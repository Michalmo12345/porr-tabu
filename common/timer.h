#ifndef TIMER_H
#define TIMER_H

/* Pomiar czasu. */

#include <time.h>

#ifdef __cplusplus
extern "C" {
#endif

/* Czas sciany w sekundach (CLOCK_MONOTONIC). */
static inline double timer_now(void)
{
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return (double)ts.tv_sec + (double)ts.tv_nsec * 1e-9;
}

#ifdef __cplusplus
}
#endif

#endif /* TIMER_H */
