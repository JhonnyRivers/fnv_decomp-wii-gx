/* NIF container index authored by Codex, 2026-12-30. */
#pragma once
#include "pal_fs.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef struct {
    uint32_t type, size;
    int64_t offset;
} PalNifBlock;
typedef struct {
    uint32_t version, user_version, stream_version, block_count, type_count;
    int64_t footer_offset;
    char (*types)[64];
    PalNifBlock* blocks;
} PalNifIndex;

/* Supports the little-endian 20.2.0.7 / Bethesda stream 34 container. */
int pal_nif_index_read(PalFile* file, PalNifIndex* out);
void pal_nif_index_free(PalNifIndex* index);

#ifdef __cplusplus
}
#endif
