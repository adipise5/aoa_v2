#ifndef WARNING_MANAGER_H
#define WARNING_MANAGER_H

#include "aoa_types.h"

void warning_init(void);
void warning_update(control_level_t level, float aoa, flight_mode_t mode);

#endif
