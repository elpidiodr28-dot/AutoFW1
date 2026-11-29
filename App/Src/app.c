#include "app.h"
#include "app_clock.h"
#include "app_watchdog.h"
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
#define DTC_CLEAR_QUEUE_LENGTH 4U
#define DTC_PERIOD_MS 100U
typedef enum { LOG_BOOT, LOG_SAMPLE, LOG_DTC, LOG_CAN, LOG_CAN_REPLY, LOG_PERSIST, LOG_WATCHDOG } log_kind_t;
typedef struct {
    log_kind_t kind;
    mediciones_muestra_t sample;
    temperatura_muestra_t temperature;
    driver_status_t temperature_status;
    motor_pot_muestra_t motor;
    driver_status_t motor_status;
    app_dtc_snapshot_t dtc;
    uint32_t dtc_event;
    union {
        app_can_metrics_t metrics;
        can_frame_t frame;
        persist_metrics_t persist;
        struct {
            app_watchdog_event_t event;
            uint32_t now_ms, missing_mask;
            driver_status_t status;
        } watchdog;
    } can;
    uint32_t can_ms;
} log_event_t;
static QueueHandle_t log_queue;
static QueueHandle_t dtc_clear_queue;
typedef struct {uint32_t id;bool config_save;app_config_t config;} local_command_t;
static TaskHandle_t diagnosis_handle;
static persist_image_t boot_image;
volatile app_config_t g_app_config_active,g_app_config_candidate,g_app_config_next;
volatile bool g_app_config_save_requested;
static mediciones_muestra_t published;
volatile app_debug_t g_app_debug;
volatile app_dtc_snapshot_t g_app_dtc;
volatile bool g_app_dtc_clear_requested;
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

bool app_get_dtc(app_dtc_snapshot_t *snapshot)
{
    if (snapshot == NULL) return false;
    taskENTER_CRITICAL();
    *snapshot = g_app_dtc;
    taskEXIT_CRITICAL();
    return true;
}

bool app_dtc_request_clear(uint32_t request_id)
{
    if (dtc_clear_queue == NULL) return false;
    local_command_t command={0};command.id=request_id;
    if (xQueueSend(dtc_clear_queue, &command, 0) == pdTRUE){app_diagnosis_wake();return true;}
    taskENTER_CRITICAL();
    g_app_debug.dtc_clear_rejected++;
    taskEXIT_CRITICAL();
    return false;
}

