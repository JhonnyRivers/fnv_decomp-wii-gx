/* Bethesda BSA v104 reader authored by Codex, 2026-12-30. */
#pragma once
#include "pal_fs.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef struct PalBsaIndex PalBsaIndex;
/* The archive remains owned by the caller and must outlive the index. */
PalBsaIndex* pal_bsa_open(PalFile* archive);
void pal_bsa_close(PalBsaIndex* index);
int pal_bsa_read(PalBsaIndex* index, const char* member, size_t limit, void** data, size_t* size);

/* Read a named member into a PAL allocation. Caller releases it with pal_free.
 * Supports named v104 archives and zlib compression. Returns -2 if absent. */
int pal_bsa_load(PalFile* archive, const char* member, size_t limit, void** data, size_t* size);

#ifdef __cplusplus
}
#endif
