#ifndef SENSOR_VALIDATOR_H
#define SENSOR_VALIDATOR_H

#include "aoa_types.h"

void sensor_validator_init(void);
void sensor_validator_push(int idx, float val);
sensor_result_t sensor_validator_get(int idx);

#endif
