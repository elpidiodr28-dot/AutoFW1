#ifndef PORT_RPM_H
#define PORT_RPM_H
#include "rpm.h"
driver_status_t port_rpm_init(void);
driver_status_t port_rpm_read(uint32_t *value);
#endif
