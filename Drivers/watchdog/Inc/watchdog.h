#ifndef WATCHDOG_H
#define WATCHDOG_H
#include "driver_status.h"

typedef struct {
    uint32_t flags;
    bool independent_watchdog;
} watchdog_reset_t;

watchdog_reset_t watchdog_take_reset(void);
driver_status_t watchdog_init(void);
driver_status_t watchdog_refresh(void);
#endif
