#ifndef APP_WATCHDOG_H
#define APP_WATCHDOG_H

#include "watchdog.h"

typedef enum {
    APP_WDG_SIGNALS,
    APP_WDG_COMMUNICATIONS,
    APP_WDG_DIAGNOSIS,
    APP_WDG_WORKERS
} app_watchdog_worker_t;

typedef enum {
    APP_WDG_ARMED,
    APP_WDG_INJECTED,
    APP_WDG_STALLED,
    APP_WDG_START_FAILED,
    APP_WDG_REFRESH_FAILED
} app_watchdog_event_t;

typedef struct {
    driver_status_t status;
    uint32_t missing_mask;
    bool withholding_refresh;
} app_watchdog_state_t;

extern volatile app_watchdog_state_t g_app_watchdog;
extern volatile bool g_app_watchdog_test_stall;

void app_watchdog_init(void);
watchdog_reset_t app_watchdog_boot_reset(void);
void app_watchdog_progress(app_watchdog_worker_t worker);
void app_watchdog_inject_if_requested(void);
void app_watchdog_task(void *argument);

/* Single owner: the supervisor task. */
void app_watchdog_start(uint32_t now_tick);
void app_watchdog_check(uint32_t now_tick);
void app_log_watchdog(app_watchdog_event_t event, uint32_t now_ms,
                      uint32_t missing_mask, driver_status_t status);

#endif
