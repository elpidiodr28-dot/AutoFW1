#include "uart.h"
#include "port_uart.h"
static bool ready;
driver_status_t uart_init(void) {
driver_status_t status = port_uart_init(); ready = (status == DRIVER_OK); return status;
}
driver_status_t uart_write(const uint8_t *data, size_t length, uint32_t timeout_ms) {
if (!data || !length || length > UINT16_MAX || !timeout_ms || timeout_ms > 1000U) return DRIVER_INVALID_ARG;
if (!ready) return DRIVER_NOT_READY;
return port_uart_write(data, length, timeout_ms);
}
