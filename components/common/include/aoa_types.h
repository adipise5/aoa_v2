/*
 * aoa_types.h - Shared type definitions for AoA Safety Controller
 * All modules reference these common types to avoid circular dependencies.
 */
#ifndef AOA_TYPES_H
#define AOA_TYPES_H

#include <stdint.h>
#include <stdbool.h>

/* ── Sensor Constants ───────────────────────────────────────────── */
#define NUM_AOA_SENSORS     3
#define SENSOR_BUF_SIZE     5   /* circular buffer depth per sensor */

/* ── Flight Modes ───────────────────────────────────────────────── */
typedef enum {
    MODE_TAKEOFF = 0,
    MODE_CLIMB,
    MODE_CRUISE,
    MODE_LANDING,
    MODE_UNKNOWN
} flight_mode_t;

/* ── Control Levels (safety envelope) ───────────────────────────── */
typedef enum {
    LEVEL_NORMAL = 0,   /* within safe limits – pilot has control   */
    LEVEL_CAUTION,      /* within ±2° of limits – warning           */
    LEVEL_PROTECTION,   /* at limits – controller intervenes        */
    LEVEL_OVERRIDE      /* beyond limits – full override + FAULT    */
} control_level_t;

/* ── Per-sensor circular buffer ─────────────────────────────────── */
typedef struct {
    float buf[SENSOR_BUF_SIZE];
    uint8_t head;
    uint8_t count;
} sensor_buf_t;

/* ── Validated sensor result ────────────────────────────────────── */
typedef struct {
    float median;       /* median-filtered value                    */
    float confidence;   /* 0.0 – 1.0                                */
    bool  valid;        /* false if outlier / missing               */
} sensor_result_t;

/* ── AoA estimate ───────────────────────────────────────────────── */
typedef struct {
    float aoa_deg;      /* fused angle of attack in degrees         */
    float confidence;   /* aggregate confidence                     */
    bool  valid;
} aoa_estimate_t;

/* ── Mode thresholds ────────────────────────────────────────────── */
typedef struct {
    float aoa_low;
    float aoa_high;
} mode_threshold_t;

/* ── Aircraft config (loaded from CSV) ──────────────────────────── */
typedef struct {
    char name[16];
    mode_threshold_t thresholds[4]; /* indexed by flight_mode_t */
} aircraft_config_t;

/* ── Elevator command ───────────────────────────────────────────── */
typedef struct {
    float cmd_deg;          /* elevator deflection command           */
    bool  override_active;  /* true when controller overrides pilot  */
} elevator_cmd_t;

/* ── Fault codes ────────────────────────────────────────────────── */
typedef enum {
    FAULT_NONE = 0,
    FAULT_SENSOR_DISAGREE,
    FAULT_MISSING_DATA,
    FAULT_UNSAFE_AOA,
    FAULT_STALE_DATA
} fault_code_t;

/* ── Shared system state (protected by mutex) ───────────────────── */
typedef struct {
    /* raw inputs */
    float        raw_aoa[NUM_AOA_SENSORS];
    bool         aoa_valid[NUM_AOA_SENSORS];
    uint32_t     aoa_ts;

    float        airspeed;
    bool         airspeed_valid;
    uint32_t     airspeed_ts;

    flight_mode_t mode;
    uint32_t      mode_ts;

    /* processed */
    sensor_result_t sensor[NUM_AOA_SENSORS];
    aoa_estimate_t  estimate;
    control_level_t level;
    elevator_cmd_t  elev;
} system_state_t;

#endif /* AOA_TYPES_H */
