#ifndef TEST_ADC_MAIN_H
#define TEST_ADC_MAIN_H
#include "driver_status.h"
typedef enum { HAL_OK, HAL_ERROR, HAL_BUSY, HAL_TIMEOUT } HAL_StatusTypeDef;
typedef struct { uint32_t Pin, Mode, Pull, Speed; } GPIO_InitTypeDef;
typedef struct { uint32_t PeriphClockSelection, AdcClockSelection; } RCC_PeriphCLKInitTypeDef;
typedef struct {
    uint32_t ScanConvMode, ContinuousConvMode, DiscontinuousConvMode;
    uint32_t ExternalTrigConv, DataAlign, NbrOfConversion;
} ADC_InitTypeDef;
typedef struct { void *Instance; ADC_InitTypeDef Init; } ADC_HandleTypeDef;
typedef struct { uint32_t Channel, Rank, SamplingTime; } ADC_ChannelConfTypeDef;
#define GPIOA ((void *)1)
#define ADC1 ((void *)2)
#define GPIO_PIN_0 1U
#define GPIO_PIN_1 2U
#define GPIO_MODE_ANALOG 1U
#define GPIO_NOPULL 0U
#define RCC_PERIPHCLK_ADC 1U
#define RCC_ADCPCLK2_DIV6 6U
#define ADC_SCAN_DISABLE 0U
#define DISABLE 0U
#define ADC_SOFTWARE_START 0U
#define ADC_DATAALIGN_RIGHT 0U
#define ADC_CHANNEL_0 0U
#define ADC_CHANNEL_1 1U
#define ADC_REGULAR_RANK_1 1U
#define ADC_SAMPLETIME_239CYCLES_5 239U
#define __HAL_RCC_GPIOA_CLK_ENABLE() ((void)0)
#define __HAL_RCC_ADC1_CLK_ENABLE() ((void)0)
void HAL_GPIO_Init(void *port, GPIO_InitTypeDef *gpio);
HAL_StatusTypeDef HAL_RCCEx_PeriphCLKConfig(RCC_PeriphCLKInitTypeDef *clock);
HAL_StatusTypeDef HAL_ADC_Init(ADC_HandleTypeDef *adc);
HAL_StatusTypeDef HAL_ADCEx_Calibration_Start(ADC_HandleTypeDef *adc);
HAL_StatusTypeDef HAL_ADC_ConfigChannel(ADC_HandleTypeDef *adc, ADC_ChannelConfTypeDef *channel);
HAL_StatusTypeDef HAL_ADC_Start(ADC_HandleTypeDef *adc);
HAL_StatusTypeDef HAL_ADC_PollForConversion(ADC_HandleTypeDef *adc, uint32_t timeout);
uint32_t HAL_ADC_GetValue(ADC_HandleTypeDef *adc);
HAL_StatusTypeDef HAL_ADC_Stop(ADC_HandleTypeDef *adc);
#endif
