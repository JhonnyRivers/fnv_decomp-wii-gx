/* C reference implementations authored by Codex, 2026-12-30. */
#include "pal_math.h"

void pal_mat4_mul_ref(PalMat4* out, const PalMat4* a, const PalMat4* b)
{
    PalMat4 result;
    for (size_t r = 0; r < 4; ++r)
        for (size_t c = 0; c < 4; ++c) {
            float sum = 0.0f;
            for (size_t k = 0; k < 4; ++k)
                sum += a->m[r][k] * b->m[k][c];
            result.m[r][c] = sum;
        }
    *out = result;
}

void pal_fp_mad_batch_ref(float* out, const float* a, float s,
                          const float* b, size_t count)
{
    for (size_t i = 0; i < count; ++i)
        out[i] = a[i] * s + b[i];
}

void pal_vec4_fma_ref(PalVec4* out, const PalVec4* a,
                      const PalVec4* b, const PalVec4* c)
{
    PalVec4 result = {
        a->x * b->x + c->x, a->y * b->y + c->y,
        a->z * b->z + c->z, a->w * b->w + c->w
    };
    *out = result;
}

void pal_transform_vec3_batch_ref(PalVec3* out, const PalVec3* in,
                                  const PalMat4* mat, size_t count)
{
    for (size_t i = 0; i < count; ++i) {
        PalVec3 v = in[i];
        PalVec3 result = {
            mat->m[0][0]*v.x + mat->m[0][1]*v.y + mat->m[0][2]*v.z + mat->m[0][3],
            mat->m[1][0]*v.x + mat->m[1][1]*v.y + mat->m[1][2]*v.z + mat->m[1][3],
            mat->m[2][0]*v.x + mat->m[2][1]*v.y + mat->m[2][2]*v.z + mat->m[2][3]
        };
        out[i] = result;
    }
}
