// Wii test integration authored by Codex, 2026-12-30.
// platform/wii/boot/main_wii.cpp
// M0 minimal Wii boot target for fnv_decomp-wii-gx.
// Verifies devkitPPC + libogc 3.x (Tuxedo) boot, MEM1/MEM2 arena detection,
// 4:3 / 16:9 video setup, OSReport output, and GDB symbol resolution.

#include <gccore.h>
#include <ogc/conf.h>
#include <ogc/ios.h>
#include <ogc/libversion.h>
#include <ogc/pad.h>
#include <ogc/system.h>
#include <ogc/lwp_watchdog.h>
#include <tuxedo/thread.h>
#include <wiiuse/wpad.h>

#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <cmath>
#include "input/pal_input.h"
#include "audio/pal_audio.h"
#include "audio/pal_dsp_adpcm.h"
#include "pal/pal_memory.h"
#include "pal/pal_fs.h"
#include "pal/pal_records.h"
#include "pal/pal_nif_index.h"
#include "pal/pal_bsa.h"
#include "pal/pal_world_static.h"
#include "gx/pal_gx.h"
#include "gx/ni_tri_shape_gx.h"
#include "gx/nif_scene.h"
#include "gx/world_camera.h"
#include "gx/dds_cmpr.h"
#include "pal/pal_math.h"

extern "C" int fnv_wii_m1_compat_selftest(void);

extern "C" int pal_fs_header_selftest(void);
extern "C" int pal_os_selftest(void);
extern "C" int pal_memory_selftest(void);
extern "C" int pal_fs_selftest(void);
extern "C" int pal_math_ref_selftest(void);

