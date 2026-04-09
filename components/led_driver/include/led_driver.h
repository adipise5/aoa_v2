#ifndef LED_DRIVER_H
#define LED_DRIVER_H

#include "aoa_types.h"

void led_init(void);
void led_set_level(control_level_t level);
void led_task(void *arg);

#endif
