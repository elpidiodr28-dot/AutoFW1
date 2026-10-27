#ifndef RPM_H
#define RPM_H
#include "driver_status.h"
driver_status_t rpm_init(void);
driver_status_t rpm_read(uint32_t *value);
#endif
