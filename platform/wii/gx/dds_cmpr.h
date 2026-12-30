/* DDS DXT1 to GX CMPR conversion authored by Codex, 2026-12-30. */
#pragma once
#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif

/* Convert the top mip of a DXT1 DDS to GX CMPR tiles in a PAL allocation. */
int pal_dds_cmpr(const void* data, size_t size, void** tiles, unsigned* width, unsigned* height);
enum { PAL_DDS_CMPR = 1, PAL_DDS_RGB5A3 = 2 };
/* DXT1 uses CMPR. DXT3 and DXT5 are decoded to tiled RGB5A3. */
int pal_dds_gx(const void* data, size_t size, void** tiles, unsigned* width,
               unsigned* height, int* format);

#ifdef __cplusplus
}
#endif
