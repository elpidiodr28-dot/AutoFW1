#include "port_memoria.h"
/* TODO hardware: no pin, sensor, bus speed or memory area is assumed. */
driver_status_t port_memoria_init(void) { return DRIVER_NOT_CONFIGURED; }
driver_status_t port_memoria_read(uint32_t offset, void *data, size_t length) { (void)offset; (void)data; (void)length; return DRIVER_NOT_CONFIGURED; }
driver_status_t port_memoria_write(uint32_t offset, const void *data, size_t length) { (void)offset; (void)data; (void)length; return DRIVER_NOT_CONFIGURED; }
driver_status_t port_memoria_erase(uint32_t offset, size_t length) { (void)offset; (void)length; return DRIVER_NOT_CONFIGURED; }
