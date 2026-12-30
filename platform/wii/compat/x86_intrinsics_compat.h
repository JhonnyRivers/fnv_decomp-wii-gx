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