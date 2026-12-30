/* Paired Singles implementation authored by Codex, 2026-12-30. */
#include "pal_math.h"

void pal_math_init_gqr(void)
{
#if defined(GEKKO)
    unsigned int zero = 0;
    __asm__ volatile("mtspr 912,%0" : : "r"(zero));
#endif
}

void pal_vec4_fma_ps(PalVec4* out, const PalVec4* a,
                     const PalVec4* b, const PalVec4* c)
{
#if defined(GEKKO)
    double x, y, z;
    __asm__ volatile(
        "psq_l %0,0(%3),0,0\n\t"
        "psq_l %1,0(%4),0,0\n\t"
        "psq_l %2,0(%5),0,0\n\t"
        "ps_madd %0,%0,%1,%2\n\t"
        "psq_st %0,0(%6),0,0\n\t"
        "psq_l %0,8(%3),0,0\n\t"
        "psq_l %1,8(%4),0,0\n\t"
        "psq_l %2,8(%5),0,0\n\t"
        "ps_madd %0,%0,%1,%2\n\t"
        "psq_st %0,8(%6),0,0"
        : "=&f"(x), "=&f"(y), "=&f"(z)
        : "r"(a), "r"(b), "r"(c), "r"(out)
        : "memory");
#else
    pal_vec4_fma_ref(out, a, b, c);
#endif
}

void pal_vec4_fma_batch_ps(PalVec4* out, const PalVec4* a,
                           const PalVec4* b, const PalVec4* c, size_t count)
{
    for (size_t i = 0; i < count; ++i)
        pal_vec4_fma_ps(out + i, a + i, b + i, c + i);
}

void pal_fp_mad_batch_ps(float* out, const float* a, float s,
                         const float* b, size_t count)
{
    size_t i = 0;
#if defined(GEKKO)
    float scale[2] = {s, s};
    for (; count - i >= 2; i += 2) {
        double x, y, z;
        __asm__ volatile(
            "psq_l %0,0(%3),0,0\n\t"
            "psq_l %1,0(%4),0,0\n\t"
            "psq_l %2,0(%5),0,0\n\t"
            "ps_madd %0,%0,%1,%2\n\t"
            "psq_st %0,0(%6),0,0"
            : "=&f"(x), "=&f"(y), "=&f"(z)
            : "r"(a + i), "r"(scale), "r"(b + i), "r"(out + i)
            : "memory");
    }
#endif
    for (; i < count; ++i)
        out[i] = a[i] * s + b[i];
}

void pal_mat4_mul_ps(PalMat4* out, const PalMat4* a, const PalMat4* b)
{
    /* Reference path until the matrix kernel is benchmarked. */
    pal_mat4_mul_ref(out, a, b);
}

void pal_transform_vec3_batch_asm(PalVec3* out, const PalVec3* in,
                                  const PalMat4* mat, size_t count)
{
    pal_transform_vec3_batch_ref(out, in, mat, count);
}
