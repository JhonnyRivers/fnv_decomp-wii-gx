/* Wii audio backend authored by Codex, 2026-12-30. */
#include "pal_audio.h"

#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wcast-function-type"
#include <aesndlib.h>
#pragma GCC diagnostic pop
#include <math.h>
#include <stdint.h>
#include <string.h>

typedef struct {
    AESNDPB* native;
    PalAudioVoice handle;
    volatile int finished;
} AudioSlot;

static AudioSlot slots[PAL_AUDIO_MAX_VOICES];
static PalAudioVoice next_handle = 1;
static int initialized;

static void voice_callback(AESNDPB* voice, u32 state, void* arg) {
    (void)voice;
    if (state == VOICE_STATE_STOPPED) ((AudioSlot*)arg)->finished = 1;
}

int pal_audio_init(void) {
    if (initialized) return 0;
    memset(slots, 0, sizeof(slots));
    AESND_Init();
    initialized = 1;
    return 0;
}

void pal_audio_stop(PalAudioVoice voice) {
    if (!voice) return;
    for (unsigned int i = 0; i < PAL_AUDIO_MAX_VOICES; ++i) {
        AudioSlot* slot = &slots[i];
        if (slot->handle != voice || !slot->native) continue;
        AESND_FreeVoice(slot->native);
        slot->native = NULL;
        slot->handle = PAL_AUDIO_INVALID_VOICE;
        slot->finished = 0;
        return;
    }
}

void pal_audio_update(void) {
    for (unsigned int i = 0; i < PAL_AUDIO_MAX_VOICES; ++i)
        if (slots[i].native && slots[i].finished) pal_audio_stop(slots[i].handle);
}

int pal_audio_voice_active(PalAudioVoice voice) {
    if (!voice) return 0;
    for (unsigned int i = 0; i < PAL_AUDIO_MAX_VOICES; ++i)
        if (slots[i].handle == voice && slots[i].native && !slots[i].finished) return 1;
    return 0;
}

PalAudioVoice pal_audio_play(const PalAudioPcm* pcm, float volume) {
    if (!initialized || !pcm || !pcm->samples || !pcm->frame_count ||
        (pcm->channels != 1 && pcm->channels != 2) ||
        pcm->sample_rate < 8000 || pcm->sample_rate > 48000 ||
        !isfinite(volume) || volume < 0.0f || volume > 1.0f ||
        pcm->frame_count > UINT32_MAX / (sizeof(int16_t) * pcm->channels))
        return PAL_AUDIO_INVALID_VOICE;
    pal_audio_update();
    for (unsigned int i = 0; i < PAL_AUDIO_MAX_VOICES; ++i) {
        AudioSlot* slot = &slots[i];
        if (slot->native) continue;
        slot->finished = 0;
        slot->native = AESND_AllocateVoiceWithArg(voice_callback, slot);
        if (!slot->native) return PAL_AUDIO_INVALID_VOICE;
        do { slot->handle = next_handle++; } while (!slot->handle);
        u16 level = (u16)(volume * 256.0f);
        AESND_SetVoiceVolume(slot->native, level, level);
        u32 bytes = (u32)(pcm->frame_count * pcm->channels * sizeof(int16_t));
        AESND_PlayVoice(slot->native, pcm->channels == 1 ? VOICE_MONO16 : VOICE_STEREO16,
                        pcm->samples, bytes, (float)pcm->sample_rate, 0, false);
        return slot->handle;
    }
    return PAL_AUDIO_INVALID_VOICE;
}

void pal_audio_shutdown(void) {
    if (!initialized) return;
    for (unsigned int i = 0; i < PAL_AUDIO_MAX_VOICES; ++i)
        if (slots[i].handle) pal_audio_stop(slots[i].handle);
    AESND_Reset();
    initialized = 0;
}
