#include <assert.h>
#include <stdio.h>
#include "motor_pot.h"
#include "motor_pwm.h"
#include "motor.h"

extern driver_status_t fake_motor_init_status, fake_motor_write_status, fake_motor_stop_status;
extern driver_status_t fake_motor_adc_status, fake_motor_adc_init_status;
extern uint16_t fake_motor_adc, fake_motor_duty;
extern unsigned fake_motor_reads, fake_motor_fail_at, fake_motor_stops;

int main(void)
{
    motor_pot_muestra_t sample;
    motor_pwm_plan_t pwm;
    uint16_t duty = 123U, compare;
    assert(motor_pot_sample(true, NULL) == DRIVER_INVALID_ARG);
    assert(motor_pot_sample(true, &sample) == DRIVER_NOT_READY && sample.adc == UINT16_MAX);
    assert(motor_pot_convertir_adc(0U, NULL) == DRIVER_INVALID_ARG);
    assert(motor_pot_convertir_adc(4096U, &duty) == DRIVER_INVALID_ARG && duty == 123U);
    uint16_t previous = 0U;
    for (unsigned adc = 0U; adc <= 4095U; ++adc) {
        assert(motor_pot_convertir_adc((uint16_t)adc, &duty) == DRIVER_OK);
        assert(duty >= previous && duty <= 1000U);
        previous = duty;
    }
    assert(motor_pot_convertir_adc(32U, &duty) == DRIVER_OK && duty == 0U);
    assert(motor_pot_convertir_adc(2048U, &duty) == DRIVER_OK && duty == 500U);
    assert(motor_pot_convertir_adc(4063U, &duty) == DRIVER_OK && duty == 1000U);
    assert(motor_pwm_calcular(8000000U, 20000U, &pwm) == DRIVER_OK);
    assert(pwm.prescaler == 0U && pwm.autoreload == 399U && pwm.frequency_hz == 20000U);
    assert(motor_pwm_compare(&pwm, 0U, &compare) == DRIVER_OK && compare == 0U);
    assert(motor_pwm_compare(&pwm, 500U, &compare) == DRIVER_OK && compare == 200U);
    assert(motor_pwm_compare(&pwm, 1000U, &compare) == DRIVER_OK && compare == 400U);
    assert(motor_pwm_compare(&pwm, 1001U, &compare) == DRIVER_INVALID_ARG);
    assert(motor_pwm_compare(NULL, 100U, &compare) == DRIVER_INVALID_ARG);
    assert(motor_pwm_compare(&pwm, 100U, NULL) == DRIVER_INVALID_ARG);
    assert(motor_pwm_calcular(72000000U, 20000U, &pwm) == DRIVER_OK);
    assert(pwm.autoreload == 3599U && pwm.frequency_hz == 20000U);
    assert(motor_pwm_calcular(8000000U, 1000U, &pwm) == DRIVER_OK && pwm.autoreload == 7999U);
    assert(motor_pwm_calcular(0U, 20000U, &pwm) == DRIVER_INVALID_ARG);
    assert(motor_pwm_calcular(8000000U, 0U, &pwm) == DRIVER_INVALID_ARG);
    assert(motor_pwm_calcular(8000000U, 20000U, NULL) == DRIVER_INVALID_ARG);
    assert(motor_pwm_calcular(100U, 20000U, &pwm) == DRIVER_INVALID_ARG);
    fake_motor_init_status = DRIVER_OK;
    assert(motor_pot_init() == DRIVER_OK);
    assert(motor_pot_sample(false, &sample) == DRIVER_OK);
    assert(sample.adc == 2048U && sample.requested_permille == 500U);
    assert(!sample.enabled && sample.applied_permille == 0U && fake_motor_duty == 0U);
    assert(fake_motor_reads == 8U);
    assert(motor_pot_sample(true, &sample) == DRIVER_OK && fake_motor_duty == 500U);
    fake_motor_adc = 0U;
    assert(motor_pot_sample(true, &sample) == DRIVER_OK && fake_motor_duty == 0U);
    fake_motor_adc = 4095U;
    assert(motor_pot_sample(true, &sample) == DRIVER_OK && fake_motor_duty == 1000U);
    fake_motor_fail_at = fake_motor_reads + 3U;
    assert(motor_pot_sample(true, &sample) == DRIVER_TIMEOUT && sample.adc == UINT16_MAX);
    assert(sample.applied_permille == 0U && fake_motor_duty == 0U);
    fake_motor_adc = 2048U;
    assert(motor_pot_sample(true, &sample) == DRIVER_OK && fake_motor_duty == 500U);
    fake_motor_adc_status = DRIVER_IO_ERROR;
    assert(motor_pot_sample(true, &sample) == DRIVER_IO_ERROR && fake_motor_duty == 0U);
    fake_motor_adc_status = DRIVER_OK;
    fake_motor_write_status = DRIVER_IO_ERROR;
    assert(motor_pot_sample(true, &sample) == DRIVER_IO_ERROR);
    assert(sample.output_status == DRIVER_IO_ERROR && sample.applied_permille == 0U);
    fake_motor_stop_status = DRIVER_IO_ERROR;
    assert(motor_pot_sample(true, &sample) == DRIVER_IO_ERROR && sample.applied_permille == UINT16_MAX);
    fake_motor_init_status = DRIVER_IO_ERROR;
    assert(motor_pot_init() == DRIVER_IO_ERROR);
    assert(motor_pot_sample(true, &sample) == DRIVER_NOT_READY);
    puts("PASS: potenciometro, PWM fijo, habilitacion, extremos, errores y recuperacion");
    return 0;
}
