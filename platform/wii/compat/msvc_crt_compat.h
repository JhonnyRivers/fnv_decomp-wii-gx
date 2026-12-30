/* platform/wii/compat/msvc_crt_compat.h
 *
 * M1: Secure-CRT helpers used by the decompiled MSVC sources.
 * Adapted for devkitPPC/newlib by Codex, 2026-12-30.
 *
 * The real MSVC implementations live in the CRT; here we provide small,
 * bounds-checked equivalents with the same call signatures. They are
 * `extern "C" inline` in C++ so decomp units that locally redeclare the same
 * function (for example `extern "C" int __cdecl strcpy_s(...)`) still compile.
 */
#pragma once

#include <stddef.h>
#include <stdint.h>
#include <string.h>
#include <stdio.h>
#include <stdarg.h>
#include <errno.h>
#include <stdlib.h>
#include <alloca.h>

/* Codex: `_gcvt` compatibility used by shader cache name formatting on Wii. */
static inline char* fnv_wii_gcvt(double value, int digits, char* buffer)
{
    if (!buffer)
        return buffer;
    (void)snprintf(buffer, 64, "%.*g", digits > 0 ? digits : 1, value);
    return buffer;
}
#ifndef _gcvt
#define _gcvt(value, digits, buffer) fnv_wii_gcvt((value), (digits), (buffer))
#endif

#ifndef _alloca
#define _alloca alloca
#endif

#ifndef _ERRNO_T_DEFINED
#define _ERRNO_T_DEFINED
typedef int errno_t;
#endif

#ifdef __cplusplus
#define FNV_CRT_FN extern "C" inline
#define FNV_CRT_BEGIN extern "C" {
#define FNV_CRT_END }
#else
#define FNV_CRT_FN static inline
#define FNV_CRT_BEGIN
#define FNV_CRT_END
#endif

FNV_CRT_BEGIN

/* MSVC's _TRUNCATE sentinel. */
#ifndef _TRUNCATE
#define _TRUNCATE ((size_t)-1)
#endif

FNV_CRT_FN errno_t strcpy_s(char* dst, size_t dstsz, const char* src)
{
    size_t len;
    if (!dst || dstsz == 0)
        return EINVAL;
    if (!src) {
        dst[0] = '\0';
        return EINVAL;
    }
    len = strlen(src);
    if (len >= dstsz) {
        dst[0] = '\0';
        return ERANGE;
    }
    memcpy(dst, src, len + 1);
    return 0;
}

FNV_CRT_FN errno_t strncpy_s(char* dst, size_t dstsz, const char* src, size_t count)
{
    size_t len;
    if (!dst || dstsz == 0)
        return EINVAL;
    if (!src) {
        dst[0] = '\0';
        return EINVAL;
    }
    len = strlen(src);
    if (count == _TRUNCATE || count > len)
        count = len;
    if (count >= dstsz) {
        dst[0] = '\0';
        return ERANGE;
    }
    memcpy(dst, src, count);
    dst[count] = '\0';
    return 0;
}

FNV_CRT_FN errno_t strcat_s(char* dst, size_t dstsz, const char* src)
{
    size_t used, len;
    if (!dst || dstsz == 0)
        return EINVAL;
    if (!src) {
        dst[0] = '\0';
        return EINVAL;
    }
    used = strlen(dst);
    len = strlen(src);
    if (used >= dstsz || len >= dstsz - used) {
        dst[0] = '\0';
        return ERANGE;
    }
    memcpy(dst + used, src, len + 1);
    return 0;
}

FNV_CRT_FN errno_t memcpy_s(void* dst, size_t dstsz, const void* src, size_t count)
{
    if (!dst)
        return EINVAL;
    if (!src) {
        if (dstsz)
            memset(dst, 0, dstsz);
        return EINVAL;
    }
    if (count > dstsz) {
        if (dstsz)
            memset(dst, 0, dstsz);
        return ERANGE;
    }
    memmove(dst, src, count);
    return 0;
}

FNV_CRT_FN errno_t memmove_s(void* dst, size_t dstsz, const void* src, size_t count)
{
    return memcpy_s(dst, dstsz, src, count);
}

FNV_CRT_FN int vsprintf_s(char* dst, size_t dstsz, const char* fmt, va_list args)
{
    int result;
    if (!dst || dstsz == 0 || !fmt)
        return -1;
    result = vsnprintf(dst, dstsz, fmt, args);
    if (result < 0) {
        dst[0] = '\0';
        return -1;
    }
    if ((size_t)result >= dstsz) {
        dst[dstsz - 1] = '\0';
        return -1;
    }
    return result;
}

FNV_CRT_FN int sprintf_s(char* dst, size_t dstsz, const char* fmt, ...)
{
    va_list args;
    int result;
    va_start(args, fmt);
    result = vsprintf_s(dst, dstsz, fmt, args);
    va_end(args);
    return result;
}

FNV_CRT_FN int _snprintf(char* dst, size_t count, const char* fmt, ...)
{
    va_list args;
    int result;
    va_start(args, fmt);
    result = vsnprintf(dst, count, fmt, args);
    va_end(args);
    if (count && result >= 0 && (size_t)result >= count)
        dst[count - 1] = '\0';
    return result;
}

FNV_CRT_FN int _stricmp(const char* a, const char* b)
{
    unsigned char ca, cb;
    if (a == b)
        return 0;
    if (!a)
        return -1;
    if (!b)
        return 1;
    do {
        ca = (unsigned char)*a++;
        cb = (unsigned char)*b++;
        if (ca >= 'A' && ca <= 'Z') ca = (unsigned char)(ca + ('a' - 'A'));
        if (cb >= 'A' && cb <= 'Z') cb = (unsigned char)(cb + ('a' - 'A'));
    } while (ca && ca == cb);
    return (int)ca - (int)cb;
}

FNV_CRT_FN int _strnicmp(const char* a, const char* b, size_t count)
{
    unsigned char ca, cb;
    if (a == b)
        return 0;
    if (!a)
        return -1;
    if (!b)
        return 1;
    while (count--) {
        ca = (unsigned char)*a++;
        cb = (unsigned char)*b++;
        if (ca >= 'A' && ca <= 'Z') ca = (unsigned char)(ca + ('a' - 'A'));
        if (cb >= 'A' && cb <= 'Z') cb = (unsigned char)(cb + ('a' - 'A'));
        if (ca != cb || !ca)
            return (int)ca - (int)cb;
    }
    return 0;
}

/* The Windows CRT exposes both spellings; several game units call the
 * POSIX-looking forms as well. */
FNV_CRT_FN int stricmp(const char* a, const char* b)
{
    return _stricmp(a, b);
}

FNV_CRT_FN int strnicmp(const char* a, const char* b, size_t count)
{
    return _strnicmp(a, b, count);
}

FNV_CRT_FN char* _strdup(const char* src)
{
    size_t len;
    char* copy;
    if (!src)
        return NULL;
    len = strlen(src) + 1;
    copy = (char*)malloc(len);
    if (copy)
        memcpy(copy, src, len);
    return copy;
}

FNV_CRT_END

#undef FNV_CRT_FN
#undef FNV_CRT_BEGIN
#undef FNV_CRT_END
