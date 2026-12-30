/* Reference tests authored by Codex, 2026-12-30. */
#include "pal_math.h"


int pal_math_ref_selftest(void)
{
    int failures = 0;
    PalMat4 a = {{{1,0,0,2},{0,1,0,3},{0,0,1,4},{0,0,0,1}}};
    PalMat4 identity = {{{1,0,0,0},{0,1,0,0},{0,0,1,0},{0,0,0,1}}};
    PalMat4 result;
    PalVec3 point = {1,2,3};
    PalVec4 x = {1,2,3,4}, y = {2,3,4,5}, z = {1,1,1,1};
    float values[] = {1,2,3};
    pal_mat4_mul_ref(&result, &a, &identity);
    if (!(result.m[0][3] == 2 && result.m[2][3] == 4)) ++failures;
    pal_transform_vec3_batch_ref(&point, &point, &a, 1);
    if (!(point.x == 3 && point.y == 5 && point.z == 7)) ++failures;
    pal_math_init_gqr();
    pal_vec4_fma_ps(&x, &x, &y, &z);
    if (!(x.x == 3 && x.y == 7 && x.z == 13 && x.w == 21)) ++failures;
    pal_fp_mad_batch_ps(values, values, 2, values, 3);
    if (!(values[0] == 3 && values[2] == 9)) ++failures;
    pal_fp_mad_batch_ps(0, 0, 0, 0, 0);
    return failures;
}
