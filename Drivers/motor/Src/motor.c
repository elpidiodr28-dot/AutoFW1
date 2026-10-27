#include "motor.h"
#include "port_motor.h"
static bool ready;
driver_status_t motor_init(void) {
driver_status_t status = port_motor_init(); ready = (status == DRIVER_OK); return status;
}
driver_status_t motor_set_duty(uint16_t permille) {
if (permille > 1000) return DRIVER_INVALID_ARG;
if (!ready) return DRIVER_NOT_READY;
return port_motor_set_duty(permille);
}
driver_status_t motor_stop(void) {
if (!ready) return DRIVER_NOT_READY;
return port_motor_stop();
}
