#ifndef UART_PARSER_H
#define UART_PARSER_H

#include "aoa_types.h"
#include "freertos/FreeRTOS.h"
#include "freertos/semphr.h"

/*
 * Parsed frame types returned by the parser.
 * The parser writes directly into the shared system_state
 * protected by the provided mutex.
 */
void uart_parser_init(system_state_t *state, SemaphoreHandle_t mtx);
void uart_parser_task(void *arg);

#endif
