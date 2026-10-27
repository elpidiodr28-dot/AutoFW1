#include "port_motor.h"
/* TODO hardware: no pin, sensor, bus speed or memory area is assumed. */
driver_status_t port_motor_init(void) { return DRIVER_NOT_CONFIGURED; }
driver_status_t port_motor_set_duty(uint16_t permille) { (void)permille; return DRIVER_NOT_CONFIGURED; }
driver_status_t port_motor_stop(void) { return DRIVER_NOT_CONFIGURED; }
