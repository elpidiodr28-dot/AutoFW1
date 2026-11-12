#ifndef CAN_LINK_H
#define CAN_LINK_H
#include "can_tx_job.h"
#include "diagnostico.h"
typedef struct {
    uint32_t rx,tx,invalid,unsupported,unavailable,busy,timeouts,queue_dropped,late_replies,tx_errors,bench_rx;
} can_link_stats_t;
typedef struct {
    diag_request_t request;
    can_tx_job_t tx;
    can_link_stats_t stats;
    can_frame_t last_response;
    uint32_t next_token;
    bool pending, tx_started;
} can_link_t;
typedef bool (*can_link_submit_t)(void *context,const diag_request_t *request);
bool can_link_idle(const can_link_t *link);
void can_link_receive(can_link_t *link,const can_frame_t *frame,uint32_t now_ms,
                      can_link_submit_t submit,void *context);
void can_link_reply(can_link_t *link,const diag_reply_t *reply,uint32_t now_ms);
void can_link_step(can_link_t *link,uint32_t now_ms);
#endif
