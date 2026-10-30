#ifndef APP_H
#define APP_H
#include "mediciones.h"
#include "temperatura.h"
#include "motor_pot.h"

void app_init(void);
/* Uso desde tareas, no ISR. Copia coherente; antes de la primera muestra es invalida. */
bool app_get_signals(mediciones_muestra_t *sample);
/* El setter de temperatura devuelve false si se compila con NTC real. */
bool app_sim_set_temperature(int32_t temperature_dc, bool valid);
bool app_sim_set_rpm(uint32_t rpm, bool valid);
/* Cambio aplicado por la tarea de senales en el siguiente ciclo. */
void app_motor_set_enabled(bool enabled);

typedef struct {
    uint32_t samples, log_dropped, uart_errors, max_lateness_ms, overruns;
    uint32_t min_heap_bytes, signal_stack_words, logger_stack_words, led_stack_words;
} app_debug_t;
extern volatile app_debug_t g_app_debug;
/* Observacion desde el depurador. Antes de consumir grados, comprobar status. */
extern volatile temperatura_muestra_t g_app_temperature;
extern volatile driver_status_t g_app_temperature_status;
/* PWM: 0..1000 equivale a 0..100%. No son RPM medidas. */
extern volatile motor_pot_muestra_t g_app_motor;
extern volatile driver_status_t g_app_motor_status;
extern volatile bool g_app_motor_enabled; /* false al arrancar. */
/* Controles de banco: editar con el micro detenido. Defaults 850/1000, validos.
 * En hardware solo RPM; con AUTONODE_TEMP_SIMULADA=1 tambien temperatura. */
extern volatile mediciones_valores_t g_app_simulated;
/* 0 normal; 500 simula registro lento. Se limita internamente a 2000 ms. */
extern volatile uint32_t g_app_log_delay_ms;
#endif
