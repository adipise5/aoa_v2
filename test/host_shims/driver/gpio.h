/* Minimal gpio shim for host build - only types used by led_driver */
#ifndef DRIVER_GPIO_H
#define DRIVER_GPIO_H

typedef int gpio_num_t;
#define GPIO_NUM_4 4

typedef struct {
	int pin_bit_mask;
	int mode;
	int pull_up_en;
	int pull_down_en;
	int intr_type;
} gpio_config_t;

static inline void gpio_config(const gpio_config_t *io) { (void)io; }
static inline void gpio_set_level(gpio_num_t pin, int level) { (void)pin; (void)level; }

#define GPIO_MODE_OUTPUT 1
#define GPIO_PULLUP_DISABLE 0
#define GPIO_PULLDOWN_DISABLE 0
#define GPIO_INTR_DISABLE 0

#endif
