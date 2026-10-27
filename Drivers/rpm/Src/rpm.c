#include "rpm.h"
#include "port_rpm.h"
static bool ready;
driver_status_t rpm_init(void) {
driver_status_t status = port_rpm_init(); ready = (status == DRIVER_OK); return status;
}
driver_status_t rpm_read(uint32_t *value) {
if (!value) return DRIVER_INVALID_ARG;
if (!ready) return DRIVER_NOT_READY;
return port_rpm_read(value);
}
