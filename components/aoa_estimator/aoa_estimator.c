#include "aoa_estimator.h"
#include <math.h>

// kalman 
static float k_x;     
static float k_p;      

static const float K_Q = 0.1f;  
static const float K_R = 1.0f;   

void aoa_estimator_init(void)
{
    k_x = 0.0f;
    k_p = 1.0f;
}

aoa_estimate_t aoa_estimator_update(const sensor_result_t sensors[NUM_AOA_SENSORS])
{
    aoa_estimate_t est = { .aoa_deg = 0, .confidence = 0, .valid = false };

    float sum_w = 0, sum_val = 0;
    for (int i = 0; i < NUM_AOA_SENSORS; i++) {
        if (sensors[i].valid) {
            sum_w   += sensors[i].confidence;
            sum_val += sensors[i].median * sensors[i].confidence;
        }
    }
    if (sum_w < 0.01f) return est;  

    float meas = sum_val / sum_w;

    k_p += K_Q;

    float k_gain = k_p / (k_p + K_R);
    k_x = k_x + k_gain * (meas - k_x);
    k_p = (1.0f - k_gain) * k_p;

    est.aoa_deg    = k_x;
    est.confidence = sum_w / NUM_AOA_SENSORS;
    if (est.confidence > 1.0f) est.confidence = 1.0f;
    est.valid = true;
    return est;
}
