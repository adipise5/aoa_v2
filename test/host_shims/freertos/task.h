/* Minimal FreeRTOS task API shim for host (pthreads based). */
#ifndef FREERTOS_TASK_H
#define FREERTOS_TASK_H

#include <stdint.h>
#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <time.h>

typedef void (*TaskFunction_t)(void *);
typedef void * TaskHandle_t;

/* Implementations provided in host_freertos.c */
TickType_t xTaskGetTickCount(void);
void vTaskDelay(const TickType_t ticks);
void vTaskDelayUntil(TickType_t *previous_wake_time, const TickType_t time_increment);

int xTaskCreatePinnedToCore(TaskFunction_t func, const char *name,
                            const uint32_t stack_depth, void *params,
                            int prio, TaskHandle_t *handle, int core_id);

int xTaskCreate(TaskFunction_t func, const char *name,
                const uint32_t stack_depth, void *params,
                int prio, TaskHandle_t *handle);

#endif
