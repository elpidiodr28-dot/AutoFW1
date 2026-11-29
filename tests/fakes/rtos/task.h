#ifndef TEST_TASK_H
#define TEST_TASK_H
#include "FreeRTOS.h"
typedef void *TaskHandle_t;
typedef void (*TaskFunction_t)(void *);
BaseType_t xTaskCreate(TaskFunction_t entry, const char *name, uint16_t depth,
                       void *arg, UBaseType_t priority, TaskHandle_t *handle);
TickType_t xTaskGetTickCount(void);
UBaseType_t uxTaskGetStackHighWaterMark(TaskHandle_t task);
void vTaskDelay(TickType_t delay);
void vTaskDelayUntil(TickType_t *previous, TickType_t period);
void vTaskSuspend(TaskHandle_t task);
BaseType_t xTaskNotifyGive(TaskHandle_t task);
uint32_t ulTaskNotifyTake(BaseType_t clear,TickType_t wait);
#endif
