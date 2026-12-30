/* Wii GX renderer interface authored by Codex, 2026-12-30. */
#pragma once
#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef struct {
    float x, y, z;
    uint8_t r, g, b, a;
    float u, v;
} PalGxVertex;

typedef float PalGxMtx[3][4];
typedef struct { uint32_t storage[16]; int valid; } PalGxTexture;

int pal_gx_init(void* video_mode, void* framebuffer);
void pal_gx_shutdown(void);
void pal_gx_begin(float vertical_fov, float aspect, float near_z, float far_z);
void pal_gx_set_fog(int enabled, float start, float end, float near_z, float far_z,
                    uint8_t r, uint8_t g, uint8_t b);
/* Texture data must be GX tiled, aligned to 32 bytes and remain alive for drawing. */
int pal_gx_texture_init(PalGxTexture* texture, void* data, unsigned width,
                        unsigned height, unsigned format);
int pal_gx_draw(const PalGxVertex* vertices, size_t vertex_count,
                const uint16_t* indices, size_t index_count,
                PalGxMtx model_view, const PalGxTexture* texture);
void pal_gx_present(void);
int pal_gx_read_pixel(unsigned x, unsigned y, uint8_t rgba[4]);

#ifdef __cplusplus
}
#endif
