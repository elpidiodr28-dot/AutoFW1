#include "app.h"
#include "mediciones_simuladas.h"
#include "autonode_build.h"
#include "temperatura.h"
#include "motor_config.h"
#include "led.h"
#include "uart.h"
#include "main.h"
#include "FreeRTOS.h"
#include "task.h"
#include "queue.h"
#include <stdio.h>
#include <string.h>

#define SAMPLE_PERIOD_MS 100U
#define LOG_QUEUE_LENGTH 4U
typedef enum { LOG_BOOT, LOG_SAMPLE } log_kind_t;
typedef struct {
    log_kind_t kind;
    mediciones_muestra_t sample;
    temperatura_muestra_t temperature;
    driver_status_t temperature_status;
    motor_pot_muestra_t motor;
    driver_status_t motor_status;
} log_event_t;
static QueueHandle_t log_queue;
static mediciones_muestra_t published;
volatile app_debug_t g_app_debug;
volatile uint32_t g_app_log_delay_ms;
volatile temperatura_muestra_t g_app_temperature = {UINT16_MAX, 0U, 0};
volatile driver_status_t g_app_temperature_status = DRIVER_NOT_READY;
volatile motor_pot_muestra_t g_app_motor = {.adc = UINT16_MAX, .applied_permille = UINT16_MAX,
    .output_status = DRIVER_NOT_READY};
volatile driver_status_t g_app_motor_status = DRIVER_NOT_READY;
volatile bool g_app_motor_enabled;
static motor_pot_muestra_t motor_sample;
static driver_status_t motor_status = DRIVER_NOT_READY;
#if AUTONODE_MOTOR_POT
static driver_status_t motor_init_status = DRIVER_NOT_READY;
#endif
static temperatura_muestra_t temperature;
static driver_status_t temperature_status = DRIVER_NOT_READY;
#if !AUTONODE_TEMP_SIMULADA
static driver_status_t temperature_init_status = DRIVER_NOT_READY;
#endif
volatile mediciones_valores_t g_app_simulated = {
    850, 1000U, true, true, MEDICIONES_ORIGEN_SIMULADO, MEDICIONES_ORIGEN_SIMULADO
};

static void require(bool success)
{
    if (!success) Error_Handler();
}

bool app_get_signals(mediciones_muestra_t *sample)
{
    if (sample == NULL) return false;
    taskENTER_CRITICAL();
    *sample = published;
    taskEXIT_CRITICAL();
    return true;
}

bool app_sim_set_temperature(int32_t value, bool valid)
{
#if !AUTONODE_TEMP_SIMULADA
    (void)value;
    (void)valid;
    return false;
#else
    if (value < SIM_TEMPERATURA_MIN_DC || value > SIM_TEMPERATURA_MAX_DC) return false;
    taskENTER_CRITICAL();
    g_app_simulated.temperatura_dc = (int16_t)value;
    g_app_simulated.temperatura_valida = valid;
    taskEXIT_CRITICAL();
    return true;
#endif
}

bool app_sim_set_rpm(uint32_t value, bool valid)
{
    if (value > SIM_RPM_MAX) return false;
    taskENTER_CRITICAL();
    g_app_simulated.rpm = value;
    g_app_simulated.rpm_valida = valid;
    taskEXIT_CRITICAL();
    return true;
}

static uint32_t ticks_ms(TickType_t ticks)
{
    return (uint32_t)((uint64_t)ticks * 1000U / configTICK_RATE_HZ);
}

void app_motor_set_enabled(bool enabled)
{
    taskENTER_CRITICAL();
    g_app_motor_enabled = enabled;
    taskEXIT_CRITICAL();
}

