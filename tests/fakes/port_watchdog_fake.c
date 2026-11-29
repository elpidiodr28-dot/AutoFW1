#include "port_watchdog.h"

watchdog_reset_t port_watchdog_take_reset(void) { return (watchdog_reset_t){0}; }
driver_status_t port_watchdog_init(void) { return DRIVER_NOT_CONFIGURED; }
driver_status_t port_watchdog_refresh(void) { return DRIVER_NOT_CONFIGURED; }
