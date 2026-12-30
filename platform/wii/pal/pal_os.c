#include "pal_os.h"

#include <malloc.h>
#include <stdarg.h>
#include <stdio.h>

#include <ogc/system.h>
#include <tuxedo/tick.h>

#define PAL_DEFAULT_STACK_SIZE 32768u
#define PAL_LOG_BUFFER_SIZE    512

static sptr pal_thread_entry(void* arg)
{
    PalThread* t = (PalThread*)arg;
    int rc = t->fn(t->arg);

    t->exit_code = rc;
    KThreadExit((sptr)rc);

    return (sptr)rc;
}

int pal_thread_create(PalThread* thread, PalThreadFn fn, void* arg,
                      size_t stack_size, int priority)
{
    int prio;
    void* stack;
    uintptr_t stack_top;

    if (thread == NULL || fn == NULL) {
        return -1;
    }

    if (stack_size == 0) {
        stack_size = PAL_DEFAULT_STACK_SIZE;
    }

    prio = priority;
    if (prio < KTHR_MAX_PRIO) {
        prio = KTHR_MAX_PRIO;
    } else if (prio > KTHR_MIN_PRIO) {
        prio = KTHR_MIN_PRIO;
    }

    stack = memalign(32, stack_size);
    if (stack == NULL) {
        return -1;
    }

    stack_top = ((uintptr_t)stack + (uintptr_t)stack_size) & ~(uintptr_t)15u;

    thread->stack = stack;
    thread->stack_size = stack_size;
    thread->fn = fn;
    thread->arg = arg;
    thread->exit_code = 0;
    thread->active = 1;

    KThreadPrepare(&thread->kthread, pal_thread_entry, thread,
                   (void*)stack_top, (u16)prio);
    KThreadResume(&thread->kthread);

    return 0;
}

int pal_thread_join(PalThread* thread, int* out_code)
{
    sptr rc;

    if (thread == NULL || thread->active == 0) {
        return -1;
    }

    rc = KThreadJoin(&thread->kthread);

    thread->exit_code = (int)rc;
    thread->active = 0;

    if (thread->stack != NULL) {
        free(thread->stack);
        thread->stack = NULL;
    }
    thread->stack_size = 0;

    if (out_code != NULL) {
        *out_code = thread->exit_code;
    }

    return 0;
}

void pal_thread_sleep_ms(uint32_t ms)
{
    KThreadSleepMs((u64)ms);
}

void pal_thread_yield(void)
{
    KThreadYield();
}

uintptr_t pal_thread_self_id(void)
{
    return (uintptr_t)KThreadGetSelf();
}

void pal_mutex_init(PalMutex* mutex)
{
    if (mutex == NULL) {
        return;
    }

    mutex->kmutex.owner = NULL;
}

void pal_mutex_destroy(PalMutex* mutex)
{
    (void)mutex;
}

void pal_mutex_lock(PalMutex* mutex)
{
    if (mutex == NULL) {
        return;
    }

    KMutexLock(&mutex->kmutex);
}

int pal_mutex_trylock(PalMutex* mutex)
{
    if (mutex == NULL) {
        return 0;
    }

    return KMutexTryLock(&mutex->kmutex) ? 1 : 0;
}

void pal_mutex_unlock(PalMutex* mutex)
{
    if (mutex == NULL) {
        return;
    }

    KMutexUnlock(&mutex->kmutex);
}

uint64_t pal_time_ticks(void)
{
    return (uint64_t)PPCGetTickCount();
}

uint64_t pal_time_us(void)
{
    return (uint64_t)PPCTicksToUs(PPCGetTickCount());
}

uint64_t pal_time_ms(void)
{
    return (uint64_t)PPCTicksToMs(PPCGetTickCount());
}

uint64_t pal_ticks_to_ms(uint64_t ticks)
{
    return (uint64_t)PPCTicksToMs((u64)ticks);
}

void pal_log(const char* fmt, ...)
{
    char buf[PAL_LOG_BUFFER_SIZE];
    va_list ap;

    if (fmt == NULL) {
        return;
    }

    va_start(ap, fmt);
    vsnprintf(buf, sizeof(buf), fmt, ap);
    va_end(ap);

    SYS_Report("%s", buf);
}
