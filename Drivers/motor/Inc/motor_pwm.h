#ifndef MOTOR_PWM_H
#define MOTOR_PWM_H
#include "driver_status.h"
typedef struct {
    uint16_t prescaler, autoreload;
    uint32_t frequency_hz; /* Calculada, no medida. */
} motor_pwm_plan_t;
driver_status_t motor_pwm_calcular(uint32_t clock_hz, uint32_t frequency_hz, motor_pwm_plan_t *plan);
driver_status_t motor_pwm_compare(const motor_pwm_plan_t *plan, uint16_t permille, uint16_t *compare);
#endif
