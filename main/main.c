#include <string.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "freertos/semphr.h"
#include "esp_log.h"

#include "aoa_types.h"
#include "config.h"
#include "uart_parser.h"
#include "coordinator.h"
#include "led_driver.h"

#define TAG "MAIN"

// 0 = Aircraft A, 1 = Aircraft B
#define AIRCRAFT_ID  0

static system_state_t g_state;
static SemaphoreHandle_t g_mtx;

void app_main(void)
{
    ESP_LOGI(TAG, "AoA Safety Controller starting");

    memset(&g_state, 0, sizeof(g_state));
    g_state.mode = MODE_UNKNOWN;

    g_mtx = xSemaphoreCreateMutex();
    configASSERT(g_mtx);

    config_init(AIRCRAFT_ID);
    led_init();
    uart_parser_init(&g_state, g_mtx);
    coordinator_init(&g_state, g_mtx);

    ESP_LOGI(TAG, "Config: %s", config_get()->name);
    ESP_LOGI(TAG, "Creating tasks...");

    // UART parser 
    xTaskCreatePinnedToCore(uart_parser_task, "uart", 4096, NULL, 5, NULL, 0);

    // Coordinator task
    xTaskCreatePinnedToCore(coordinator_task, "coord", 4096, NULL, 4, NULL, 1);

    // LED driver task 
    xTaskCreate(led_task, "led", 2048, NULL, 2, NULL);

    ESP_LOGI(TAG, "System running");
}
