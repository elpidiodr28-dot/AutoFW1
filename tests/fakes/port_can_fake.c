#include "port_can.h"
#include <string.h>
driver_status_t can_fake_init_status=DRIVER_NOT_CONFIGURED;
driver_status_t can_fake_send_status=DRIVER_OK,can_fake_finish_status=DRIVER_OK,can_fake_abort_status=DRIVER_OK;
bool can_fake_loopback;
unsigned can_fake_rx_count;
static unsigned head;
static bool pending;
static can_frame_t frames[32];
static can_port_stats_t stats;
bool can_fake_push_receive(const can_frame_t *frame)
{
    if(can_fake_rx_count==32U)return false;
    frames[(head+can_fake_rx_count)%32U]=*frame;can_fake_rx_count++;return true;
}
void can_fake_reset(void)
{
    can_fake_init_status=DRIVER_NOT_CONFIGURED;can_fake_send_status=DRIVER_OK;
    can_fake_finish_status=DRIVER_OK;can_fake_abort_status=DRIVER_OK;
    can_fake_loopback=false;can_fake_rx_count=0U;head=0U;pending=false;stats=(can_port_stats_t){0};
}
driver_status_t port_can_init(void){return can_fake_init_status;}
driver_status_t port_can_send(const can_frame_t *frame)
{
    if(pending)return DRIVER_BUSY;
    if(can_fake_send_status!=DRIVER_OK)return can_fake_send_status;
    pending=true;
    if(can_fake_loopback && !can_fake_push_receive(frame))stats.rx_dropped++;
    return DRIVER_OK;
}
driver_status_t port_can_tx_result(void)
{
    if(!pending)return DRIVER_NOT_READY;
    if(can_fake_finish_status!=DRIVER_BUSY)pending=false;
    return can_fake_finish_status;
}
driver_status_t port_can_abort_tx(void)
{
    if(can_fake_abort_status==DRIVER_OK)pending=false;
    return can_fake_abort_status;
}
driver_status_t port_can_receive_wait(can_frame_t *frame,uint32_t timeout_ms)
{
    (void)timeout_ms;
    if(!can_fake_rx_count)return DRIVER_TIMEOUT;
    *frame=frames[head];head=(head+1U)%32U;can_fake_rx_count--;stats.rx++;return DRIVER_OK;
}
driver_status_t port_can_receive(can_frame_t *frame){return port_can_receive_wait(frame,0U);}
driver_status_t port_can_get_stats(can_port_stats_t *value)
{if(!value)return DRIVER_INVALID_ARG;*value=stats;return DRIVER_OK;}
