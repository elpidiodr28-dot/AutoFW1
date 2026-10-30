#include "port_motor.h"
#include "motor_pwm.h"
#include "motor_config.h"
#include "main.h"
#include "autonode_build.h"

static TIM_HandleTypeDef timer1;
static motor_pwm_plan_t pwm;
static bool ready;
driver_status_t port_motor_init(void)
{
    ready = false;
#if AUTONODE_WOKWI
    return DRIVER_NOT_CONFIGURED;
#else
    GPIO_InitTypeDef gpio = {0};
    __HAL_RCC_GPIOA_CLK_ENABLE();
    HAL_GPIO_WritePin(GPIOA, GPIO_PIN_10, GPIO_PIN_RESET);
    gpio.Pin = GPIO_PIN_10;
    gpio.Mode = GPIO_MODE_OUTPUT_PP;
    gpio.Pull = GPIO_NOPULL;
    gpio.Speed = GPIO_SPEED_FREQ_LOW;
    HAL_GPIO_Init(GPIOA, &gpio);
    __HAL_RCC_TIM1_CLK_ENABLE();
    RCC_ClkInitTypeDef clock;
    uint32_t latency;
    HAL_RCC_GetClockConfig(&clock, &latency);
    uint32_t clock_hz = HAL_RCC_GetPCLK2Freq();
    if (clock.APB2CLKDivider != RCC_HCLK_DIV1) clock_hz *= 2U;
    driver_status_t status = motor_pwm_calcular(clock_hz, MOTOR_PWM_HZ, &pwm);
    if (status != DRIVER_OK) return status;
    timer1.Instance = TIM1;
    timer1.Init.Prescaler = pwm.prescaler;
    timer1.Init.CounterMode = TIM_COUNTERMODE_UP;
    timer1.Init.Period = pwm.autoreload;
    timer1.Init.ClockDivision = TIM_CLOCKDIVISION_DIV1;
    timer1.Init.RepetitionCounter = 0U;
    timer1.Init.AutoReloadPreload = TIM_AUTORELOAD_PRELOAD_ENABLE;
    if (HAL_TIM_PWM_Init(&timer1) != HAL_OK) return DRIVER_IO_ERROR;
    TIM_OC_InitTypeDef channel = {0};
    channel.OCMode = TIM_OCMODE_PWM1;
    channel.Pulse = 0U;
    channel.OCPolarity = TIM_OCPOLARITY_HIGH;
    channel.OCNPolarity = TIM_OCNPOLARITY_HIGH;
    channel.OCFastMode = TIM_OCFAST_DISABLE;
    channel.OCIdleState = TIM_OCIDLESTATE_RESET;
    channel.OCNIdleState = TIM_OCNIDLESTATE_RESET;
    if (HAL_TIM_PWM_ConfigChannel(&timer1, &channel, TIM_CHANNEL_3) != HAL_OK)
        return DRIVER_IO_ERROR;
    /* Mantener PWM a su ultimo valor al detener CPU: congelar TIM1 podria
     * dejar la salida fija en alto en mitad de un pulso. */
    __HAL_DBGMCU_UNFREEZE_TIM1();
    if (HAL_TIM_PWM_Start(&timer1, TIM_CHANNEL_3) != HAL_OK) return DRIVER_IO_ERROR;
    gpio.Mode = GPIO_MODE_AF_PP;
    HAL_GPIO_Init(GPIOA, &gpio);
    ready = true;
    return DRIVER_OK;
#endif
}
driver_status_t port_motor_set_duty(uint16_t permille)
{
    if (permille > 1000U) return DRIVER_INVALID_ARG;
    if (!ready) return DRIVER_NOT_READY;
    uint16_t compare;
    driver_status_t status = motor_pwm_compare(&pwm, permille, &compare);
    if (status != DRIVER_OK) return status;
    /* CCR tiene preload: cambia al siguiente periodo sin reiniciar el contador. */
    __HAL_TIM_SET_COMPARE(&timer1, TIM_CHANNEL_3, compare);
    return DRIVER_OK;
}
driver_status_t port_motor_stop(void)
{
    return port_motor_set_duty(0U);
}
