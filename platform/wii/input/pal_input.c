/* Wii input backend authored by Codex, 2026-12-30. */
#include "pal_input.h"

#include <math.h>
#include <string.h>
#include <ogc/pad.h>
#include <wiiuse/wpad.h>

static PalInputState states[PAL_INPUT_CHANNELS];
static int horizontal[PAL_INPUT_CHANNELS];
static int initialized;

typedef struct { uint32_t native, logical; } ButtonMap;
#define MAP(a, b) { a, PAL_BUTTON_##b }
static const ButtonMap remote_map[] = {
    MAP(WPAD_BUTTON_A, A), MAP(WPAD_BUTTON_B, B),
    MAP(WPAD_BUTTON_UP, UP), MAP(WPAD_BUTTON_DOWN, DOWN),
    MAP(WPAD_BUTTON_LEFT, LEFT), MAP(WPAD_BUTTON_RIGHT, RIGHT),
    MAP(WPAD_BUTTON_PLUS, START), MAP(WPAD_BUTTON_MINUS, BACK),
    MAP(WPAD_BUTTON_HOME, HOME), MAP(WPAD_BUTTON_1, X), MAP(WPAD_BUTTON_2, Y)
};
static const ButtonMap classic_map[] = {
    MAP(WPAD_CLASSIC_BUTTON_A, A), MAP(WPAD_CLASSIC_BUTTON_B, B),
    MAP(WPAD_CLASSIC_BUTTON_X, X), MAP(WPAD_CLASSIC_BUTTON_Y, Y),
    MAP(WPAD_CLASSIC_BUTTON_UP, UP), MAP(WPAD_CLASSIC_BUTTON_DOWN, DOWN),
    MAP(WPAD_CLASSIC_BUTTON_LEFT, LEFT), MAP(WPAD_CLASSIC_BUTTON_RIGHT, RIGHT),
    MAP(WPAD_CLASSIC_BUTTON_PLUS, START), MAP(WPAD_CLASSIC_BUTTON_MINUS, BACK),
    MAP(WPAD_CLASSIC_BUTTON_HOME, HOME), MAP(WPAD_CLASSIC_BUTTON_FULL_L, L),
    MAP(WPAD_CLASSIC_BUTTON_FULL_R, R), MAP(WPAD_CLASSIC_BUTTON_ZL, Z),
    MAP(WPAD_CLASSIC_BUTTON_ZR, Z)
};
static const ButtonMap gc_map[] = {
    MAP(PAD_BUTTON_A, A), MAP(PAD_BUTTON_B, B), MAP(PAD_BUTTON_X, X),
    MAP(PAD_BUTTON_Y, Y), MAP(PAD_BUTTON_UP, UP), MAP(PAD_BUTTON_DOWN, DOWN),
    MAP(PAD_BUTTON_LEFT, LEFT), MAP(PAD_BUTTON_RIGHT, RIGHT),
    MAP(PAD_BUTTON_START, START), MAP(PAD_TRIGGER_L, L),
    MAP(PAD_TRIGGER_R, R), MAP(PAD_TRIGGER_Z, Z)
};
#undef MAP

static uint32_t map_buttons(uint32_t raw, const ButtonMap* map, size_t count) {
    uint32_t result = 0;
    for (size_t i = 0; i < count; ++i)
        if (raw & map[i].native) result |= map[i].logical;
    return result;
}
#define MAP_BUTTONS(raw, map) map_buttons(raw, map, sizeof(map) / sizeof(map[0]))

