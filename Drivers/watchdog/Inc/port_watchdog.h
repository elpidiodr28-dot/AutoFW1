#ifndef PORT_WATCHDOG_H
#define PORT_WATCHDOG_H
#include "watchdog.h"
watchdog_reset_t port_watchdog_take_reset(void);
driver_status_t port_watchdog_init(void);
driver_status_t port_watchdog_refresh(void);
#endif
