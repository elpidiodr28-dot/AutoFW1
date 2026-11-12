#include "app_clock.h"
#include "board_clock.h"
#include "autonode_build.h"
#include "FreeRTOS.h"
#include "task.h"
#if !AUTONODE_WOKWI
static uint16_t previous;
static uint32_t elapsed;
#endif
driver_status_t app_clock_init(void)
{
#if AUTONODE_WOKWI
 return DRIVER_OK;
#else
 driver_status_t result=board_clock_init();if(result!=DRIVER_OK)return result;
 taskENTER_CRITICAL();previous=board_clock_read();elapsed=0U;taskEXIT_CRITICAL();return DRIVER_OK;
#endif
}
uint32_t app_clock_ms(void)
{
#if AUTONODE_WOKWI
 return (uint32_t)((uint64_t)xTaskGetTickCount()*1000U/configTICK_RATE_HZ);
#else
 taskENTER_CRITICAL();uint16_t current=board_clock_read();
 elapsed+=(uint16_t)(current-previous);previous=current;uint32_t now=elapsed;
 taskEXIT_CRITICAL();return now;
#endif
}
