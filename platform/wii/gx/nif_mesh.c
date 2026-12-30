/* Static NIF mesh decoder authored by Codex, 2026-12-30. */
#include "nif_mesh.h"
#include "pal/pal_memory.h"
#include "compat/endian_wii.h"
#include <string.h>

typedef struct { const unsigned char* p; size_t left; } Reader;
static const unsigned char* consume(Reader* r, size_t n) {
    if (n > r->left) return NULL;
    const unsigned char* p = r->p;
    r->p += n; r->left -= n;
    return p;
}
static int num(Reader* r, unsigned n, uint32_t* value) {
    const unsigned char* p = consume(r, n);
    if (!p) return -1;
    *value = n == 4 ? fnv_read_le32(p) : n == 2 ? fnv_read_le16(p) : *p;
    return 0;
}
static float real(const unsigned char* p) {
    uint32_t bits = fnv_read_le32(p);
    float value;
    memcpy(&value, &bits, sizeof(value));
    return value;
}
static uint8_t channel(float v) {
    if (!(v > 0)) return 0;
    if (v >= 1) return 255;
    return (uint8_t)(v * 255 + 0.5f);
}
void pal_nif_mesh_free(PalNifMesh* mesh) {
    if (!mesh) return;
    pal_free(mesh->vertices);
    pal_free(mesh->indices);
    memset(mesh, 0, sizeof(*mesh));
}

int pal_nif_mesh_read(PalFile* file, const PalNifIndex* index, unsigned block, PalNifMesh* mesh) {
    if (!mesh) return -1;
    memset(mesh, 0, sizeof(*mesh));
    if (!file || !index || index->stream_version != 34 || block >= index->block_count ||
        !index->blocks || !index->types) return -1;
    PalNifBlock b = index->blocks[block];
    if (b.type >= index->type_count || !b.size || b.size > (16u << 20)) return -1;
    int strips = !strcmp(index->types[b.type], "NiTriStripsData");
    if (!strips && strcmp(index->types[b.type], "NiTriShapeData")) return -1;
    unsigned char* bytes = pal_alloc(b.size, 32, PAL_ARENA_AUTO);
    if (!bytes) return -1;
    if (pal_fs_seek(file, b.offset, PAL_SEEK_SET) || pal_fs_read(file, bytes, b.size) != b.size) {
        pal_free(bytes); return -1;
    }
    Reader r = {bytes, b.size};
    uint32_t count, flags, present, triangles, points;
    const unsigned char* p;
    /* Group ID, vertex count, keep/compress flags, vertex presence. */
    if (!consume(&r, 4) || num(&r, 2, &count) || !count || !consume(&r, 2) ||
        num(&r, 1, &present) || !present || !(p = consume(&r, count * 12u))) goto fail;
    mesh->vertices = pal_alloc(count * sizeof(PalGxVertex), 32, PAL_ARENA_AUTO);
    if (!mesh->vertices) goto fail;
    mesh->vertex_count = count;
    for (unsigned i = 0; i < count; ++i) {
        PalGxVertex* v = &mesh->vertices[i];
        v->x = real(p + i * 12); v->y = real(p + i * 12 + 4); v->z = real(p + i * 12 + 8);
        v->r = v->g = v->b = v->a = 255; v->u = v->v = 0;
    }
    if (num(&r, 2, &flags) || num(&r, 1, &present)) goto fail;
    if (present && !consume(&r, count * ((flags & 0x1000) ? 36u : 12u))) goto fail;
    if (!consume(&r, 16) || num(&r, 1, &present)) goto fail;
    if (present) {
        p = consume(&r, count * 16u);
        if (!p) goto fail;
        for (unsigned i = 0; i < count; ++i) {
            PalGxVertex* v = &mesh->vertices[i];
            v->r = channel(real(p + i * 16)); v->g = channel(real(p + i * 16 + 4));
            v->b = channel(real(p + i * 16 + 8)); v->a = channel(real(p + i * 16 + 12));
        }
    }
    if (flags & 1) {
        p = consume(&r, count * 8u);
        if (!p) goto fail;
        for (unsigned i = 0; i < count; ++i) {
            mesh->vertices[i].u = real(p + i * 8);
            mesh->vertices[i].v = real(p + i * 8 + 4);
        }
    }
    if (!consume(&r, 6) || num(&r, 2, &triangles)) goto fail;
    if (strips) {
        uint32_t count_strips;
        if (num(&r, 2, &count_strips) || !count_strips) goto fail;
        const unsigned char* lengths = consume(&r, count_strips * 2u);
        if (!lengths || num(&r, 1, &present) || !present) goto fail;
        uint32_t total = 0, max_triangles = 0;
        for (uint32_t i = 0; i < count_strips; ++i) {
            uint32_t len = fnv_read_le16(lengths + i * 2);
            total += len;
            if (len >= 3) max_triangles += len - 2;
        }
        if (!max_triangles || max_triangles > 262144 || !(p = consume(&r, total * 2u))) goto fail;
        mesh->indices = pal_alloc(max_triangles * 3u * sizeof(uint16_t), 32, PAL_ARENA_AUTO);
        if (!mesh->indices) goto fail;
        size_t out = 0;
        for (uint32_t i = 0; i < count_strips; ++i) {
            uint32_t len = fnv_read_le16(lengths + i * 2);
            for (uint32_t j = 0; j < len; ++j)
                if (fnv_read_le16(p + j * 2) >= count) goto fail;
            for (uint32_t j = 2; j < len; ++j) {
                uint16_t a = fnv_read_le16(p + (j - 2) * 2);
                uint16_t b = fnv_read_le16(p + (j - 1) * 2);
                uint16_t c = fnv_read_le16(p + j * 2);
                if (a == b || b == c || a == c) continue;
                mesh->indices[out++] = (j & 1) ? b : a;
                mesh->indices[out++] = (j & 1) ? a : b;
                mesh->indices[out++] = c;
            }
            p += len * 2u;
        }
        if (!out) goto fail;
        mesh->index_count = out;
        pal_free(bytes);
        return 0;
    }
    if (num(&r, 4, &points) ||
        points != triangles * 3u || !points || num(&r, 1, &present) || !present ||
        !(p = consume(&r, points * 2u))) goto fail;
    mesh->indices = pal_alloc(points * sizeof(uint16_t), 32, PAL_ARENA_AUTO);
    if (!mesh->indices) goto fail;
    mesh->index_count = points;
    for (unsigned i = 0; i < points; ++i) {
        mesh->indices[i] = fnv_read_le16(p + i * 2);
        if (mesh->indices[i] >= count) goto fail;
    }
    pal_free(bytes);
    return 0;
fail:
    pal_free(bytes);
    pal_nif_mesh_free(mesh);
    return -1;
}
