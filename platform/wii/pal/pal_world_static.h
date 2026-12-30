/* Static world reference discovery authored by Codex, 2026-12-30. */
#pragma once
#include "pal_records.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef struct {
    uint32_t reference_id, base_id, cell_id;
    char model[260];
    float position[3], rotation[3];
    float scale;
} PalStaticReference;

/* Find the first placed reference to a STAT with a model in a single plugin.
 * This initial reader does not resolve overrides or cross-plugin form IDs. */
int pal_world_find_static(PalFile* plugin, PalStaticReference* out);
/* Collect static references from the first cell containing a matching reference. */
int pal_world_read_cell(PalFile* plugin, PalStaticReference* out, size_t capacity, size_t* count);
/* Collect references from an explicitly selected CELL/GRUP form ID. */
int pal_world_read_cell_id(PalFile* plugin, uint32_t cell_id, PalStaticReference* out,
                           size_t capacity, size_t* count);

#ifdef __cplusplus
}
#endif
