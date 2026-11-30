/* Cooperative test harness, not a FreeRTOS/peripheral emulator.
 * Include the adapter to inject the protected sample without production hooks.
 * Assertions use the public snapshot/command API and emitted UART records.
 */
#include <assert.h>
#include <setjmp.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "diagnostico.h"
static bool dispatch_with_preemption(dtc_t *dev,const diag_request_t *request,
    const mediciones_muestra_t *sample,uint32_t now,diag_reply_t *reply,uint32_t *transition);
#define diagnostico_execute dispatch_with_preemption
#include "../App/Src/app.c"
#undef diagnostico_execute
#include "comunicaciones.h"
#include "fakes/memoria_fake.h"

struct test_queue {
    unsigned length, item_size, head, count;
    unsigned char *data;
};
static QueueHandle_t queues[8];
static unsigned queue_count, task_count, critical_depth;
static TickType_t test_tick;
static jmp_buf task_exit, logger_exit;
static char uart_output[16384];
static size_t uart_used;
static void (*cycle_check)(void);
static unsigned stop_at_ms;
extern driver_status_t can_fake_init_status;
extern bool can_fake_loopback;
extern unsigned can_fake_rx_count;
bool can_fake_push_receive(const can_frame_t *frame);
void can_fake_reset(void);
static bool stop_comms;
static bool obd_flow;
static jmp_buf comms_exit;
static bool in_diagnosis,hold_worker,preserve_storage,poll_every_tick;
static uint32_t notifications,wall_offset,last_cycle=UINT32_MAX;

driver_status_t app_clock_init(void){return DRIVER_OK;}
uint32_t app_clock_ms(void){return test_tick+wall_offset;}
static void flush_logger(void);
static void publish_temperature(int16_t dc);
BaseType_t xTaskNotifyGive(TaskHandle_t task){(void)task;notifications++;return pdPASS;}
uint32_t ulTaskNotifyTake(BaseType_t clear,TickType_t wait)
{
    assert(clear==pdTRUE && critical_depth==0U && wait<=100U);
    if(notifications){uint32_t result=notifications;notifications=0U;return result;}
    test_tick+=wait;
    if(test_tick%100U==0U){publish_temperature(!obd_flow && test_tick==2100U?850:1050);if(!obd_flow && test_tick==2200U)g_app_dtc_clear_requested=true;}
    return 0U;
}

static bool dispatch_with_preemption(dtc_t *dev,const diag_request_t *request,
    const mediciones_muestra_t *sample,uint32_t now,diag_reply_t *reply,uint32_t *transition)
{
    bool clear=request->pdu.length==1U && request->pdu.data[0]==4U;
    bool preempted=clear && critical_depth==0U;
    /* An unmasked task switch after time capture can exhaust the budget. */
    if(preempted)test_tick=request->admitted_ms+DIAG_BUDGET_MS;
    bool result=diagnostico_execute(dev,request,sample,now,reply,transition);
    if(preempted)assert((*transition & DTC_EVENT_CLEARED)==0U);
    return result;
}

void test_enter_critical(void) { critical_depth++; }
void test_exit_critical(void) { assert(critical_depth > 0U); critical_depth--; }
void Error_Handler(void) { assert(!"Unexpected Error_Handler"); abort(); }
size_t xPortGetMinimumEverFreeHeapSize(void) { return 700U; }
TickType_t xTaskGetTickCount(void) { return test_tick; }
UBaseType_t uxTaskGetStackHighWaterMark(TaskHandle_t task) { (void)task; return 64U; }
void vTaskSuspend(TaskHandle_t task) { (void)task; abort(); }
void vTaskDelay(TickType_t delay)
{
    if(in_diagnosis){
        assert(delay==1U);
        if((poll_every_tick || test_tick%100U==0U) && last_cycle!=test_tick){last_cycle=test_tick;if(cycle_check)cycle_check();}
        if(test_tick>=stop_at_ms)longjmp(task_exit,1);
        flush_logger();
        if(!hold_worker)persistencia_poll(0U);
        flush_logger();
    }
    test_tick += delay;
    if(stop_comms){assert(delay==1U);longjmp(comms_exit,1);}
}

