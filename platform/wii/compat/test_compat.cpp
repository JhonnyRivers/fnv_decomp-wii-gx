// Wii portability adaptations authored by Codex, 2026-12-30.
/* platform/wii/compat/test_compat.cpp
 *
 * M1 smoke test for the Wii compat layer (msvc_compat.h + endian_wii.h).
 * Force-included compat macros must compile under devkitPPC GCC 16.2.0,
 * and the little/big-endian helpers must round-trip values on big-endian
 * Broadway (PowerPC 750CL) as well as on a little-endian host.
 */

#include "msvc_compat.h"
#include "endian_wii.h"
#include "x86_intrinsics_compat.h"
#if defined(GEKKO)
#include "../../../include/fnv_interlocked_compat.h"
#endif

#include <stdio.h>
#include <string.h>

/* Exercise the neutralized MSVC calling conventions. */
static int __cdecl fnv_test_cdecl(int a)
{
    return a + 1;
}

static int __stdcall fnv_test_stdcall(int a)
{
    return a + 2;
}

/* devkitPPC/GCC treats __fastcall as an x86 attribute directive even on
 * PowerPC, where it is ignored (-Wattributes). Spell it only on MSVC; on
 * non-MSVC targets the neutralized signature uses the single PowerPC EABI
 * convention. */
#if defined(_MSC_VER)
#define FNV_TEST_FASTCALL __fastcall
#else
#define FNV_TEST_FASTCALL
#endif

static int FNV_TEST_FASTCALL fnv_test_fastcall(int a, int b)
{
    return a + b;
}

#undef FNV_TEST_FASTCALL

/* Exercise the __declspec(x) -> __fnv_declspec_##x expansion path. */
__declspec(noreturn) static void fnv_test_unreachable(void)
{
    for (;;) {
    }
}

__declspec(noinline) static int fnv_test_noinline(int a)
{
    return a * 2;
}

__declspec(align(16)) static unsigned char fnv_test_aligned_buf[16];

/* Force the debugbreak/rddtsc fallbacks defined under __powerpc__. */
static unsigned int fnv_test_timebase(void)
{
#if defined(__powerpc__) || defined(__PPC__) || defined(GEKKO)
    __debugbreak();
    return __rdtsc();
#else
    return 0u;
#endif
}

static int fnv_test_endian(void)
{
    int failures = 0;

    /* Little-endian read/write round-trip. */
    {
        unsigned char buf[8];
        uint32_t in = 0xDEADBEEFu;
        uint32_t out;

        memset(buf, 0, sizeof(buf));
        fnv_write_le32(buf, in);
        out = fnv_read_le32(buf);
        if (out != in) {
            ++failures;
        }
#if FNV_IS_BIG_ENDIAN
        /* On big-endian the LE encoding must be byte-swapped in memory. */
        if (buf[0] != 0xEFu || buf[1] != 0xBEu || buf[2] != 0xADu || buf[3] != 0xDEu) {
            ++failures;
        }
#endif
    }

    /* Big-endian read/write round-trip. */
    {
        unsigned char buf[8];
        uint16_t in16 = 0x1234u;
        uint16_t out16;

        memset(buf, 0, sizeof(buf));
        fnv_write_le16(buf, in16);
        out16 = fnv_read_le16(buf);
        if (out16 != in16) {
            ++failures;
        }
    }

    /* 64-bit and float round-trips. */
    {
        unsigned char buf[16];
        uint64_t in64 = 0x0123456789ABCDEFull;
        uint64_t out64;
        float fin = 3.14159f;
        float fout = 0.0f;

        memset(buf, 0, sizeof(buf));
        fnv_write_le64(buf, in64);
        out64 = fnv_read_le64(buf);
        if (out64 != in64) {
            ++failures;
        }

        memset(buf, 0, sizeof(buf));
        fnv_write_le_f32(buf, fin);
        fout = fnv_read_le_f32(buf);
        if (fout != fin) {
            ++failures;
        }
    }

    /* In-place byte swap must be an involution. */
    {
        uint32_t v = 0xA1B2C3D4u;
        uint32_t expect = fnv_bswap32(v);

        fnv_swap_inplace_u32(&v);
        if (v != expect) {
            ++failures;
        }
        fnv_swap_inplace_u32(&v);
        if (v != 0xA1B2C3D4u) {
            ++failures;
        }
    }

    /* Null-pointer guards must not crash. */
    fnv_write_le32(0, 0u);
    if (fnv_read_le32(0) != 0u) {
        ++failures;
    }

    return failures;
}

extern "C" int fnv_wii_m1_compat_selftest(void)
{
    int failures = 0;

    failures += (fnv_test_cdecl(40) == 41) ? 0 : 1;
    failures += (fnv_test_stdcall(40) == 42) ? 0 : 1;
    failures += (fnv_test_fastcall(40, 2) == 42) ? 0 : 1;
    failures += (fnv_test_noinline(21) == 42) ? 0 : 1;
    failures += fnv_test_endian();
#if defined(GEKKO)
    volatile long counter = 0;
    if (InterlockedIncrement(&counter) != 1 || InterlockedDecrement(&counter) != 0)
        ++failures;
#endif

    (void)fnv_test_aligned_buf;
    (void)fnv_test_timebase;
    (void)&fnv_test_unreachable; /* noreturn declspec path compiled, never called */

    if (failures == 0) {
        printf("test_compat: OK\n");
        return 0;
    }

    printf("test_compat: %d failure(s)\n", failures);
    return 1;
}

