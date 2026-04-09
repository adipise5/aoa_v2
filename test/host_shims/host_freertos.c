/* host_freertos.c - provide non-inline symbols used across multiple translation units */
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "freertos/semphr.h"
#include <pthread.h>
#include <time.h>
#include <stdlib.h>

int xTaskCreatePinnedToCore(TaskFunction_t func, const char *name,
							const uint32_t stack_depth, void *params,
							int prio, TaskHandle_t *handle, int core_id)
{
	(void)name; (void)stack_depth; (void)prio; (void)core_id;
	pthread_t *t = malloc(sizeof(pthread_t));
	if (!t) return -1;
	pthread_create(t, NULL, (void *(*)(void *))func, params);
	if (handle) *handle = t;
	return 0;
}

int xTaskCreate(TaskFunction_t func, const char *name,
				const uint32_t stack_depth, void *params,
				int prio, TaskHandle_t *handle)
{
	return xTaskCreatePinnedToCore(func, name, stack_depth, params, prio, handle, 0);
}

TickType_t xTaskGetTickCount(void)
{
	struct timespec ts;
	clock_gettime(CLOCK_MONOTONIC, &ts);
	return (TickType_t)(ts.tv_sec * 1000 + ts.tv_nsec / 1000000);
}

void vTaskDelay(const TickType_t ticks)
{
	usleep((useconds_t)ticks * 1000);
}

void vTaskDelayUntil(TickType_t *previous_wake_time, const TickType_t time_increment)
{
	TickType_t target = *previous_wake_time + time_increment;
	TickType_t now = xTaskGetTickCount();
	if (target > now) {
		vTaskDelay(target - now);
	}
	*previous_wake_time = target;
}

