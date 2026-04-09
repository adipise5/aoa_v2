#ifndef AOA_ESTIMATOR_H
#define AOA_ESTIMATOR_H

#include "aoa_types.h"

void aoa_estimator_init(void);
aoa_estimate_t aoa_estimator_update(const sensor_result_t sensors[NUM_AOA_SENSORS]);

#endif
