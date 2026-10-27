#include "port_uart.h"
/* TODO hardware: no pin, sensor, bus speed or memory area is assumed. */
driver_status_t port_uart_init(void) { return DRIVER_NOT_CONFIGURED; }
driver_status_t port_uart_write(const uint8_t *data, size_t length, uint32_t timeout_ms) { (void)data; (void)length; (void)timeout_ms; return DRIVER_NOT_CONFIGURED; }
