/* Minimal semaphore/mutex shim using pthread mutex */
#ifndef FREERTOS_SEMPHR_H
#define FREERTOS_SEMPHR_H

#include <pthread.h>
#include <stdlib.h>

typedef pthread_mutex_t * SemaphoreHandle_t;

static inline SemaphoreHandle_t xSemaphoreCreateMutex(void)
{
    pthread_mutex_t *m = malloc(sizeof(pthread_mutex_t));
    pthread_mutex_init(m, NULL);
    return m;
}

static inline int xSemaphoreTake(SemaphoreHandle_t m, unsigned long wait)
{
    (void)wait;
    return (pthread_mutex_lock(m) == 0);
}

static inline int xSemaphoreGive(SemaphoreHandle_t m)
{
    return (pthread_mutex_unlock(m) == 0);
}

#endif
