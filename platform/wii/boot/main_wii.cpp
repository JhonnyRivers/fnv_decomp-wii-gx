// platform/wii/boot/main_wii.cpp
// M0 minimal Wii boot target for fnv_decomp-wii-gx.
// Verifies devkitPPC + libogc 3.x (Tuxedo) boot, MEM1/MEM2 arena detection,
// 4:3 / 16:9 video setup, OSReport output, and GDB symbol resolution.

#include <gccore.h>
#include <ogc/conf.h>
#include <ogc/libversion.h>
#include <ogc/pad.h>
#include <ogc/system.h>
#include <tuxedo/thread.h>
#include <wiiuse/wpad.h>

#include <cstdint>
#include <cstdio>
#include <cstdlib>

extern "C" int fnv_wii_m1_compat_selftest(void);

extern "C" int pal_fs_header_selftest(void);
extern "C" int pal_os_selftest(void);

namespace {

void* g_xfb = nullptr;
GXRModeObj* g_rmode = nullptr;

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

    WPAD_Init();
    PAD_Init();

    std::printf("\x1b[2;0H");
    log_both("========================================");
    log_both("[M0] fnv_decomp-wii-gx bootstrap");
    log_both("[M0] BOOT_OK");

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

    const int compat_result = fnv_wii_m1_compat_selftest();
    log_both(compat_result == 0 ? "[M1] COMPAT_OK" : "[M1] COMPAT_FAILED");
    const int header_result = pal_fs_header_selftest();
    log_both(header_result == 0 ? "[M2] HEADER_OK" : "[M2] HEADER_FAILED");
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
    while (SYS_MainLoop()) {
        WPAD_ScanPads();
        PAD_ScanPads();

        const u32 wpad_down = WPAD_ButtonsDown(0);
        const u16 pad_down = PAD_ButtonsDown(0);

        frame = fnv_wii_m0_heartbeat(frame);
        if (frame == 10u) {
            log_both("[M0] FRAMES_10_OK");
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

        VIDEO_WaitVSync();
    }

    return 0;
}
