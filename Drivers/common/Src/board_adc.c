#include "board_adc.h"
#include "main.h"
#include "autonode_build.h"

static ADC_HandleTypeDef adc1;
static bool ready;
static uint8_t selected = UINT8_MAX;

static driver_status_t adc_status(HAL_StatusTypeDef status)
{
    if (status == HAL_OK) return DRIVER_OK;
    return status == HAL_TIMEOUT ? DRIVER_TIMEOUT : DRIVER_IO_ERROR;
}

driver_status_t board_adc_init(void)
{
    if (ready) return DRIVER_OK;
#if AUTONODE_WOKWI
    return DRIVER_NOT_CONFIGURED;
#else
    GPIO_InitTypeDef gpio = {0};
    RCC_PeriphCLKInitTypeDef clock = {0};
    __HAL_RCC_GPIOA_CLK_ENABLE();
    clock.PeriphClockSelection = RCC_PERIPHCLK_ADC;
    clock.AdcClockSelection = RCC_ADCPCLK2_DIV6;
    if (HAL_RCCEx_PeriphCLKConfig(&clock) != HAL_OK) return DRIVER_IO_ERROR;
    __HAL_RCC_ADC1_CLK_ENABLE();
    gpio.Pin = GPIO_PIN_0 | GPIO_PIN_1;
    gpio.Mode = GPIO_MODE_ANALOG;
    gpio.Pull = GPIO_NOPULL;
    HAL_GPIO_Init(GPIOA, &gpio);
    adc1.Instance = ADC1;
    adc1.Init.ScanConvMode = ADC_SCAN_DISABLE;
    adc1.Init.ContinuousConvMode = DISABLE;
    adc1.Init.DiscontinuousConvMode = DISABLE;
    adc1.Init.ExternalTrigConv = ADC_SOFTWARE_START;
    adc1.Init.DataAlign = ADC_DATAALIGN_RIGHT;
    adc1.Init.NbrOfConversion = 1U;
    HAL_StatusTypeDef status = HAL_ADC_Init(&adc1);
    if (status == HAL_OK) status = HAL_ADCEx_Calibration_Start(&adc1);
    ready = (status == HAL_OK);
    selected = UINT8_MAX;
    return adc_status(status);
#endif
}

static driver_status_t convert(uint16_t *value)
{
    HAL_StatusTypeDef status = HAL_ADC_Start(&adc1);
    if (status != HAL_OK) {
        (void)HAL_ADC_Stop(&adc1);
        return adc_status(status);
    }
    status = HAL_ADC_PollForConversion(&adc1, 2U);
    uint16_t sample = 0U;
    if (status == HAL_OK) sample = (uint16_t)HAL_ADC_GetValue(&adc1);
    HAL_StatusTypeDef stopped = HAL_ADC_Stop(&adc1);
    if (status != HAL_OK) return adc_status(status);
    if (stopped != HAL_OK) return adc_status(stopped);
    *value = sample;
    return DRIVER_OK;
}

driver_status_t board_adc_read(uint8_t channel, uint16_t *value)
{
    if (value == NULL || channel > 1U) return DRIVER_INVALID_ARG;
    if (!ready) return DRIVER_NOT_READY;
    if (selected != channel) {
        ADC_ChannelConfTypeDef config = {0};
        config.Channel = channel == 0U ? ADC_CHANNEL_0 : ADC_CHANNEL_1;
        config.Rank = ADC_REGULAR_RANK_1;
        config.SamplingTime = ADC_SAMPLETIME_239CYCLES_5;
        selected = UINT8_MAX;
        HAL_StatusTypeDef status = HAL_ADC_ConfigChannel(&adc1, &config);
        if (status != HAL_OK) return adc_status(status);
        /* Descartar la primera conversion al cambiar de entrada. */
        uint16_t discard;
        driver_status_t result = convert(&discard);
        if (result != DRIVER_OK) return result;
        selected = channel;
    }
    return convert(value);
}