BaseType_t xTaskCreate(TaskFunction_t entry, const char *name, uint16_t depth,
                       void *arg, UBaseType_t priority, TaskHandle_t *handle)
{
    (void)entry; (void)arg;if(handle)*handle=(void*)1;
    if (strcmp(name, "diagnostico") == 0) {
        assert(priority == 2U && depth >= 128U);
    }
    task_count++;
    return pdPASS;
}

QueueHandle_t xQueueCreate(UBaseType_t length, UBaseType_t item_size)
{
    assert(queue_count < 8U);
    QueueHandle_t q = calloc(1U, sizeof(*q));
    assert(q != NULL);
    q->length = length;
    q->item_size = item_size;
    q->data = calloc(length, item_size);
    assert(q->data != NULL);
    queues[queue_count++] = q;
    return q;
}

BaseType_t xQueueSend(QueueHandle_t q, const void *item, TickType_t wait)
{
    assert(critical_depth == 0U && wait == 0U);
    if (q->count == q->length) return pdFALSE;
    unsigned index = (q->head + q->count) % q->length;
    memcpy(q->data + index * q->item_size, item, q->item_size);
    q->count++;
    return pdTRUE;
}

BaseType_t xQueueReceive(QueueHandle_t q, void *item, TickType_t wait)
{
    assert(critical_depth == 0U);
    if (q->count == 0U) {
        if (wait == portMAX_DELAY) longjmp(logger_exit, 1);
        return pdFALSE;
    }
    memcpy(item, q->data + q->head * q->item_size, q->item_size);
    q->head = (q->head + 1U) % q->length;
    q->count--;
    return pdTRUE;
}

driver_status_t led_init(void) { return DRIVER_OK; }
driver_status_t led_toggle(void) { return DRIVER_OK; }
driver_status_t uart_init(void) { return DRIVER_OK; }
driver_status_t uart_write(const uint8_t *data, size_t length, uint32_t timeout)
{
    assert(critical_depth == 0U && timeout == 50U);
    assert(uart_used + length < sizeof(uart_output));
    memcpy(uart_output + uart_used, data, length);
    uart_used += length;
    uart_output[uart_used] = '\0';
    return DRIVER_OK;
}

static void flush_logger(void)
{
    if (setjmp(logger_exit) == 0) logger(NULL);
}

static void publish_temperature(int16_t dc)
{
    published.secuencia++;
    published.actualizado_ms = app_clock_ms();
    published.valores.temperatura_dc = dc;
    published.valores.temperatura_valida = true;
    published.valores.temperatura_origen = MEDICIONES_ORIGEN_SIMULADO;
    published.valores.rpm = 1000U;
    published.valores.rpm_valida = true;
    published.valores.rpm_origen = MEDICIONES_ORIGEN_SIMULADO;
}

void vTaskDelayUntil(TickType_t *previous, TickType_t period)
{
    assert(period == 100U && critical_depth == 0U);
    if (cycle_check != NULL) cycle_check();
    if (test_tick >= stop_at_ms) longjmp(task_exit, 1);
    flush_logger();
    *previous += period;
    test_tick = *previous;
    publish_temperature(!obd_flow && test_tick == 2100U ? 850 : 1050);
    if (!obd_flow && test_tick == 2200U) g_app_dtc_clear_requested = true;
}

static void reset_app(void)
{
    for (unsigned i = 0U; i < queue_count; ++i) {
        free(queues[i]->data);
        free(queues[i]);
    }
    queue_count = 0U;
    task_count = 0U;
    test_tick = 0U;
    uart_used = 0U;
    uart_output[0] = '\0';
    g_app_debug = (app_debug_t){0};
    g_app_dtc = (app_dtc_snapshot_t){0};
    g_app_dtc_clear_requested = false;
    published = (mediciones_muestra_t){0};
    cycle_check = NULL;
    obd_flow = false;
    notifications=wall_offset=0U;last_cycle=UINT32_MAX;hold_worker=false;poll_every_tick=false;
    if (!preserve_storage) {
        mem_fake_reset();
    }
    preserve_storage = false;
    can_fake_reset();
    app_init();
    assert(task_count == 7U);
    assert(!app_get_dtc(NULL));
    app_dtc_snapshot_t snapshot;
    assert(app_get_dtc(&snapshot) && !snapshot.ready);
}

static void run_diagnosis(void)
{
    in_diagnosis=true;
    if (setjmp(task_exit) == 0) diagnosis_task(NULL);
    in_diagnosis=false;
}

