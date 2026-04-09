#ifndef ELEVATOR_CMD_H
#define ELEVATOR_CMD_H

#include "aoa_types.h"

void elevator_init(void);
elevator_cmd_t elevator_compute(control_level_t level, const aoa_estimate_t *est,
                                flight_mode_t mode);

#endif
