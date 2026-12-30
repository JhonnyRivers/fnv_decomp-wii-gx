/* NIF container index authored by Codex, 2026-12-30. */
#include "pal_nif_index.h"
#include "../compat/endian_wii.h"
#include <string.h>

typedef struct { PalFile* file; int64_t pos, end; } Cursor;

static int take(Cursor* c, void* out, uint32_t n) {
    if (n > (uint64_t)(c->end - c->pos)) return -1;
    if (out) {
        if (pal_fs_seek(c->file, c->pos, PAL_SEEK_SET) ||
            pal_fs_read(c->file, out, n) != n) return -1;
    }
    c->pos += n;
    return 0;
}
static int number(Cursor* c, unsigned bytes, uint32_t* out) {
    unsigned char b[4] = {0};
    if (take(c, b, bytes)) return -1;
    *out = bytes == 4 ? fnv_read_le32(b) : bytes == 2 ? fnv_read_le16(b) : b[0];
    return 0;
}

void pal_nif_index_free(PalNifIndex* index) {
    if (!index) return;
    pal_free(index->types);
    pal_free(index->blocks);
    memset(index, 0, sizeof(*index));
}

int pal_nif_index_read(PalFile* file, PalNifIndex* out) {
    if (!file || !out) return -1;
    memset(out, 0, sizeof(*out));
    Cursor c = {file, 0, pal_fs_size(file)};
    if (c.end < 0) return -1;
    char line[128];
    unsigned len = 0;
    do {
        if (len >= sizeof(line) - 1 || take(&c, &line[len], 1)) goto fail;
    } while (line[len++] != '\n');
    line[len] = 0;
    if (strncmp(line, "Gamebryo File Format, Version 20.2.0.7",
                sizeof("Gamebryo File Format, Version 20.2.0.7") - 1)) goto fail;
    uint32_t v, endian, users, blocks, stream, ntypes;
    if (number(&c, 4, &v) || v != 0x14020007 ||
        number(&c, 1, &endian) || endian != 1 ||
        number(&c, 4, &users) || number(&c, 4, &blocks) ||
        number(&c, 4, &stream) || stream != 34 ||
        !blocks || blocks > 262144) goto fail;
    /* Bethesda export metadata contains three byte-length strings. */
    for (unsigned i = 0; i < 3; ++i) {
        uint32_t n;
        if (number(&c, 1, &n) || take(&c, NULL, n)) goto fail;
    }
    if (number(&c, 2, &ntypes) || !ntypes || ntypes > 4096) goto fail;
    out->types = pal_alloc(ntypes * sizeof(*out->types), 32, PAL_ARENA_AUTO);
    out->blocks = pal_alloc(blocks * sizeof(*out->blocks), 32, PAL_ARENA_AUTO);
    if (!out->types || !out->blocks) goto fail;
    memset(out->types, 0, ntypes * sizeof(*out->types));
    for (uint32_t i = 0; i < ntypes; ++i) {
        uint32_t n;
        if (number(&c, 4, &n) || !n || n >= sizeof(*out->types) ||
            take(&c, out->types[i], n)) goto fail;
    }
    for (uint32_t i = 0; i < blocks; ++i) {
        uint32_t type;
        if (number(&c, 2, &type) || (type & 0x8000) || type >= ntypes) goto fail;
        out->blocks[i].type = type;
    }
    for (uint32_t i = 0; i < blocks; ++i)
        if (number(&c, 4, &out->blocks[i].size)) goto fail;
    uint32_t strings, max_string;
    if (number(&c, 4, &strings) || number(&c, 4, &max_string) ||
        strings > 1000000 || max_string > 1048576) goto fail;
    for (uint32_t i = 0; i < strings; ++i) {
        uint32_t n;
        if (number(&c, 4, &n) || n > max_string || take(&c, NULL, n)) goto fail;
    }
    uint32_t groups;
    if (number(&c, 4, &groups) || groups > blocks || take(&c, NULL, groups * 4)) goto fail;
    int64_t offset = c.pos;
    for (uint32_t i = 0; i < blocks; ++i) {
        out->blocks[i].offset = offset;
        if (out->blocks[i].size > (uint64_t)(c.end - offset)) goto fail;
        offset += out->blocks[i].size;
    }
    out->version = v; out->user_version = users; out->stream_version = stream;
    out->footer_offset = offset;
    out->block_count = blocks; out->type_count = ntypes;
    return 0;
fail:
    pal_nif_index_free(out);
    return -1;
}
