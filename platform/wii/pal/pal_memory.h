#pragma once

#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif

/*
 * PAL_Memory: dual-arena allocator (Wii MEM1 / MEM2, 24 MB / ~54 MB).
 */

typedef enum {
    PAL_ARENA_AUTO = 0,
    PAL_ARENA_MEM1 = 1,
    PAL_ARENA_MEM2 = 2
} PalArena;

typedef struct {
    size_t total_bytes;
    size_t used_bytes;
    size_t peak_bytes;
    size_t alloc_count;
    size_t free_count;
} PalArenaStats;

typedef struct {
    PalArenaStats mem1;
    PalArenaStats mem2;
    int expanded_mode;
} PalMemStats;

int pal_mem_init(void);
void pal_mem_shutdown(void);
void* pal_alloc(size_t size, size_t align, PalArena arena);
void* pal_realloc(void* ptr, size_t new_size, size_t align, PalArena arena);
void pal_free(void* ptr);
void pal_mem_get_stats(PalMemStats* out);
void pal_mem_report(void);

#ifdef __cplusplus
}
#endif</arg_value><arg_key>path</arg_key><arg_value>platform/wii/pal/pal_memory.h</arg_value>
