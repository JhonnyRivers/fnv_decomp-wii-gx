/* Free camera for static world integration authored by Codex, 2026-12-30. */
#pragma once
#include "pal_gx.h"
#include "input/pal_input.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef struct {
    float position[3], yaw, pitch, speed;
} PalWorldCamera;

void pal_camera_init(PalWorldCamera* camera, const float position[3], float speed);
int pal_camera_update(PalWorldCamera* camera, const PalInputState* input, float seconds);
void pal_camera_view(const PalWorldCamera* camera, PalGxMtx view);
int pal_camera_selftest(void);

#ifdef __cplusplus
}
#endif
