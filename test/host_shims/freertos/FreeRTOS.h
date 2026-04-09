/* Minimal FreeRTOS compatibility header for host build */
#ifndef FREERTOS_FREERTOS_H
#define FREERTOS_FREERTOS_H

#include <stdint.h>
typedef uint64_t TickType_t;
#define pdMS_TO_TICKS(ms) ((TickType_t)(ms))
#define portMAX_DELAY ((TickType_t)(-1))

/* lightweight assert used in firmware */
#include <stdio.h>
#include <stdlib.h>
#define configASSERT(x) do { if (!(x)) { fprintf(stderr, "configASSERT failed: %s:%d\n", __FILE__, __LINE__); exit(2); } } while(0)

/* Provide prototypes so files that include only FreeRTOS.h get them */
typedef void (*TaskFunction_t)(void *);
typedef void * TaskHandle_t;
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
