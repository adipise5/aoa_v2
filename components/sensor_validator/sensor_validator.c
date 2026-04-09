#include "sensor_validator.h"
#include <string.h>
#include <math.h>

#define OUTLIER_THRESH  5.0f   

static sensor_buf_t g_buf[NUM_AOA_SENSORS];

void sensor_validator_init(void)
{
    memset(g_buf, 0, sizeof(g_buf));
}

void sensor_validator_push(int idx, float val)
{
    if (idx < 0 || idx >= NUM_AOA_SENSORS) return;
    sensor_buf_t *b = &g_buf[idx];
    b->buf[b->head] = val;
    b->head = (b->head + 1) % SENSOR_BUF_SIZE;
    if (b->count < SENSOR_BUF_SIZE) b->count++;

    
#ifdef ESP_LOGI
    ESP_LOGI("SVAL", "sensor[%d] push %.2f (count=%d)", idx, val, b->count);
#endif
}


static void sort_f(float *a, int n)
{
    for (int i = 0; i < n - 1; i++)
        for (int j = i + 1; j < n; j++)
            if (a[j] < a[i]) { float t = a[i]; a[i] = a[j]; a[j] = t; }
}

sensor_result_t sensor_validator_get(int idx)
{
    sensor_result_t r = { .median = 0, .confidence = 0, .valid = false };
    if (idx < 0 || idx >= NUM_AOA_SENSORS) return r;
    sensor_buf_t *b = &g_buf[idx];
    if (b->count == 0) return r;

    float tmp[SENSOR_BUF_SIZE];
    int n = b->count;
    for (int i = 0; i < n; i++) {
        int pos = (b->head - n + i + SENSOR_BUF_SIZE) % SENSOR_BUF_SIZE;
        tmp[i] = b->buf[pos];
    }
    sort_f(tmp, n);
    r.median = tmp[n / 2];

    // confidence 
    int good = 0;
    for (int i = 0; i < n; i++) {
        if (fabsf(tmp[i] - r.median) < OUTLIER_THRESH) good++;
    }
    
    r.confidence = (float)good / (float)n; 
    r.valid = (r.confidence > 0.2f);
    return r;
}
