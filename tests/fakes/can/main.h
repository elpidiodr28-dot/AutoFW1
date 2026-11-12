#ifndef TEST_CAN_MAIN_H
#define TEST_CAN_MAIN_H
#include <stdint.h>
typedef enum { HAL_OK, HAL_ERROR, HAL_BUSY, HAL_TIMEOUT } HAL_StatusTypeDef;
typedef struct { unsigned unused; } CAN_HandleTypeDef;
typedef struct {
 uint32_t FilterIdHigh,FilterIdLow,FilterMaskIdHigh,FilterMaskIdLow;
 uint32_t FilterFIFOAssignment,FilterBank,FilterMode,FilterScale,FilterActivation,SlaveStartFilterBank;
} CAN_FilterTypeDef;
typedef struct { uint32_t StdId,ExtId,IDE,RTR,DLC,TransmitGlobalTime; } CAN_TxHeaderTypeDef;
typedef struct { uint32_t StdId,ExtId,IDE,RTR,DLC; } CAN_RxHeaderTypeDef;
#define CAN_ID_STD 0U
#define CAN_ID_EXT 4U
#define CAN_RTR_DATA 0U
#define CAN_RTR_REMOTE 2U
#define CAN_FILTERMODE_IDLIST 1U
#define CAN_FILTERSCALE_16BIT 0U
#define CAN_FILTER_FIFO0 0U
#define CAN_RX_FIFO0 0U
#define ENABLE 1U
#define DISABLE 0U
#define RESET 0U
#define CAN_IT_RX_FIFO0_MSG_PENDING 2U
#define CAN_IT_RX_FIFO0_OVERRUN 4U
#define CAN_FLAG_RQCP0 0U
#define CAN_FLAG_TXOK0 1U
#define CAN_FLAG_RQCP1 8U
#define CAN_FLAG_TXOK1 9U
#define CAN_FLAG_RQCP2 16U
#define CAN_FLAG_TXOK2 17U
#define CAN_TX_MAILBOX0 1U
#define CAN_TX_MAILBOX1 2U
#define CAN_TX_MAILBOX2 4U
uint32_t test_can_get_flag(uint32_t flag);
void test_can_clear_flag(uint32_t flag);
#define __HAL_CAN_GET_FLAG(h,f) test_can_get_flag(f)
#define __HAL_CAN_CLEAR_FLAG(h,f) test_can_clear_flag(f)
HAL_StatusTypeDef HAL_CAN_ConfigFilter(CAN_HandleTypeDef *, const CAN_FilterTypeDef *);
HAL_StatusTypeDef HAL_CAN_Start(CAN_HandleTypeDef *);
HAL_StatusTypeDef HAL_CAN_Stop(CAN_HandleTypeDef *);
HAL_StatusTypeDef HAL_CAN_ActivateNotification(CAN_HandleTypeDef *, uint32_t);
HAL_StatusTypeDef HAL_CAN_DeactivateNotification(CAN_HandleTypeDef *, uint32_t);
uint32_t HAL_CAN_GetTxMailboxesFreeLevel(const CAN_HandleTypeDef *);
HAL_StatusTypeDef HAL_CAN_AddTxMessage(CAN_HandleTypeDef *, const CAN_TxHeaderTypeDef *, const uint8_t *, uint32_t *);
uint32_t HAL_CAN_IsTxMessagePending(const CAN_HandleTypeDef *, uint32_t);
HAL_StatusTypeDef HAL_CAN_AbortTxRequest(CAN_HandleTypeDef *, uint32_t);
uint32_t HAL_CAN_GetRxFifoFillLevel(const CAN_HandleTypeDef *, uint32_t);
HAL_StatusTypeDef HAL_CAN_GetRxMessage(CAN_HandleTypeDef *, uint32_t, CAN_RxHeaderTypeDef *, uint8_t *);
#endif
