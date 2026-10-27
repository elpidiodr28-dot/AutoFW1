#include "temperatura.h"
#include "port_temperatura.h"
static bool ready;
driver_status_t temperatura_init(void) {
driver_status_t status = port_temperatura_init(); ready = (status == DRIVER_OK); return status;
}
driver_status_t temperatura_read(int16_t *deci_c) {
if (!deci_c) return DRIVER_INVALID_ARG;
if (!ready) return DRIVER_NOT_READY;
return port_temperatura_read(deci_c);
}
