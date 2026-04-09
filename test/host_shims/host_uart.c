/* host_uart.c - simple UART feeder that reads test/sim_input.csv and
 * injects frames into a byte queue which uart_read_bytes will consume.
 */
#include "driver/uart.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <pthread.h>
#include <unistd.h>

static pthread_mutex_t q_m = PTHREAD_MUTEX_INITIALIZER;
static pthread_cond_t q_cv = PTHREAD_COND_INITIALIZER;
static unsigned char *q_buf = NULL;
static size_t q_head = 0, q_tail = 0, q_cap = 0;

static void q_push_byte(unsigned char b)
{
    pthread_mutex_lock(&q_m);
    if (q_cap == 0) {
        q_cap = 8192;
        q_buf = malloc(q_cap);
        q_head = q_tail = 0;
    }
    q_buf[q_tail++] = b;
    if (q_tail >= q_cap) q_tail = 0;
    if (q_tail == q_head) {
        // overflow, advance head
        q_head = (q_head + 1) % q_cap;
    }
    pthread_cond_signal(&q_cv);
    pthread_mutex_unlock(&q_m);
}

static int q_pop_byte(unsigned char *out)
{
    pthread_mutex_lock(&q_m);
    if (q_buf == NULL || q_head == q_tail) {
        pthread_mutex_unlock(&q_m);
        return 0;
    }
    *out = q_buf[q_head++];
    if (q_head >= q_cap) q_head = 0;
    pthread_mutex_unlock(&q_m);
    return 1;
}

static void *feeder_thread(void *arg)
{
    (void)arg;
    // Candidate locations for simulation files (try from project root or test/)
    const char *candidates[] = {
        "test/sim_input.csv",
        "./test/sim_input.csv",
        "test/sim_frames.txt",
        "./test/sim_frames.txt",
        "../sim_input.csv",
        "../sim_frames.txt",
        NULL
    };

    FILE *f = NULL;
    const char **p = candidates;
    const char *used = NULL;
    while (*p) {
        f = fopen(*p, "r");
        if (f) { used = *p; break; }
        p++;
    }
    if (f) {
        printf("[host_uart] using input file: %s\n", used);
        char line[512];
        // skip header
        fgets(line, sizeof(line), f);
        while (fgets(line, sizeof(line), f)) {
            // parse csv row: idx,ts,mode,s1,s2,s3,airspeed
            char *p = line;
            char *cols[7] = {0};
            for (int i = 0; i < 7; i++) {
                cols[i] = p;
                char *c = strchr(p, ',');
                if (!c) break;
                *c = '\0';
                p = c + 1;
            }
            // build frames like generate_sim.py
            char buf[256];
            int ts = atoi(cols[1]);
            const char *mode = cols[2];
            const char *s1 = cols[3];
            const char *s2 = cols[4];
            const char *s3 = cols[5];
            const char *spd = cols[6] ? strtok(cols[6], "\n") : NULL;

            if ((s1 && *s1) || (s2 && *s2) || (s3 && *s3)) {
                const char *v1 = (s1 && *s1) ? s1 : "0";
                const char *v2 = (s2 && *s2) ? s2 : "0";
                const char *v3 = (s3 && *s3) ? s3 : "0";
                snprintf(buf, sizeof(buf), "$AOA,S1=%s,S2=%s,S3=%s,TS=%d*\n", v1, v2, v3, ts);
                for (char *c = buf; *c; ++c) q_push_byte((unsigned char)*c);
            }
            if (spd && *spd) {
                snprintf(buf, sizeof(buf), "$FLIGHT_PARAMS,AIRSPEED=%s,TS=%d*\n", spd, ts);
                for (char *c = buf; *c; ++c) q_push_byte((unsigned char)*c);
            }
            if (mode && *mode) {
                // mode may be empty string
                if (strcmp(mode, "") != 0) {
                    snprintf(buf, sizeof(buf), "$FLIGHT_MODE,MODE=%s,TS=%d*\n", mode, ts);
                    for (char *c = buf; *c; ++c) q_push_byte((unsigned char)*c);
                }
            }
            // small delay between rows
            usleep(20000); // 20ms
        }
        fclose(f);
        printf("[host_uart] finished queuing frames from %s\n", used);
    } else {
        // fallback: try to find sim_frames.txt in candidates
        p = candidates;
        while (*p) {
            f = fopen(*p, "r");
            if (f) { used = *p; break; }
            p++;
        }
        if (!f) {
            printf("[host_uart] no sim_input.csv or sim_frames.txt found in tested paths\n");
            return NULL;
        }
        printf("[host_uart] using frames file: %s\n", used);
        char line[512];
        while (fgets(line, sizeof(line), f)) {
            for (char *c = line; *c; ++c) q_push_byte((unsigned char)*c);
            usleep(5000);
        }
        fclose(f);
        printf("[host_uart] finished queuing frames from %s\n", used);
    }
    return NULL;
}

int uart_param_config(uart_port_t port, const uart_config_t *cfg)
{
    (void)port; (void)cfg; return 0;
}

int uart_driver_install(uart_port_t port, int rx_buf_size, int tx_buf_size, int queue_size, void *queue, int intr_alloc_flags)
{
    (void)port; (void)rx_buf_size; (void)tx_buf_size; (void)queue_size; (void)queue; (void)intr_alloc_flags;
    pthread_t t;
    pthread_create(&t, NULL, feeder_thread, NULL);
    pthread_detach(t);
    return 0;
}

int uart_read_bytes(uart_port_t port, uint8_t *buf, int len, uint32_t ticks_to_wait)
{
    (void)port;
    uint32_t waited = 0;
    uint32_t step = 5; // ms
    while (waited <= ticks_to_wait) {
        if (q_pop_byte(buf)) return 1;
        usleep(step * 1000);
        waited += step;
    }
    return 0;
}
