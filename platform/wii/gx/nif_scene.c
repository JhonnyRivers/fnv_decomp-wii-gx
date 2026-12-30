/* Static NIF scene traversal authored by Codex, 2026-12-30. */
#include "nif_scene.h"
#include "compat/endian_wii.h"
#include <string.h>
#include <ogc/gu.h>
#include <ogc/system.h>

typedef struct { const uint8_t* p; size_t left; } SceneReader;

static int read_u32(SceneReader* r, uint32_t* out) {
    if (r->left < 4) return -1;
    *out = fnv_read_le32(r->p); r->p += 4; r->left -= 4;
    return 0;
}

static int read_u16(SceneReader* r, uint16_t* out) {
    if (r->left < 2) return -1;
    *out = fnv_read_le16(r->p); r->p += 2; r->left -= 2;
    return 0;
}

static float read_float(const uint8_t* p) {
    uint32_t bits = fnv_read_le32(p);
    float value;
    memcpy(&value, &bits, sizeof(value));
    return value;
}

static void concat(const PalGxMtx a, const PalGxMtx b, PalGxMtx out) {
    PalGxMtx result;
    guMtxConcat(a, b, result);
    memcpy(out, result, sizeof(result));
}

void pal_nif_scene_free(PalNifScene* scene) {
    if (!scene) return;
    for (size_t i = 0; i < scene->count; ++i) {
        pal_nif_mesh_free(&scene->instances[i].mesh);
        pal_free(scene->instances[i].texture_data);
    }
    pal_free(scene->instances);
    memset(scene, 0, sizeof(*scene));
}

typedef struct {
    PalFile* file;
    const PalNifIndex* index;
    PalNifScene* scene;
    uint32_t stack[64], visits;
} SceneLoader;

/* Read the diffuse path from a stream-34 Bethesda lighting shader. */
static void read_diffuse(SceneLoader* loader, SceneReader* shape, char path[260]) {
    uint32_t materials, shader;
    if (read_u32(shape, &materials) || materials > shape->left / 8) return;
    shape->p += materials * 8; shape->left -= materials * 8;
    if (shape->left < 5) return;
    shape->p += 5; shape->left -= 5; /* active material and update flag */
    if (read_u32(shape, &shader) || shader >= loader->index->block_count) return;
    PalNifBlock b = loader->index->blocks[shader];
    if (b.type >= loader->index->type_count || b.size < 20 ||
        strcmp(loader->index->types[b.type], "BSShaderPPLightingProperty")) return;
    uint8_t word[8];
    if (pal_fs_seek(loader->file, b.offset + b.size - 20, PAL_SEEK_SET) ||
        pal_fs_read(loader->file, word, 4) != 4) return;
    uint32_t set = fnv_read_le32(word);
    if (set >= loader->index->block_count) return;
    b = loader->index->blocks[set];
    if (b.type >= loader->index->type_count || b.size < 8 ||
        strcmp(loader->index->types[b.type], "BSShaderTextureSet")) return;
    if (pal_fs_seek(loader->file, b.offset, PAL_SEEK_SET) ||
        pal_fs_read(loader->file, word, 8) != 8 || !fnv_read_le32(word)) return;
    uint32_t n = fnv_read_le32(word + 4);
    if (!n || n >= 260 || n > b.size - 8 ||
        pal_fs_read(loader->file, path, n) != n) { path[0] = 0; return; }
    path[n] = 0;
}

