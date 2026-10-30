#include "motor_pwm.h"

driver_status_t motor_pwm_calcular(uint32_t clock_hz, uint32_t frequency_hz, motor_pwm_plan_t *plan)
{
    if (plan == NULL || clock_hz == 0U || frequency_hz == 0U) return DRIVER_INVALID_ARG;
    /* Reservar CCR=ARR+1 para representar tambien el 100% en 16 bits. */
    uint64_t divider = ((uint64_t)clock_hz + (uint64_t)frequency_hz * 65535U - 1U) /
        ((uint64_t)frequency_hz * 65535U);
    if (divider == 0U) divider = 1U;
    if (divider > 65536U) return DRIVER_INVALID_ARG;
    uint64_t denominator = divider * frequency_hz;
    uint64_t counts = ((uint64_t)clock_hz + denominator / 2U) / denominator;
    if (counts < 2U || counts > 65535U) return DRIVER_INVALID_ARG;
    uint64_t cycles = counts * divider;
    *plan = (motor_pwm_plan_t){(uint16_t)(divider - 1U), (uint16_t)(counts - 1U),
        (uint32_t)(((uint64_t)clock_hz + cycles / 2U) / cycles)};
    return DRIVER_OK;
}

driver_status_t motor_pwm_compare(const motor_pwm_plan_t *plan, uint16_t permille, uint16_t *compare)
{
    if (plan == NULL || compare == NULL || permille > 1000U || plan->autoreload == UINT16_MAX)
        return DRIVER_INVALID_ARG;
    *compare = (uint16_t)((((uint32_t)plan->autoreload + 1U) * permille + 500U) / 1000U);
    return DRIVER_OK;
}