namespace {

void* g_xfb = nullptr;
GXRModeObj* g_rmode = nullptr;
// Synthetic PCM smoke sample authored by Codex. No game assets are required.
alignas(32) int16_t g_audio_smoke[4800];
alignas(32) uint8_t g_dsp_smoke[0x60 + ((4800 + 13) / 14) * 8];
PalNifScene g_world_scene = {};
PalStaticReference g_world_reference = {};
PalWorldCamera g_camera = {};

// Dedicated non-inlined function used by tools/gdb_verify.py to verify symbol resolution.
extern "C" __attribute__((noinline)) uint32_t fnv_wii_m0_heartbeat(uint32_t frame) {
    return frame + 1u;
}

void log_both(const char* line) {
    SYS_Report("%s\n", line);
    std::printf("%s\n", line);
}

void log_memory_arenas() {
    char buf[160];
    const uint32_t mem1_size = SYS_GetArena1Size();
    const uint32_t mem1_lo = reinterpret_cast<uint32_t>(SYS_GetArena1Lo());
    const uint32_t mem1_hi = reinterpret_cast<uint32_t>(SYS_GetArena1Hi());

#if defined(HW_RVL)
    const uint32_t mem2_size = SYS_GetArena2Size();
    const uint32_t mem2_lo = reinterpret_cast<uint32_t>(SYS_GetArena2Lo());
    const uint32_t mem2_hi = reinterpret_cast<uint32_t>(SYS_GetArena2Hi());
#else
    const uint32_t mem2_size = 0;
    const uint32_t mem2_lo = 0;
    const uint32_t mem2_hi = 0;
#endif

    std::snprintf(buf, sizeof(buf),
                  "[M0] MEM1 Arena: %u bytes (%.2f MiB) [0x%08x - 0x%08x]",
                  mem1_size, static_cast<double>(mem1_size) / (1024.0 * 1024.0),
                  mem1_lo, mem1_hi);
    log_both(buf);

    std::snprintf(buf, sizeof(buf),
                  "[M0] MEM2 Arena: %u bytes (%.2f MiB) [0x%08x - 0x%08x]",
                  mem2_size, static_cast<double>(mem2_size) / (1024.0 * 1024.0),
                  mem2_lo, mem2_hi);
    log_both(buf);
}

void log_pal_math_benchmark() {
    PalMat4 a = {{{1.25f, -0.5f, 2.0f, 0.25f},
                  {-1.0f, 3.0f, 0.75f, 2.5f},
                  {0.125f, -2.0f, 1.5f, 4.0f},
                  {2.0f, 0.5f, -1.25f, 1.0f}}};
    PalMat4 b = {{{0.5f, 1.0f, -2.0f, 0.25f},
                  {3.0f, -1.5f, 0.75f, 2.0f},
                  {-0.25f, 4.0f, 1.25f, -0.5f},
                  {1.5f, 0.125f, 2.0f, -3.0f}}};
    PalMat4 out;
    constexpr unsigned iterations = 8192;
    uint64_t start = gettime();
    for (unsigned i = 0; i < iterations; ++i) pal_mat4_mul_ref(&out, &a, &b);
    uint32_t ref_us = static_cast<uint32_t>(ticks_to_microsecs(gettime() - start));
    volatile float sink = out.m[0][0];
    start = gettime();
    for (unsigned i = 0; i < iterations; ++i) pal_mat4_mul_ps(&out, &a, &b);
    uint32_t ps_us = static_cast<uint32_t>(ticks_to_microsecs(gettime() - start));
    sink = out.m[0][0];
    SYS_Report("[M3] MAT4_BENCH iterations=%u ref_us=%u ps_us=%u sink=%.3f\n",
               iterations, ref_us, ps_us, static_cast<double>(sink));
}

// Codex: load and place a static reference using the open archive indices.
bool load_reference(const PalStaticReference& ref, PalBsaIndex* meshes, PalBsaIndex* textures) {
    char path[280];
    int written = std::snprintf(path, sizeof(path), "meshes/%s", ref.model);
    if (written < 0 || static_cast<size_t>(written) >= sizeof(path)) return false;
    void* bytes = nullptr; size_t size = 0;
    int loaded = pal_bsa_read(meshes, path, 16u << 20, &bytes, &size);
    if (loaded) {
        static bool reported_bsa_miss = false;
        if (!reported_bsa_miss) {
            SYS_Report("[M6] WORLD_FIRST_BSA_READ_FAIL rc=%d path=%s\n", loaded, path);
            reported_bsa_miss = true;
        }
        return false;
    }
    PalFile* file = pal_fs_open_memory(bytes, size);
    PalNifIndex index = {};
    PalNifScene scene = {};
    int index_result = file ? pal_nif_index_read(file, &index) : -1;
    int scene_result = !index_result ? pal_nif_scene_read(file, &index, &scene) : -1;
    bool ok = file && !index_result && !scene_result;
    if (!ok) {
        static bool reported_nif_failure = false;
        if (!reported_nif_failure) {
            SYS_Report("[M6] WORLD_FIRST_NIF_FAIL index=%d scene=%d path=%s\n",
                       index_result, scene_result, path);
            reported_nif_failure = true;
        }
    }
    pal_nif_index_free(&index);
    pal_fs_close(file);
    pal_free(bytes);
    if (!ok) return false;
    if (textures) {
        for (size_t i = 0; i < scene.count; ++i) {
            PalNifInstance& instance = scene.instances[i];
            if (!instance.diffuse[0]) continue;
            void* dds = nullptr; size_t dds_size = 0;
            if (pal_bsa_read(textures, instance.diffuse, 16u << 20, &dds, &dds_size)) continue;
            unsigned width = 0, height = 0;
            int format = 0;
            if (!pal_dds_gx(dds, dds_size, &instance.texture_data, &width, &height, &format) &&
                pal_gx_texture_init(&instance.texture, instance.texture_data, width, height,
                                    format == PAL_DDS_CMPR ? GX_TF_CMPR : GX_TF_RGB5A3)) {
                pal_free(instance.texture_data);
                instance.texture_data = nullptr;
            }
            pal_free(dds);
        }
    }
    float x = ref.rotation[0], y = ref.rotation[1];
    float z = ref.rotation[2];
    float sx = std::sin(x), cx = std::cos(x), sy = std::sin(y), cy = std::cos(y);
    float sz = std::sin(z), cz = std::cos(z);
    PalGxMtx transform = {
        {cz*cy, cz*sy*sx-sz*cx, cz*sy*cx+sz*sx, ref.position[0]},
        {sz*cy, sz*sy*sx+cz*cx, sz*sy*cx-cz*sx, ref.position[1]},
        {-sy, cy*sx, cy*cx, ref.position[2]}
    };
    for (unsigned row = 0; row < 3; ++row)
        for (unsigned col = 0; col < 3; ++col) transform[row][col] *= ref.scale;
    pal_nif_scene_transform(&scene, transform);
    ok = !pal_nif_scene_append(&g_world_scene, &scene);
    pal_nif_scene_free(&scene);
    return ok;
}

// Load a bounded set of static references from one cell.
bool load_world_scene(const char* plugin_path, const char* archive_path, const char* textures_path,
                      uint32_t target_cell = 0) {
    PalFile* plugin = pal_fs_open(plugin_path, "rb");
    if (!plugin) return false;
    // The first exterior cell can contain many marker references before its
    // first mesh. Keep this bounded buffer off the small Wii thread stack.
    constexpr size_t reference_capacity = 256;
    PalStaticReference* refs = static_cast<PalStaticReference*>(
        pal_alloc(reference_capacity * sizeof(PalStaticReference), 32, PAL_ARENA_AUTO));
    if (!refs) { pal_fs_close(plugin); return false; }
    size_t count = 0;
    int found = target_cell ? pal_world_read_cell_id(plugin, target_cell, refs,
                                                      reference_capacity, &count)
                            : pal_world_read_cell(plugin, refs, reference_capacity, &count);
    pal_fs_close(plugin);
    if (found || !count) {
        SYS_Report("[M6] WORLD_CELL_SCAN_FAILED result=%d refs=%u\n", found,
                   static_cast<unsigned>(count));
        pal_free(refs); return false;
    }
    PalFile* archive = pal_fs_open(archive_path, "rb");
    if (!archive) {
        SYS_Report("[M6] WORLD_MESH_ARCHIVE_OPEN_FAILED\n");
        pal_free(refs); return false;
    }
    PalBsaIndex* meshes = pal_bsa_open(archive);
    bool same_archive = !std::strcmp(archive_path, textures_path);
    PalFile* textures = same_archive ? archive : pal_fs_open(textures_path, "rb");
    PalBsaIndex* texture_index = same_archive ? meshes : pal_bsa_open(textures);
    bool loaded = false;
    if (!meshes) SYS_Report("[M6] WORLD_MESH_BSA_INDEX_FAILED\n");
    unsigned attempts = 0;
    for (size_t i = 0; meshes && i < count; ++i) {
        ++attempts;
        bool reference_loaded = load_reference(refs[i], meshes, texture_index);
        if (reference_loaded && !loaded) {
            g_world_reference = refs[i];
            loaded = true;
        }
    }
    if (loaded)
        SYS_Report("[M6] WORLD_SCENE_LOADED refs=%u attempts=%u meshes=%u vertices=%u indices=%u first=%s\n",
                   static_cast<unsigned>(count), attempts, static_cast<unsigned>(g_world_scene.count),
                   static_cast<unsigned>(g_world_scene.count ? g_world_scene.instances[0].mesh.vertex_count : 0),
                   static_cast<unsigned>(g_world_scene.count ? g_world_scene.instances[0].mesh.index_count : 0),
                   g_world_reference.model);
    else if (meshes)
        SYS_Report("[M6] WORLD_MESHES_NOT_FOUND refs=%u attempts=%u first=%s\n",
                   static_cast<unsigned>(count), attempts, refs[0].model);
    if (!same_archive) { pal_bsa_close(texture_index); pal_fs_close(textures); }
    pal_bsa_close(meshes);
    pal_fs_close(archive);
    pal_free(refs);
    return loaded;
}

// Frame the loaded reference while the world camera is being integrated.
void frame_world_scene(Mtx view, float* far_z) {
    float low[3] = {1e30f, 1e30f, 1e30f}, high[3] = {-1e30f, -1e30f, -1e30f};
    for (size_t i = 0; i < g_world_scene.count; ++i) {
        const PalNifInstance& instance = g_world_scene.instances[i];
        for (size_t j = 0; j < instance.mesh.vertex_count; ++j) {
            const PalGxVertex& v = instance.mesh.vertices[j];
            for (unsigned k = 0; k < 3; ++k) {
                float p = instance.world[k][0]*v.x + instance.world[k][1]*v.y +
                          instance.world[k][2]*v.z + instance.world[k][3];
                if (p < low[k]) low[k] = p;
                if (p > high[k]) high[k] = p;
            }
        }
    }
    float extent = 1.0f;
    float position[3];
    for (unsigned k = 0; k < 3; ++k) {
        float span = high[k] - low[k];
        if (span > extent) extent = span;
        position[k] = (low[k] + high[k]) * 0.5f;
    }
    position[1] -= extent * 3.0f;
    pal_camera_init(&g_camera, position, extent * 1.5f);
    pal_camera_view(&g_camera, view);
    *far_z = extent * 10.0f + 100.0f;
}

// Project the first triangle's centroid to sample a covered EFB pixel.
bool scene_sample(const Mtx view, float aspect, unsigned* x, unsigned* y) {
    if (!g_world_scene.count) return false;
    const PalNifInstance& instance = g_world_scene.instances[0];
    if (instance.mesh.index_count < 3) return false;
    Mtx model_view __attribute__((aligned(32)));
    guMtxConcat(view, instance.world, model_view);
    float p[3] = {};
    for (unsigned i = 0; i < 3; ++i) {
        const PalGxVertex& v = instance.mesh.vertices[instance.mesh.indices[i]];
        for (unsigned k = 0; k < 3; ++k)
            p[k] += (model_view[k][0]*v.x + model_view[k][1]*v.y +
                     model_view[k][2]*v.z + model_view[k][3]) / 3.0f;
    }
    if (!(p[2] < -0.1f)) return false;
    float nx = p[0] / (-p[2] * 0.577350269f * aspect);
    float ny = p[1] / (-p[2] * 0.577350269f);
    if (!(nx > -1 && nx < 1 && ny > -1 && ny < 1)) return false;
    *x = static_cast<unsigned>((nx + 1) * 0.5f * g_rmode->fbWidth);
    *y = static_cast<unsigned>((1 - ny) * 0.5f * g_rmode->efbHeight);
    return true;
}

#ifdef FNV_WII_DEV_SD
bool probe_record_stream(const char* path, bool fixture) {
    PalFile* file = pal_fs_open(path, "rb");
    if (!file) return false;
    PalRecordReader reader;
    PalRecord record;
    bool ok = !pal_records_init(&reader, file) &&
              pal_records_next(&reader, &record) == 1 && !memcmp(record.type, "TES4", 4);
    if (ok && fixture) {
        uint8_t bytes[4];
        ok = pal_records_next(&reader, &record) == 1 && !memcmp(record.type, "STAT", 4) &&
             record.depth == 1 && pal_records_read(&reader, &record, 0, bytes, 4) == 4 &&
             bytes[0] == 0x11 && pal_records_next(&reader, &record) == 0;
    }
    pal_fs_close(file);
    return ok;
}
bool probe_nif_fixture() {
    PalFile* archive = pal_fs_open("Data/fixture.bsa", "rb");
    if (!archive) return false;
    void* raw = nullptr;
    size_t raw_size = 0;
    bool ok = !pal_bsa_load(archive, "MESHES/raw.bin", 1024, &raw, &raw_size) &&
                 raw_size == 11 && !memcmp(raw, "PAL fixture", 11);
    pal_free(raw);
    pal_fs_close(archive);
    if (ok) ok = load_world_scene("Data/world.bin", "Data/fixture.bsa", "Data/fixture.bsa") &&
                 g_world_scene.count == 4 && g_world_reference.base_id == 7 &&
                 g_world_reference.cell_id == 42 &&
                 g_world_scene.instances[0].mesh.vertex_count == 3 &&
                 g_world_scene.instances[1].mesh.index_count == 3 &&
                 g_world_scene.instances[0].texture.valid &&
                 g_world_scene.instances[1].texture.valid &&
                 g_world_scene.instances[0].world[0][3] > 1.09f;
    if (!ok) pal_nif_scene_free(&g_world_scene);
    return ok;
}
#endif

} // namespace

