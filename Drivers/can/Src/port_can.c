#include "port_can.h"
#include "autonode_build.h"
#if !AUTONODE_CAN_MCP2515
#include "main.h"
#include "FreeRTOS.h"
#include "queue.h"

extern CAN_HandleTypeDef hcan;
static QueueHandle_t rx_queue;
static bool ready, tx_active;
static uint32_t mailbox;
static volatile can_port_stats_t stats;
static const uint32_t complete_flags[3] = {CAN_FLAG_RQCP0,CAN_FLAG_RQCP1,CAN_FLAG_RQCP2};
static const uint32_t success_flags[3] = {CAN_FLAG_TXOK0,CAN_FLAG_TXOK1,CAN_FLAG_TXOK2};

driver_status_t port_can_init(void)
{
#if AUTONODE_WOKWI
    return DRIVER_NOT_CONFIGURED;
#else
    if (ready) return DRIVER_OK;
    if (!rx_queue) rx_queue = xQueueCreate(8U,sizeof(can_frame_t));
    if (!rx_queue) return DRIVER_IO_ERROR;
    CAN_FilterTypeDef filter = {0};
    filter.FilterMode = CAN_FILTERMODE_IDLIST;
    filter.FilterScale = CAN_FILTERSCALE_16BIT;
    filter.FilterFIFOAssignment = CAN_FILTER_FIFO0;
    filter.FilterActivation = ENABLE;
    filter.SlaveStartFilterBank = 14U;
    filter.FilterIdHigh = 0x7DFU<<5;
    filter.FilterIdLow = 0x7E0U<<5;
    filter.FilterMaskIdHigh = 0x7E8U<<5;
    filter.FilterMaskIdLow = 0x7E8U<<5;
    if (HAL_CAN_ConfigFilter(&hcan,&filter) != HAL_OK || HAL_CAN_Start(&hcan) != HAL_OK)
        return DRIVER_IO_ERROR;
    ready = true;
    if (HAL_CAN_ActivateNotification(&hcan,CAN_IT_RX_FIFO0_MSG_PENDING|CAN_IT_RX_FIFO0_OVERRUN) != HAL_OK) {
        ready = false;
        (void)HAL_CAN_DeactivateNotification(&hcan,CAN_IT_RX_FIFO0_MSG_PENDING|CAN_IT_RX_FIFO0_OVERRUN);
        (void)HAL_CAN_Stop(&hcan);
        return DRIVER_IO_ERROR;
    }
    return DRIVER_OK;
#endif
}

driver_status_t port_can_send(const can_frame_t *frame)
{
    if (!frame || frame->fd || frame->brs || frame->extended || frame->id>0x7FFU || frame->length>8U)
        return DRIVER_INVALID_ARG;
    if (!ready) return DRIVER_NOT_READY;
    if (tx_active || HAL_CAN_GetTxMailboxesFreeLevel(&hcan)==0U) return DRIVER_BUSY;
    for (unsigned i=0U;i<3U;++i) __HAL_CAN_CLEAR_FLAG(&hcan,complete_flags[i]);
    CAN_TxHeaderTypeDef header = {0};
    header.StdId=frame->id; header.IDE=CAN_ID_STD; header.RTR=CAN_RTR_DATA;
    header.DLC=frame->length; header.TransmitGlobalTime=DISABLE;
    if (HAL_CAN_AddTxMessage(&hcan,&header,frame->data,&mailbox) != HAL_OK) return DRIVER_IO_ERROR;
    tx_active=true;
    return DRIVER_OK;
}

driver_status_t port_can_tx_result(void)
{
    if (!ready || !tx_active) return DRIVER_NOT_READY;
    unsigned index=mailbox==CAN_TX_MAILBOX0?0U:mailbox==CAN_TX_MAILBOX1?1U:2U;
    /* Sample pending first: completion may arrive between register reads.
     * TX IRQs are disabled, so RQCP/TXOK remain latched until we clear them. */
    bool pending=HAL_CAN_IsTxMessagePending(&hcan,mailbox)!=0U;
    if (__HAL_CAN_GET_FLAG(&hcan,complete_flags[index]) != RESET) {
        bool success=__HAL_CAN_GET_FLAG(&hcan,success_flags[index]) != RESET;
        __HAL_CAN_CLEAR_FLAG(&hcan,complete_flags[index]);
        tx_active=false;
        if (success) stats.tx_ok++; else stats.tx_errors++;
        return success?DRIVER_OK:DRIVER_IO_ERROR;
    }
    if (pending) return DRIVER_BUSY;
    tx_active=false; stats.tx_errors++;
    return DRIVER_IO_ERROR;
}

driver_status_t port_can_abort_tx(void)
{
    if (!ready) return DRIVER_NOT_READY;
    if (!tx_active) return DRIVER_OK;
    if (HAL_CAN_AbortTxRequest(&hcan,mailbox) != HAL_OK) return DRIVER_IO_ERROR;
    if (HAL_CAN_IsTxMessagePending(&hcan,mailbox)) return DRIVER_BUSY;
    unsigned index=mailbox==CAN_TX_MAILBOX0?0U:mailbox==CAN_TX_MAILBOX1?1U:2U;
    __HAL_CAN_CLEAR_FLAG(&hcan,complete_flags[index]);
    tx_active=false;
    return DRIVER_OK;
}

driver_status_t port_can_receive_wait(can_frame_t *frame,uint32_t timeout_ms)
{
    if (!frame || timeout_ms>1000U) return DRIVER_INVALID_ARG;
    if (!ready) return DRIVER_NOT_READY;
    return xQueueReceive(rx_queue,frame,pdMS_TO_TICKS(timeout_ms))==pdTRUE?DRIVER_OK:DRIVER_TIMEOUT;
}
driver_status_t port_can_receive(can_frame_t *frame) { return port_can_receive_wait(frame,0U); }
driver_status_t port_can_get_stats(can_port_stats_t *value)
{
    if (!value) return DRIVER_INVALID_ARG;
    taskENTER_CRITICAL(); *value=stats; taskEXIT_CRITICAL();
    return DRIVER_OK;
}

void HAL_CAN_RxFifo0MsgPendingCallback(CAN_HandleTypeDef *handle)
{
    if (handle!=&hcan || !ready) return;
    BaseType_t woken=pdFALSE;
    for (unsigned i=0U;i<3U && HAL_CAN_GetRxFifoFillLevel(handle,CAN_RX_FIFO0)>0U;++i) {
        CAN_RxHeaderTypeDef header={0}; can_frame_t frame={0};
        if (HAL_CAN_GetRxMessage(handle,CAN_RX_FIFO0,&header,frame.data)!=HAL_OK) {stats.errors++;break;}
        if (header.RTR!=CAN_RTR_DATA || header.IDE!=CAN_ID_STD || header.DLC>8U) {stats.rx_rejected++;continue;}
        frame.id=header.StdId;frame.length=(uint8_t)header.DLC;stats.rx++;
        if (xQueueSendFromISR(rx_queue,&frame,&woken)!=pdTRUE) stats.rx_dropped++;
    }
    portYIELD_FROM_ISR(woken);
}
void HAL_CAN_ErrorCallback(CAN_HandleTypeDef *handle) { if(handle==&hcan)stats.errors++; }
#endif
