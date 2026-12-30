/* Static NIF mesh decoder authored by Codex, 2026-12-30. */
#pragma once
#include "pal_gx.h"
#include "pal/pal_nif_index.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef struct {
    PalGxVertex* vertices;
    uint16_t* indices;
    size_t vertex_count, index_count;
} PalNifMesh;

/* Decode a NiTriShapeData block from a stream-34 NIF. */
int pal_nif_mesh_read(PalFile* file, const PalNifIndex* index, unsigned block, PalNifMesh* mesh);
void pal_nif_mesh_free(PalNifMesh* mesh);

#ifdef __cplusplus
}
#endif
