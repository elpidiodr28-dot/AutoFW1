#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "persistencia_store.h"
#include "fakes/memoria_fake.h"
static persist_image_t image(bool stored)
{persist_image_t i={0};i.config=app_config_default;i.stored=stored;return i;}
static void check_reboot(bool stored,int16_t activation)
{
 persist_store_t reboot;assert(persist_store_load(&reboot)==DRIVER_OK);
 assert(reboot.origin==PERSIST_LOADED && reboot.image.stored==stored);
 assert(reboot.image.config.dtc.activation_dc==activation);
}
int main(void)
{
 assert(persist_crc32((const uint8_t*)"123456789",9U)==0xCBF43926U);
 persist_image_t i=image(true),decoded;uint8_t record[64];uint32_t sequence;
 assert(persist_record_encode(&i,0x12345678U,record));
 const uint8_t prefix[]={0x4F,0x54,0x55,0x41,1,0,64,0,0x78,0x56,0x34,0x12,1,0,0,0,0xE8,3,0xB6,3,0xD0,7,0,0,0x2C,1,0,0,100,0,0,0,100,0,0,0};
 assert(memcmp(record,prefix,sizeof(prefix))==0 && record[62]==0x5AU && record[63]==0xA5U);
 assert(persist_record_decode(record,&decoded,&sequence) && sequence==0x12345678U && decoded.stored);
 for(unsigned b=0U;b<64U;++b){uint8_t saved=record[b];record[b]^=1U;assert(!persist_record_decode(record,&decoded,&sequence));record[b]=saved;}
 /* Semantically invalid records must fail even with an internally valid CRC. */
 const unsigned invalid_fields[]={4U,12U,16U};
 for(unsigned n=0U;n<3U;++n){uint8_t altered[64];memcpy(altered,record,64U);altered[invalid_fields[n]]=2U;
  if(n==2U)altered[17]=0U;
  uint32_t crc=persist_crc32(altered,56U);for(unsigned b=0U;b<4U;++b)altered[56U+b]=(uint8_t)(crc>>(b*8U));
  assert(!persist_record_decode(altered,&decoded,&sequence));}
 app_config_t invalid=app_config_default;invalid.dtc.activation_dc=invalid.dtc.recovery_dc;
 assert(!app_config_valid(&invalid));invalid=app_config_default;invalid.signals_period_ms=99U;assert(!app_config_valid(&invalid));
 mem_fake_reset();persist_store_t s;assert(persist_store_load(&s)==DRIVER_OK && s.origin==PERSIST_EMPTY);
 for(unsigned cycle=0U;cycle<10U;++cycle){i=image(true);i.config.dtc.activation_dc=1100;
  assert(persist_store_save(&s,&i)==DRIVER_OK);check_reboot(true,1100);
  i.stored=false;assert(persist_store_save(&s,&i)==DRIVER_OK);check_reboot(false,1100);
 }
 unsigned writes=mem_fake_writes;assert(persist_store_save(&s,&i)==DRIVER_OK && writes==mem_fake_writes);
 for(unsigned n=0U;n<80U;++n){i.stored=!i.stored;assert(persist_store_save(&s,&i)==DRIVER_OK);check_reboot(i.stored,1100);}
 assert(mem_fake_erases>0U);
 /* A torn newer record cannot hide the previous confirmed state. */
 for(int cut=0;cut<=32;++cut){mem_fake_reset();i=image(true);assert(persist_store_load(&s)==DRIVER_OK);assert(persist_store_save(&s,&i)==DRIVER_OK);
  mem_fake_cut_words=cut;i.stored=false;driver_status_t status=persist_store_save(&s,&i);
  mem_fake_cut_words=-1;check_reboot(status==DRIVER_OK?false:true,1000);
  assert(persist_store_load(&s)==DRIVER_OK);assert(persist_store_save(&s,&i)==DRIVER_OK);check_reboot(false,1000);
 }
 mem_fake_reset();assert(persist_store_load(&s)==DRIVER_OK);i=image(false);
 for(unsigned n=0U;n<32U;++n){i.stored=!i.stored;assert(persist_store_save(&s,&i)==DRIVER_OK);}
 mem_fake_partial_erase=true;i.stored=!i.stored;assert(persist_store_save(&s,&i)==DRIVER_IO_ERROR);
 mem_fake_partial_erase=false;check_reboot(!i.stored,1000);
 assert(persist_store_save(&s,&i)==DRIVER_OK);check_reboot(i.stored,1000);
 for(int cut=0;cut<=32;++cut){mem_fake_reset();assert(persist_store_load(&s)==DRIVER_OK);i=image(false);
  for(unsigned n=0U;n<32U;++n){i.stored=!i.stored;assert(persist_store_save(&s,&i)==DRIVER_OK);}
  mem_fake_cut_words=cut;i.stored=true;driver_status_t status=persist_store_save(&s,&i);
  mem_fake_cut_words=-1;check_reboot(status==DRIVER_OK,1000);
 }
 mem_fake_reset();assert(persist_store_load(&s)==DRIVER_OK);i=image(true);assert(persist_store_save(&s,&i)==DRIVER_OK);
 /* Corrupt the only record: reject, never restore partial configuration. */
 mem_fake_bytes[20]^=1U;assert(persist_store_load(&s)==DRIVER_OK && s.origin==PERSIST_INVALID && !s.image.stored);
 /* Known-valid fixtures at the uint32 wrap. */
 mem_fake_reset();assert(persist_record_encode(&i,UINT32_MAX,mem_fake_bytes));i.stored=false;
 assert(persist_record_encode(&i,0U,mem_fake_bytes+64));assert(persist_store_load(&s)==DRIVER_OK && !s.image.stored && s.sequence==0U);
 i.stored=true;mem_fake_reads=0;mem_fake_fail_read_at=32;
 assert(persist_store_save(&s,&i)==DRIVER_IO_ERROR);mem_fake_fail_read_at=-1;check_reboot(false,1000);
 assert(persist_store_save(&s,&i)==DRIVER_OK);check_reboot(true,1000);
 mem_fake_reads=0;mem_fake_fail_read_at=33;i.stored=false;
 assert(persist_store_save(&s,&i)==DRIVER_IO_ERROR);mem_fake_fail_read_at=-1;
 check_reboot(false,1000); /* Commit reached Flash; its ACK/readback was lost. */
 assert(persist_store_save(&s,&i)==DRIVER_OK);check_reboot(false,1000);
 mem_fake_bytes[s.slot*64U+20U]^=1U;check_reboot(true,1000); /* Fall back to older valid record. */
 puts("PASS: persistent journal, CRC, 10 reset cycles, rotations, halfword cuts and sequence wrap");return 0;
}