static void check_burst(void)
{
    app_dtc_snapshot_t snapshot;
    assert(app_get_dtc(&snapshot) && snapshot.ready);
    assert(snapshot.clear_processed == 4U && snapshot.last_clear_request == 4U);
    assert(!snapshot.status.stored && !snapshot.status.pending);
    assert(g_app_debug.dtc_clear_rejected == 1U);
    assert(g_app_debug.log_dropped == 2U); /* BOOT + load + 4 CLEAR, queue length 4. */
    assert(g_app_debug.dtc_stack_words == 64U);
}

static void check_timeline(void)
{
    app_dtc_snapshot_t snapshot;
    assert(app_get_dtc(&snapshot) && snapshot.ready);
    if (test_tick < 2000U) assert(!snapshot.status.stored);
    if (test_tick == 2000U) assert(snapshot.status.active && snapshot.status.stored);
    if (test_tick == 2100U) assert(!snapshot.status.active && snapshot.status.stored);
    if (test_tick == 2200U) {
        assert(!snapshot.status.stored && snapshot.clear_processed == 1U);
        assert(snapshot.last_clear_request == 0U && !g_app_dtc_clear_requested);
    }
    if (test_tick > 2200U && test_tick < 4300U) assert(!snapshot.status.stored);
    if (test_tick == 4300U) assert(snapshot.status.stored && snapshot.status.active);
}

static void check_obd_flow(void)
{
    for(unsigned i=0U;i<3U;++i)comunicaciones_poll();
    if(test_tick==1100U)assert(g_app_can.last_response.data[1]==0x41U && g_app_can.last_response.data[2]==0U);
    if(test_tick==1200U)assert(g_app_can.last_response.data[3]==0x91U);
    if(test_tick==1300U)assert(g_app_can.last_response.data[3]==0x0FU && g_app_can.last_response.data[4]==0xA0U);
    if(test_tick==1400U)assert(g_app_can.last_response.data[1]==0x43U && g_app_can.last_response.data[2]==0U);
    if(test_tick==1500U)assert(g_app_can.last_response.data[1]==0x44U && !g_app_dtc.status.stored);
    if(test_tick==3700U)assert(g_app_can.last_response.data[1]==0x43U && g_app_can.last_response.data[2]==1U);
    if(test_tick==3800U)assert(g_app_can.last_response.data[1]==0x44U && !g_app_dtc.status.stored);
    if(test_tick>=1000U && test_tick<=1400U)g_app_can_bench_command=1U+(test_tick-1000U)/100U;
    if(test_tick==3600U)g_app_can_bench_command=4U;
    if(test_tick==3700U)g_app_can_bench_command=5U;
    comunicaciones_poll();
}

static bool late_flow;
static void check_failed_clear(void)
{
    for(unsigned i=0U;i<3U;++i)comunicaciones_poll();
    if(test_tick==0U){g_app_can_bench_command=5U;comunicaciones_poll();}
    if(late_flow && test_tick==100U){wall_offset+=201U;hold_worker=false;}
}
static void check_restored(void)
{
    assert(g_app_dtc.status.stored && !g_app_dtc.status.active);
    assert(g_app_config_active.dtc.activation_dc==1100);
}
static void check_config_save(void)
{if(test_tick>=100U)assert(!g_app_dtc.status.stored);}
static void check_delayed_clear(void)
{
    for(unsigned i=0U;i<3U;++i)comunicaciones_poll();
    if(test_tick==0U){g_app_can_bench_command=5U;comunicaciones_poll();}
    if(test_tick==100U){assert(g_app_can.metrics.link.tx==0U);hold_worker=false;}
}

