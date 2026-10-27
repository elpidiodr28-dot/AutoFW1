#ifndef PORT_MOTOR_H
#define PORT_MOTOR_H
#include "motor.h"
driver_status_t port_motor_init(void);
driver_status_t port_motor_set_duty(uint16_t permille);
driver_status_t port_motor_stop(void);
#endif