static int visit(SceneLoader* loader, uint32_t block, const PalGxMtx parent, unsigned depth) {
    if (block == UINT32_MAX) return 0;
    if (block >= loader->index->block_count || depth >= 64 || ++loader->visits > 65536) return -1;
    for (unsigned i = 0; i < depth; ++i) if (loader->stack[i] == block) return -1;
    loader->stack[depth] = block;
    PalNifBlock b = loader->index->blocks[block];
    if (b.type >= loader->index->type_count) return -1;
    const char* type = loader->index->types[b.type];
    int node = !strcmp(type, "NiNode") || !strcmp(type, "BSFadeNode");
    int shape = !strcmp(type, "NiTriShape") || !strcmp(type, "NiTriStrips");
    if (!node && !shape) return 0;
    if (!b.size || b.size > (1u << 20)) return -1;
    uint8_t* bytes = pal_alloc(b.size, 32, PAL_ARENA_AUTO);
    if (!bytes) return -1;
    int result = -1;
    SceneReader r = {NULL, 0};
    if (pal_fs_seek(loader->file, b.offset, PAL_SEEK_SET) ||
        pal_fs_read(loader->file, bytes, b.size) != b.size) goto done;
    r.p = bytes;
    r.left = b.size;
    uint32_t name, extras, controller, collision;
    uint16_t flags, unknown;
    if (read_u32(&r, &name) || read_u32(&r, &extras) || extras > r.left / 4) goto done;
    r.p += extras * 4; r.left -= extras * 4;
    if (read_u32(&r, &controller) || read_u16(&r, &flags) ||
        read_u16(&r, &unknown) || r.left < 52) goto done;
    PalGxMtx local, world;
    float scale = read_float(r.p + 48);
    for (unsigned i = 0; i < 3; ++i) {
        for (unsigned j = 0; j < 3; ++j) local[i][j] = read_float(r.p + 12 + (i*3+j)*4) * scale;
        local[i][3] = read_float(r.p + i*4);
    }
    r.p += 52; r.left -= 52;
    uint32_t properties;
    if (read_u32(&r, &properties) || properties > r.left / 4) goto done;
    r.p += properties * 4; r.left -= properties * 4;
    if (read_u32(&r, &collision)) goto done;
    if (flags & 1u) { result = 0; goto done; }
    concat(parent, local, world);
    if (node) {
        uint32_t children;
        if (read_u32(&r, &children)) goto done;
        if (children > r.left / 4) {
            static int reported_child_count;
            if (!reported_child_count) {
                SYS_Report("[M6] NIF_CHILD_COUNT_INVALID block=%u type=%s children=%u left=%u\n",
                           block, type, children, (unsigned)r.left);
                reported_child_count = 1;
            }
            goto done;
        }
        for (uint32_t i = 0; i < children; ++i) {
            uint32_t child;
            if (read_u32(&r, &child) || visit(loader, child, world, depth + 1)) goto done;
        }
    } else {
        uint32_t data, skin;
        if (read_u32(&r, &data) || read_u32(&r, &skin)) goto done;
        /* Skinned geometry needs a separate animation path. */
        if (skin != UINT32_MAX) { result = 0; goto done; }
        PalNifScene* scene = loader->scene;
        if (scene->count == 1024) goto done;
        if (scene->count == scene->capacity) {
            size_t capacity = scene->capacity ? scene->capacity * 2 : 8;
            PalNifInstance* p = pal_realloc(scene->instances, capacity * sizeof(*p), 32, PAL_ARENA_AUTO);
            if (!p) goto done;
            scene->instances = p; scene->capacity = capacity;
        }
        PalNifInstance* instance = &scene->instances[scene->count];
        memset(instance, 0, sizeof(*instance));
        int mesh_result = pal_nif_mesh_read(loader->file, loader->index, data, &instance->mesh);
        if (mesh_result) {
            static int reported_mesh_error;
            if (!reported_mesh_error) {
                SYS_Report("[M6] NIF_MESH_BLOCK_ERROR shape=%u data=%u result=%d\n",
                           block, data, mesh_result);
                reported_mesh_error = 1;
            }
            goto done;
        }
        memcpy(instance->world, world, sizeof(world));
        read_diffuse(loader, &r, instance->diffuse);
        ++scene->count;
    }
    result = 0;
done:
    if (result) {
        static int reported_scene_error;
        if (!reported_scene_error) {
            SYS_Report("[M6] NIF_SCENE_BLOCK_ERROR block=%u type=%s depth=%u size=%u left=%u\n",
                       block, type, depth, b.size, (unsigned)r.left);
            reported_scene_error = 1;
        }
    }
    pal_free(bytes);
    return result;
}

int pal_nif_scene_read(PalFile* file, const PalNifIndex* index, PalNifScene* scene) {
    if (!scene) return -1;
    memset(scene, 0, sizeof(*scene));
    if (!file || !index || index->stream_version != 34 || index->user_version != 11 ||
        !index->blocks || !index->types || pal_fs_seek(file, index->footer_offset, PAL_SEEK_SET)) return -1;
    uint8_t word[4];
    if (pal_fs_read(file, word, 4) != 4) return -1;
    uint32_t roots = fnv_read_le32(word);
    if (!roots || roots > index->block_count || roots > 4096) return -1;
    /* Read all root references first because traversal seeks within the file. */
    uint32_t* refs = pal_alloc(roots * sizeof(*refs), 32, PAL_ARENA_AUTO);
    if (!refs) return -1;
    for (uint32_t i = 0; i < roots; ++i) {
        if (pal_fs_read(file, word, 4) != 4) { pal_free(refs); return -1; }
        refs[i] = fnv_read_le32(word);
    }
    const PalGxMtx identity = {{1,0,0,0},{0,1,0,0},{0,0,1,0}};
    SceneLoader loader = {file, index, scene, {0}, 0};
    int result = 0;
    for (uint32_t i = 0; i < roots; ++i) if (visit(&loader, refs[i], identity, 0)) { result = -1; break; }
    pal_free(refs);
    if (result || !scene->count) { pal_nif_scene_free(scene); return -1; }
    return 0;
}

/* O0 avoids the observed stall with multiple instances on Broadway.
 * The optimized build's stall remains under investigation. */
__attribute__((optimize("O0"))) int pal_nif_scene_draw(const PalNifScene* scene, PalGxMtx view) {
    if (!scene || !scene->count || !scene->instances) return -1;
    for (size_t i = 0; i < scene->count; ++i) {
        const PalNifInstance* instance = &scene->instances[i];
        PalGxMtx model_view __attribute__((aligned(32)));
        guMtxConcat(view, instance->world, model_view);
        for (size_t offset = 0; offset < instance->mesh.index_count; offset += 65535) {
            size_t n = instance->mesh.index_count - offset;
            if (n > 65535) n = 65535;
            if (pal_gx_draw(instance->mesh.vertices, instance->mesh.vertex_count,
                            instance->mesh.indices + offset, n, model_view,
                            instance->texture.valid ? &instance->texture : NULL)) return -1;
        }
    }
    return 0;
}

void pal_nif_scene_transform(PalNifScene* scene, const PalGxMtx transform) {
    if (!scene || !transform) return;
    for (size_t i = 0; i < scene->count; ++i)
        concat(transform, scene->instances[i].world, scene->instances[i].world);
}

int pal_nif_scene_append(PalNifScene* dst, PalNifScene* src) {
    if (!dst || !src || dst == src || src->count > 4096 - dst->count) return -1;
    size_t count = dst->count + src->count;
    if (count > dst->capacity) {
        PalNifInstance* p = pal_realloc(dst->instances, count * sizeof(*p), 32, PAL_ARENA_AUTO);
        if (!p) return -1;
        dst->instances = p; dst->capacity = count;
    }
    if (src->count) memcpy(dst->instances + dst->count, src->instances, src->count * sizeof(*src->instances));
    dst->count = count;
    pal_free(src->instances);
    memset(src, 0, sizeof(*src));
    return 0;
}
