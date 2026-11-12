#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "port_can.h"
#include "main.h"
#include "queue.h"

CAN_HandleTypeDef hcan;
struct test_queue { unsigned size,count,head; unsigned char data[8U*sizeof(can_frame_t)]; };
static struct test_queue rx;
static HAL_StatusTypeDef filter_result = HAL_ERROR;
static unsigned filter_calls, pending, tx_complete, tx_success, fifo, rx_calls;
static bool remote_frame, extended_frame, fail_read, abort_stuck, complete_on_pending;
void test_enter_critical(void) {}
void test_exit_critical(void) {}
QueueHandle_t xQueueCreate(UBaseType_t length,UBaseType_t size)
{ assert(length == 8U && size == sizeof(can_frame_t)); rx.size=size; return &rx; }
BaseType_t xQueueSendFromISR(QueueHandle_t q,const void *item,BaseType_t *woken)
{
 if(q->count==8U)return pdFALSE;
 memcpy(q->data+((q->head+q->count)%8U)*q->size,item,q->size);q->count++;*woken=pdTRUE;return pdTRUE;
}
BaseType_t xQueueReceive(QueueHandle_t q,void *item,TickType_t wait)
{ assert(wait<=100U); if(!q->count)return pdFALSE; memcpy(item,q->data+q->head*q->size,q->size);q->head=(q->head+1U)%8U;q->count--;return pdTRUE; }
HAL_StatusTypeDef HAL_CAN_ConfigFilter(CAN_HandleTypeDef *h,const CAN_FilterTypeDef *f)
{ assert(h==&hcan); assert(f->FilterIdHigh==(0x7DFU<<5)); assert(f->FilterIdLow==(0x7E0U<<5)); assert(f->FilterMaskIdHigh==(0x7E8U<<5));filter_calls++;return filter_result; }
HAL_StatusTypeDef HAL_CAN_Start(CAN_HandleTypeDef *h) { (void)h;return HAL_OK; }
HAL_StatusTypeDef HAL_CAN_Stop(CAN_HandleTypeDef *h) { (void)h;return HAL_OK; }
HAL_StatusTypeDef HAL_CAN_ActivateNotification(CAN_HandleTypeDef *h,uint32_t bits)
{ (void)h;assert(bits==(CAN_IT_RX_FIFO0_MSG_PENDING|CAN_IT_RX_FIFO0_OVERRUN));return HAL_OK; }
HAL_StatusTypeDef HAL_CAN_DeactivateNotification(CAN_HandleTypeDef *h,uint32_t bits)
{ (void)h;(void)bits;return HAL_OK; }
uint32_t HAL_CAN_GetTxMailboxesFreeLevel(const CAN_HandleTypeDef *h) { (void)h;return pending?0U:3U; }
HAL_StatusTypeDef HAL_CAN_AddTxMessage(CAN_HandleTypeDef *h,const CAN_TxHeaderTypeDef *header,const uint8_t *data,uint32_t *mailbox)
{ (void)h;assert(header->StdId==0x7E8U && header->DLC==8U && data[0]==1U);*mailbox=CAN_TX_MAILBOX1;pending=1U;return HAL_OK; }
uint32_t HAL_CAN_IsTxMessagePending(const CAN_HandleTypeDef *h,uint32_t mb)
{
 (void)h;assert(mb==CAN_TX_MAILBOX1);
 if(complete_on_pending){complete_on_pending=false;pending=0U;tx_complete=1U;tx_success=1U;}
 return pending;
}
HAL_StatusTypeDef HAL_CAN_AbortTxRequest(CAN_HandleTypeDef *h,uint32_t mb)
{ (void)h;(void)mb;if(!abort_stuck)pending=0U;return HAL_OK; }
uint32_t test_can_get_flag(uint32_t flag)
{ if(flag==CAN_FLAG_RQCP1)return tx_complete;if(flag==CAN_FLAG_TXOK1)return tx_success;return 0U; }
void test_can_clear_flag(uint32_t flag) { if(flag==CAN_FLAG_RQCP1){tx_complete=0U;tx_success=0U;} }
uint32_t HAL_CAN_GetRxFifoFillLevel(const CAN_HandleTypeDef *h,uint32_t n)
{ (void)h;(void)n;return fifo; }
HAL_StatusTypeDef HAL_CAN_GetRxMessage(CAN_HandleTypeDef *h,uint32_t n,CAN_RxHeaderTypeDef *header,uint8_t *data)
{ (void)h;(void)n;if(fail_read)return HAL_ERROR;fifo--;rx_calls++;header->StdId=0x7E0U;header->DLC=2U;header->IDE=extended_frame?CAN_ID_EXT:CAN_ID_STD;header->RTR=remote_frame?CAN_RTR_REMOTE:CAN_RTR_DATA;data[0]=1U;data[1]=3U;return HAL_OK; }
void HAL_CAN_RxFifo0MsgPendingCallback(CAN_HandleTypeDef *h);
void HAL_CAN_ErrorCallback(CAN_HandleTypeDef *h);
int main(void)
{
 can_frame_t f={.id=0x7E8U,.length=8U,.data={1U,0x44U}};
 assert(port_can_init()==DRIVER_IO_ERROR && filter_calls==1U);
 filter_result=HAL_OK;assert(port_can_init()==DRIVER_OK);assert(port_can_init()==DRIVER_OK);
 f.fd=true;assert(port_can_send(&f)==DRIVER_INVALID_ARG);f.fd=false;
 assert(port_can_send(&f)==DRIVER_OK);
 assert(port_can_send(&f)==DRIVER_BUSY);assert(port_can_tx_result()==DRIVER_BUSY);
 pending=0U;tx_complete=1U;tx_success=1U;assert(port_can_tx_result()==DRIVER_OK);
 assert(port_can_tx_result()==DRIVER_NOT_READY);
 assert(port_can_send(&f)==DRIVER_OK);complete_on_pending=true;
 assert(port_can_tx_result()==DRIVER_OK); /* Completion during the status read. */
 assert(port_can_send(&f)==DRIVER_OK);pending=0U;tx_complete=1U;
 assert(port_can_tx_result()==DRIVER_IO_ERROR); /* No TXOK means failure. */
 assert(port_can_send(&f)==DRIVER_OK);abort_stuck=true;
 assert(port_can_abort_tx()==DRIVER_BUSY);assert(port_can_send(&f)==DRIVER_BUSY);
 abort_stuck=false;assert(port_can_abort_tx()==DRIVER_OK);
 fifo=6U;HAL_CAN_RxFifo0MsgPendingCallback(&hcan);assert(fifo==3U && rx_calls==3U);
 HAL_CAN_RxFifo0MsgPendingCallback(&hcan);fifo=3U;HAL_CAN_RxFifo0MsgPendingCallback(&hcan);
 can_port_stats_t stats;assert(port_can_get_stats(&stats)==DRIVER_OK && stats.rx_dropped==1U);
 for(unsigned i=0;i<8U;++i){memset(&f,0xA5,sizeof(f));assert(port_can_receive_wait(&f,0U)==DRIVER_OK);assert(f.data[2]==0U && f.length==2U);}
 assert(port_can_receive_wait(&f,0U)==DRIVER_TIMEOUT);
 remote_frame=true;fifo=1U;HAL_CAN_RxFifo0MsgPendingCallback(&hcan);remote_frame=false;
 extended_frame=true;fifo=1U;HAL_CAN_RxFifo0MsgPendingCallback(&hcan);extended_frame=false;
 fail_read=true;fifo=1U;HAL_CAN_RxFifo0MsgPendingCallback(&hcan);HAL_CAN_ErrorCallback(&hcan);
 assert(port_can_get_stats(&stats)==DRIVER_OK && stats.rx_rejected==2U && stats.errors==2U);
 puts("PASS: bxCAN filter, bounded ISR, RTR, queues, TXOK/error and confirmed abort");
 return 0;
}