int main(int argc, char** argv) {
    (void)argc;
    (void)argv;

    VIDEO_Init();
    CONF_Init();

    g_rmode = VIDEO_GetPreferredMode(nullptr);
    const s32 aspect = CONF_GetAspectRatio();
    const bool is_widescreen = (aspect == CONF_ASPECT_16_9);

    // Adjust VI horizontal scaling hints consistently for 16:9 anamorphic vs 4:3.
    if (is_widescreen) {
        g_rmode->viWidth = 678;
        g_rmode->viXOrigin = (VI_MAX_WIDTH_NTSC - 678) / 2;
    } else {
        g_rmode->viWidth = 640;
        g_rmode->viXOrigin = (VI_MAX_WIDTH_NTSC - 640) / 2;
    }

    g_xfb = MEM_K0_TO_K1(SYS_AllocateFramebuffer(g_rmode));
    CON_Init(g_xfb, 20, 20, g_rmode->fbWidth, g_rmode->xfbHeight,
             g_rmode->fbWidth * VI_DISPLAY_PIX_SZ);

    VIDEO_Configure(g_rmode);
    VIDEO_SetNextFramebuffer(g_xfb);
    VIDEO_SetBlack(false);
    VIDEO_Flush();
    VIDEO_WaitVSync();
    if (g_rmode->viTVMode & VI_NON_INTERLACE) {
        VIDEO_WaitVSync();
    }

    const int input_init_result = pal_input_init();
    const int audio_init_result = pal_audio_init();
    // Synthetic ADPCM test tone authored by Codex. No game audio is included.
    g_dsp_smoke[2] = 0x12; g_dsp_smoke[3] = 0xc0; // 4800 samples
    g_dsp_smoke[10] = 0xbb; g_dsp_smoke[11] = 0x80; // 48000 Hz
    for (unsigned i = 0; i < 4800; ++i) {
        const unsigned frame = i / 14, sample = i % 14, phase = i % 110;
        const int value = static_cast<int>((phase < 55 ? phase : 110 - phase) / 4) - 7;
        uint8_t* block = &g_dsp_smoke[0x60 + frame * 8];
        block[0] = 7;
        block[1 + sample / 2] |= static_cast<uint8_t>((value & 15) << ((sample & 1) ? 0 : 4));
    }
    const int dsp_decode_result = pal_dsp_decode(g_dsp_smoke, sizeof(g_dsp_smoke),
                                                  g_audio_smoke, 4800, nullptr);
    const PalAudioPcm smoke_pcm = {g_audio_smoke, 4800, 48000, 1};
    const PalAudioVoice smoke_voice = dsp_decode_result == 0
        ? pal_audio_play(&smoke_pcm, 0.1f) : PAL_AUDIO_INVALID_VOICE;

    std::printf("\x1b[2;0H");
    log_both("========================================");

    // Synthetic geometry authored by Codex exercises the native GX path.
    const int gx_result = pal_gx_init(g_rmode, g_xfb);
    if (gx_result != 0) log_both("[M4] GX_INIT_FAILED");
    Mtx view;
    guMtxIdentity(view);
    view[2][3] = -3.0f;
    float scene_far = 100.0f;
    log_both("[M0] fnv_decomp-wii-gx bootstrap");
    log_both("[M0] BOOT_OK");
    log_both(input_init_result == 0 && pal_input_selftest() == 0
                 ? "[M5] INPUT_OK" : "[M5] INPUT_FAILED");
    log_both(pal_dsp_selftest() == 0 ? "[M5] DSP_ADPCM_OK" : "[M5] DSP_ADPCM_FAILED");
    if (audio_init_result != 0 || smoke_voice == PAL_AUDIO_INVALID_VOICE)
        log_both("[M5] AUDIO_START_FAILED");

    char buf[160];
    std::snprintf(buf, sizeof(buf), "[M0] libogc: %s", _V_STRING);
    log_both(buf);

    std::snprintf(buf, sizeof(buf),
                  "[M0] Video: %ux%u (viWidth=%u, viXOrigin=%u) aspect=%s progressive=%s",
                  static_cast<unsigned>(g_rmode->fbWidth),
                  static_cast<unsigned>(g_rmode->xfbHeight),
                  static_cast<unsigned>(g_rmode->viWidth),
                  static_cast<unsigned>(g_rmode->viXOrigin),
                  is_widescreen ? "16:9" : "4:3",
                  (g_rmode->viTVMode & VI_NON_INTERLACE) ? "yes" : "no");
    log_both(buf);

    log_memory_arenas();
#if defined(HW_RVL)
    {
        /* Confirm active IOS at runtime (do not assume meta.xml preserved IOS58). @codex, 2027-01-02. */
        const s32 ios_ver = IOS_GetVersion();
        const s32 ios_maj = IOS_GetRevisionMajor();
        const s32 ios_min = IOS_GetRevisionMinor();
        std::snprintf(buf, sizeof(buf),
                      "[M2] IOS_VERSION=%d rev=%d.%d ios58=%s",
                      static_cast<int>(ios_ver),
                      static_cast<int>(ios_maj),
                      static_cast<int>(ios_min),
                      ios_ver == 58 ? "yes" : "no");
        log_both(buf);
    }
#endif
    const int memory_result = pal_mem_init();
    log_both(memory_result == 0 && pal_memory_selftest() == 0
                 ? "[M2] MEMORY_OK" : "[M2] MEMORY_FAILED");
    if (memory_result == 0) pal_mem_report();
    log_both(memory_result == 0 && pal_fs_selftest() == 0
                 ? "[M2] FILESYSTEM_OK" : "[M2] FILESYSTEM_FAILED");
#ifdef FNV_WII_DEV_SD
    log_both("[M2] DEV_SD_MOUNT_BEGIN");
    if (pal_fs_mount_dev_sd() == 0) {
        PalBethesdaHeaderInfo info;
        if (probe_record_stream("Data/fixture.bin", true))
            log_both("[M2] DEV_SD_FIXTURE_OK");
        if (probe_nif_fixture()) {
            log_both("[M2] BSA_FIXTURE_OK");
            log_both("[M4] NIF_INDEX_FIXTURE_OK");
            log_both("[M6] STATIC_REFERENCE_FIXTURE_OK");
        }
        if (pal_fs_probe_file("Data/FalloutNV.esm", &info) == 0 && info.type == PAL_HDR_TES4 &&
            probe_record_stream("Data/FalloutNV.esm", false)) {
            log_both("[M2] GAME_DATA_RECORD_OK");
            if (load_world_scene("Data/FalloutNV.esm", "Data/Fallout - Meshes.bsa",
                                 "Data/Fallout - Meshes.bsa", 0x00105659))
                log_both("[M6] STATIC_REFERENCE_LOADED");
            else
                log_both("[M6] STATIC_REFERENCE_LOAD_FAILED");
        } else {
            log_both("[M2] GAME_DATA_UNAVAILABLE");
        }
    } else {
        log_both("[M2] DEV_SD_UNAVAILABLE");
    }
#endif

#ifndef FNV_WII_DEV_SD
    if (pal_fs_init(nullptr) == 0) {
        std::snprintf(buf, sizeof(buf), "[M2] USB_MOUNT_OK backend=%s root=%s",
                      pal_fs_get_backend_name(),
                      pal_fs_get_root() ? pal_fs_get_root() : "?");
        log_both(buf);
        uint64_t probed_bytes = 0;
        uint32_t probed_crc = 0;
        const u64 t0 = gettime();
        if (pal_fs_stream_crc32_probe("Data/FalloutNV.esm", 32768u, 262144u,
                                      &probed_bytes, &probed_crc) == 0) {
            const u64 elapsed_us = ticks_to_microsecs(gettime() - t0);
            const unsigned kbps = elapsed_us > 0
                ? static_cast<unsigned>((probed_bytes * 1000000ULL) / (elapsed_us * 1024ULL))
                : 0u;
            std::snprintf(buf, sizeof(buf),
                          "[M2] USB_STREAM_PROBE_OK bytes=%llu crc32=0x%08x us=%llu kbps=%u",
                          static_cast<unsigned long long>(probed_bytes),
                          static_cast<unsigned>(probed_crc),
                          static_cast<unsigned long long>(elapsed_us),
                          kbps);
            log_both(buf);
        } else {
            log_both("[M2] USB_STREAM_PROBE_UNAVAILABLE");
        }
        if (load_world_scene("Data/FalloutNV.esm", "Data/Fallout - Meshes.bsa",
                             "Data/Fallout - Textures.bsa", 0x00105659))
            log_both("[M6] STATIC_REFERENCE_LOADED");
        else
            log_both("[M6] STATIC_REFERENCE_UNAVAILABLE");
    } else {
        log_both("[M2] USB_UNAVAILABLE");
    }
#endif
    if (g_world_scene.count) frame_world_scene(view, &scene_far);

    const int compat_result = fnv_wii_m1_compat_selftest();
    log_both(compat_result == 0 ? "[M1] COMPAT_OK" : "[M1] COMPAT_FAILED");
    const int header_result = pal_fs_header_selftest();
    log_both(header_result == 0 ? "[M2] HEADER_OK" : "[M2] HEADER_FAILED");
    const int math_result = pal_math_ref_selftest();
    log_both(math_result == 0 ? "[M3] MATH_REF_OK" : "[M3] MATH_REF_FAILED");
    if (math_result == 0) log_pal_math_benchmark();
    log_both(pal_camera_selftest() == 0 ? "[M6] CAMERA_OK" : "[M6] CAMERA_FAILED");
    const int os_result = pal_os_selftest();
    log_both(os_result == 0 ? "[M2] OS_OK" : "[M2] OS_FAILED");

    KThread* self = KThreadGetSelf();
    std::snprintf(buf, sizeof(buf),
                  "[M0] Tuxedo KThread: %p prio=0x%02x %s",
                  static_cast<void*>(self),
                  self ? static_cast<unsigned>(self->prio) : 0u,
                  self ? "OK" : "MISSING");
    log_both(buf);

    log_both("[M0] Ready. Press HOME (Wiimote) or START (GC) to exit.");
    log_both("========================================");

    uint32_t frame = 0;
    uint64_t last_tick = gettime();
    bool audio_reported = false;
    while (SYS_MainLoop()) {
        pal_input_poll();
        uint64_t now = gettime();
        float dt = ticks_to_microsecs(now - last_tick) * 0.000001f;
        last_tick = now;
        if (g_world_scene.count) {
            PalInputState input = {};
            if (!pal_input_get(0, &input)) pal_camera_update(&g_camera, &input, dt);
            pal_camera_view(&g_camera, view);
        }
        pal_audio_update();
        if (gx_result == 0) {
            pal_gx_begin(60.0f, is_widescreen ? 16.0f / 9.0f : 4.0f / 3.0f, 0.1f, scene_far);
            uint8_t pre_draw_corner[4] = {};
            if (g_world_scene.count && frame == 2u) pal_gx_read_pixel(4, 4, pre_draw_corner);
            int draw_result;
            if (g_world_scene.count)
                draw_result = pal_nif_scene_draw(&g_world_scene, view);
            else
                draw_result = pal_gx_draw_ni_fixture(view);
            if (draw_result != 0) {
                SYS_Report("[M4] GX_DRAW_FAILED\n");
            } else {
                if (frame == (g_world_scene.count ? 2u : 0u)) {
                    uint8_t center[4] = {}, corner[4] = {};
                    unsigned sample_x = g_rmode->fbWidth / 2, sample_y = g_rmode->efbHeight / 2;
                    bool projected = scene_sample(view, is_widescreen ? 16.0f / 9.0f : 4.0f / 3.0f,
                                                  &sample_x, &sample_y);
                    pal_gx_read_pixel(sample_x, sample_y, center);
                    pal_gx_read_pixel(4, 4, corner);
                    SYS_Report("[M4] GX_EFB_%s projected=%u sample=%u,%u center=%u,%u,%u corner=%u,%u,%u pre=%u,%u,%u\n",
                               (center[0] != corner[0] || center[1] != corner[1] ||
                                center[2] != corner[2]) ? "PIXELS_OK" : "PIXELS_FAILED",
                               projected ? 1u : 0u, sample_x, sample_y,
                               center[0], center[1], center[2], corner[0], corner[1], corner[2],
                               pre_draw_corner[0], pre_draw_corner[1], pre_draw_corner[2]);
                }
                pal_gx_present();
            }
        }
        if (smoke_voice && !audio_reported && !pal_audio_voice_active(smoke_voice)) {
            log_both("[M5] AUDIO_PCM_COMPLETE");
            audio_reported = true;
        }

        const u32 wpad_down = WPAD_ButtonsDown(0);
        const u16 pad_down = PAD_ButtonsDown(0);

        frame = fnv_wii_m0_heartbeat(frame);
        if (frame == 10u) {
            SYS_Report("[M0] FRAMES_10_OK\n");
            if (gx_result == 0) SYS_Report("[M4] GX_FRAME_SUBMITTED\n");
        }

#ifdef FNV_WII_AUTOTEST_EXIT
        if (frame >= 30u) {
            log_both("[M0] AUTOTEST_EXIT_OK");
            break;
        }
#endif

        if ((wpad_down & WPAD_BUTTON_HOME) || (pad_down & PAD_BUTTON_START)) {
            log_both("[M0] EXIT_REQUESTED");
            break;
        }

        if (gx_result != 0) VIDEO_WaitVSync();
    }

    pal_input_shutdown();
    pal_audio_shutdown();
    pal_gx_shutdown();
    pal_fs_shutdown();
    pal_nif_scene_free(&g_world_scene);
    pal_mem_shutdown();
    return 0;
}
