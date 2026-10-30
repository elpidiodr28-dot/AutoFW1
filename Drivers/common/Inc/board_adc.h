#ifndef BOARD_ADC_H
#define BOARD_ADC_H
#include "driver_status.h"

/* ADC1 compartido por PA0 (NTC) y PA1 (potenciometro).
 * Unico propietario: tarea senales. No usar desde otras tareas ni ISR.
 */
driver_status_t board_adc_init(void);
driver_status_t board_adc_read(uint8_t channel, uint16_t *value);
#endif
