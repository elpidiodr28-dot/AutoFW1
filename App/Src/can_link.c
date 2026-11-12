#include "can_link.h"
bool can_link_idle(const can_link_t *link) { return link && !link->pending && link->tx.state!=CAN_TX_FAULT; }
void can_link_receive(can_link_t *link,const can_frame_t *frame,uint32_t now_ms,
                      can_link_submit_t submit,void *context)
{
    if(!link || !frame || !submit)return;
    link->stats.rx++;
    isotp_sf_pdu_t pdu;
    if(!isotp_sf_decode(frame,&pdu)){link->stats.invalid++;return;}
    if(frame->id==0x7E8U){link->last_response=*frame;link->stats.bench_rx++;return;}
    if(frame->id!=0x7E0U && frame->id!=0x7DFU){link->stats.invalid++;return;}
    if(!can_link_idle(link)){link->stats.busy++;return;}
    link->next_token++;if(!link->next_token)link->next_token++;
    link->request=(diag_request_t){link->next_token,now_ms,pdu};
    if(!submit(context,&link->request)){link->stats.queue_dropped++;return;}
    link->pending=true;link->tx_started=false;
}
void can_link_reply(can_link_t *link,const diag_reply_t *reply,uint32_t now_ms)
{
    if(!link || !reply)return;
    if(!link->pending || link->tx_started || reply->token!=link->request.token ||
       reply->admitted_ms!=link->request.admitted_ms){link->stats.late_replies++;return;}
    if((uint32_t)(now_ms-link->request.admitted_ms)>=DIAG_BUDGET_MS){
        link->stats.timeouts++;link->pending=false;return;
    }
    if(reply->result!=OBD_REPLY){
        if(reply->result==OBD_UNSUPPORTED)link->stats.unsupported++;
        else if(reply->result==OBD_UNAVAILABLE)link->stats.unavailable++;
        else link->stats.invalid++;
        link->pending=false;return;
    }
    can_frame_t frame;
    if(!isotp_sf_encode(0x7E8U,&reply->pdu,&frame) ||
       !can_tx_job_start(&link->tx,&frame,link->request.admitted_ms,DIAG_BUDGET_MS)){
        link->stats.tx_errors++;link->pending=false;return;
    }
    link->tx_started=true;
}
void can_link_step(can_link_t *link,uint32_t now_ms)
{
    if(!link || !link->pending)return;
    if(!link->tx_started){
        if((uint32_t)(now_ms-link->request.admitted_ms)>=DIAG_BUDGET_MS){link->stats.timeouts++;link->pending=false;}
        return;
    }
    can_tx_job_step(&link->tx,now_ms);
    switch(link->tx.state){
    case CAN_TX_OK:link->stats.tx++;link->pending=false;break;
    case CAN_TX_TIMEOUT:link->stats.timeouts++;link->pending=false;break;
    case CAN_TX_ERROR:case CAN_TX_FAULT:link->stats.tx_errors++;link->pending=false;break;
    default:break;
    }
}
