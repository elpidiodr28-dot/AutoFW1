#include "app_watchdog.h"
#include "port_watchdog.h"
#include "task.h"
#include <assert.h>
#include <stdio.h>

static uint32_t clock_ms, wall_offset;
static unsigned feed_count, event_count, suspend_count, critical_depth;
static app_watchdog_event_t latest_event;
static uint32_t latest_mask;
static driver_status_t start_status = DRIVER_IO_ERROR;
static driver_status_t refresh_status = DRIVER_OK;

uint32_t app_clock_ms(void) { return clock_ms + wall_offset; }
TickType_t xTaskGetTickCount(void) { return clock_ms; }
void vTaskDelayUntil(TickType_t *last, TickType_t delay) { *last += delay; }
void vTaskSuspend(TaskHandle_t task) { assert(task == NULL); ++suspend_count; }
void test_enter_critical(void) { ++critical_depth; }
void test_exit_critical(void) { assert(critical_depth != 0U); --critical_depth; }

watchdog_reset_t port_watchdog_take_reset(void)
{
    return (watchdog_reset_t){0x20000000U, true};
}
driver_status_t port_watchdog_init(void) { return start_status; }
driver_status_t port_watchdog_refresh(void) { ++feed_count; return refresh_status; }

void app_log_watchdog(app_watchdog_event_t event, uint32_t now, uint32_t mask,
                      driver_status_t status)
{
    assert(critical_depth == 0U);
    (void)now;
    (void)status;
    latest_event = event;
    latest_mask = mask;
    ++event_count;
}

int main(void)
{
    app_watchdog_init();
    assert(app_watchdog_boot_reset().independent_watchdog);
    g_app_watchdog_test_stall = true;
    app_watchdog_inject_if_requested();
    assert(suspend_count == 0U);
    app_watchdog_start(0U);
    app_watchdog_check(100U);
    assert(latest_event == APP_WDG_START_FAILED && feed_count == 0U);

    app_watchdog_init();
    start_status = DRIVER_OK;
    wall_offset = 45000U; /* A debugger pause can advance the logging clock. */
    const uint32_t start = UINT32_MAX - 208U;
    app_watchdog_start(start);
    assert(latest_event == APP_WDG_ARMED);
    app_watchdog_check(start + 100U);
    assert(feed_count == 1U); /* Initial grace period. */
    clock_ms = start;
    app_watchdog_progress(APP_WDG_SIGNALS);
    clock_ms = start + 420U;
    app_watchdog_progress(APP_WDG_COMMUNICATIONS);
    app_watchdog_progress(APP_WDG_DIAGNOSIS);
    g_app_watchdog_test_stall = true;
    app_watchdog_inject_if_requested();
    assert(suspend_count == 1U && latest_event == APP_WDG_INJECTED);
    assert(!g_app_watchdog_test_stall);
    app_watchdog_check(start + 499U);
    assert(feed_count == 2U);
    app_watchdog_check(start + 500U);
    assert(feed_count == 2U && latest_event == APP_WDG_STALLED);
    assert(latest_mask == (1U << APP_WDG_SIGNALS));
    assert(g_app_watchdog.withholding_refresh);
    clock_ms = start + 501U;
    app_watchdog_progress(APP_WDG_SIGNALS);
    const unsigned events = event_count;
    app_watchdog_check(clock_ms);
    assert(feed_count == 2U && event_count == events); /* Stall is latched. */

    app_watchdog_init();
    app_watchdog_start(0U);
    clock_ms = 1U;
    app_watchdog_progress(APP_WDG_SIGNALS);
    app_watchdog_progress(APP_WDG_DIAGNOSIS);
    app_watchdog_check(500U);
    assert(latest_mask == (1U << APP_WDG_COMMUNICATIONS)); /* Worker never started. */

    app_watchdog_init();
    app_watchdog_start(0U);
    refresh_status = DRIVER_IO_ERROR;
    app_watchdog_check(100U);
    assert(latest_event == APP_WDG_REFRESH_FAILED && g_app_watchdog.withholding_refresh);
    puts("PASS: watchdog startup, reset cause, suspension, deadlines and wrap");
    return 0;
}
