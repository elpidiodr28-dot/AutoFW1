#include "board_clock.h"
#include "autonode_build.h"
#include "main.h"
driver_status_t board_clock_init(void)
{
#if AUTONODE_WOKWI
 return DRIVER_NOT_CONFIGURED;
#else
 RCC_ClkInitTypeDef clocks={0};uint32_t latency;
 HAL_RCC_GetClockConfig(&clocks,&latency);
 uint32_t frequency=HAL_RCC_GetPCLK1Freq();
 if(clocks.APB1CLKDivider!=RCC_HCLK_DIV1)frequency*=2U;
 if(frequency<1000U || frequency%1000U || frequency/1000U>65536U)return DRIVER_NOT_CONFIGURED;
 __HAL_RCC_TIM3_CLK_ENABLE();TIM3->CR1=0U;TIM3->DIER=0U;TIM3->SMCR=0U;
 TIM3->PSC=frequency/1000U-1U;TIM3->ARR=65535U;TIM3->CNT=0U;
 TIM3->EGR=TIM_EGR_UG;TIM3->SR=0U;
 __HAL_DBGMCU_FREEZE_TIM3();TIM3->CR1=TIM_CR1_CEN;return DRIVER_OK;
#endif
}
uint16_t board_clock_read(void)
{
#if AUTONODE_WOKWI
 return 0U;
#else
 return (uint16_t)TIM3->CNT;
#endif
}
