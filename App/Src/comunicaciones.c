#include "comunicaciones.h"
#include "app.h"
#include "app_clock.h"
#include "app_watchdog.h"
#include "autonode_build.h"
#include "FreeRTOS.h"
#include "task.h"
#include "queue.h"

static QueueHandle_t requests,replies;
static can_link_t link;
static can_tx_job_t bench_tx;
static app_can_snapshot_t view;
static uint32_t bench_started,bench_baseline,last_logged,last_observed,reply_dropped;
static uint8_t bench_service,bench_pid;
volatile app_can_snapshot_t g_app_can;
volatile uint32_t g_app_can_bench_command;

static uint32_t now_ms(void){return app_clock_ms();}
bool app_get_can(app_can_snapshot_t *snapshot)
{
    if(!snapshot)return false;
    taskENTER_CRITICAL();*snapshot=g_app_can;taskEXIT_CRITICAL();return true;
}
bool comunicaciones_init(void)
{
    requests=xQueueCreate(4U,sizeof(diag_request_t));
    replies=xQueueCreate(4U,sizeof(diag_reply_t));
    link=(can_link_t){0};bench_tx=(can_tx_job_t){0};view=(app_can_snapshot_t){0};
    view.metrics.status=DRIVER_NOT_READY;view.bench_status=DRIVER_NOT_READY;
    view.loopback=AUTONODE_CAN_LOOPBACK!=0;
    bench_started=bench_baseline=last_logged=last_observed=reply_dropped=0U;
    g_app_can_bench_command=0U;
    taskENTER_CRITICAL();g_app_can=view;taskEXIT_CRITICAL();
    return requests && replies;
}
bool comunicaciones_receive_request(diag_request_t *request)
{return request && requests && xQueueReceive(requests,request,0)==pdTRUE;}
bool comunicaciones_send_reply(const diag_reply_t *reply)
{
    if(!reply || !replies)return false;
    if(xQueueSend(replies,reply,0)==pdTRUE)return true;
    taskENTER_CRITICAL();reply_dropped++;taskEXIT_CRITICAL();return false;
}
static bool submit(void *context,const diag_request_t *request)
{(void)context;if(xQueueSend(requests,request,0)!=pdTRUE)return false;app_diagnosis_wake();return true;}
void comunicaciones_start(void)
{
    view.metrics.status=can_driver_init();view.ready=view.metrics.status==DRIVER_OK;
}
static void start_bench(uint32_t now)
{
    uint32_t command=g_app_can_bench_command;
    if(!command || view.bench_pending || !can_link_idle(&link))return;
    if(command>5U){view.bench_status=DRIVER_INVALID_ARG;g_app_can_bench_command=0U;return;}
    isotp_sf_pdu_t pdu={0};
    if(command<=3U){pdu.length=2U;pdu.data[0]=1U;pdu.data[1]=command==1U?0U:command==2U?5U:12U;}
    else {pdu.length=1U;pdu.data[0]=command==4U?3U:4U;}
    can_frame_t frame;
    if(!isotp_sf_encode(0x7E0U,&pdu,&frame) || !can_tx_job_start(&bench_tx,&frame,now,200U))return;
    bench_service=pdu.data[0];bench_pid=pdu.data[1];bench_started=now;
    bench_baseline=link.stats.bench_rx;view.bench_pending=true;view.bench_status=DRIVER_BUSY;
    g_app_can_bench_command=0U;
}
static void observe_bench(uint32_t now)
{
    if(!view.bench_pending)return;
    if(bench_tx.state==CAN_TX_FAULT){view.metrics.status=DRIVER_IO_ERROR;view.bench_status=DRIVER_IO_ERROR;view.bench_pending=false;return;}
    if(bench_tx.state==CAN_TX_ERROR || bench_tx.state==CAN_TX_TIMEOUT){
        view.bench_status=bench_tx.state==CAN_TX_TIMEOUT?DRIVER_TIMEOUT:DRIVER_IO_ERROR;
        view.bench_pending=false;if(bench_tx.state==CAN_TX_TIMEOUT)view.bench_timeouts++;return;
    }
    if(bench_tx.state!=CAN_TX_OK)return;
    isotp_sf_pdu_t pdu;
    if(link.stats.bench_rx!=bench_baseline && isotp_sf_decode(&link.last_response,&pdu) &&
       pdu.data[0]==(uint8_t)(bench_service+0x40U) &&
       (bench_service!=1U || (pdu.length>=2U && pdu.data[1]==bench_pid))){
        view.bench_completed++;view.bench_pending=false;view.bench_status=DRIVER_OK;
    } else if((uint32_t)(now-bench_started)>=500U){
        view.bench_timeouts++;view.bench_pending=false;view.bench_status=DRIVER_TIMEOUT;
    }
}
void comunicaciones_poll(void)
{
    uint32_t now=now_ms();
    if(view.metrics.status==DRIVER_OK){
        start_bench(now);can_tx_job_step(&bench_tx,now);
        for(unsigned i=0U;i<8U;++i){
            can_frame_t frame;
            uint32_t wait=i==0U?(link.pending || view.bench_pending?1U:10U):0U;
            driver_status_t status=can_driver_receive_wait(&frame,wait);
            if(status==DRIVER_TIMEOUT)break;
            if(status!=DRIVER_OK){view.metrics.status=status;break;}
            can_link_receive(&link,&frame,now_ms(),submit,NULL);
        }
        for(unsigned i=0U;i<4U;++i){
            diag_reply_t reply;
            if(xQueueReceive(replies,&reply,0)!=pdTRUE)break;
            can_link_reply(&link,&reply,now_ms());
        }
        now=now_ms();can_link_step(&link,now);observe_bench(now);
        if(link.tx.state==CAN_TX_FAULT)view.metrics.status=DRIVER_IO_ERROR;
    }
    view.ready=view.metrics.status==DRIVER_OK;
    view.metrics.link=link.stats;
    taskENTER_CRITICAL();view.metrics.link.queue_dropped+=reply_dropped;taskEXIT_CRITICAL();
    (void)can_driver_get_stats(&view.metrics.port);
    view.metrics.stack_words=(uint32_t)uxTaskGetStackHighWaterMark(NULL);
    view.metrics.updated_ms=now_ms();view.last_response=link.last_response;
    taskENTER_CRITICAL();g_app_can=view;taskEXIT_CRITICAL();
    if(last_observed!=link.stats.bench_rx){
        last_observed=link.stats.bench_rx;app_log_can_reply(&link.last_response,view.metrics.updated_ms);
    }
    if((uint32_t)(view.metrics.updated_ms-last_logged)>=1000U){
        last_logged=view.metrics.updated_ms;app_log_can_metrics(&view.metrics);
    }
}
void comunicaciones_task(void *argument)
{
    (void)argument;comunicaciones_start();
    for (;;) {
        comunicaciones_poll();
        app_watchdog_progress(APP_WDG_COMMUNICATIONS);
        vTaskDelay(pdMS_TO_TICKS(view.ready ? 1U : 100U));
    }
}
