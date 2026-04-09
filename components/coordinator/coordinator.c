/*
 * coordinator.c - Coordinated Controller Pattern implementation.
 *
 * Runs a deterministic cyclic loop at 50 Hz (20 ms period).
 * Each cycle executes the full processing pipeline:
 *   read → validate → estimate → evaluate → command → fault → warn → output
 *
 * This is NOT a super-loop: it uses vTaskDelayUntil for deterministic timing
 * and communicates with the UART task via mutex-protected shared state.
 */
#include "coordinator.h"
#include "sensor_validator.h"
#include "aoa_estimator.h"
#include "flight_control_fsm.h"
#include "warning_manager.h"
#include "elevator_cmd.h"
#include "fault_logger.h"
#include "led_driver.h"
#include "config.h"
#include "esp_log.h"
#include "esp_timer.h"

#define TAG         "COORD"
#define CYCLE_MS    20      /* 50 Hz cyclic rate */
#define STALE_MS    2000    /* max age of AoA data before stale fault */
#define LOG_EVERY   50      /* print status every 50 cycles (1 s) */

static system_state_t    *s_state;
static SemaphoreHandle_t  s_mtx;

void coordinator_init(system_state_t *state, SemaphoreHandle_t mtx)
{
    s_state = state;
    s_mtx   = mtx;

    sensor_validator_init();
    aoa_estimator_init();
    fsm_init();
    warning_init();
    elevator_init();
    fault_init();
}

void coordinator_task(void *arg)
{
    (void)arg;
    TickType_t wake = xTaskGetTickCount();
    uint32_t cycle = 0;

    static const char *lvl_s[] = { "NORM", "CAUT", "PROT", "OVER" };
    static const char *md_s[]  = { "TOFF", "CLMB", "CRSE", "LAND", "????" };

    for (;;) {
        /* ── 1. Snapshot shared state under mutex ──────────────── */
        float raw[NUM_AOA_SENSORS];
        bool  raw_ok[NUM_AOA_SENSORS];
        flight_mode_t mode;
        uint32_t aoa_ts;

        xSemaphoreTake(s_mtx, portMAX_DELAY);
        for (int i = 0; i < NUM_AOA_SENSORS; i++) {
            raw[i]    = s_state->raw_aoa[i];
            raw_ok[i] = s_state->aoa_valid[i];
        }
        mode   = s_state->mode;
        aoa_ts = s_state->aoa_ts;
        xSemaphoreGive(s_mtx);

        /* ── 2. Push valid readings into sensor validator ──────── */
        for (int i = 0; i < NUM_AOA_SENSORS; i++) {
            if (raw_ok[i])
                sensor_validator_push(i, raw[i]);
        }

        /* ── 3. Get validated sensor results ──────────────────── */
        sensor_result_t sv[NUM_AOA_SENSORS];
        for (int i = 0; i < NUM_AOA_SENSORS; i++)
            sv[i] = sensor_validator_get(i);

        /* ── 4. Fuse + Kalman filter ──────────────────────────── */
        aoa_estimate_t est = aoa_estimator_update(sv);

        /* ── 5. Evaluate FSM → control level ──────────────────── */
        control_level_t level = fsm_evaluate(&est, mode);

        /* ── 6. Compute elevator command ──────────────────────── */
        elevator_cmd_t elev = elevator_compute(level, &est, mode);

        /* ── 7. Fault checks ──────────────────────────────────── */
        fault_check_sensors(sv);
        uint32_t now_ms = (uint32_t)(esp_timer_get_time() / 1000);
        fault_check_staleness(aoa_ts, now_ms, STALE_MS);
        if (level == LEVEL_OVERRIDE && est.valid)
            fault_log(FAULT_UNSAFE_AOA, "AoA outside envelope");

        /* ── 8. Update warnings + LED ─────────────────────────── */
        warning_update(level, est.aoa_deg, mode);
        led_set_level(level);

        /* ── 9. Write results back to shared state ────────────── */
        xSemaphoreTake(s_mtx, portMAX_DELAY);
        for (int i = 0; i < NUM_AOA_SENSORS; i++)
            s_state->sensor[i] = sv[i];
        s_state->estimate = est;
        s_state->level    = level;
        s_state->elev     = elev;
        xSemaphoreGive(s_mtx);

        /* ── Periodic status log (1 Hz) ───────────────────────── */
        if (++cycle % LOG_EVERY == 0) {
            ESP_LOGI(TAG, "AoA=%.2f° conf=%.2f [%s] mode=%s elev=%.1f°%s",
                     est.aoa_deg, est.confidence,
                     lvl_s[level],
                     mode < MODE_UNKNOWN ? md_s[mode] : md_s[4],
                     elev.cmd_deg,
                     elev.override_active ? " OVR" : "");
        }

        /* ── Deterministic cycle timing ───────────────────────── */
        vTaskDelayUntil(&wake, pdMS_TO_TICKS(CYCLE_MS));
    }
}
