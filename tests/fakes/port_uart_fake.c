#include "port_uart.h"
driver_status_t fake_uart_init_result = DRIVER_NOT_CONFIGURED;
driver_status_t fake_uart_write_result = DRIVER_OK;
driver_status_t port_uart_init(void) { return fake_uart_init_result; }
driver_status_t port_uart_write(const uint8_t *data, size_t length, uint32_t timeout_ms)
{ (void)data; (void)length; (void)timeout_ms; return fake_uart_write_result; }
