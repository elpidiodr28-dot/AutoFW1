#ifndef CAN_TX_JOB_H
#define CAN_TX_JOB_H
#include "can_driver.h"
typedef enum { CAN_TX_IDLE, CAN_TX_READY, CAN_TX_WAIT, CAN_TX_ABORT,
               CAN_TX_OK, CAN_TX_ERROR, CAN_TX_TIMEOUT, CAN_TX_FAULT } can_tx_state_t;
typedef struct {
    can_frame_t frame;
    uint32_t admitted_ms, budget_ms, abort_ms;
    can_tx_state_t state;
} can_tx_job_t;
bool can_tx_job_start(can_tx_job_t *job,const can_frame_t *frame,uint32_t now_ms,uint32_t budget_ms);
void can_tx_job_step(can_tx_job_t *job,uint32_t now_ms);
#endif
