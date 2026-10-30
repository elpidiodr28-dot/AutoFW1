#include "port_uart.h"
#include "main.h"
#include <limits.h>

static UART_HandleTypeDef uart2;

driver_status_t port_uart_init(void)
{
    GPIO_InitTypeDef gpio = {0};
    __HAL_RCC_GPIOA_CLK_ENABLE();
    __HAL_RCC_USART2_CLK_ENABLE();
    gpio.Pin = GPIO_PIN_2;
    gpio.Mode = GPIO_MODE_AF_PP;
    gpio.Speed = GPIO_SPEED_FREQ_HIGH;
    HAL_GPIO_Init(GPIOA, &gpio);
    gpio.Pin = GPIO_PIN_3;
    gpio.Mode = GPIO_MODE_INPUT;
    gpio.Pull = GPIO_PULLUP;
    HAL_GPIO_Init(GPIOA, &gpio);
    uart2.Instance = USART2;
    uart2.Init.BaudRate = 115200U;
    uart2.Init.WordLength = UART_WORDLENGTH_8B;
    uart2.Init.StopBits = UART_STOPBITS_1;
    uart2.Init.Parity = UART_PARITY_NONE;
    uart2.Init.Mode = UART_MODE_TX_RX;
    uart2.Init.HwFlowCtl = UART_HWCONTROL_NONE;
    return HAL_UART_Init(&uart2) == HAL_OK ? DRIVER_OK : DRIVER_IO_ERROR;
}

driver_status_t port_uart_write(const uint8_t *data, size_t length, uint32_t timeout_ms)
{
    if (data == NULL || length == 0U || length > UINT16_MAX ||
        timeout_ms == 0U || timeout_ms > 1000U) return DRIVER_INVALID_ARG;
    HAL_StatusTypeDef result = HAL_UART_Transmit(&uart2, (uint8_t *)data,
                                                (uint16_t)length, timeout_ms);
    if (result == HAL_OK) return DRIVER_OK;
    return result == HAL_TIMEOUT ? DRIVER_TIMEOUT : DRIVER_IO_ERROR;
}
