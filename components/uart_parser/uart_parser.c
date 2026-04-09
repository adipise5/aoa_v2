/*
 * uart_parser.c - Non-blocking UART frame reader & parser
 *
 * Runs as a dedicated FreeRTOS task. Reads lines terminated by '*'
 * and parses the three frame types into the shared system state.
 * Never blocks the rest of the system.
 */
#include "uart_parser.h"
#include "driver/uart.h"
#include "esp_log.h"
#include <string.h>
#include <stdlib.h>

#define TAG         "UART"
#define UART_NUM    UART_NUM_0
#define UART_BUF    512
#ifndef LINE_MAX
#define LINE_MAX    256
#endif

static system_state_t    *s_state;
static SemaphoreHandle_t  s_mtx;

/* ── helpers ────────────────────────────────────────────────────── */
static flight_mode_t str_to_mode(const char *s)
{
    if (strcmp(s, "TAKEOFF") == 0) return MODE_TAKEOFF;
    if (strcmp(s, "CLIMB") == 0)   return MODE_CLIMB;
    if (strcmp(s, "CRUISE") == 0)  return MODE_CRUISE;
    if (strcmp(s, "LANDING") == 0) return MODE_LANDING;
    return MODE_UNKNOWN;
}

static void parse_aoa(const char *body)
{
    float s1, s2, s3;
    int ts;
    if (sscanf(body, "S1=%f,S2=%f,S3=%f,TS=%d", &s1, &s2, &s3, &ts) >= 3) {
        xSemaphoreTake(s_mtx, portMAX_DELAY);
        s_state->raw_aoa[0] = s1; s_state->aoa_valid[0] = true;
        s_state->raw_aoa[1] = s2; s_state->aoa_valid[1] = true;
        s_state->raw_aoa[2] = s3; s_state->aoa_valid[2] = true;
        s_state->aoa_ts = (uint32_t)ts;
        xSemaphoreGive(s_mtx);
        ESP_LOGD(TAG, "AOA: %.2f %.2f %.2f ts=%d", s1, s2, s3, ts);
    }
}

static void parse_flight_params(const char *body)
{
    float spd;
    int ts;
    if (sscanf(body, "AIRSPEED=%f,TS=%d", &spd, &ts) >= 1) {
        xSemaphoreTake(s_mtx, portMAX_DELAY);
        s_state->airspeed = spd;
        s_state->airspeed_valid = true;
        s_state->airspeed_ts = (uint32_t)ts;
        xSemaphoreGive(s_mtx);
    }
}

static void parse_flight_mode(const char *body)
{
    char ms[16];
    int ts;
    if (sscanf(body, "MODE=%15[^,],TS=%d", ms, &ts) >= 1) {
        flight_mode_t m = str_to_mode(ms);
        xSemaphoreTake(s_mtx, portMAX_DELAY);
        s_state->mode    = m;
        s_state->mode_ts = (uint32_t)ts;
        xSemaphoreGive(s_mtx);
    }
}

static void process_line(const char *line)
{
    if (strncmp(line, "$AOA,", 5) == 0) {
        parse_aoa(line + 5);
    } else if (strncmp(line, "$FLIGHT_PARAMS,", 15) == 0) {
        parse_flight_params(line + 15);
    } else if (strncmp(line, "$FLIGHT_MODE,", 13) == 0) {
        parse_flight_mode(line + 13);
    }
}

/* ── init ───────────────────────────────────────────────────────── */
void uart_parser_init(system_state_t *state, SemaphoreHandle_t mtx)
{
    s_state = state;
    s_mtx   = mtx;

    const uart_config_t cfg = {
        .baud_rate  = 115200,
        .data_bits  = UART_DATA_8_BITS,
        .parity     = UART_PARITY_DISABLE,
        .stop_bits  = UART_STOP_BITS_1,
        .flow_ctrl  = UART_HW_FLOWCTRL_DISABLE,
    };
    uart_param_config(UART_NUM, &cfg);
    uart_driver_install(UART_NUM, UART_BUF * 2, 0, 0, NULL, 0);
}

/* ── task: reads chars, assembles lines ending with '*' ─────────── */
void uart_parser_task(void *arg)
{
    char line[LINE_MAX];
    int  pos = 0;
    uint8_t byte;

    for (;;) {
        int n = uart_read_bytes(UART_NUM, &byte, 1, pdMS_TO_TICKS(20));
        if (n > 0) {
            if (byte == '*' || byte == '\n' || byte == '\r') {
                if (pos > 0) {
                    line[pos] = '\0';
                    /* Log received line so we can confirm UART input reaches the parser */
                    ESP_LOGI(TAG, "RX: %s", line);
                    process_line(line);
                    pos = 0;
                }
            } else if (pos < LINE_MAX - 1) {
                line[pos++] = (char)byte;
            }
        }
        /* yield even when idle – non-blocking */
    }
}
