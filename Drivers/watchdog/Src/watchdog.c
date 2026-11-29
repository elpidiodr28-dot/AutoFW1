#include "watchdog.h"
#include "port_watchdog.h"
static bool ready;

watchdog_reset_t watchdog_take_reset(void)
{
    return port_watchdog_take_reset();
}

driver_status_t watchdog_init(void) {
    if (ready) return DRIVER_OK;
    driver_status_t status = port_watchdog_init();
    ready = status == DRIVER_OK;
    return status;
}
driver_status_t watchdog_refresh(void) {
    if (!ready) return DRIVER_NOT_READY;
    return port_watchdog_refresh();
}
