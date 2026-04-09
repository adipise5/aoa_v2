#ifndef FAULT_LOGGER_H
#define FAULT_LOGGER_H

#include "aoa_types.h"

void fault_init(void);
void fault_log(fault_code_t code, const char *detail);
void fault_check_sensors(const sensor_result_t s[NUM_AOA_SENSORS]);
void fault_check_staleness(uint32_t aoa_ts, uint32_t now_ms, uint32_t max_age_ms);

#endif
