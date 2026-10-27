#ifndef PORT_UART_H
#define PORT_UART_H
#include "uart.h"
driver_status_t port_uart_init(void);
driver_status_t port_uart_write(const uint8_t *data, size_t length, uint32_t timeout_ms);
#endif
