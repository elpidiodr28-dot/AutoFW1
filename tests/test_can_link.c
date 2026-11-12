#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "can_link.h"

static driver_status_t send_result=DRIVER_OK, finish_result=DRIVER_OK, abort_result=DRIVER_OK;
static unsigned sends, aborts, submissions;
static bool accept_submit=true;
static diag_request_t queued;
static can_frame_t sent;
driver_status_t can_driver_send(const can_frame_t *f) { sends++;sent=*f;return send_result; }
driver_status_t can_driver_tx_result(void) { return finish_result; }
driver_status_t can_driver_abort_tx(void) { aborts++;return abort_result; }
static bool submit(void *ctx,const diag_request_t *request)
{ (void)ctx;queued=*request;submissions++;return accept_submit; }
static can_frame_t request_frame(void)
{ can_frame_t f={.id=0x7E0U,.length=8U,.data={2,1,5}};return f; }

int main(void)
{
    can_frame_t frame=request_frame(); can_tx_job_t job={0};
    send_result=DRIVER_BUSY;
    assert(can_tx_job_start(&job,&frame,0U,200U));
    can_tx_job_step(&job,0U);assert(job.state==CAN_TX_READY);
    can_tx_job_step(&job,200U);assert(job.state==CAN_TX_TIMEOUT && aborts==0U);
    send_result=DRIVER_OK;finish_result=DRIVER_BUSY;abort_result=DRIVER_BUSY;
    assert(can_tx_job_start(&job,&frame,300U,200U));can_tx_job_step(&job,300U);
    assert(job.state==CAN_TX_WAIT);
    can_tx_job_step(&job,500U);assert(job.state==CAN_TX_ABORT);
    assert(!can_tx_job_start(&job,&frame,501U,200U));
    can_tx_job_step(&job,510U);assert(job.state==CAN_TX_FAULT);
    assert(!can_tx_job_start(&job,&frame,511U,200U));
    job=(can_tx_job_t){0};finish_result=DRIVER_IO_ERROR;
    assert(can_tx_job_start(&job,&frame,0U,200U));can_tx_job_step(&job,0U);can_tx_job_step(&job,1U);
    assert(job.state==CAN_TX_ERROR);
    finish_result=DRIVER_BUSY;abort_result=DRIVER_OK;
    assert(can_tx_job_start(&job,&frame,UINT32_MAX-99U,200U));
    can_tx_job_step(&job,UINT32_MAX-99U);can_tx_job_step(&job,100U);
    assert(job.state==CAN_TX_TIMEOUT);

    can_link_t link={0};finish_result=DRIVER_OK;
    can_link_receive(&link,&frame,10U,submit,NULL);
    assert(link.pending && submissions==1U);
    can_link_receive(&link,&frame,11U,submit,NULL);
    assert(submissions==1U && link.stats.busy==1U);
    diag_reply_t reply={.token=queued.token,.admitted_ms=queued.admitted_ms,
                        .result=OBD_REPLY,.pdu={3U,{0x41,5,0x7D}}};
    can_link_reply(&link,&reply,20U);can_link_step(&link,20U);
    assert(sent.id==0x7E8U && sent.data[3]==0x7DU && link.pending);
    can_link_receive(&link,&sent,21U,submit,NULL); /* Loopback reply is not a request. */
    assert(submissions==1U && link.stats.bench_rx==1U);
    can_link_step(&link,21U);assert(!link.pending && link.stats.tx==1U);
    for (unsigned i=0U;i<100U;++i) {
        uint32_t now=1000U+i*100U;
        can_link_receive(&link,&frame,now,submit,NULL);
        reply.token=queued.token;reply.admitted_ms=queued.admitted_ms;
        can_link_reply(&link,&reply,now+1U);can_link_step(&link,now+1U);can_link_step(&link,now+2U);
        assert(!link.pending);
    }
    can_link_receive(&link,&frame,20000U,submit,NULL);
    reply.token=queued.token;reply.admitted_ms=queued.admitted_ms;
    can_link_step(&link,20200U);assert(!link.pending);
    can_link_receive(&link,&frame,20201U,submit,NULL);
    can_link_reply(&link,&reply,20202U);assert(link.stats.late_replies==1U && link.pending);
    reply.token=queued.token;reply.admitted_ms=queued.admitted_ms;reply.result=OBD_UNSUPPORTED;
    can_link_reply(&link,&reply,20203U);assert(!link.pending && link.stats.unsupported==1U);
    accept_submit=false;can_link_receive(&link,&frame,21000U,submit,NULL);
    assert(!link.pending && link.stats.queue_dropped==1U);
    frame.data[0]=0x10U;can_link_receive(&link,&frame,21001U,submit,NULL);assert(link.stats.invalid==1U);
    printf("PASS: TX lifecycle, confirmed abort, 100 exchanges, late tokens and loopback routing (%u sends)\n",sends);
    return 0;
}
