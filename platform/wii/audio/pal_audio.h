/* Initial Wii audio interface authored by Codex, 2026-12-30. */
#pragma once

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

enum { PAL_AUDIO_MAX_VOICES = 32 };

typedef uint32_t PalAudioVoice;
#define PAL_AUDIO_INVALID_VOICE ((PalAudioVoice)0)

/* Signed native-endian PCM samples are interleaved. The caller retains the
 * sample buffer until the voice is stopped or playback finishes. */
typedef struct {
    const int16_t* samples;
    size_t frame_count;
    uint32_t sample_rate;
    uint8_t channels;
} PalAudioPcm;

int pal_audio_init(void);
void pal_audio_shutdown(void);
PalAudioVoice pal_audio_play(const PalAudioPcm* pcm, float volume);
void pal_audio_stop(PalAudioVoice voice);
void pal_audio_update(void);
int pal_audio_voice_active(PalAudioVoice voice);

#ifdef __cplusplus
}
#endif
