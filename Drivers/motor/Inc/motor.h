#ifndef MOTOR_H
#define MOTOR_H
#include "driver_status.h"
driver_status_t motor_init(void);
driver_status_t motor_set_duty(uint16_t permille);
driver_status_t motor_stop(void);
#endif
