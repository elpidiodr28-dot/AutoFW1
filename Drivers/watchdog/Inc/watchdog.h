#ifndef WATCHDOG_H
#define WATCHDOG_H
#include "driver_status.h"
driver_status_t watchdog_init(void);
driver_status_t watchdog_refresh(void);
#endif
