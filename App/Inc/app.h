#ifndef APP_H
#define APP_H
#include "mediciones.h"
#include "temperatura.h"
#include "motor_pot.h"
#include "dtc.h"
#include "comunicaciones.h"
#include "persistencia.h"

void app_init(void);
/* Internal producers: copy into the nonblocking logger queue. */
void app_log_can_metrics(const app_can_metrics_t *metrics);
void app_log_can_reply(const can_frame_t *frame,uint32_t now_ms);
void app_log_persist(const persist_metrics_t *metrics);
void app_diagnosis_wake(void);
/* Accepted for the next boot, not applied to the live DTC object. */
bool app_config_request_save(const app_config_t *config,uint32_t request_id);
extern volatile app_config_t g_app_config_active,g_app_config_candidate,g_app_config_next;
extern volatile bool g_app_config_save_requested;
/* Uso desde tareas, no ISR. Copia coherente; antes de la primera muestra es invalida. */
bool app_get_signals(mediciones_muestra_t *sample);
/* El setter de temperatura devuelve false si se compila con NTC real. */
bool app_sim_set_temperature(int32_t temperature_dc, bool valid);
bool app_sim_set_rpm(uint32_t rpm, bool valid);
/* Cambio aplicado por la tarea de senales en el siguiente ciclo. */
void app_motor_set_enabled(bool enabled);

typedef struct {
    dtc_status_t status;
    uint32_t updated_ms;
    uint32_t clear_processed;
    uint32_t last_clear_request;
    bool ready;
} app_dtc_snapshot_t;

/* Task context only. true means queued, not processed or persisted.
 * Correlate completion with clear_processed/last_clear_request or UART CLEARED.
 */
bool app_dtc_request_clear(uint32_t request_id);
bool app_get_dtc(app_dtc_snapshot_t *snapshot);
extern volatile app_dtc_snapshot_t g_app_dtc;
/* Bench control: set true while stopped, then resume. The task queues ID=0.
 * Do not call RTOS functions from GDB while the scheduler is stopped.
 */
extern volatile bool g_app_dtc_clear_requested;

typedef struct {
    uint32_t samples, log_dropped, uart_errors, max_lateness_ms, overruns;
    uint32_t min_heap_bytes, signal_stack_words, logger_stack_words, led_stack_words;
    uint32_t dtc_stack_words, dtc_clear_rejected;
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