void app_diagnosis_wake(void){if(diagnosis_handle)(void)xTaskNotifyGive(diagnosis_handle);}
bool app_config_request_save(const app_config_t *config,uint32_t request_id)
{
    if(!dtc_clear_queue || !app_config_valid(config))return false;
    local_command_t command={0};command.id=request_id;command.config_save=true;command.config=*config;
    if(xQueueSend(dtc_clear_queue,&command,0)!=pdTRUE){persistencia_note_rejected();return false;}
    app_diagnosis_wake();return true;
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

void app_log_can_metrics(const app_can_metrics_t *metrics)
{
    if(!metrics)return;
    log_event_t event={0};event.kind=LOG_CAN;event.can.metrics=*metrics;enqueue_log(&event);
}
void app_log_can_reply(const can_frame_t *frame,uint32_t now_ms)
{
    if(!frame)return;
    log_event_t event={0};event.kind=LOG_CAN_REPLY;event.can.frame=*frame;event.can_ms=now_ms;enqueue_log(&event);
}
void app_log_persist(const persist_metrics_t *metrics)
{
    if(!metrics)return;
    log_event_t event={0};event.kind=LOG_PERSIST;event.can.persist=*metrics;enqueue_log(&event);
}

void app_log_watchdog(app_watchdog_event_t kind, uint32_t now_ms,
                      uint32_t missing_mask, driver_status_t status)
{
    log_event_t event = {0};
    event.kind = LOG_WATCHDOG;
    event.can.watchdog.event = kind;
    event.can.watchdog.now_ms = now_ms;
    event.can.watchdog.missing_mask = missing_mask;
    event.can.watchdog.status = status;
    enqueue_log(&event);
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
        char line[320];
        int length;
        if (event.kind == LOG_BOOT) {
            const watchdog_reset_t reset = app_watchdog_boot_reset();
            length = snprintf(line, sizeof(line),
                "BOOT MS=%lu AutoNode iniciado PERIOD_MS=100 LED_MS=500 TEMP=%s MOTOR=%s PWM_HZ=%lu RESET=%s RESET_FLAGS=%08lX\r\n",
                (unsigned long)app_clock_ms(),
                AUTONODE_TEMP_SIMULADA ? "SIM" : "NTC_PA0",
                AUTONODE_MOTOR_POT ? "PA1_PA10" : "OFF", (unsigned long)MOTOR_PWM_HZ,
                reset.independent_watchdog ? "IWDG" : reset.flags ? "OTHER" : "UNKNOWN",
                (unsigned long)reset.flags);
        } else if (event.kind == LOG_WATCHDOG) {
            static const char *const names[] = {
                "ARMED", "INJECTED", "STALLED", "START_FAILED", "REFRESH_FAILED"
            };
            length = snprintf(line, sizeof(line), "WATCHDOG MS=%lu EVENT=%s MISSING=0x%02lX STATUS=%u\r\n",
                (unsigned long)event.can.watchdog.now_ms, names[event.can.watchdog.event],
                (unsigned long)event.can.watchdog.missing_mask, (unsigned)event.can.watchdog.status);
        } else if(event.kind==LOG_PERSIST){
            const persist_metrics_t *p=&event.can.persist;
            length=snprintf(line,sizeof(line),
                "PERSIST MS=%lu GEN=%lu REQ=%lu SEQ=%lu SAVED=%lu ERR=%lu REJECT=%lu ACK_WAIT=%lu DUR_MS=%lu STK=%lu STATUS=%u ORIGIN=%u STORED=%u READY=%u\r\n",
                (unsigned long)p->updated_ms,(unsigned long)p->generation,(unsigned long)p->cookie,
                (unsigned long)p->sequence,(unsigned long)p->commits,(unsigned long)p->errors,
                (unsigned long)p->rejected,(unsigned long)p->ack_blocked,(unsigned long)p->duration_ms,
                (unsigned long)p->stack_words,(unsigned)p->status,(unsigned)p->origin,
                (unsigned)p->stored,(unsigned)p->ready);
        } else if(event.kind==LOG_CAN){
            const app_can_metrics_t *m=&event.can.metrics;
            length=snprintf(line,sizeof(line),
                "CAN MS=%lu RX=%lu TX=%lu DROP=%lu BAD=%lu BUSY=%lu TIMEOUT=%lu TXERR=%lu RXERR=%lu UNSUP=%lu UNAV=%lu LATE=%lu QDROP=%lu STK=%lu STATUS=%u\r\n",
                (unsigned long)m->updated_ms,(unsigned long)m->link.rx,(unsigned long)m->link.tx,
                (unsigned long)m->port.rx_dropped,(unsigned long)(m->link.invalid+m->port.rx_rejected),
                (unsigned long)m->link.busy,(unsigned long)m->link.timeouts,(unsigned long)m->link.tx_errors,
                (unsigned long)m->port.errors,(unsigned long)m->link.unsupported,(unsigned long)m->link.unavailable,
                (unsigned long)m->link.late_replies,(unsigned long)m->link.queue_dropped,
                (unsigned long)m->stack_words,(unsigned)m->status);
        } else if(event.kind==LOG_CAN_REPLY){
            const can_frame_t *f=&event.can.frame;
            length=snprintf(line,sizeof(line),
                "CAN_REPLY MS=%lu ID=%03lX DLC=%u DATA=%02X%02X%02X%02X%02X%02X%02X%02X\r\n",
                (unsigned long)event.can_ms,(unsigned long)f->id,(unsigned)f->length,
                (unsigned)f->data[0],(unsigned)f->data[1],(unsigned)f->data[2],(unsigned)f->data[3],
                (unsigned)f->data[4],(unsigned)f->data[5],(unsigned)f->data[6],(unsigned)f->data[7]);
        } else if (event.kind == LOG_DTC) {
            const char *name = event.dtc_event == DTC_EVENT_CONFIRMED ? "CONFIRMED" :
                event.dtc_event == DTC_EVENT_NORMAL ? "NORMAL" : "CLEARED";
            length = snprintf(line, sizeof(line),
                "DTC MS=%lu EVENT=%s ACTIVE=%u STORED=%u PENDING=%u CHG=%lu REQ=%lu\r\n",
                (unsigned long)event.dtc.updated_ms, name,
                (unsigned)event.dtc.status.active, (unsigned)event.dtc.status.stored,
                (unsigned)event.dtc.status.pending, (unsigned long)event.dtc.status.changes,
                (unsigned long)event.dtc.last_clear_request);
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
                "HEALTH MS=%lu DROP=%lu TXERR=%lu LATE=%lu MISS=%lu HEAP=%lu STK=%lu,%lu,%lu DTC_STK=%lu DTC_REJECT=%lu\r\n",
                (unsigned long)event.sample.actualizado_ms, (unsigned long)debug.log_dropped,
                (unsigned long)debug.uart_errors, (unsigned long)debug.max_lateness_ms,
                (unsigned long)debug.overruns, (unsigned long)debug.min_heap_bytes,
                (unsigned long)debug.signal_stack_words, (unsigned long)debug.logger_stack_words,
                (unsigned long)debug.led_stack_words, (unsigned long)debug.dtc_stack_words,
                (unsigned long)debug.dtc_clear_rejected);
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
    uint32_t due_ms=app_clock_ms();
    for (;;) {
        app_watchdog_inject_if_requested();
        uint32_t late_ms = ticks_ms((TickType_t)(xTaskGetTickCount() - last));
        uint32_t started_ms=app_clock_ms(),wall_late=started_ms-due_ms;
        if(wall_late<0x80000000U && wall_late>late_ms)late_ms=wall_late;
        /* Una fuente fallida publica invalidez; no detiene la adquisicion. */
        (void)mediciones_actualizar(&dev, started_ms);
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
        uint32_t duration_ms=app_clock_ms()-started_ms;
        taskENTER_CRITICAL();
        g_app_debug.signal_stack_words = (uint32_t)stack;
        if (duration_ms>=SAMPLE_PERIOD_MS || (TickType_t)(xTaskGetTickCount() - last) >= pdMS_TO_TICKS(SAMPLE_PERIOD_MS))
            g_app_debug.overruns++;
        taskEXIT_CRITICAL();
        app_watchdog_progress(APP_WDG_SIGNALS);
        due_ms+=SAMPLE_PERIOD_MS;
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

static void publish_dtc(const dtc_t *dev, app_dtc_snapshot_t *snapshot, uint32_t now_ms)
{
    require(dtc_get_status(dev, &snapshot->status));
    snapshot->updated_ms = now_ms;
    snapshot->ready = true;
    taskENTER_CRITICAL();
    g_app_dtc = *snapshot;
    taskEXIT_CRITICAL();
}

static void log_dtc(uint32_t transition, const app_dtc_snapshot_t *snapshot)
{
    if (transition == DTC_EVENT_NONE) return;
    log_event_t event = {0};
    event.kind = LOG_DTC;
    event.dtc = *snapshot;
    event.dtc_event = transition;
    enqueue_log(&event);
}

typedef struct {
    dtc_t dev;
    app_dtc_snapshot_t snapshot;
    persist_image_t desired;
    uint32_t generation,cookie,last_attempt_ms,next_eval_ms,clear_generation;
    diag_request_t clear_request;
    bool dirty,clear_pending;
} diagnosis_state_t;

static bool queue_desired(diagnosis_state_t *state,uint32_t cookie)
{
    state->desired.stored=state->dev.status.stored;
    state->generation++;if(!state->generation)state->generation++;
    state->cookie=cookie;state->last_attempt_ms=app_clock_ms();
    persistencia_set_desired(state->generation);
    persist_operation_t op={state->generation,cookie,state->desired};
    state->dirty=!persistencia_submit(&op);
    taskENTER_CRITICAL();g_app_config_next=state->desired.config;taskEXIT_CRITICAL();
    return !state->dirty;
}

static void diagnosis_acks(diagnosis_state_t *state)
{
    for(unsigned i=0U;i<4U;++i){
        persist_ack_t ack;if(!persistencia_receive_ack(&ack))break;
        uint32_t now=app_clock_ms();
        if(ack.status!=DRIVER_OK && ack.generation==state->generation){state->dirty=true;state->last_attempt_ms=now;}
        if(!state->clear_pending || ack.generation!=state->clear_generation || ack.cookie!=state->clear_request.token)continue;
        if((uint32_t)(now-state->clear_request.admitted_ms)<DIAG_BUDGET_MS){
            diag_reply_t reply={0};reply.token=state->clear_request.token;reply.admitted_ms=state->clear_request.admitted_ms;
            reply.result=ack.status==DRIVER_OK?OBD_REPLY:OBD_UNAVAILABLE;
            if(ack.status==DRIVER_OK){reply.pdu.length=1U;reply.pdu.data[0]=0x44U;}
            (void)comunicaciones_send_reply(&reply);
        }
        /* Never assign DTC from an ACK: it may describe an older image. */
        state->clear_pending=false;
    }
}

static void diagnosis_step(diagnosis_state_t *state)
{
    diagnosis_acks(state);
    uint32_t now=app_clock_ms();
    if(state->clear_pending && (uint32_t)(now-state->clear_request.admitted_ms)>=DIAG_BUDGET_MS)state->clear_pending=false;
    if(g_app_dtc_clear_requested && app_dtc_request_clear(0U))g_app_dtc_clear_requested=false;
    if(g_app_config_save_requested){
        app_config_t config;taskENTER_CRITICAL();config=g_app_config_candidate;taskEXIT_CRITICAL();
        if(app_config_request_save(&config,0U))g_app_config_save_requested=false;
        else if(!app_config_valid(&config)){g_app_config_save_requested=false;persistencia_note_rejected();}
    }
    for(unsigned i=0U;i<DTC_CLEAR_QUEUE_LENGTH;++i){
        local_command_t command;if(xQueueReceive(dtc_clear_queue,&command,0)!=pdTRUE)break;
        now=app_clock_ms();
        if(command.config_save)state->desired.config=command.config;
        else {
            uint32_t transition=dtc_clear(&state->dev,now);
            state->snapshot.clear_processed++;state->snapshot.last_clear_request=command.id;
            publish_dtc(&state->dev,&state->snapshot,now);log_dtc(transition,&state->snapshot);
        }
        (void)queue_desired(state,command.id);
    }
    mediciones_muestra_t sample;require(app_get_signals(&sample));now=app_clock_ms();
    if((uint32_t)(now-state->next_eval_ms)<0x80000000U){
        bool before=state->dev.status.stored;
        uint32_t transition=dtc_update(&state->dev,&sample,now);
        publish_dtc(&state->dev,&state->snapshot,now);log_dtc(transition,&state->snapshot);
        if(before!=state->dev.status.stored)(void)queue_desired(state,0U);
        state->next_eval_ms+=DTC_PERIOD_MS;
        if((uint32_t)(now-state->next_eval_ms)<0x80000000U)state->next_eval_ms=now+DTC_PERIOD_MS;
    }
    diag_request_t request;
    if(comunicaciones_receive_request(&request)){
        diag_reply_t reply;uint32_t transition;
        /* Only bounded pure dispatch is protected; Flash/queues/logging are not. */
        taskENTER_CRITICAL();now=app_clock_ms();
        bool executed=diagnostico_execute(&state->dev,&request,&sample,now,&reply,&transition);
        taskEXIT_CRITICAL();
        if(executed){
            if(transition!=DTC_EVENT_NONE){
                publish_dtc(&state->dev,&state->snapshot,now);
                app_dtc_snapshot_t cleared=state->snapshot;cleared.last_clear_request=request.token;
                log_dtc(transition,&cleared);
            }
            if(reply.result==OBD_CLEAR){
                if(queue_desired(state,request.token)){
                    state->clear_request=request;state->clear_generation=state->generation;state->clear_pending=true;
                }else {reply.result=OBD_UNAVAILABLE;(void)comunicaciones_send_reply(&reply);}
            }else (void)comunicaciones_send_reply(&reply);
        }
    }
    now=app_clock_ms();
    if(state->dirty && (uint32_t)(now-state->last_attempt_ms)>=100U){
        persist_operation_t op={state->generation,state->cookie,state->desired};
        state->dirty=!persistencia_submit(&op);state->last_attempt_ms=now;
    }
    uint32_t stack=(uint32_t)uxTaskGetStackHighWaterMark(NULL);
    taskENTER_CRITICAL();g_app_debug.dtc_stack_words=stack;taskEXIT_CRITICAL();
}

static void diagnosis_task(void *argument)
{
    (void)argument;
    diagnosis_state_t state={0};state.desired=boot_image;
    require(dtc_init(&state.dev,&boot_image.config.dtc));state.dev.status.stored=boot_image.stored;
    state.next_eval_ms=app_clock_ms();
    if(!persistencia_boot_valid())(void)queue_desired(&state,0U);
    for(;;){
        diagnosis_step(&state);
        app_watchdog_progress(APP_WDG_DIAGNOSIS);
        /* Lower-priority persistence/logger must run even with continuous commands. */
        vTaskDelay(pdMS_TO_TICKS(1U));
        uint32_t now=app_clock_ms(),remaining=state.next_eval_ms-now;
        if(remaining>100U)remaining=0U;
        (void)ulTaskNotifyTake(pdTRUE,pdMS_TO_TICKS(remaining));
    }
}

void app_init(void)
{
    app_watchdog_init();
    require(app_clock_init()==DRIVER_OK);
    diagnosis_handle=NULL;
    g_app_config_save_requested=false;
    require(led_init() == DRIVER_OK);
    require(uart_init() == DRIVER_OK);
    log_queue = xQueueCreate(LOG_QUEUE_LENGTH, sizeof(log_event_t));
    require(log_queue != NULL);
    dtc_clear_queue = xQueueCreate(DTC_CLEAR_QUEUE_LENGTH, sizeof(local_command_t));
    require(dtc_clear_queue != NULL);
    require(comunicaciones_init());
    require(persistencia_init());persistencia_boot_image(&boot_image);
    g_app_config_active=boot_image.config;g_app_config_candidate=boot_image.config;g_app_config_next=boot_image.config;
    const log_event_t boot = {0}; /* LOG_BOOT = 0. */
    require(xQueueSend(log_queue, &boot, 0) == pdTRUE);
    persist_snapshot_t persistence;require(app_get_persist(&persistence));app_log_persist(&persistence.metrics);
    require(xTaskCreate(logger, "registro", 512U, NULL, tskIDLE_PRIORITY + 1U, NULL) == pdPASS);
    require(xTaskCreate(signals_task, "senales", 256U, NULL, tskIDLE_PRIORITY + 3U, NULL) == pdPASS);
    require(xTaskCreate(diagnosis_task, "diagnostico", 256U, NULL, tskIDLE_PRIORITY + 2U, &diagnosis_handle) == pdPASS);
    require(xTaskCreate(persistencia_task, "persistencia", 256U, NULL, tskIDLE_PRIORITY + 1U, NULL) == pdPASS);
    require(xTaskCreate(comunicaciones_task, "comunicaciones", 384U, NULL, tskIDLE_PRIORITY + 4U, NULL) == pdPASS);
    require(xTaskCreate(heartbeat, "heartbeat", 128U, NULL, tskIDLE_PRIORITY + 1U, NULL) == pdPASS);
#if AUTONODE_WATCHDOG
    require(xTaskCreate(app_watchdog_task, "supervision", 160U, NULL, tskIDLE_PRIORITY + 5U, NULL) == pdPASS);
#endif
}
