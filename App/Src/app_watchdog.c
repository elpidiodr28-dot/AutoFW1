#include "app_watchdog.h"
#include "app_clock.h"
#include "autonode_build.h"
#include "FreeRTOS.h"
#include "task.h"

#define SUPERVISION_PERIOD_MS 100U
#define WORKER_TIMEOUT_MS 500U

static uint32_t started_tick;
static uint32_t seen_mask;
static uint32_t last_progress[APP_WDG_WORKERS];
static watchdog_reset_t boot_reset;
volatile app_watchdog_state_t g_app_watchdog;
volatile bool g_app_watchdog_test_stall;

void app_watchdog_init(void)
{
    started_tick = 0U;
    seen_mask = 0U;
    g_app_watchdog_test_stall = false;
    g_app_watchdog = (app_watchdog_state_t){.status = DRIVER_NOT_CONFIGURED};
    if (AUTONODE_WATCHDOG) boot_reset = watchdog_take_reset();
}

watchdog_reset_t app_watchdog_boot_reset(void)
{
    return boot_reset;
}

void app_watchdog_progress(app_watchdog_worker_t worker)
{
    if (!AUTONODE_WATCHDOG || (unsigned)worker >= APP_WDG_WORKERS) return;
    taskENTER_CRITICAL();
    last_progress[worker] = (uint32_t)xTaskGetTickCount();
    seen_mask |= 1UL << (unsigned)worker;
    taskEXIT_CRITICAL();
}

void app_watchdog_inject_if_requested(void)
{
    if (!g_app_watchdog_test_stall || g_app_watchdog.status != DRIVER_OK) return;
    g_app_watchdog_test_stall = false;
    app_log_watchdog(APP_WDG_INJECTED, app_clock_ms(), 1UL << APP_WDG_SIGNALS, DRIVER_OK);
    vTaskSuspend(NULL);
}

void app_watchdog_start(uint32_t now_tick)
{
    if (!AUTONODE_WATCHDOG) return;
    started_tick = now_tick;
    driver_status_t status = watchdog_init();
    g_app_watchdog.status = status;
    app_log_watchdog(status == DRIVER_OK ? APP_WDG_ARMED : APP_WDG_START_FAILED,
                     app_clock_ms(), 0U, status);
}

void app_watchdog_check(uint32_t now_tick)
{
    if (g_app_watchdog.status != DRIVER_OK || g_app_watchdog.withholding_refresh) return;

    uint32_t missing = 0U;
    taskENTER_CRITICAL();
    for (unsigned i = 0U; i < APP_WDG_WORKERS; ++i) {
        const uint32_t bit = 1UL << i;
        const uint32_t last = (seen_mask & bit) ? last_progress[i] : started_tick;
        /* A worker can report progress after the supervisor sampled now_tick. */
        const uint32_t elapsed = now_tick - last;
        if (elapsed >= pdMS_TO_TICKS(WORKER_TIMEOUT_MS) && elapsed < 0x80000000U)
            missing |= bit;
    }
    taskEXIT_CRITICAL();

    if (missing != 0U) {
        g_app_watchdog.missing_mask = missing;
        g_app_watchdog.withholding_refresh = true;
        app_log_watchdog(APP_WDG_STALLED, app_clock_ms(), missing, DRIVER_TIMEOUT);
        return;
    }

    driver_status_t status = watchdog_refresh();
    if (status != DRIVER_OK) {
        g_app_watchdog.status = status;
        g_app_watchdog.withholding_refresh = true;
        app_log_watchdog(APP_WDG_REFRESH_FAILED, app_clock_ms(), 0U, status);
    }
}

void app_watchdog_task(void *argument)
{
    (void)argument;
    TickType_t last = xTaskGetTickCount();
    app_watchdog_start((uint32_t)last);
    for (;;) {
        vTaskDelayUntil(&last, pdMS_TO_TICKS(SUPERVISION_PERIOD_MS));
        app_watchdog_check((uint32_t)xTaskGetTickCount());
    }
}
