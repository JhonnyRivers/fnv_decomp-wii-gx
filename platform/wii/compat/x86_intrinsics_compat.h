/* platform/wii/compat/x86_intrinsics_compat.h
 *
 * M1: Minimal x86/SSE/x87 intrinsics fallbacks for PowerPC/GCC.
 * Only active when MSVC is NOT defined (guarded by msvc_compat.h #ifndef _MSC_VER).
 * Real implementations should eventually live in PAL_Math/M2+.
 */
#pragma once

#ifndef _MSC_VER

/* x86 intrinsic fallbacks compiled as no-ops or portable C on PowerPC.
 * These prevent compilation errors when decomp/source references
 * MSVC-only intrinsics (__readmsr, __writemsr, etc.) on the Wii.
 */

/* --- SSE / MMX fallbacks (PowerPC has AltiVec but not SSE) --- */

#if defined(__powerpc__) || defined(__PPC__) || defined(GEKKO)

/* Scalar storage compatible with the x86 SSE register types. The game's
 * SSE code paths (Havok, some decomp variants) compile against these
 * definitions; the Wii renderer and math paths use PAL_Math/Paired Singles. */
#ifndef FNV_WII_SSE_TYPES_DEFINED
#define FNV_WII_SSE_TYPES_DEFINED
typedef union { float f[4]; float m128_f32[4]; } __m128 __attribute__((aligned(16)));
typedef struct { float f[2]; } __m64;
typedef struct { double d[2]; } __m128d __attribute__((aligned(16)));
typedef struct { int8_t b[16]; } __m128i __attribute__((aligned(16)));
#endif

static inline __m128 _mm_setzero_ps(void)
{
    __m128 value;
    value.f[0] = value.f[1] = value.f[2] = value.f[3] = 0.0f;
    return value;
}

static inline __m128 _mm_set_ps(float w, float z, float y, float x)
{
    __m128 value;
    value.f[0] = x; value.f[1] = y; value.f[2] = z; value.f[3] = w;
    return value;
}

static inline __m128 _mm_setr_ps(float x, float y, float z, float w)
{
    __m128 value;
    value.f[0] = x; value.f[1] = y; value.f[2] = z; value.f[3] = w;
    return value;
}

static inline __m128 _mm_set1_ps(float value)
{
    __m128 result;
    result.f[0] = result.f[1] = result.f[2] = result.f[3] = value;
    return result;
}

static inline __m128 _mm_loadu_ps(const float* source)
{
    __m128 value;
    value.f[0] = source[0]; value.f[1] = source[1];
    value.f[2] = source[2]; value.f[3] = source[3];
    return value;
}

// Codex: SSE-compatible scalar operations needed by SpeedTree/Havok Wii variants.
static inline __m128 _mm_load_ps(const float* source) { return _mm_loadu_ps(source); }
extern "C" inline __m128 _mm_sub_ps(__m128 a, __m128 b)
{
    for (int i = 0; i < 4; ++i) a.f[i] -= b.f[i];
    return a;
}
extern "C" inline __m128 _mm_add_ps(__m128 a, __m128 b)
{
    for (int i = 0; i < 4; ++i) a.f[i] += b.f[i];
    return a;
}
extern "C" inline __m128 _mm_mul_ps(__m128 a, __m128 b)
{
    for (int i = 0; i < 4; ++i) a.f[i] *= b.f[i];
    return a;
}
extern "C" inline __m128 _mm_rcp_ps(__m128 a)
{
    for (int i = 0; i < 4; ++i) a.f[i] = 1.0f / a.f[i];
    return a;
}
static inline __m128 _mm_unpackhi_ps(__m128 a, __m128 b)
{
    __m128 value;
    value.f[0] = a.f[2]; value.f[1] = b.f[2];
    value.f[2] = a.f[3]; value.f[3] = b.f[3];
    return value;
}

// Codex: scalar load and immediate lane shuffle used by remaining Havok units.
static inline __m128 _mm_load_ss(const float* source)
{
    __m128 value = _mm_setzero_ps();
    value.f[0] = *source;
    return value;
}
static inline __m128 _mm_set_ss(float value)
{
    __m128 result = _mm_setzero_ps();
    result.f[0] = value;
    return result;
}
static inline __m128 _mm_sub_ss(__m128 a, __m128 b)
{
    a.f[0] -= b.f[0];
    return a;
}
static inline __m128 _mm_cmpeq_ss(__m128 a, __m128 b)
{
    __m128 result = a;
    union { float f; uint32_t u; } bits;
    bits.u = a.f[0] == b.f[0] ? 0xffffffffu : 0u;
    result.f[0] = bits.f;
    return result;
}

