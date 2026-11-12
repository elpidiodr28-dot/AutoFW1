#ifndef PERSISTENCIA_H
#define PERSISTENCIA_H
#include "persistencia_store.h"
typedef struct {uint32_t generation,cookie;persist_image_t image;} persist_operation_t;
typedef struct {uint32_t generation,cookie;driver_status_t status;} persist_ack_t;
typedef struct {
 uint32_t updated_ms,generation,cookie,sequence,commits,errors,rejected,ack_blocked,duration_ms,stack_words;
 driver_status_t status;persist_origin_t origin;bool stored,ready;
} persist_metrics_t;
typedef struct {persist_metrics_t metrics;uint32_t desired_generation,committed_generation;bool durable;} persist_snapshot_t;
bool persistencia_init(void);
void persistencia_boot_image(persist_image_t *image);
bool persistencia_boot_valid(void);
void persistencia_set_desired(uint32_t generation);
void persistencia_note_rejected(void);
bool persistencia_submit(const persist_operation_t *operation);
bool persistencia_receive_ack(persist_ack_t *ack);
bool app_get_persist(persist_snapshot_t *snapshot);
extern volatile persist_snapshot_t g_app_persist;
void persistencia_poll(uint32_t wait_ms);
void persistencia_task(void *argument);
#endif
