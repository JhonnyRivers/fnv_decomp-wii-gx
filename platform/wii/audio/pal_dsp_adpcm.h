/* DSP-ADPCM decoding authored by Codex, 2026-12-30. */
#pragma once
#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef struct {
    uint32_t sample_count, sample_rate;
    int16_t coefficients[16], history1, history2;
} PalDspHeader;

/* Parse a standard 0x60-byte big-endian mono DSP header. */
int pal_dsp_header_read(const void* data, size_t size, PalDspHeader* header);
/* Decode a complete mono DSP file into caller-owned native-endian PCM.
 * The destination capacity is measured in samples. Loop points are not applied. */
int pal_dsp_decode(const void* data, size_t size, int16_t* pcm, size_t capacity,
                   PalDspHeader* header);
int pal_dsp_selftest(void);

#ifdef __cplusplus
}
#endif
