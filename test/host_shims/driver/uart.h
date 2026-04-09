/* Minimal UART driver header for host simulation */
#ifndef DRIVER_UART_H
#define DRIVER_UART_H

#include <stdint.h>

typedef int uart_port_t;
typedef struct {
    int baud_rate;
    int data_bits;
    int parity;
    int stop_bits;
    int flow_ctrl;
} uart_config_t;

int uart_param_config(uart_port_t port, const uart_config_t *cfg);
int uart_driver_install(uart_port_t port, int rx_buf_size, int tx_buf_size, int queue_size, void *queue, int intr_alloc_flags);
int uart_read_bytes(uart_port_t port, uint8_t *buf, int len, uint32_t ticks_to_wait);

#define UART_NUM_0 0
#define UART_DATA_8_BITS 8
#define UART_PARITY_DISABLE 0
#define UART_STOP_BITS_1 1
#define UART_HW_FLOWCTRL_DISABLE 0

#endif
