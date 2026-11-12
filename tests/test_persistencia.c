#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "persistencia.h"
#include "queue.h"
#include "task.h"
#include "fakes/memoria_fake.h"
struct test_queue {unsigned size,length,count,head;uint8_t bytes[512];};
static struct test_queue queues[2];static unsigned created,critical;
static uint32_t clock_ms;
void test_enter_critical(void){critical++;}
void test_exit_critical(void){assert(critical);critical--;}
uint32_t app_clock_ms(void){return clock_ms;}
void app_diagnosis_wake(void){}
void app_log_persist(const persist_metrics_t *metrics){(void)metrics;assert(!critical);}
UBaseType_t uxTaskGetStackHighWaterMark(TaskHandle_t t){(void)t;return 64U;}
void vTaskDelay(TickType_t n){clock_ms+=n;}
QueueHandle_t xQueueCreate(UBaseType_t n,UBaseType_t size)
{assert(created<2U && size*n<=512U);struct test_queue*q=&queues[created++];memset(q,0,sizeof(*q));q->length=n;q->size=size;return q;}
BaseType_t xQueueSend(QueueHandle_t q,const void *v,TickType_t wait)
{assert(!critical && !wait);if(q->count==q->length)return pdFALSE;memcpy(q->bytes+((q->head+q->count)%q->length)*q->size,v,q->size);q->count++;return pdTRUE;}
BaseType_t xQueueReceive(QueueHandle_t q,void*v,TickType_t wait)
{(void)wait;assert(!critical);if(!q->count)return pdFALSE;memcpy(v,q->bytes+q->head*q->size,q->size);q->head=(q->head+1U)%q->length;q->count--;return pdTRUE;}
static persist_operation_t op(uint32_t gen,bool stored,int16_t activation)
{persist_operation_t o={0};o.generation=gen;o.cookie=gen+100U;o.image.config=app_config_default;o.image.config.dtc.activation_dc=activation;o.image.stored=stored;return o;}
int main(void)
{
 mem_fake_reset();assert(persistencia_init());persist_image_t boot;persistencia_boot_image(&boot);assert(!boot.stored);
 persist_ack_t ack;
 for(uint32_t n=1U;n<=4U;++n){persist_operation_t o=op(n,(n&1U)!=0U,n>=2U?1100:1000);assert(persistencia_submit(&o));}
 persist_operation_t latest=op(5U,true,1100);assert(!persistencia_submit(&latest));
 for(unsigned n=0U;n<4U;++n)persistencia_poll(0U);
 /* ACK backpressure must not discard a confirmation or consume a new op. */
 assert(persistencia_submit(&latest));persistencia_poll(0U);
 persist_snapshot_t state;assert(app_get_persist(&state));assert(state.metrics.commits==5U);
 unsigned writes=mem_fake_writes;persist_operation_t sixth=op(6U,false,1100);assert(persistencia_submit(&sixth));
 persistencia_poll(0U);assert(mem_fake_writes==writes);
 assert(persistencia_receive_ack(&ack) && ack.generation==1U && ack.cookie==101U && ack.status==DRIVER_OK);
 persistencia_poll(0U); /* release retained ACK, still do not reorder the next write */
 for(uint32_t n=2U;n<=5U;++n){assert(persistencia_receive_ack(&ack) && ack.generation==n);}
 persistencia_poll(0U);assert(persistencia_receive_ack(&ack) && ack.generation==6U);
 persist_store_t reboot;assert(persist_store_load(&reboot)==DRIVER_OK && !reboot.image.stored && reboot.image.config.dtc.activation_dc==1100);
 mem_fake_cut_words=0;persist_operation_t failed=op(7U,true,1100);assert(persistencia_submit(&failed));persistencia_poll(0U);
 assert(persistencia_receive_ack(&ack) && ack.generation==7U && ack.status==DRIVER_IO_ERROR);
 mem_fake_cut_words=-1;assert(persist_store_load(&reboot)==DRIVER_OK && !reboot.image.stored);
 assert(persistencia_submit(&failed));persistencia_poll(0U);assert(persistencia_receive_ack(&ack) && ack.status==DRIVER_OK);
 assert(persist_store_load(&reboot)==DRIVER_OK && reboot.image.stored);
 assert(app_get_persist(&state) && state.metrics.errors==1U && state.metrics.rejected==1U);
 puts("PASS: persistence FIFO, config retention, ACK backpressure, failures and retry");return 0;
}
