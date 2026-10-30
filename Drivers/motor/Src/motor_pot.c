#include "motor_pot.h"
#include "motor_config.h"
#include "port_motor_pot.h"
#include "motor.h"

static bool ready;

driver_status_t motor_pot_convertir_adc(uint16_t adc, uint16_t *permille)
{
    if (permille == NULL || adc > MOTOR_POT_ADC_MAX) return DRIVER_INVALID_ARG;
    if (adc <= MOTOR_POT_ADC_MARGEN) { *permille = 0U; return DRIVER_OK; }
    if (adc >= MOTOR_POT_ADC_MAX - MOTOR_POT_ADC_MARGEN) { *permille = 1000U; return DRIVER_OK; }
    uint32_t span = MOTOR_POT_ADC_MAX - 2U * MOTOR_POT_ADC_MARGEN;
    *permille = (uint16_t)(((uint32_t)(adc - MOTOR_POT_ADC_MARGEN) * 1000U + span / 2U) / span);
    return DRIVER_OK;
}

driver_status_t motor_pot_init(void)
{
    ready = false;
    driver_status_t status = motor_init();
    if (status == DRIVER_OK) status = port_motor_pot_init();
    if (status != DRIVER_OK) { (void)motor_stop(); return status; }
    ready = true;
    return DRIVER_OK;
}

static driver_status_t failed(motor_pot_muestra_t *sample, driver_status_t cause)
{
    sample->output_status = motor_stop();
    sample->applied_permille = sample->output_status == DRIVER_OK ? 0U : UINT16_MAX;
    return cause;
}

driver_status_t motor_pot_sample(bool enabled, motor_pot_muestra_t *sample)
{
    if (sample == NULL) return DRIVER_INVALID_ARG;
    *sample = (motor_pot_muestra_t){UINT16_MAX, 0U, UINT16_MAX, enabled, DRIVER_NOT_READY};
    if (!ready) return DRIVER_NOT_READY;
    uint32_t sum = 0U;
    for (unsigned i = 0U; i < MOTOR_POT_PROMEDIO; ++i) {
        uint16_t adc;
        driver_status_t status = port_motor_pot_read_adc(&adc);
        if (status != DRIVER_OK) return failed(sample, status);
        if (adc > MOTOR_POT_ADC_MAX) return failed(sample, DRIVER_IO_ERROR);
        sum += adc;
    }
    sample->adc = (uint16_t)((sum + MOTOR_POT_PROMEDIO / 2U) / MOTOR_POT_PROMEDIO);
    driver_status_t status = motor_pot_convertir_adc(sample->adc, &sample->requested_permille);
    if (status != DRIVER_OK) return failed(sample, status);
    uint16_t applied = enabled ? sample->requested_permille : 0U;
    status = motor_set_duty(applied);
    sample->output_status = status;
    if (status != DRIVER_OK) {
        driver_status_t stopped = motor_stop();
        sample->applied_permille = stopped == DRIVER_OK ? 0U : UINT16_MAX;
        return status;
    }
    sample->applied_permille = applied;
    return DRIVER_OK;
}
