#ifndef COORDINATOR_H
#define COORDINATOR_H

#include "aoa_types.h"
#include "freertos/FreeRTOS.h"
#include "freertos/semphr.h"

/*
 * Coordinated Controller Pattern:
 * The coordinator owns the cyclic execution loop. Each cycle it:
 *   1. Reads shared state (under mutex)
 *   2. Pushes raw values into sensor validator
 *   3. Runs AoA estimator
 *   4. Evaluates FSM for control level
 *   5. Computes elevator command
 *   6. Checks faults
 *   7. Updates warnings and LED
 *   8. Writes results back to shared state (under mutex)
 */
void coordinator_init(system_state_t *state, SemaphoreHandle_t mtx);
void coordinator_task(void *arg);

#endif
