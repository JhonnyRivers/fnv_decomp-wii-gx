#pragma once

#include <stdint.h>
#include <stddef.h>
#include <tuxedo/thread.h>
#include <tuxedo/sync.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef int (*PalThreadFn)(void* arg);

typedef struct PalThread {
    KThread     kthread;
    void*       stack;
    size_t      stack_size;
    PalThreadFn fn;
    void*       arg;
    int         exit_code;
    int         active;
} PalThread;

typedef struct PalMutex {
    KMutex kmutex;
} PalMutex;

/*
 * Thread API
 *
 * pal_thread_create initializes and starts a thread. The caller owns the
 * PalThread object and the backing stack memory (stack_size bytes, 32-byte
 * aligned). Priority follows libogc/Tuxedo convention (lower value = higher
 * priority; KTHR_MAX_PRIO..KTHR_MIN_PRIO).
 * Returns 0 on success, non-zero on failure.
 */
int       pal_thread_create(PalThread* thread, PalThreadFn fn, void* arg,
                            size_t stack_size, int priority);

/*
 * pal_thread_join waits for the thread to finish. If out_code is non-NULL,
 * the thread exit code is stored there.
 * Returns 0 on success, non-zero on failure.
 */
int       pal_thread_join(PalThread* thread, int* out_code);

void      pal_thread_sleep_ms(uint32_t ms);
void      pal_thread_yield(void);

/* Returns an opaque identifier for the current thread. */
uintptr_t pal_thread_self_id(void);

/*
 * Mutex API
 */
void pal_mutex_init(PalMutex* mutex);
void pal_mutex_destroy(PalMutex* mutex);
void pal_mutex_lock(PalMutex* mutex);

/* Returns 1 if the mutex was locked, 0 if it was already held. */
int  pal_mutex_trylock(PalMutex* mutex);

void pal_mutex_unlock(PalMutex* mutex);

/*
 * Time API
 *
 * Ticks are raw PPC timebase ticks. Conversion helpers are provided for
 * millisecond/microsecond values.
 */
uint64_t pal_time_ticks(void);
uint64_t pal_time_us(void);
uint64_t pal_time_ms(void);
uint64_t pal_ticks_to_ms(uint64_t ticks);

/*
 * Logging
 *
 * Writes a formatted message to the platform debug output (USB Gecko / EXI /
 * Dolphin OSReport channel depending on build configuration).
 */
void pal_log(const char* fmt, ...);

#ifdef __cplusplus
}
#endif
