#ifndef PERSISTENCIA_STORE_H
#define PERSISTENCIA_STORE_H
#include "dtc.h"
#include "memoria.h"
typedef struct {dtc_config_t dtc;uint32_t signals_period_ms,diagnosis_period_ms;} app_config_t;
typedef struct {app_config_t config;bool stored;} persist_image_t;
typedef enum {PERSIST_LOADED,PERSIST_EMPTY,PERSIST_INVALID,PERSIST_UNAVAILABLE} persist_origin_t;
typedef struct {persist_image_t image;uint32_t sequence,slot;persist_origin_t origin;bool ready,valid;} persist_store_t;
extern const app_config_t app_config_default;
bool app_config_valid(const app_config_t *config);
bool persist_image_equal(const persist_image_t *a,const persist_image_t *b);
uint32_t persist_crc32(const uint8_t *bytes,size_t length);
bool persist_record_encode(const persist_image_t *image,uint32_t sequence,uint8_t record[64]);
bool persist_record_decode(const uint8_t record[64],persist_image_t *image,uint32_t *sequence);
driver_status_t persist_store_load(persist_store_t *store);
driver_status_t persist_store_save(persist_store_t *store,const persist_image_t *image);
#endif
