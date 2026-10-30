#ifndef PORT_MOTOR_POT_H
#define PORT_MOTOR_POT_H
#include "driver_status.h"
driver_status_t port_motor_pot_init(void);
driver_status_t port_motor_pot_read_adc(uint16_t *adc);
#endif
