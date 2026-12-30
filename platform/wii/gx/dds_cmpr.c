/* DDS DXT1 to GX CMPR conversion authored by Codex, 2026-12-30. */
#include "dds_cmpr.h"
#include "pal/pal_memory.h"
#include "compat/endian_wii.h"
#include <stdint.h>
#include <string.h>

static uint8_t reverse_pairs(uint8_t x) {
    return (uint8_t)((x & 3u) << 6 | (x & 12u) << 2 | (x & 48u) >> 2 | (x & 192u) >> 6);
}

int pal_dds_cmpr(const void* data, size_t size, void** tiles, unsigned* width, unsigned* height) {
    if (!tiles || !width || !height) return -1;
    *tiles = NULL; *width = *height = 0;
    if (!data || size < 128) return -1;
    const uint8_t* p = data;
    if (memcmp(p, "DDS ", 4) || fnv_read_le32(p + 4) != 124 ||
        fnv_read_le32(p + 76) != 32 || memcmp(p + 84, "DXT1", 4)) return -1;
    unsigned h = fnv_read_le32(p + 12), w = fnv_read_le32(p + 16);
    if (!w || !h || w > 1024 || h > 1024) return -1;
    unsigned bw = (w + 3) / 4, bh = (h + 3) / 4;
    if ((size_t)bw * bh * 8 > size - 128) return -1;
    unsigned tw = (w + 7) / 8, th = (h + 7) / 8;
    uint8_t* out = pal_alloc((size_t)tw * th * 32, 32, PAL_ARENA_AUTO);
    if (!out) return -1;
    p += 128;
    for (unsigned y = 0; y < th; ++y) for (unsigned x = 0; x < tw; ++x) {
        for (unsigned sy = 0; sy < 2; ++sy) for (unsigned sx = 0; sx < 2; ++sx) {
            unsigned bx = x * 2 + sx, by = y * 2 + sy;
            if (bx >= bw) bx = bw - 1;
            if (by >= bh) by = bh - 1;
            const uint8_t* b = p + (by * bw + bx) * 8;
            *out++ = b[1]; *out++ = b[0]; *out++ = b[3]; *out++ = b[2];
            for (unsigned row = 0; row < 4; ++row) *out++ = reverse_pairs(b[4 + row]);
        }
    }
    *tiles = out - (size_t)tw * th * 32;
    *width = w; *height = h;
    return 0;
}

static void rgb565(uint16_t v, unsigned rgb[3]) {
    unsigned r = v >> 11, g = (v >> 5) & 63, b = v & 31;
    rgb[0] = (r << 3) | (r >> 2);
    rgb[1] = (g << 2) | (g >> 4);
    rgb[2] = (b << 3) | (b >> 2);
}

int pal_dds_gx(const void* data, size_t size, void** tiles, unsigned* width,
               unsigned* height, int* format) {
    if (!format || !tiles || !width || !height) return -1;
    *format = 0; *tiles = NULL; *width = *height = 0;
    if (!data || size < 128) return -1;
    const uint8_t* p = data;
    if (!memcmp(p + 84, "DXT1", 4)) {
        if (pal_dds_cmpr(data, size, tiles, width, height)) return -1;
        *format = PAL_DDS_CMPR;
        return 0;
    }
    int dxt5 = !memcmp(p + 84, "DXT5", 4);
    if ((!dxt5 && memcmp(p + 84, "DXT3", 4)) ||
        memcmp(p, "DDS ", 4) || fnv_read_le32(p + 4) != 124 ||
        fnv_read_le32(p + 76) != 32) return -1;
    unsigned h = fnv_read_le32(p + 12), w = fnv_read_le32(p + 16);
    if (!w || !h || w > 1024 || h > 1024) return -1;
    unsigned bw = (w + 3) / 4, bh = (h + 3) / 4;
    size_t bytes = (size_t)bw * bh * 32;
    if ((size_t)bw * bh * 16 > size - 128) return -1;
    uint8_t* result = pal_alloc(bytes, 32, PAL_ARENA_AUTO);
    if (!result) return -1;
    uint8_t* out = result;
    p += 128;
    for (unsigned block = 0; block < bw * bh; ++block, p += 16) {
        unsigned colors[4][3], alpha[8] = {0};
        rgb565(fnv_read_le16(p + 8), colors[0]);
        rgb565(fnv_read_le16(p + 10), colors[1]);
        for (unsigned k = 0; k < 3; ++k) {
            colors[2][k] = (2*colors[0][k] + colors[1][k]) / 3;
            colors[3][k] = (colors[0][k] + 2*colors[1][k]) / 3;
        }
        uint64_t alpha_bits = 0;
        if (dxt5) {
            alpha[0] = p[0]; alpha[1] = p[1];
            if (alpha[0] > alpha[1]) {
                for (unsigned k = 1; k <= 6; ++k)
                    alpha[k+1] = ((7-k)*alpha[0] + k*alpha[1]) / 7;
            } else {
                for (unsigned k = 1; k <= 4; ++k)
                    alpha[k+1] = ((5-k)*alpha[0] + k*alpha[1]) / 5;
                alpha[6] = 0; alpha[7] = 255;
            }
            for (unsigned k = 0; k < 6; ++k) alpha_bits |= (uint64_t)p[2+k] << (8*k);
        }
        uint32_t indices = fnv_read_le32(p + 12);
        for (unsigned i = 0; i < 16; ++i) {
            unsigned a = dxt5 ? alpha[(alpha_bits >> (3*i)) & 7u]
                              : ((p[i/2] >> (4*(i&1))) & 15u) * 17u;
            unsigned* c = colors[(indices >> (2*i)) & 3u];
            uint16_t value = a == 255
                ? (uint16_t)(0x8000u | (c[0] >> 3) << 10 | (c[1] >> 3) << 5 | (c[2] >> 3))
                : (uint16_t)((a >> 5) << 12 | (c[0] >> 4) << 8 | (c[1] >> 4) << 4 | (c[2] >> 4));
            *out++ = (uint8_t)(value >> 8); *out++ = (uint8_t)value;
        }
    }
    *tiles = result; *width = w; *height = h; *format = PAL_DDS_RGB5A3;
    return 0;
}