int main(void)
{
    assert(!app_dtc_request_clear(1U)); /* Before app_init. */
    reset_app();
    for (uint32_t id = 1U; id <= 4U; ++id) assert(app_dtc_request_clear(id));
    assert(!app_dtc_request_clear(5U));
    stop_at_ms = 0U;
    cycle_check = check_burst;
    run_diagnosis();

    reset_app();
    publish_temperature(1050);
    stop_at_ms = 4300U;
    cycle_check = check_timeline;
    run_diagnosis();
    test_tick = 9000U; /* Logger delay must not rewrite transition timestamps. */
    flush_logger();
    assert(strstr(uart_output, "DTC MS=2000 EVENT=CONFIRMED ACTIVE=1 STORED=1") != NULL);
    assert(strstr(uart_output, "DTC MS=2100 EVENT=NORMAL ACTIVE=0 STORED=1") != NULL);
    assert(strstr(uart_output, "DTC MS=2200 EVENT=CLEARED ACTIVE=0 STORED=0") != NULL);
    assert(strstr(uart_output, "DTC MS=4300 EVENT=CONFIRMED ACTIVE=1 STORED=1") != NULL);
    assert(g_app_debug.log_dropped == 0U);

    log_event_t event = {0};
    event.kind = LOG_SAMPLE;
    event.sample = published;
    event.sample.secuencia = 10U;
    enqueue_log(&event);
    flush_logger();
    assert(strstr(uart_output, "DATA N=10 ") != NULL);
    assert(strstr(uart_output, "HEALTH ") != NULL);
    assert(strstr(uart_output, "DTC_STK=64") != NULL);

    reset_app();can_fake_init_status=DRIVER_OK;can_fake_loopback=true;
    comunicaciones_start();publish_temperature(1050);stop_at_ms=3800U;obd_flow=true;
    cycle_check=check_obd_flow;run_diagnosis();flush_logger();
    assert(g_app_can.metrics.link.tx==7U && g_app_can.metrics.link.timeouts==0U);
    assert(strstr(uart_output,"CAN_REPLY ")!=NULL);
    assert(strstr(uart_output,"REQ=5\r\n")!=NULL);
    assert(strstr(uart_output,"REQ=7\r\n")!=NULL);
    can_frame_t invalid={.id=0x7E0U,.length=8U,.data={0x10U}};
    for(unsigned i=0U;i<32U;++i)assert(can_fake_push_receive(&invalid));
    stop_comms=true;
    if(setjmp(comms_exit)==0)comunicaciones_task(NULL);
    stop_comms=false;
    assert(can_fake_rx_count==24U); /* One batch, then a real 1-tick block. */

    reset_app();can_fake_init_status=DRIVER_OK;can_fake_loopback=true;comunicaciones_start();
    publish_temperature(850);stop_at_ms=600U;cycle_check=check_failed_clear;mem_fake_cut_words=0;
    run_diagnosis();flush_logger();assert(g_app_can.metrics.link.tx==0U && g_app_can.metrics.link.unavailable>=1U);

    reset_app();can_fake_init_status=DRIVER_OK;can_fake_loopback=true;comunicaciones_start();
    publish_temperature(850);stop_at_ms=600U;cycle_check=check_failed_clear;hold_worker=true;late_flow=true;
    run_diagnosis();flush_logger();assert(g_app_can.metrics.link.tx==0U);
    persist_store_t reboot;assert(persist_store_load(&reboot)==DRIVER_OK && !reboot.image.stored);
    late_flow=false;

    reset_app();can_fake_init_status=DRIVER_OK;can_fake_loopback=true;comunicaciones_start();
    /* Pump communications between ACK wakeups, as its independent task does.
     * Polling only at 100-ms evaluation boundaries delays TX until the deadline. */
    publish_temperature(850);stop_at_ms=300U;cycle_check=check_delayed_clear;hold_worker=true;poll_every_tick=true;
    run_diagnosis();flush_logger();assert(g_app_can.metrics.link.tx==1U);
    assert(persist_store_load(&reboot)==DRIVER_OK && !reboot.image.stored);

    mem_fake_reset();persist_image_t saved={0};saved.config=app_config_default;saved.config.dtc.activation_dc=1100;saved.stored=true;
    assert(persist_store_load(&reboot)==DRIVER_OK && persist_store_save(&reboot,&saved)==DRIVER_OK);
    preserve_storage=true;reset_app();publish_temperature(850);stop_at_ms=0U;cycle_check=check_restored;run_diagnosis();
    preserve_storage=true;reset_app();publish_temperature(850);
    app_config_t next=saved.config;next.dtc.activation_dc=1200;
    assert(app_config_request_save(&next,88U));assert(app_dtc_request_clear(77U));
    stop_at_ms=300U;cycle_check=check_config_save;run_diagnosis();flush_logger();
    assert(g_app_config_active.dtc.activation_dc==1100);
    assert(persist_store_load(&reboot)==DRIVER_OK && !reboot.image.stored && reboot.image.config.dtc.activation_dc==1200);
    puts("PASS: DTC task, bounded clear queue, snapshots and timestamped UART events");
    return 0;
}
