#include "pal_os.h"

static int test_thread(void* arg)
{
    return *(const int*)arg;
}

int pal_os_selftest(void)
{
    PalThread thread;
    PalMutex mutex;
    int value = 42;
    int result = 0;
    int failures = 0;
    uint64_t before = pal_time_ticks();

    if (!pal_thread_self_id())
        ++failures;
    pal_mutex_init(&mutex);
    if (!pal_mutex_trylock(&mutex)) {
        ++failures;
    } else {
        pal_mutex_unlock(&mutex);
    }
    pal_mutex_lock(&mutex);
    pal_mutex_unlock(&mutex);
    pal_mutex_destroy(&mutex);

    if (pal_thread_create(&thread, test_thread, &value, 32768, KTHR_MIN_PRIO) != 0) {
        ++failures;
    } else if (pal_thread_join(&thread, &result) != 0 || result != value) {
        ++failures;
    }
    if (pal_time_ticks() < before)
        ++failures;
    return failures;
}
