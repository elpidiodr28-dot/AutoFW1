#ifndef TEMPERATURA_H
#define TEMPERATURA_H
#include "driver_status.h"
typedef struct {
    uint16_t adc; /* 0..4095; UINT16_MAX si no se completo la adquisicion. */
    uint16_t mv;  /* Aproximados, segun VDDA configurada. */
    int16_t deci_c; /* Utilizable solo si temperatura_sample devuelve DRIVER_OK. */
} temperatura_muestra_t;

/* Un solo propietario: tarea de senales. No llamar desde ISR. */
driver_status_t temperatura_init(void);
driver_status_t temperatura_read(int16_t *deci_c);
driver_status_t temperatura_sample(temperatura_muestra_t *sample);
/* Conversion pura; no modifica la salida ante un error. */
driver_status_t temperatura_convertir_adc(uint16_t adc, int16_t *deci_c);
#endif
