/* Initial Wii input interface authored by Codex, 2026-12-30. */
#pragma once

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

enum { PAL_INPUT_CHANNELS = 4 };

/* Logical buttons shared by the Wii Remote, Classic and GameCube pads. */
enum {
    PAL_BUTTON_A = 1u << 0, PAL_BUTTON_B = 1u << 1,
    PAL_BUTTON_X = 1u << 2, PAL_BUTTON_Y = 1u << 3,
    PAL_BUTTON_UP = 1u << 4, PAL_BUTTON_DOWN = 1u << 5,
    PAL_BUTTON_LEFT = 1u << 6, PAL_BUTTON_RIGHT = 1u << 7,
    PAL_BUTTON_START = 1u << 8, PAL_BUTTON_BACK = 1u << 9,
    PAL_BUTTON_L = 1u << 10, PAL_BUTTON_R = 1u << 11,
    PAL_BUTTON_Z = 1u << 12, PAL_BUTTON_HOME = 1u << 13
};

typedef enum {
    PAL_INPUT_NONE = 0,
    PAL_INPUT_WII_REMOTE,
    PAL_INPUT_NUNCHUK,
    PAL_INPUT_CLASSIC,
    PAL_INPUT_MOTION_PLUS,
    PAL_INPUT_GAMECUBE
} PalInputDevice;

typedef struct {
    PalInputDevice device;
    uint32_t held;
    uint32_t pressed;
    uint32_t released;
    float stick_x, stick_y;
    float right_x, right_y;
    float ir_x, ir_y;
    int ir_valid;
    int gyro_valid;
    /* Raw MotionPlus readings, in device units. */
    int16_t gyro_x, gyro_y, gyro_z;
} PalInputState;

/* Poll once per frame. A disconnected channel reports PAL_INPUT_NONE. */
int pal_input_init(void);
void pal_input_shutdown(void);
void pal_input_poll(void);
int pal_input_get(unsigned int channel, PalInputState* out);
/* Horizontal layout rotates the Remote D-pad and maps 1/2 to B/A. */
int pal_input_set_horizontal(unsigned int channel, int enabled);
int pal_input_selftest(void);

#ifdef __cplusplus
}
#endif
