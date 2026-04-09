#ifndef FLIGHT_CONTROL_FSM_H
#define FLIGHT_CONTROL_FSM_H

#include "aoa_types.h"

void fsm_init(void);
control_level_t fsm_evaluate(const aoa_estimate_t *est, flight_mode_t mode);

#endif
