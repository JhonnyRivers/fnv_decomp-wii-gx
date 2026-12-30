#pragma once

// Wii CRT adapters authored by Codex, 2026-12-30.
#include <errno.h>
#include <stdio.h>

static inline int fnv_wii_fopen_s(FILE** out, const char* path, const char* mode)
{
    if (!out)
        return EINVAL;
    *out = NULL;
    if (!path || !mode)
        return EINVAL;
    *out = fopen(path, mode);
    return *out ? 0 : errno;
}

// newlib provides a synchronized fclose; the Windows no-lock variant is absent.
#define fopen_s fnv_wii_fopen_s
#define _fclose_nolock fclose