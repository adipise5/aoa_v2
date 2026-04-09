/*
 * warning_manager.c - Emits human-readable warnings to serial monitor.
 * Suppresses repeated same-level warnings to avoid log flood.
 */
#include "warning_manager.h"
#include "esp_log.h"

#define TAG "WARN"

static const char *level_str[] = { "NORMAL", "CAUTION", "PROTECTION", "OVERRIDE" };
static const char *mode_str[]  = { "TAKEOFF", "CLIMB", "CRUISE", "LANDING", "UNKNOWN" };

static control_level_t s_prev = LEVEL_NORMAL;

void warning_init(void) { s_prev = LEVEL_NORMAL; }

void warning_update(control_level_t level, float aoa, flight_mode_t mode)
{
    if (level == s_prev && level == LEVEL_NORMAL) return; /* suppress noise */

    if (level != s_prev) {
        ESP_LOGW(TAG, ">>> LEVEL CHANGE: %s → %s  AoA=%.2f° mode=%s",
                 level_str[s_prev], level_str[level], aoa,
                 mode < MODE_UNKNOWN ? mode_str[mode] : "?");
        s_prev = level;
    }

    if (level >= LEVEL_CAUTION) {
        ESP_LOGW(TAG, "[%s] AoA=%.2f° mode=%s",
                 level_str[level], aoa,
                 mode < MODE_UNKNOWN ? mode_str[mode] : "?");
    }
}
