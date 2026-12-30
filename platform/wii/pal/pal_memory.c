/* Wii arena allocator authored by Codex, 2026-12-30. */
#include "pal_memory.h"
#include <ogc/system.h>
#include <tuxedo/sync.h>
#include <stdint.h>
#include <string.h>

typedef struct __attribute__((aligned(32))) Block {
    size_t size;
    size_t requested;
    void* user;
    struct Block* prev;
    struct Block* next;
} Block;

typedef struct {
    void* begin;
    void* original_lo;
    void* end;
    Block* first;
    PalArenaStats stats;
} Pool;

static Pool pools[2];
static KMutex mutex;
static int ready;
static int expanded;

static uintptr_t align_up(uintptr_t value, size_t alignment) {
    return (value + alignment - 1) & ~(uintptr_t)(alignment - 1);
}

static int reserve_pool(Pool* pool, void* lo, void* hi, size_t limit) {
    uintptr_t start = align_up((uintptr_t)lo, 32);
    uintptr_t top = (uintptr_t)hi;
    if (top <= start) return -1;
    size_t size = (top - start) / 2;
    if (size > limit) size = limit;
    size &= ~(size_t)31;
    if (size < sizeof(Block) + 32) return -1;
    pool->begin = (void*)start;
    pool->original_lo = lo;
    pool->end = (void*)(start + size);
    pool->first = (Block*)start;
    memset(pool->first, 0, sizeof(Block));
    pool->first->size = size;
    pool->stats.total_bytes = size;
    return 0;
}

int pal_mem_init(void) {
    if (ready) return 0;
    memset(pools, 0, sizeof(pools));
    mutex.owner = NULL;
    expanded = SYS_GetArena1Size() > 24u * 1024u * 1024u;
    if (reserve_pool(&pools[0], SYS_GetArena1Lo(), SYS_GetArena1Hi(), 4u << 20))
        return -1;
    if (reserve_pool(&pools[1], SYS_GetArena2Lo(), SYS_GetArena2Hi(), 32u << 20)) {
        memset(pools, 0, sizeof(pools));
        return -1;
    }
    SYS_SetArena1Lo(pools[0].end);
    SYS_SetArena2Lo(pools[1].end);
    ready = 1;
    return 0;
}

/* Caller holds the mutex. Blocks remain in physical order for coalescing. */
static void* allocate_in(Pool* pool, size_t size, size_t alignment) {
    for (Block* b = pool->first; b; b = b->next) {
        if (b->user) continue;
        uintptr_t begin = (uintptr_t)b;
        uintptr_t user = align_up(begin + sizeof(Block), alignment);
        size_t padding = user - begin;
        if (padding > b->size || size > b->size - padding) continue;
        size_t used = align_up(padding + size, 32);
        if (used > b->size) continue;
        if (b->size - used >= sizeof(Block) + 32) {
            Block* tail = (Block*)(begin + used);
            memset(tail, 0, sizeof(*tail));
            tail->size = b->size - used;
            tail->prev = b;
            tail->next = b->next;
            if (tail->next) tail->next->prev = tail;
            b->next = tail;
            b->size = used;
        }
        b->user = (void*)user;
        b->requested = size;
        pool->stats.used_bytes += b->size;
        if (pool->stats.used_bytes > pool->stats.peak_bytes)
            pool->stats.peak_bytes = pool->stats.used_bytes;
        ++pool->stats.alloc_count;
        return b->user;
    }
    return NULL;
}

void* pal_alloc(size_t size, size_t alignment, PalArena arena) {
    if (!ready || !size || (arena != PAL_ARENA_AUTO && arena != PAL_ARENA_MEM1 &&
                            arena != PAL_ARENA_MEM2)) return NULL;
    if (!alignment) alignment = 32;
    if ((alignment & (alignment - 1)) || alignment > (1u << 20) ||
        size > SIZE_MAX - alignment - sizeof(Block) - 32) return NULL;
    if (alignment < 32) alignment = 32;
    KMutexLock(&mutex);
    void* result = NULL;
    if (arena == PAL_ARENA_AUTO || arena == PAL_ARENA_MEM2)
        result = allocate_in(&pools[1], size, alignment);
    if (!result && (arena == PAL_ARENA_AUTO || arena == PAL_ARENA_MEM1))
        result = allocate_in(&pools[0], size, alignment);
    KMutexUnlock(&mutex);
    return result;
}

static Block* find_block(void* ptr, Pool** owner) {
    for (unsigned i = 0; i < 2; ++i)
        for (Block* b = pools[i].first; b; b = b->next)
            if (b->user == ptr) {
                *owner = &pools[i];
                return b;
            }
    return NULL;
}

static void merge_next(Block* b) {
    Block* next = b->next;
    if (!next || next->user) return;
    b->size += next->size;
    b->next = next->next;
    if (b->next) b->next->prev = b;
}

void pal_free(void* ptr) {
    if (!ready || !ptr) return;
    KMutexLock(&mutex);
    Pool* pool = NULL;
    Block* b = find_block(ptr, &pool);
    if (b) {
        pool->stats.used_bytes -= b->size;
        ++pool->stats.free_count;
        b->user = NULL;
        b->requested = 0;
        merge_next(b);
        if (b->prev && !b->prev->user) merge_next(b->prev);
    }
    KMutexUnlock(&mutex);
}

void* pal_realloc(void* ptr, size_t size, size_t align, PalArena arena) {
    if (!ptr) return pal_alloc(size, align, arena);
    if (!size) { pal_free(ptr); return NULL; }
    if (!ready) return NULL;
    KMutexLock(&mutex);
    Pool* pool = NULL;
    Block* b = find_block(ptr, &pool);
    size_t old_size = b ? b->requested : 0;
    if (b && arena == PAL_ARENA_AUTO)
        arena = pool == &pools[0] ? PAL_ARENA_MEM1 : PAL_ARENA_MEM2;
    KMutexUnlock(&mutex);
    if (!old_size) return NULL;
    void* replacement = pal_alloc(size, align, arena);
    if (!replacement) return NULL;
    memcpy(replacement, ptr, old_size < size ? old_size : size);
    pal_free(ptr);
    return replacement;
}

void pal_mem_get_stats(PalMemStats* out) {
    if (!out) return;
    memset(out, 0, sizeof(*out));
    if (!ready) return;
    KMutexLock(&mutex);
    out->mem1 = pools[0].stats;
    out->mem2 = pools[1].stats;
    out->expanded_mode = expanded;
    KMutexUnlock(&mutex);
}

void pal_mem_report(void) {
    PalMemStats s;
    pal_mem_get_stats(&s);
    SYS_Report("[M2] MEM1 pool %u/%u peak=%u; MEM2 pool %u/%u peak=%u expanded=%d\n",
               (unsigned)s.mem1.used_bytes, (unsigned)s.mem1.total_bytes,
               (unsigned)s.mem1.peak_bytes, (unsigned)s.mem2.used_bytes,
               (unsigned)s.mem2.total_bytes, (unsigned)s.mem2.peak_bytes, s.expanded_mode);
}

/* Shutdown requires all clients to have stopped using the pools. */
void pal_mem_shutdown(void) {
    if (!ready) return;
    if (SYS_GetArena1Lo() == pools[0].end) SYS_SetArena1Lo(pools[0].original_lo);
    if (SYS_GetArena2Lo() == pools[1].end) SYS_SetArena2Lo(pools[1].original_lo);
    ready = 0;
    memset(pools, 0, sizeof(pools));
}
