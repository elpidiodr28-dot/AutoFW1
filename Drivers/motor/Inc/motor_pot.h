#ifndef MOTOR_POT_H
#define MOTOR_POT_H
#include "driver_status.h"
typedef struct {
    uint16_t adc; /* UINT16_MAX si la adquisicion no se completo. */
    uint16_t requested_permille;
    uint16_t applied_permille; /* UINT16_MAX si no se pudo confirmar la orden de salida. */
    bool enabled;
    driver_status_t output_status;
} motor_pot_muestra_t;
/* Unica tarea propietaria: senales. Control abierto de PWM; no mide RPM. */
driver_status_t motor_pot_init(void);
driver_status_t motor_pot_sample(bool enabled, motor_pot_muestra_t *sample);
driver_status_t motor_pot_convertir_adc(uint16_t adc, uint16_t *permille);
#endif