static bool signals_read(void *context, mediciones_valores_t *values)
{
    (void)context;
    int16_t previous_temperature = values->temperatura_dc;
    taskENTER_CRITICAL();
    *values = g_app_simulated;
    taskEXIT_CRITICAL();
    /* El origen describe la fuente, no es un control modificable de la simulacion. */
    values->temperatura_origen = MEDICIONES_ORIGEN_SIMULADO;
    values->rpm_origen = MEDICIONES_ORIGEN_SIMULADO;
    if (values->temperatura_dc < SIM_TEMPERATURA_MIN_DC ||
        values->temperatura_dc > SIM_TEMPERATURA_MAX_DC) values->temperatura_valida = false;
    if (values->rpm > SIM_RPM_MAX) values->rpm_valida = false;
#if !AUTONODE_TEMP_SIMULADA
    temperature = (temperatura_muestra_t){UINT16_MAX, 0U, 0};
    temperature_status = temperature_init_status == DRIVER_OK ?
        temperatura_sample(&temperature) : temperature_init_status;
    values->temperatura_origen = MEDICIONES_ORIGEN_REAL;
    values->temperatura_valida = (temperature_status == DRIVER_OK);
    values->temperatura_dc = values->temperatura_valida ? temperature.deci_c : previous_temperature;
#else
    (void)previous_temperature;
    temperature = (temperatura_muestra_t){UINT16_MAX, 0U, 0};
    temperature_status = DRIVER_NOT_CONFIGURED;
#endif
#if AUTONODE_MOTOR_POT
    bool enabled;
    taskENTER_CRITICAL();
    enabled = g_app_motor_enabled;
    taskEXIT_CRITICAL();
    motor_sample = (motor_pot_muestra_t){.adc = UINT16_MAX, .applied_permille = UINT16_MAX,
        .enabled = enabled, .output_status = DRIVER_NOT_READY};
    motor_status = motor_init_status == DRIVER_OK ?
        motor_pot_sample(enabled, &motor_sample) : motor_init_status;
#else
    motor_sample = (motor_pot_muestra_t){.adc = UINT16_MAX, .output_status = DRIVER_NOT_CONFIGURED};
    motor_status = DRIVER_NOT_CONFIGURED;
#endif
    return true;
}

static void enqueue_log(const log_event_t *event)
{
    if (xQueueSend(log_queue, event, 0) != pdTRUE) {
        taskENTER_CRITICAL();
        g_app_debug.log_dropped++;
        taskEXIT_CRITICAL();
    }
}

static const char *origin(mediciones_origen_t source)
{
    if (source == MEDICIONES_ORIGEN_SIMULADO) return "SIM";
    if (source == MEDICIONES_ORIGEN_REAL) return "REAL";
    return "UNK";
}

static void write_line(const char *line)
{
    if (uart_write((const uint8_t *)line, strlen(line), 50U) != DRIVER_OK) {
        taskENTER_CRITICAL();
        g_app_debug.uart_errors++;
        taskEXIT_CRITICAL();
    }
}

static void logger(void *argument)
{
    (void)argument;
    for (;;) {
        log_event_t event;
        if (xQueueReceive(log_queue, &event, portMAX_DELAY) != pdTRUE) continue;
        uint32_t delay = g_app_log_delay_ms;
        if (delay > 2000U) delay = 2000U;
        if (delay) vTaskDelay(pdMS_TO_TICKS(delay));
        char line[192];
        int length;
        if (event.kind == LOG_BOOT) {
            length = snprintf(line, sizeof(line),
                "BOOT MS=%lu AutoNode iniciado PERIOD_MS=100 LED_MS=500 TEMP=%s MOTOR=%s PWM_HZ=%lu\r\n",
                (unsigned long)ticks_ms(xTaskGetTickCount()),
                AUTONODE_TEMP_SIMULADA ? "SIM" : "NTC_PA0",
                AUTONODE_MOTOR_POT ? "PA1_PA10" : "OFF", (unsigned long)MOTOR_PWM_HZ);
        } else {
            const mediciones_muestra_t *sample = &event.sample;
            length = snprintf(line, sizeof(line),
                "DATA N=%lu MS=%lu TEMP_DC=%d TV=%u TS=%s RPM=%lu RV=%u RS=%s ADC=%u MV=%u TERR=%u POT=%u PWM_REQ=%u PWM=%u MEN=%u MERR=%u MOUTERR=%u\r\n",
                (unsigned long)sample->secuencia, (unsigned long)sample->actualizado_ms,
                (int)sample->valores.temperatura_dc, (unsigned)sample->valores.temperatura_valida,
                origin(sample->valores.temperatura_origen), (unsigned long)sample->valores.rpm,
                (unsigned)sample->valores.rpm_valida, origin(sample->valores.rpm_origen),
                (unsigned)event.temperature.adc, (unsigned)event.temperature.mv,
                (unsigned)event.temperature_status, (unsigned)event.motor.adc,
                (unsigned)event.motor.requested_permille, (unsigned)event.motor.applied_permille,
                (unsigned)event.motor.enabled, (unsigned)event.motor_status,
                (unsigned)event.motor.output_status);
        }
        if (length > 0 && (size_t)length < sizeof(line)) write_line(line);
        if (event.kind == LOG_SAMPLE && event.sample.secuencia % 10U == 0U) {
            app_debug_t debug;
            uint32_t min_heap = (uint32_t)xPortGetMinimumEverFreeHeapSize();
            uint32_t stack = (uint32_t)uxTaskGetStackHighWaterMark(NULL);
            taskENTER_CRITICAL();
            g_app_debug.min_heap_bytes = min_heap;
            g_app_debug.logger_stack_words = stack;
            debug = g_app_debug;
            taskEXIT_CRITICAL();
            length = snprintf(line, sizeof(line),
                "HEALTH MS=%lu DROP=%lu TXERR=%lu LATE=%lu MISS=%lu HEAP=%lu STK=%lu,%lu,%lu\r\n",
                (unsigned long)event.sample.actualizado_ms, (unsigned long)debug.log_dropped,
                (unsigned long)debug.uart_errors, (unsigned long)debug.max_lateness_ms,
                (unsigned long)debug.overruns, (unsigned long)debug.min_heap_bytes,
                (unsigned long)debug.signal_stack_words, (unsigned long)debug.logger_stack_words,
                (unsigned long)debug.led_stack_words);
            if (length > 0 && (size_t)length < sizeof(line)) write_line(line);
        }
    }
}

