#include "can_tx_job.h"
bool can_tx_job_start(can_tx_job_t *job,const can_frame_t *frame,uint32_t now_ms,uint32_t budget_ms)
{
    if (!job || !frame || !budget_ms || budget_ms>=UINT32_C(0x80000000) ||
        job->state==CAN_TX_READY || job->state==CAN_TX_WAIT || job->state==CAN_TX_ABORT ||
        job->state==CAN_TX_FAULT) return false;
    job->frame=*frame;job->admitted_ms=now_ms;job->budget_ms=budget_ms;job->state=CAN_TX_READY;
    return true;
}
void can_tx_job_step(can_tx_job_t *job,uint32_t now_ms)
{
    if (!job) return;
    bool expired=(uint32_t)(now_ms-job->admitted_ms)>=job->budget_ms;
    if (job->state==CAN_TX_READY) {
        if (expired) {job->state=CAN_TX_TIMEOUT;return;}
        driver_status_t status=can_driver_send(&job->frame);
        if (status==DRIVER_OK) job->state=CAN_TX_WAIT;
        else if(status!=DRIVER_BUSY) job->state=CAN_TX_ERROR;
        return;
    }
    if (job->state==CAN_TX_WAIT) {
        if (expired) {job->state=CAN_TX_ABORT;job->abort_ms=now_ms;}
        else {
            driver_status_t status=can_driver_tx_result();
            if(status==DRIVER_OK)job->state=CAN_TX_OK;
            else if(status!=DRIVER_BUSY)job->state=CAN_TX_ERROR;
            return;
        }
    }
    if (job->state==CAN_TX_ABORT) {
        driver_status_t status=can_driver_abort_tx();
        if(status==DRIVER_OK)job->state=CAN_TX_TIMEOUT;
        else if(status!=DRIVER_BUSY || (uint32_t)(now_ms-job->abort_ms)>=10U)job->state=CAN_TX_FAULT;
    }
}
