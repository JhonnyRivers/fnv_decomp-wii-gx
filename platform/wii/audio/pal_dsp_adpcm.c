/* DSP-ADPCM decoding authored by Codex, 2026-12-30. */
#include "pal_dsp_adpcm.h"
#include <string.h>

static uint16_t be16(const uint8_t* p) {
    return (uint16_t)((uint16_t)p[0] << 8 | p[1]);
}
static uint32_t be32(const uint8_t* p) {
    return (uint32_t)be16(p) << 16 | be16(p + 2);
}
int pal_dsp_header_read(const void* data, size_t size, PalDspHeader* h) {
    if (!data || !h || size < 0x60) return -1;
    const uint8_t* p = data;
    /* Format zero denotes DSP-ADPCM. */
    if (be16(p + 0x0e) != 0) return -1;
    h->sample_count = be32(p);
    h->sample_rate = be32(p + 8);
    if (!h->sample_count || h->sample_rate < 8000 || h->sample_rate > 48000) return -1;
    for (unsigned i = 0; i < 16; ++i) h->coefficients[i] = (int16_t)be16(p + 0x1c + i * 2);
    h->history1 = (int16_t)be16(p + 0x40);
    h->history2 = (int16_t)be16(p + 0x42);
    return 0;
}

int pal_dsp_decode(const void* data, size_t size, int16_t* pcm, size_t capacity,
                   PalDspHeader* header) {
    PalDspHeader h;
    if (!pcm || pal_dsp_header_read(data, size, &h) || capacity < h.sample_count) return -1;
    size_t frames = h.sample_count / 14u + (h.sample_count % 14u != 0);
    if (frames > (size - 0x60) / 8) return -1;
    const uint8_t* p = (const uint8_t*)data + 0x60;
    /* Validate all predictors before modifying the output. */
    for (size_t f = 0; f < frames; ++f) if ((p[f * 8] >> 4) >= 8) return -1;
    int32_t h1 = h.history1, h2 = h.history2;
    size_t out = 0;
    for (size_t f = 0; f < frames; ++f, p += 8) {
        unsigned predictor = p[0] >> 4;
        int32_t scale = 1 << (p[0] & 15);
        int32_t c1 = h.coefficients[predictor * 2], c2 = h.coefficients[predictor * 2 + 1];
        for (unsigned i = 0; i < 14 && out < h.sample_count; ++i) {
            int32_t nibble = (p[1 + i / 2] >> ((i & 1) ? 0 : 4)) & 15;
            if (nibble >= 8) nibble -= 16;
            int64_t value = (int64_t)nibble * scale * 2048 + 1024 +
                            (int64_t)c1 * h1 + (int64_t)c2 * h2;
            value >>= 11;
            if (value > 32767) value = 32767;
            if (value < -32768) value = -32768;
            pcm[out++] = (int16_t)value;
            h2 = h1; h1 = (int32_t)value;
        }
    }
    if (header) *header = h;
    return 0;
}

int pal_dsp_selftest(void) {
    /* Synthetic frame with predictor zero and scale 2. */
    uint8_t data[0x68] = {0};
    int16_t pcm[14];
    data[3] = 14; data[10] = 0x7d; data[11] = 0x00; /* 32000 Hz */
    data[0x60] = 1; data[0x61] = 0x17; data[0x62] = 0x8f;
    PalDspHeader h;
    if (pal_dsp_decode(data, sizeof(data), pcm, 14, &h) ||
        h.sample_rate != 32000 || pcm[0] != 2 || pcm[1] != 14 ||
        pcm[2] != -16 || pcm[3] != -2 || pcm[4] != 0) return -1;
    if (!pal_dsp_decode(data, sizeof(data) - 1, pcm, 14, NULL) ||
        !pal_dsp_decode(data, sizeof(data), pcm, 13, NULL)) return -1;
    data[0x60] = 0x80;
    if (!pal_dsp_decode(data, sizeof(data), pcm, 14, NULL)) return -1;
    /* A unit predictor carries the initial history through a zero frame. */
    memset(data + 0x60, 0, 8);
    data[0x1c] = 0x08; data[0x40] = 0x00; data[0x41] = 100;
    if (pal_dsp_decode(data, sizeof(data), pcm, 14, NULL) ||
        pcm[0] != 100 || pcm[13] != 100) return -1;
    return 0;
}