/* Each channel prefers a connected Remote over a GameCube pad. */
static PalInputState read_channel(unsigned int channel, unsigned int pads) {
    PalInputState next = {0};
    u32 type = 0;
    if (WPAD_Probe((s32)channel, &type) == WPAD_ERR_NONE) {
        WPADData* data = WPAD_Data((int)channel);
        if (!data) return next;
        next.device = PAL_INPUT_WII_REMOTE;
        uint32_t raw = WPAD_ButtonsHeld((int)channel);
        next.held = MAP_BUTTONS(raw, remote_map);
        if (data->exp.type == EXP_NUNCHUK) {
            next.device = PAL_INPUT_NUNCHUK;
            if (raw & WPAD_NUNCHUK_BUTTON_C) next.held |= PAL_BUTTON_L;
            if (raw & WPAD_NUNCHUK_BUTTON_Z) next.held |= PAL_BUTTON_Z;
            float angle = data->exp.nunchuk.js.ang * (3.14159265358979323846f / 180.0f);
            float mag = fminf(1.0f, data->exp.nunchuk.js.mag);
            next.stick_x = sinf(angle) * mag;
            next.stick_y = cosf(angle) * mag;
        } else if (data->exp.type == EXP_CLASSIC) {
            next.device = PAL_INPUT_CLASSIC;
            next.held |= MAP_BUTTONS(raw, classic_map);
            float angle = data->exp.classic.ljs.ang * (3.14159265358979323846f / 180.0f);
            float mag = fminf(1.0f, data->exp.classic.ljs.mag);
            next.stick_x = sinf(angle) * mag;
            next.stick_y = cosf(angle) * mag;
            angle = data->exp.classic.rjs.ang * (3.14159265358979323846f / 180.0f);
            mag = fminf(1.0f, data->exp.classic.rjs.mag);
            next.right_x = sinf(angle) * mag;
            next.right_y = cosf(angle) * mag;
        } else if (data->exp.type == EXP_MOTION_PLUS) {
            next.device = PAL_INPUT_MOTION_PLUS;
            next.gyro_valid = 1;
            next.gyro_x = data->exp.mp.rx;
            next.gyro_y = data->exp.mp.ry;
            next.gyro_z = data->exp.mp.rz;
        } else if (horizontal[channel]) {
            next.held &= ~(PAL_BUTTON_UP | PAL_BUTTON_DOWN | PAL_BUTTON_LEFT |
                           PAL_BUTTON_RIGHT | PAL_BUTTON_X | PAL_BUTTON_Y);
            if (raw & WPAD_BUTTON_RIGHT) next.held |= PAL_BUTTON_UP;
            if (raw & WPAD_BUTTON_LEFT) next.held |= PAL_BUTTON_DOWN;
            if (raw & WPAD_BUTTON_UP) next.held |= PAL_BUTTON_LEFT;
            if (raw & WPAD_BUTTON_DOWN) next.held |= PAL_BUTTON_RIGHT;
            if (raw & WPAD_BUTTON_1) next.held |= PAL_BUTTON_B;
            if (raw & WPAD_BUTTON_2) next.held |= PAL_BUTTON_A;
        }
        next.ir_valid = !!data->ir.valid;
        if (next.ir_valid) {
            /* WPAD uses the configured 640x480 virtual resolution. */
            next.ir_x = fminf(1.0f, fmaxf(0.0f, data->ir.x / 640.0f));
            next.ir_y = fminf(1.0f, fmaxf(0.0f, data->ir.y / 480.0f));
        }
    } else if (pads & (PAD_CHAN0_BIT >> channel)) {
        next.device = PAL_INPUT_GAMECUBE;
        next.held = MAP_BUTTONS(PAD_ButtonsHeld((int)channel), gc_map);
        next.stick_x = fmaxf(-1.0f, PAD_StickX((int)channel) / 127.0f);
        next.stick_y = fmaxf(-1.0f, PAD_StickY((int)channel) / 127.0f);
        next.right_x = fmaxf(-1.0f, PAD_SubStickX((int)channel) / 127.0f);
        next.right_y = fmaxf(-1.0f, PAD_SubStickY((int)channel) / 127.0f);
    }
    return next;
}

/* Release held buttons on disconnect or device replacement. */
static void apply_sample(PalInputState* current, PalInputState next) {
    uint32_t previous = current->held;
    if (current->device != next.device) {
        next.pressed = next.held;
        next.released = previous;
    } else {
        next.pressed = next.held & ~previous;
        next.released = previous & ~next.held;
    }
    *current = next;
}

int pal_input_init(void) {
    if (initialized) return 0;
    memset(states, 0, sizeof(states));
    memset(horizontal, 0, sizeof(horizontal));
    if (WPAD_Init() < 0) return -1;
    PAD_Init();
    for (int i = 0; i < PAL_INPUT_CHANNELS; ++i) WPAD_SetVRes(i, 640, 480);
    initialized = 1;
    return 0;
}

void pal_input_shutdown(void) {
    if (initialized) WPAD_Shutdown();
    initialized = 0;
    memset(states, 0, sizeof(states));
}

void pal_input_poll(void) {
    if (!initialized) return;
    WPAD_ScanPads();
    unsigned int pads = PAD_ScanPads();
    for (unsigned int i = 0; i < PAL_INPUT_CHANNELS; ++i)
        apply_sample(&states[i], read_channel(i, pads));
}

int pal_input_get(unsigned int channel, PalInputState* out) {
    if (!initialized || channel >= PAL_INPUT_CHANNELS || !out) return -1;
    *out = states[channel];
    return 0;
}

int pal_input_set_horizontal(unsigned int channel, int enabled) {
    if (!initialized || channel >= PAL_INPUT_CHANNELS) return -1;
    horizontal[channel] = !!enabled;
    return 0;
}

int pal_input_selftest(void) {
    PalInputState state = {0}, sample = {0};
    sample.device = PAL_INPUT_NUNCHUK;
    sample.held = PAL_BUTTON_A;
    apply_sample(&state, sample);
    if (state.pressed != PAL_BUTTON_A || state.released) return 1;
    apply_sample(&state, sample);
    if (state.pressed || state.released) return 2;
    sample.held = PAL_BUTTON_B;
    apply_sample(&state, sample);
    if (state.pressed != PAL_BUTTON_B || state.released != PAL_BUTTON_A) return 3;
    memset(&sample, 0, sizeof(sample));
    apply_sample(&state, sample);
    if (state.device != PAL_INPUT_NONE || state.released != PAL_BUTTON_B) return 4;
    return 0;
}
