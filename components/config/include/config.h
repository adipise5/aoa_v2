#ifndef CONFIG_H
#define CONFIG_H

#include "aoa_types.h"

/* Select aircraft: 0 = Aircraft A, 1 = Aircraft B */
void config_init(int aircraft_id);
const aircraft_config_t *config_get(void);
const mode_threshold_t  *config_get_threshold(flight_mode_t mode);

#endif
