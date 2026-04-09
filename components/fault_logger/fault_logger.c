/*
 * fault_logger.c - Records and logs fault conditions to serial monitor.
 * Rate-limited to avoid log flood.
 */
#include "fault_logger.h"
#include "esp_log.h"
#include "esp_timer.h"
#include <math.h>

#define TAG "FAULT"
#define DISAGREE_THRESH  3.0f  /* degrees between sensors = disagreement */
#define LOG_INTERVAL_US  500000 /* 500ms minimum between same-code logs */

static int64_t s_last_log[5]; /* one per fault_code_t */

void fault_init(void)
{
    for (int i = 0; i < 5; i++) s_last_log[i] = 0;
}

void fault_log(fault_code_t code, const char *detail)
{
    int64_t now = esp_timer_get_time();
    if (now - s_last_log[code] < LOG_INTERVAL_US) return;
    s_last_log[code] = now;

    static const char *names[] = {
        "NONE", "SENSOR_DISAGREE", "MISSING_DATA", "UNSAFE_AOA", "STALE_DATA"
    };
    ESP_LOGE(TAG, "FAULT[%s]: %s", names[code], detail ? detail : "");
}

void fault_check_sensors(const sensor_result_t s[NUM_AOA_SENSORS])
{
    /* check pairwise disagreement among valid sensors */
    int valid_cnt = 0;
    for (int i = 0; i < NUM_AOA_SENSORS; i++)
        if (s[i].valid) valid_cnt++;

    if (valid_cnt == 0) {
        fault_log(FAULT_MISSING_DATA, "no valid AoA sensors");
        return;
    }

    for (int i = 0; i < NUM_AOA_SENSORS; i++) {
        for (int j = i + 1; j < NUM_AOA_SENSORS; j++) {
            if (s[i].valid && s[j].valid) {
                if (fabsf(s[i].median - s[j].median) > DISAGREE_THRESH) {
                    fault_log(FAULT_SENSOR_DISAGREE, "sensor pair disagree >3°");
                }
            }
        }
    }
}

void fault_check_staleness(uint32_t aoa_ts, uint32_t now_ms, uint32_t max_age_ms)
{
    if (now_ms > aoa_ts + max_age_ms) {
        fault_log(FAULT_STALE_DATA, "AoA data stale");
    }
}
