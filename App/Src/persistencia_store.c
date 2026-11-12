#include "persistencia_store.h"
#include <string.h>
const app_config_t app_config_default={{1000,950,2000U,300U},100U,100U};
static void put16(uint8_t *p,uint16_t v){p[0]=(uint8_t)v;p[1]=(uint8_t)(v>>8);}
static void put32(uint8_t *p,uint32_t v){put16(p,(uint16_t)v);put16(p+2,(uint16_t)(v>>16));}
static uint16_t get16(const uint8_t *p){return (uint16_t)((uint16_t)p[0]|((uint16_t)p[1]<<8));}
static uint32_t get32(const uint8_t *p){return (uint32_t)get16(p)|((uint32_t)get16(p+2)<<16);}
bool app_config_valid(const app_config_t *c)
{
 return c && c->dtc.activation_dc>=-400 && c->dtc.activation_dc<=1500 &&
  c->dtc.recovery_dc>=-400 && c->dtc.recovery_dc<c->dtc.activation_dc &&
  c->dtc.confirm_ms>=100U && c->dtc.confirm_ms<=60000U &&
  c->dtc.max_age_ms>=100U && c->dtc.max_age_ms<=1000U &&
  c->signals_period_ms==100U && c->diagnosis_period_ms==100U;
}
bool persist_image_equal(const persist_image_t *a,const persist_image_t *b)
{
 return a && b && a->stored==b->stored && a->config.dtc.activation_dc==b->config.dtc.activation_dc &&
 a->config.dtc.recovery_dc==b->config.dtc.recovery_dc && a->config.dtc.confirm_ms==b->config.dtc.confirm_ms &&
 a->config.dtc.max_age_ms==b->config.dtc.max_age_ms && a->config.signals_period_ms==b->config.signals_period_ms &&
 a->config.diagnosis_period_ms==b->config.diagnosis_period_ms;
}
uint32_t persist_crc32(const uint8_t *p,size_t n)
{
 uint32_t crc=UINT32_MAX;
 for(size_t i=0U;i<n;++i){crc^=p[i];for(unsigned bit=0U;bit<8U;++bit)crc=(crc>>1)^((crc&1U)?0xEDB88320U:0U);}
 return crc^UINT32_MAX;
}
bool persist_record_encode(const persist_image_t *i,uint32_t seq,uint8_t r[64])
{
 if(!i || !r || !app_config_valid(&i->config))return false;
 memset(r,0,64U);put32(r,0x4155544FU);put16(r+4,1U);put16(r+6,64U);put32(r+8,seq);put32(r+12,i->stored?1U:0U);
 put16(r+16,(uint16_t)i->config.dtc.activation_dc);put16(r+18,(uint16_t)i->config.dtc.recovery_dc);
 put32(r+20,i->config.dtc.confirm_ms);put32(r+24,i->config.dtc.max_age_ms);
 put32(r+28,i->config.signals_period_ms);put32(r+32,i->config.diagnosis_period_ms);
 put32(r+56,persist_crc32(r,56U));put16(r+60,UINT16_MAX);put16(r+62,0xA55AU);return true;
}
bool persist_record_decode(const uint8_t r[64],persist_image_t *i,uint32_t *seq)
{
 if(!r || !i || !seq || get32(r)!=0x4155544FU || get16(r+4)!=1U || get16(r+6)!=64U ||
  get32(r+12)>1U || get16(r+60)!=UINT16_MAX || get16(r+62)!=0xA55AU || get32(r+56)!=persist_crc32(r,56U))return false;
 for(unsigned n=36U;n<56U;++n)if(r[n])return false;
 persist_image_t decoded={0};decoded.stored=get32(r+12)!=0U;
 /* Conversion through int32 avoids implementation-defined unsigned->int16. */
 uint16_t activation=get16(r+16),recovery=get16(r+18);
 decoded.config.dtc.activation_dc=(int16_t)(activation<32768U?(int32_t)activation:(int32_t)activation-65536);
 decoded.config.dtc.recovery_dc=(int16_t)(recovery<32768U?(int32_t)recovery:(int32_t)recovery-65536);
 decoded.config.dtc.confirm_ms=get32(r+20);decoded.config.dtc.max_age_ms=get32(r+24);
 decoded.config.signals_period_ms=get32(r+28);decoded.config.diagnosis_period_ms=get32(r+32);
 if(!app_config_valid(&decoded.config))return false;
 *i=decoded;*seq=get32(r+8);return true;
}
static bool erased(const uint8_t *r){for(unsigned i=0U;i<64U;++i)if(r[i]!=0xFFU)return false;return true;}
static driver_status_t scan(persist_store_t *s,uint32_t free_slot[2])
{
 *s=(persist_store_t){0};s->image.config=app_config_default;s->origin=PERSIST_EMPTY;
 free_slot[0]=free_slot[1]=UINT32_MAX;
 for(uint32_t slot=0U;slot<32U;++slot){
  uint8_t record[64];persist_image_t image;uint32_t seq;
  driver_status_t result=memoria_read(slot*64U,record,64U);
  if(result!=DRIVER_OK){s->origin=PERSIST_UNAVAILABLE;return result;}
  if(erased(record)){if(free_slot[slot/16U]==UINT32_MAX)free_slot[slot/16U]=slot;continue;}
  if(!s->valid)s->origin=PERSIST_INVALID;
  if(persist_record_decode(record,&image,&seq) && (!s->valid || ((uint32_t)(seq-s->sequence)!=0U && (uint32_t)(seq-s->sequence)<0x80000000U))){
   s->valid=true;s->image=image;s->sequence=seq;s->slot=slot;s->origin=PERSIST_LOADED;
  }
 }
 s->ready=true;return DRIVER_OK;
}
driver_status_t persist_store_load(persist_store_t *s)
{
 if(!s)return DRIVER_INVALID_ARG;
 *s=(persist_store_t){0};s->image.config=app_config_default;s->origin=PERSIST_UNAVAILABLE;
 driver_status_t result=memoria_init();if(result!=DRIVER_OK)return result;
 uint32_t free_slot[2];return scan(s,free_slot);
}
driver_status_t persist_store_save(persist_store_t *s,const persist_image_t *image)
{
 if(!s || !image || !app_config_valid(&image->config))return DRIVER_INVALID_ARG;
 if(!s->ready)return DRIVER_NOT_READY;
 /* Rescan after every uncertain result; never erase the last confirmed page. */
 persist_store_t current;uint32_t free_slot[2];driver_status_t result=scan(&current,free_slot);
 if(result!=DRIVER_OK)return result;
 *s=current;
 if(s->valid && persist_image_equal(&s->image,image))return DRIVER_OK;
 unsigned page=s->valid?s->slot/16U:0U;
 uint32_t slot=free_slot[page];
 if(slot==UINT32_MAX){page^=1U;slot=free_slot[page];}
 if(slot==UINT32_MAX){
  result=memoria_erase(page*1024U,1024U);if(result!=DRIVER_OK)return result;
  slot=page*16U;
 }
 uint8_t record[64],verify[64];uint32_t sequence=s->valid?s->sequence+1U:1U;
 if(!persist_record_encode(image,sequence,record))return DRIVER_INVALID_ARG;
 result=memoria_write(slot*64U,record,62U);if(result!=DRIVER_OK)return result;
 result=memoria_read(slot*64U,verify,64U);if(result!=DRIVER_OK)return result;
 if(memcmp(record,verify,62U)!=0 || get16(verify+62)!=UINT16_MAX)return DRIVER_IO_ERROR;
 result=memoria_write(slot*64U+62U,record+62,2U);if(result!=DRIVER_OK)return result;
 result=memoria_read(slot*64U,verify,64U);if(result!=DRIVER_OK)return result;
 persist_image_t confirmed;uint32_t confirmed_seq;
 if(!persist_record_decode(verify,&confirmed,&confirmed_seq) || confirmed_seq!=sequence || !persist_image_equal(image,&confirmed))return DRIVER_IO_ERROR;
 s->image=confirmed;s->sequence=sequence;s->slot=slot;s->origin=PERSIST_LOADED;s->valid=true;return DRIVER_OK;
}
