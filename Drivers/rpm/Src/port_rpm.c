#include "port_rpm.h"
/* TODO hardware: no pin, sensor, bus speed or memory area is assumed. */
driver_status_t port_rpm_init(void) { return DRIVER_NOT_CONFIGURED; }
driver_status_t port_rpm_read(uint32_t *value) { (void)value; return DRIVER_NOT_CONFIGURED; }
