/* Free camera for static world integration authored by Codex, 2026-12-30. */
#include "world_camera.h"
#include <math.h>
#include <string.h>

void pal_camera_init(PalWorldCamera* c, const float pos[3], float speed) {
    if (!c || !pos) return;
    memset(c, 0, sizeof(*c));
    memcpy(c->position, pos, sizeof(c->position));
    c->speed = speed > 0 ? speed : 1.0f;
}

int pal_camera_update(PalWorldCamera* c, const PalInputState* input, float dt) {
    if (!c || !input || !isfinite(dt) || dt <= 0) return 0;
    if (dt > 0.05f) dt = 0.05f;
    float x = input->stick_x, forward = input->stick_y;
    float turn = input->right_x, look = input->right_y;
    /* Ignore small analog drift. */
    if (fabsf(x) < 0.12f) x = 0;
    if (fabsf(forward) < 0.12f) forward = 0;
    if (fabsf(turn) < 0.12f) turn = 0;
    if (fabsf(look) < 0.12f) look = 0;
    float vertical = !!(input->held & PAL_BUTTON_A) - !!(input->held & PAL_BUTTON_B);
    if (!x && !forward && !turn && !look && !vertical) return 0;
    c->yaw += turn * dt * 1.8f;
    c->pitch = fminf(1.5f, fmaxf(-1.5f, c->pitch + look * dt * 1.8f));
    float sy = sinf(c->yaw), cy = cosf(c->yaw);
    float distance = c->speed * dt;
    /* Bethesda world coordinates use Z as the vertical axis. */
    c->position[0] += (cy * x - sy * forward) * distance;
    c->position[1] += (sy * x + cy * forward) * distance;
    c->position[2] += vertical * distance;
    return 1;
}

void pal_camera_view(const PalWorldCamera* c, PalGxMtx view) {
    if (!c || !view) return;
    float sy = sinf(c->yaw), cy = cosf(c->yaw), sp = sinf(c->pitch), cp = cosf(c->pitch);
    view[0][0] = cy;     view[0][1] = sy;     view[0][2] = 0;
    view[1][0] = sy*sp;  view[1][1] = -cy*sp; view[1][2] = cp;
    view[2][0] = sy*cp;  view[2][1] = -cy*cp; view[2][2] = -sp;
    for (unsigned i = 0; i < 3; ++i)
        view[i][3] = -(view[i][0]*c->position[0] + view[i][1]*c->position[1] +
                       view[i][2]*c->position[2]);
}

int pal_camera_selftest(void) {
    const float pos[3] = {1, 2, 3};
    PalWorldCamera c;
    PalInputState input = {0};
    PalGxMtx view;
    pal_camera_init(&c, pos, 10);
    pal_camera_view(&c, view);
    if (view[0][3] != -1 || view[1][3] != -3 || view[2][3] != 2) return -1;
    input.stick_y = 1;
    if (!pal_camera_update(&c, &input, 1) || fabsf(c.position[1] - 2.5f) > 0.001f) return -1;
    input.right_x = 1;
    if (!pal_camera_update(&c, &input, 0.05f) || c.yaw <= 0) return -1;
    return 0;
}
