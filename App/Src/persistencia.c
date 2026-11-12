#include "persistencia.h"
#include "app_clock.h"
#include "FreeRTOS.h"
#include "task.h"
#include "queue.h"
/* The owner and logger are adapters; no HAL or DTC mutation in this worker. */
extern void app_diagnosis_wake(void);
extern void app_log_persist(const persist_metrics_t *metrics);
static QueueHandle_t operations,confirmations;
static persist_store_t store;
static persist_image_t boot;
static bool boot_valid,ack_pending;
static persist_ack_t retained;
volatile persist_snapshot_t g_app_persist;
bool app_get_persist(persist_snapshot_t *snapshot)
{if(!snapshot)return false;taskENTER_CRITICAL();*snapshot=g_app_persist;taskEXIT_CRITICAL();return true;}
bool persistencia_init(void)
{
 driver_status_t status=persist_store_load(&store);boot=store.image;boot_valid=status==DRIVER_OK && store.valid;
 ack_pending=false;
 operations=xQueueCreate(4U,sizeof(persist_operation_t));confirmations=xQueueCreate(4U,sizeof(persist_ack_t));
 persist_snapshot_t view={0};view.metrics.origin=store.origin;view.metrics.status=status;
 view.metrics.ready=status==DRIVER_OK;view.metrics.stored=store.image.stored;view.metrics.sequence=store.sequence;
 view.durable=boot_valid;
 taskENTER_CRITICAL();g_app_persist=view;taskEXIT_CRITICAL();return operations && confirmations;
}
void persistencia_boot_image(persist_image_t *image){if(image)*image=boot;}
bool persistencia_boot_valid(void){return boot_valid;}
void persistencia_set_desired(uint32_t generation)
{taskENTER_CRITICAL();g_app_persist.desired_generation=generation;g_app_persist.durable=g_app_persist.committed_generation==generation && g_app_persist.metrics.ready;taskEXIT_CRITICAL();}
void persistencia_note_rejected(void)
{taskENTER_CRITICAL();g_app_persist.metrics.rejected++;taskEXIT_CRITICAL();}
bool persistencia_submit(const persist_operation_t *operation)
{
 if(!operation || !operations || !app_config_valid(&operation->image.config))return false;
 if(xQueueSend(operations,operation,0)==pdTRUE)return true;
 persistencia_note_rejected();return false;
}
bool persistencia_receive_ack(persist_ack_t *ack)
{return ack && confirmations && xQueueReceive(confirmations,ack,0)==pdTRUE;}
void persistencia_poll(uint32_t wait_ms)
{
 if(!operations || !confirmations || wait_ms>1000U)return;
 if(ack_pending){
  if(xQueueSend(confirmations,&retained,0)==pdTRUE){ack_pending=false;app_diagnosis_wake();}
  else {taskENTER_CRITICAL();g_app_persist.metrics.ack_blocked++;taskEXIT_CRITICAL();}
  return;
 }
 persist_operation_t operation;
 if(xQueueReceive(operations,&operation,pdMS_TO_TICKS(wait_ms))!=pdTRUE)return;
 uint32_t started=app_clock_ms();driver_status_t status=persist_store_save(&store,&operation.image);
 uint32_t now=app_clock_ms();persist_metrics_t event;
 uint32_t stack_words=(uint32_t)uxTaskGetStackHighWaterMark(NULL);
 taskENTER_CRITICAL();
 g_app_persist.metrics.updated_ms=now;g_app_persist.metrics.generation=operation.generation;
 g_app_persist.metrics.cookie=operation.cookie;g_app_persist.metrics.status=status;
 g_app_persist.metrics.duration_ms=now-started;g_app_persist.metrics.sequence=store.sequence;
 g_app_persist.metrics.stack_words=stack_words;
 if(status==DRIVER_OK){
  g_app_persist.metrics.commits++;g_app_persist.metrics.stored=store.image.stored;
  g_app_persist.committed_generation=operation.generation;
 }else g_app_persist.metrics.errors++;
 g_app_persist.durable=status==DRIVER_OK && g_app_persist.desired_generation==operation.generation;
 event=g_app_persist.metrics;taskEXIT_CRITICAL();
 app_log_persist(&event);
 retained=(persist_ack_t){operation.generation,operation.cookie,status};
 if(xQueueSend(confirmations,&retained,0)==pdTRUE)app_diagnosis_wake();else ack_pending=true;
}
void persistencia_task(void *argument)
{(void)argument;for(;;){persistencia_poll(100U);vTaskDelay(pdMS_TO_TICKS(1U));}}
