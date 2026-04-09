
#include "flight_control_fsm.h"
#include "config.h"

#define CAUTION_MARGIN  2.0f  

void fsm_init(void) { /* no state needed */ }

control_level_t fsm_evaluate(const aoa_estimate_t *est, flight_mode_t mode)
{
   // safety 
    if (!est->valid) return LEVEL_OVERRIDE;

    const mode_threshold_t *th = config_get_threshold(mode);
    float aoa = est->aoa_deg;

    // VERRIDE: beyond limits 
    if (aoa < th->aoa_low || aoa > th->aoa_high)
        return LEVEL_OVERRIDE;

    // PROTECTION: at limits (within 0.5°) 
    if (aoa < th->aoa_low + 0.5f || aoa > th->aoa_high - 0.5f)
        return LEVEL_PROTECTION;

    // CAUTION: within ±2° of limits 
    if (aoa < th->aoa_low + CAUTION_MARGIN || aoa > th->aoa_high - CAUTION_MARGIN)
        return LEVEL_CAUTION;

    return LEVEL_NORMAL;
}
