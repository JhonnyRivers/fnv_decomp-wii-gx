/* platform/wii/compat/msvc_compat.h
 *
 * M1: Neutralize MSVC-specific calling conventions, declspecs, and common
 * x86 intrinsics so fnv_decomp C++ sources can compile under devkitPPC/GCC.
 *
 * This header is force-included by Makefile.wii (-include ...).
 * It is intentionally conservative: only active for non-MSVC compilers.
 */
#pragma once

#ifndef _MSC_VER

/* Calling conventions (x86 only). PowerPC EABI uses a single convention. */
#ifndef __cdecl
#define __cdecl
#endif
#ifndef __stdcall
#define __stdcall
#endif
#ifndef __fastcall
#define __fastcall
#endif
#ifndef __thiscall
#define __thiscall
#endif
#ifndef __clrcall
#define __clrcall
#endif

/* MSVC-specific qualifiers/keywords. */
#ifndef __assume
/* Optimization hint; no evaluation on GCC. Codex, 2026-12-30. */
#define __assume(expression) ((void)0)
#endif
#ifndef __pragma
/* MSVC __pragma(...) operator ignored on GCC. Codex, 2027-01-01. */
#define __pragma(x)
#endif
#ifndef __forceinline
#define __forceinline inline __attribute__((always_inline))
#endif
#ifndef __unaligned
#define __unaligned
#endif
#ifndef __w64
#define __w64
#endif
#ifndef __ptr32
#define __ptr32
#endif
#ifndef __ptr64
#define __ptr64
#endif
#ifndef __sptr
#define __sptr
#endif
#ifndef __uptr
#define __uptr
#endif

/* __declspec handling. Keep this minimal and GCC-safe. */
#ifndef __declspec
#define __declspec(x) __fnv_declspec_##x
#endif
#define __fnv_declspec_dllexport
#define __fnv_declspec_dllimport
#define __fnv_declspec_nothrow __attribute__((nothrow))
#define __fnv_declspec_noreturn __attribute__((noreturn))
#define __fnv_declspec_noinline __attribute__((noinline))
#define __fnv_declspec_deprecated __attribute__((deprecated))
#define __fnv_declspec_align(x) __attribute__((aligned(x)))
#define __fnv_declspec_selectany __attribute__((weak))
#define __fnv_declspec_thread __thread
#define __fnv_declspec_novtable
#define __fnv_declspec_noalias
#define __fnv_declspec_restrict __restrict

/* MSVC integer typedefs used by decomp/source. */
#include <stdint.h>
#ifndef __int8
typedef int8_t __int8;
#endif
#ifndef __int16
typedef int16_t __int16;
#endif
#ifndef __int32
typedef int32_t __int32;
#endif
#ifndef __int64
typedef int64_t __int64;
#endif

/* MSVC debug/assert helper sometimes referenced in decomp stubs. */
#ifndef _cdecl
#define _cdecl
#endif

/* Minimal x86/SSE/x87 fallbacks. Real implementations belong in PAL_Math/M2+. */
#if defined(__powerpc__) || defined(__PPC__) || defined(GEKKO)
static inline void fnv_wii_debugbreak(void) {
    /* No-op on retail Wii; Dolphin/GDB can trap via explicit breakpoint. */
}
#ifndef __debugbreak
#define __debugbreak() fnv_wii_debugbreak()
#endif

/* rdtsc fallback: use PPC time base (lower 32 bits). */
static inline unsigned int fnv_wii_rdtsc_low(void) {
    unsigned int t;
    __asm__ volatile("mftb %0" : "=r"(t));
    return t;
}
#ifndef __rdtsc
#define __rdtsc() fnv_wii_rdtsc_low()
#endif
#endif /* powerpc */

/* Secure-CRT helpers used throughout the decompiled MSVC sources
 * (strcpy_s, memcpy_s, _stricmp, ...). */
#include "msvc_crt_compat.h"

#endif /* !_MSC_VER */