static void signals_task(void *argument)
{
    (void)argument;
    mediciones_t dev;
#if !AUTONODE_TEMP_SIMULADA
    /* Una inicializacion fallida se publica como invalidez; el registro sigue. */
    temperature_init_status = temperatura_init();
#endif
#if AUTONODE_MOTOR_POT
    motor_init_status = motor_pot_init();
#endif
    require(mediciones_init(&dev, signals_read, NULL));
    TickType_t last = xTaskGetTickCount();
    for (;;) {
        uint32_t late_ms = ticks_ms((TickType_t)(xTaskGetTickCount() - last));
        /* Una fuente fallida publica invalidez; no detiene la adquisicion. */
        (void)mediciones_actualizar(&dev, ticks_ms(xTaskGetTickCount()));
        log_event_t event = {0};
        event.kind = LOG_SAMPLE;
        require(mediciones_obtener(&dev, &event.sample));
        event.temperature = temperature;
        event.temperature_status = temperature_status;
        event.motor = motor_sample;
        event.motor_status = motor_status;
        taskENTER_CRITICAL();
        published = event.sample;
        g_app_temperature = event.temperature;
        g_app_temperature_status = event.temperature_status;
        g_app_motor = event.motor;
        g_app_motor_status = event.motor_status;
        g_app_debug.samples = event.sample.secuencia;
        if (late_ms > g_app_debug.max_lateness_ms) g_app_debug.max_lateness_ms = late_ms;
        taskEXIT_CRITICAL();
        enqueue_log(&event);
        UBaseType_t stack = uxTaskGetStackHighWaterMark(NULL);
        taskENTER_CRITICAL();
        g_app_debug.signal_stack_words = (uint32_t)stack;
        if ((TickType_t)(xTaskGetTickCount() - last) >= pdMS_TO_TICKS(SAMPLE_PERIOD_MS))
            g_app_debug.overruns++;
        taskEXIT_CRITICAL();
        vTaskDelayUntil(&last, pdMS_TO_TICKS(SAMPLE_PERIOD_MS));
    }
}

static void heartbeat(void *argument)
{
    (void)argument;
    TickType_t last = xTaskGetTickCount();
    for (;;) {
        require(led_toggle() == DRIVER_OK);
        UBaseType_t stack = uxTaskGetStackHighWaterMark(NULL);
        taskENTER_CRITICAL();
        g_app_debug.led_stack_words = (uint32_t)stack;
        taskEXIT_CRITICAL();
        vTaskDelayUntil(&last, pdMS_TO_TICKS(500U));
    }
}

void app_init(void)
{
    require(led_init() == DRIVER_OK);
    require(uart_init() == DRIVER_OK);
    log_queue = xQueueCreate(LOG_QUEUE_LENGTH, sizeof(log_event_t));
    require(log_queue != NULL);
    const log_event_t boot = {0}; /* LOG_BOOT = 0. */
    require(xQueueSend(log_queue, &boot, 0) == pdTRUE);
    require(xTaskCreate(logger, "registro", 512U, NULL, tskIDLE_PRIORITY + 1U, NULL) == pdPASS);
    require(xTaskCreate(signals_task, "senales", 256U, NULL, tskIDLE_PRIORITY + 3U, NULL) == pdPASS);
    require(xTaskCreate(heartbeat, "heartbeat", 128U, NULL, tskIDLE_PRIORITY + 1U, NULL) == pdPASS);
}
