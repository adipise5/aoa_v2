/*
 * led_driver.c - Controls GPIO_NUM_4 LED based on control level.
 *
 * NORMAL     → OFF
 * CAUTION    → slow blink 500ms
 * PROTECTION → fast blink 200ms
 * OVERRIDE   → solid ON
 *
 * Runs as its own FreeRTOS task for deterministic timing.
 */
#include "led_driver.h"
#include "driver/gpio.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

#define LED_PIN  GPIO_NUM_4

static volatile control_level_t s_level = LEVEL_NORMAL;

void led_init(void)
{
    gpio_config_t io = {
        .pin_bit_mask = (1ULL << LED_PIN),
        .mode         = GPIO_MODE_OUTPUT,
        .pull_up_en   = GPIO_PULLUP_DISABLE,
        .pull_down_en = GPIO_PULLDOWN_DISABLE,
        .intr_type    = GPIO_INTR_DISABLE,
    };
    gpio_config(&io);
    gpio_set_level(LED_PIN, 0);
}

void led_set_level(control_level_t level)
{
    s_level = level;
}

void led_task(void *arg)
{
    (void)arg;
    for (;;) {
        switch (s_level) {
        case LEVEL_NORMAL:
            gpio_set_level(LED_PIN, 0);
            vTaskDelay(pdMS_TO_TICKS(100));
            break;
        case LEVEL_CAUTION:
            gpio_set_level(LED_PIN, 1);
            vTaskDelay(pdMS_TO_TICKS(500));
            gpio_set_level(LED_PIN, 0);
            vTaskDelay(pdMS_TO_TICKS(500));
            break;
        case LEVEL_PROTECTION:
            gpio_set_level(LED_PIN, 1);
            vTaskDelay(pdMS_TO_TICKS(200));
            gpio_set_level(LED_PIN, 0);
            vTaskDelay(pdMS_TO_TICKS(200));
            break;
        case LEVEL_OVERRIDE:
            gpio_set_level(LED_PIN, 1);
            vTaskDelay(pdMS_TO_TICKS(100));
            break;
        }
    }
}
