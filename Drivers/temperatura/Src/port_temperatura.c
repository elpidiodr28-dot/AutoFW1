#include "port_temperatura.h"
/* TODO hardware: no pin, sensor, bus speed or memory area is assumed. */
driver_status_t port_temperatura_init(void) { return DRIVER_NOT_CONFIGURED; }
driver_status_t port_temperatura_read(int16_t *deci_c) { (void)deci_c; return DRIVER_NOT_CONFIGURED; }