// Codex: scalar reciprocal-square-root operations used by Havok vector math.
static inline __m128 _mm_rsqrt_ss(__m128 value)
{
    value.f[0] = 1.0f / __builtin_sqrtf(value.f[0]);
    return value;
}
static inline __m128 _mm_mul_ss(__m128 a, __m128 b)
{
    a.f[0] *= b.f[0];
    return a;
}

static inline __m128 _mm_shuffle_ps(__m128 a, __m128 b, int mask)
{
    __m128 value;
    value.f[0] = a.f[mask & 3];
    value.f[1] = a.f[(mask >> 2) & 3];
    value.f[2] = b.f[(mask >> 4) & 3];
    value.f[3] = b.f[(mask >> 6) & 3];
    return value;
}

// Codex: scalar SSE fallbacks used by the Havok collision-object cleanup path.
static inline __m128 _mm_and_ps(__m128 a, __m128 b)
{
    __m128 value;
    for (int i = 0; i < 4; ++i) {
        union { float f; uint32_t u; } av, bv, out;
        av.f = a.f[i]; bv.f = b.f[i]; out.u = av.u & bv.u; value.f[i] = out.f;
    }
    return value;
}
static inline __m128 _mm_andnot_ps(__m128 a, __m128 b)
{
    __m128 value;
    for (int i = 0; i < 4; ++i) {
        union { float f; uint32_t u; } av, bv, out;
        av.f = a.f[i]; bv.f = b.f[i]; out.u = (~av.u) & bv.u; value.f[i] = out.f;
    }
    return value;
}

static inline __m128 _mm_cmple_ps(__m128 a, __m128 b)
{
    __m128 value;
    for (int i = 0; i < 4; ++i) {
        union { float f; uint32_t u; } out;
        out.u = a.f[i] <= b.f[i] ? 0xffffffffu : 0u;
        value.f[i] = out.f;
    }
    return value;
}

static inline __m128 _mm_cmpeq_ps(__m128 a, __m128 b)
{
    __m128 value;
    for (int i = 0; i < 4; ++i) {
        union { float f; uint32_t u; } out;
        out.u = a.f[i] == b.f[i] ? 0xffffffffu : 0u;
        value.f[i] = out.f;
    }
    return value;
}

static inline __m128 _mm_add_ss(__m128 a, __m128 b)
{
    a.f[0] += b.f[0];
    return a;
}

static inline void _mm_store_ss(float* destination, __m128 value)
{
    *destination = value.f[0];
}

static inline int _mm_movemask_ps(__m128 a)
{
    int value = 0;
    for (int i = 0; i < 4; ++i) {
        union { float f; uint32_t u; } lane;
        lane.f = a.f[i];
        value |= (int)((lane.u >> 31) & 1u) << i;
    }
    return value;
}

static inline void _mm_storeu_ps(float* destination, __m128 value)
{
    destination[0] = value.f[0]; destination[1] = value.f[1];
    destination[2] = value.f[2]; destination[3] = value.f[3];
}
static inline void _mm_store_ps(float* destination, __m128 value) { _mm_storeu_ps(destination, value); }

/* Read Time-Stamp Counter (TBCR + time base, lower 32 bits) */
static inline unsigned int _mm_cvtsd_si32(double d)
{
    (void)d;
    return 0;
}

/* SSE-style multiply-add fallback */
static inline double _mm_dp_pd(double a, double b, int mask)
{
    (void)a; (void)b; (void)mask;
    return 0.0;
}

/* Minimal memset / memcpy replacements using AltiVec or PPC equivalents
   would go here, but for now we just declare them as no-ops that
   should be replaced by real implementations. */
static inline void _mm_empty(void) {
    /* No-op: x87 FPU empty stack */
}

#else /* !defined(__powerpc__) && !defined(__PPC__) && !defined(GEKKO) */

/* x86-specific fallbacks would go here for a hypothetical x86 build */
static inline void _mm_empty(void) {
    /* No-op on non-PowerPC platforms that have x87 */
}

#endif /* powerpc */

#endif /* !_MSC_VER */
