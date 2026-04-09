/*
 * config.c - Aircraft configuration with CSV-embedded thresholds
 *
 * CSV format: aircraft,mode,aoa_low,aoa_high
 * Parsed at init from compiled-in table (no filesystem needed on ESP32-CAM).
 */
#include "config.h"
#include <string.h>
#include <stdlib.h>
#include <stdio.h>
#include "esp_log.h"

#define TAG "CONFIG"

/* ── Embedded CSV data ──────────────────────────────────────────── */
static const char *csv_data =
    "A,TAKEOFF,2.0,15.0\n"
    "A,CLIMB,1.0,12.0\n"
    "A,CRUISE,0.0,10.0\n"
    "A,LANDING,3.0,18.0\n"
    "B,TAKEOFF,3.0,14.0\n"
    "B,CLIMB,2.0,11.0\n"
    "B,CRUISE,1.0,9.0\n"
    "B,LANDING,4.0,17.0\n";

static aircraft_config_t g_cfg;

static flight_mode_t parse_mode(const char *s)
{
    if (strcmp(s, "TAKEOFF") == 0) return MODE_TAKEOFF;
    if (strcmp(s, "CLIMB") == 0)   return MODE_CLIMB;
    if (strcmp(s, "CRUISE") == 0)  return MODE_CRUISE;
    if (strcmp(s, "LANDING") == 0) return MODE_LANDING;
    return MODE_UNKNOWN;
}

void config_init(int aircraft_id)
{
    const char target = (aircraft_id == 0) ? 'A' : 'B';
    snprintf(g_cfg.name, sizeof(g_cfg.name), "Aircraft %c", target);

    /* parse CSV line by line */
    char tmp[256];
    strncpy(tmp, csv_data, sizeof(tmp) - 1);
    tmp[sizeof(tmp) - 1] = '\0';

    char *line = strtok(tmp, "\n");
    while (line) {
        char ac, mode_str[16];
        float lo, hi;
        if (sscanf(line, "%c,%15[^,],%f,%f", &ac, mode_str, &lo, &hi) == 4) {
            if (ac == target) {
                flight_mode_t m = parse_mode(mode_str);
                if (m != MODE_UNKNOWN) {
                    g_cfg.thresholds[m].aoa_low  = lo;
                    g_cfg.thresholds[m].aoa_high = hi;
                    ESP_LOGI(TAG, "%s %s: low=%.1f high=%.1f",
                             g_cfg.name, mode_str, lo, hi);
                }
            }
        }
        line = strtok(NULL, "\n");
    }
}

const aircraft_config_t *config_get(void)
{
    return &g_cfg;
}

const mode_threshold_t *config_get_threshold(flight_mode_t mode)
{
    if (mode >= MODE_UNKNOWN) return &g_cfg.thresholds[MODE_CRUISE];
    return &g_cfg.thresholds[mode];
}
