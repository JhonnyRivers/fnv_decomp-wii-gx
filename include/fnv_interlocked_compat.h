#pragma once

// GCC implementations authored by Codex for the Wii port, 2026-12-30.
#define FNV_INTERLOCKED_COMPAT_IMPLEMENTED 1
#ifdef __cplusplus
extern "C" {
#endif
inline __attribute__((always_inline)) long InterlockedDecrement(volatile long* value)
{
    return __sync_sub_and_fetch(value, 1);
}

inline __attribute__((always_inline)) long InterlockedIncrement(volatile long* value)
{
    return __sync_add_and_fetch(value, 1);
}
#ifdef __cplusplus
}
#endif
