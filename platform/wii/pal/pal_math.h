// Wii reference integration adapted by Codex, 2026-12-30.
#pragma once

/*
 * platform/wii/pal/pal_math.h
 *
 * Platform Abstraction Layer (PAL) math for fnv_decomp-wii-gx (Nintendo Wii /
 * PowerPC 750CL Broadway, devkitPPC GCC, libogc 3.2.1).
 *
 * Conventions (ADR-0002):
 * - PalMat4 is row-major: m[row][col].
 * - Matrix multiply: out[r][c] = sum_k a[r][k] * b[k][c].
 * - Point transform uses column-vector convention with implicit w = 1:
 *     out.x = m[0][0]*x + m[0][1]*y + m[0][2]*z + m[0][3];
 *     out.y = m[1][0]*x + m[1][1]*y + m[1][2]*z + m[1][3];
 *     out.z = m[2][0]*x + m[2][1]*y + m[2][2]*z + m[2][3];
 *   (equivalent to M * [x, y, z, 1]^T, reading rows of M as dot products)
 *
 * Paired Singles (PS) paths require pal_math_init_gqr() to have been called
 * once during platform init (sets GQR0 = 0 for IEEE f32 psq_l/psq_st).
 */

#include <math.h>
#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif

/* -------------------------------------------------------------------------- */
/* Types                                                                      */
/* -------------------------------------------------------------------------- */

typedef struct {
    float x;
    float y;
    float z;
} PalVec3;

typedef struct {
    float x;
    float y;
    float z;
    float w;
} __attribute__((aligned(16))) PalVec4;

typedef struct {
    float m[4][4];
} __attribute__((aligned(16))) PalMat4;

/* -------------------------------------------------------------------------- */
/* Initialization                                                             */
/* -------------------------------------------------------------------------- */

/*
 * Configure GQR0 for IEEE single-precision Paired Singles loads/stores.
 * Must be called once before using any *_ps / *_asm PAL math routine.
 * Sets GQR0 = 0 (LD_SCALE=0, LD_TYPE=0/f32, ST_SCALE=0, ST_TYPE=0/f32).
 */
void pal_math_init_gqr(void);

/* -------------------------------------------------------------------------- */
/* Vec3 (C, intended for -O3)                                                 */
/* -------------------------------------------------------------------------- */

static inline PalVec3 pal_vec3_add(PalVec3 a, PalVec3 b)
{
    PalVec3 out;
    out.x = a.x + b.x;
    out.y = a.y + b.y;
    out.z = a.z + b.z;
    return out;
}

static inline PalVec3 pal_vec3_sub(PalVec3 a, PalVec3 b)
{
    PalVec3 out;
    out.x = a.x - b.x;
    out.y = a.y - b.y;
    out.z = a.z - b.z;
    return out;
}

static inline PalVec3 pal_vec3_scale(PalVec3 v, float s)
{
    PalVec3 out;
    out.x = v.x * s;
    out.y = v.y * s;
    out.z = v.z * s;
    return out;
}

static inline float pal_vec3_dot(PalVec3 a, PalVec3 b)
{
    return a.x * b.x + a.y * b.y + a.z * b.z;
}

static inline PalVec3 pal_vec3_cross(PalVec3 a, PalVec3 b)
{
    PalVec3 out;
    out.x = a.y * b.z - a.z * b.y;
    out.y = a.z * b.x - a.x * b.z;
    out.z = a.x * b.y - a.y * b.x;
    return out;
}

static inline float pal_vec3_length_sq(PalVec3 v)
{
    return v.x * v.x + v.y * v.y + v.z * v.z;
}

static inline float pal_vec3_length(PalVec3 v)
{
    return sqrtf(pal_vec3_length_sq(v));
}

static inline PalVec3 pal_vec3_normalize(PalVec3 v)
{
    float len_sq = pal_vec3_length_sq(v);
    if (len_sq > 0.0f) {
        float inv_len = 1.0f / sqrtf(len_sq);
        return pal_vec3_scale(v, inv_len);
    }
    /* Degenerate input: return zero vector. */
    PalVec3 zero;
    zero.x = 0.0f;
    zero.y = 0.0f;
    zero.z = 0.0f;
    return zero;
}

/* -------------------------------------------------------------------------- */
/* Mat4 multiply                                                              */
/* -------------------------------------------------------------------------- */

/*
 * out = a * b
 * Row-major: out[r][c] = sum_k a[r][k] * b[k][c]
 * out may alias neither a nor b.
 */
void pal_mat4_mul_ref(PalMat4* out, const PalMat4* a, const PalMat4* b);
void pal_mat4_mul_ps(PalMat4* out, const PalMat4* a, const PalMat4* b);

#define pal_mat4_mul pal_mat4_mul_ref

/* -------------------------------------------------------------------------- */
/* Batched FP multiply-add: out[i] = a[i] * s + b[i]                          */
/* -------------------------------------------------------------------------- */

void pal_fp_mad_batch_ref(float* out, const float* a, float s, const float* b, size_t count);
void pal_fp_mad_batch_ps(float* out, const float* a, float s, const float* b, size_t count);

#define pal_fp_mad_batch pal_fp_mad_batch_ps

/* -------------------------------------------------------------------------- */
/* Vec4 fused multiply-add: out = a * b + c (component-wise)                  */
/* -------------------------------------------------------------------------- */

void pal_vec4_fma_ref(PalVec4* out, const PalVec4* a, const PalVec4* b, const PalVec4* c);
void pal_vec4_fma_ps(PalVec4* out, const PalVec4* a, const PalVec4* b, const PalVec4* c);
void pal_vec4_fma_batch_ps(PalVec4* out, const PalVec4* a, const PalVec4* b, const PalVec4* c, size_t count);

#define pal_vec4_fma pal_vec4_fma_ps

/* -------------------------------------------------------------------------- */
/* Batched 3D point transform (column-vector, w = 1)                          */
/* -------------------------------------------------------------------------- */

/*
 * out[i] = mat * in[i], for i in [0, count).
 *
 * Column-vector convention (implicit w = 1):
 *   out[i].x = mat->m[0][0]*in[i].x + mat->m[0][1]*in[i].y + mat->m[0][2]*in[i].z + mat->m[0][3];
 *   out[i].y = mat->m[1][0]*in[i].x + mat->m[1][1]*in[i].y + mat->m[1][2]*in[i].z + mat->m[1][3];
 *   out[i].z = mat->m[2][0]*in[i].x + mat->m[2][1]*in[i].y + mat->m[2][2]*in[i].z + mat->m[2][3];
 *
 * out and in may alias only if out == in (in-place).
 */
void pal_transform_vec3_batch_ref(PalVec3* out, const PalVec3* in, const PalMat4* mat, size_t count);
void pal_transform_vec3_batch_asm(PalVec3* out, const PalVec3* in, const PalMat4* mat, size_t count);

#define pal_transform_vec3_batch pal_transform_vec3_batch_ref

#ifdef __cplusplus
}
#endif
