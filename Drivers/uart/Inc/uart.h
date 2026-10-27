#ifndef UART_H
#define UART_H
#include "driver_status.h"
driver_status_t uart_init(void);
driver_status_t uart_write(const uint8_t *data, size_t length, uint32_t timeout_ms);
#endif
