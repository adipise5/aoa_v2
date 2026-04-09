/*
 * elevator_cmd.c - Computes simulated elevator deflection command.
 *
 * NORMAL      → pass-through (0° correction)
 * CAUTION     → pass-through (warning only)
 * PROTECTION  → corrective: push AoA toward center of safe envelope
 * OVERRIDE    → full override: maximum nose-down authority
 */
#include "elevator_cmd.h"
#include "config.h"

void elevator_init(void) { /* stateless */ }

elevator_cmd_t elevator_compute(control_level_t level, const aoa_estimate_t *est,
                                flight_mode_t mode)
{
    elevator_cmd_t cmd = { .cmd_deg = 0.0f, .override_active = false };

    if (!est->valid) {
        /* No valid AoA → command nose-down for safety */
        cmd.cmd_deg = -5.0f;
        cmd.override_active = true;
        return cmd;
    }

    const mode_threshold_t *th = config_get_threshold(mode);
    float mid = (th->aoa_low + th->aoa_high) / 2.0f;

    switch (level) {
    case LEVEL_NORMAL:
    case LEVEL_CAUTION:
        /* pilot retains control */
        cmd.cmd_deg = 0.0f;
        cmd.override_active = false;
        break;

    case LEVEL_PROTECTION:
        /* proportional correction toward midpoint */
        cmd.cmd_deg = (mid - est->aoa_deg) * 0.5f;
        cmd.override_active = true;
        break;

    case LEVEL_OVERRIDE:
        /* full authority nose-down */
        cmd.cmd_deg = -5.0f;
        cmd.override_active = true;
        break;
    }
    return cmd;
}
