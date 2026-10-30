#include <assert.h>
#include <stdio.h>
#include "main.h"
#include "board_adc.h"
#include "port_temperatura.h"
#include "port_motor_pot.h"

static unsigned calibrations, starts, stops, configurations;
static uint32_t selected_channel;
static bool discard;
static HAL_StatusTypeDef poll_status = HAL_OK, config_status = HAL_OK;

void HAL_GPIO_Init(void *port, GPIO_InitTypeDef *gpio)
{
    assert(port == GPIOA && gpio->Pin == (GPIO_PIN_0 | GPIO_PIN_1));
    assert(gpio->Mode == GPIO_MODE_ANALOG && gpio->Pull == GPIO_NOPULL);
}
HAL_StatusTypeDef HAL_RCCEx_PeriphCLKConfig(RCC_PeriphCLKInitTypeDef *clock)
{
    assert(clock->PeriphClockSelection == RCC_PERIPHCLK_ADC);
    assert(clock->AdcClockSelection == RCC_ADCPCLK2_DIV6);
    return HAL_OK;
}
HAL_StatusTypeDef HAL_ADC_Init(ADC_HandleTypeDef *adc)
{
    assert(adc->Instance == ADC1 && adc->Init.ScanConvMode == ADC_SCAN_DISABLE);
    assert(adc->Init.NbrOfConversion == 1U);
    return HAL_OK;
}
HAL_StatusTypeDef HAL_ADCEx_Calibration_Start(ADC_HandleTypeDef *adc)
{
    (void)adc;
    ++calibrations;
    return HAL_OK;
}
HAL_StatusTypeDef HAL_ADC_ConfigChannel(ADC_HandleTypeDef *adc, ADC_ChannelConfTypeDef *channel)
{
    (void)adc;
    assert(channel->Rank == ADC_REGULAR_RANK_1 && channel->SamplingTime == ADC_SAMPLETIME_239CYCLES_5);
    ++configurations;
    selected_channel = channel->Channel;
    discard = true;
    return config_status;
}
HAL_StatusTypeDef HAL_ADC_Start(ADC_HandleTypeDef *adc) { (void)adc; ++starts; return HAL_OK; }
HAL_StatusTypeDef HAL_ADC_PollForConversion(ADC_HandleTypeDef *adc, uint32_t timeout)
{
    (void)adc;
    assert(timeout == 2U);
    return poll_status;
}
uint32_t HAL_ADC_GetValue(ADC_HandleTypeDef *adc)
{
    (void)adc;
    if (discard) { discard = false; return 4095U; } /* Carga del canal anterior. */
    return selected_channel == ADC_CHANNEL_0 ? 1855U : 3000U;
}
HAL_StatusTypeDef HAL_ADC_Stop(ADC_HandleTypeDef *adc) { (void)adc; ++stops; return HAL_OK; }

int main(void)
{
    uint16_t value = 123U;
    assert(board_adc_read(0U, NULL) == DRIVER_INVALID_ARG);
    assert(board_adc_read(2U, &value) == DRIVER_INVALID_ARG);
    assert(board_adc_read(0U, &value) == DRIVER_NOT_READY && value == 123U);
    assert(port_temperatura_init() == DRIVER_OK);
    assert(port_motor_pot_init() == DRIVER_OK);
    assert(calibrations == 1U); /* ADC1 inicializado una sola vez. */
    assert(port_temperatura_read_adc(&value) == DRIVER_OK && value == 1855U);
    assert(starts == 2U && stops == 2U && configurations == 1U);
    assert(port_temperatura_read_adc(&value) == DRIVER_OK && value == 1855U);
    assert(starts == 3U && configurations == 1U);
    assert(port_motor_pot_read_adc(&value) == DRIVER_OK && value == 3000U);
    assert(starts == 5U && configurations == 2U);
    assert(port_temperatura_read_adc(&value) == DRIVER_OK && value == 1855U);
    poll_status = HAL_TIMEOUT;
    value = 123U;
    assert(port_motor_pot_read_adc(&value) == DRIVER_TIMEOUT && value == 123U);
    assert(stops == starts); /* Se detiene tambien tras timeout. */
    poll_status = HAL_OK;
    assert(port_motor_pot_read_adc(&value) == DRIVER_OK && value == 3000U);
    config_status = HAL_ERROR;
    value = 123U;
    assert(port_temperatura_read_adc(&value) == DRIVER_IO_ERROR && value == 123U);
    config_status = HAL_OK;
    assert(port_motor_pot_read_adc(&value) == DRIVER_OK && value == 3000U);
    assert(port_temperatura_read_adc(&value) == DRIVER_OK && value == 1855U);
    assert(calibrations == 1U && starts == stops);
    puts("PASS: ADC compartido PA0/PA1, descarte al cambiar canal, timeout y recuperacion");
    return 0;
}
