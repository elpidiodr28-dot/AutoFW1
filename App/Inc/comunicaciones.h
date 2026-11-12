#ifndef COMUNICACIONES_H
#define COMUNICACIONES_H
#include "can_link.h"
typedef struct {
    can_link_stats_t link;
    can_port_stats_t port;
    uint32_t stack_words,updated_ms;
    driver_status_t status;
} app_can_metrics_t;
typedef struct {
    app_can_metrics_t metrics;
    can_frame_t last_response;
    uint32_t bench_completed,bench_timeouts;
    driver_status_t bench_status;
    bool ready,bench_pending,loopback;
} app_can_snapshot_t;
extern volatile app_can_snapshot_t g_app_can;
/* 0 idle; 1 supported PIDs, 2 temperature, 3 RPM, 4 DTC, 5 clear. */
extern volatile uint32_t g_app_can_bench_command;
bool app_get_can(app_can_snapshot_t *snapshot);
bool comunicaciones_init(void);
bool comunicaciones_receive_request(diag_request_t *request);
bool comunicaciones_send_reply(const diag_reply_t *reply);
/* Single communications owner. start requires a running scheduler.
 * poll processes a bounded batch; the task blocks at least one tick after it.
 */
void comunicaciones_start(void);
void comunicaciones_poll(void);
void comunicaciones_task(void *argument);
#endif
