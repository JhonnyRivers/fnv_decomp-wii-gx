/* Wii allocator tests authored by Codex, 2026-12-30. */
#include "pal_memory.h"
#include <stdint.h>
#include <string.h>

int pal_memory_selftest(void) {
    PalMemStats before, after;
    pal_mem_get_stats(&before);
    unsigned char* a = (unsigned char*)pal_alloc(117, 256, PAL_ARENA_MEM1);
    unsigned char* b = (unsigned char*)pal_alloc(79, 32, PAL_ARENA_MEM2);
    if (!a || !b) { pal_free(a); pal_free(b); return 1; }
    int failures = ((uintptr_t)a % 256 != 0) || ((uintptr_t)b % 32 != 0);
    memset(a, 0x5a, 117);
    unsigned char* grown = (unsigned char*)pal_realloc(a, 513, 64, PAL_ARENA_AUTO);
    if (!grown) { pal_free(a); pal_free(b); return 2; }
    for (unsigned i = 0; i < 117; ++i) if (grown[i] != 0x5a) { ++failures; break; }
    pal_free(grown);
    pal_free(b);
    pal_mem_get_stats(&after);
    if (after.mem1.used_bytes != before.mem1.used_bytes ||
        after.mem2.used_bytes != before.mem2.used_bytes) ++failures;
    if (pal_alloc(16, 3, PAL_ARENA_AUTO)) ++failures;
    return failures;
}
