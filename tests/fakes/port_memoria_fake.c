#include "memoria_fake.h"
#include "port_memoria.h"
#include <string.h>
uint8_t mem_fake_bytes[2048];
int mem_fake_cut_words=-1,mem_fake_fail_read_at=-1;
unsigned mem_fake_reads,mem_fake_writes,mem_fake_erases;
bool mem_fake_partial_erase,mem_fake_corrupt_write;
driver_status_t mem_fake_init_status=DRIVER_NOT_CONFIGURED;
void mem_fake_reset(void)
{
 memset(mem_fake_bytes,0xFF,sizeof(mem_fake_bytes));mem_fake_cut_words=-1;mem_fake_fail_read_at=-1;
 mem_fake_reads=mem_fake_writes=mem_fake_erases=0U;mem_fake_partial_erase=mem_fake_corrupt_write=false;
 mem_fake_init_status=DRIVER_OK;
}
driver_status_t port_memoria_init(void){return mem_fake_init_status;}
driver_status_t port_memoria_read(uint32_t offset,void *data,size_t length)
{
 if(offset>2048U || length>2048U-offset)return DRIVER_INVALID_ARG;
 if(mem_fake_fail_read_at>=0 && mem_fake_reads++==(unsigned)mem_fake_fail_read_at)return DRIVER_IO_ERROR;
 memcpy(data,mem_fake_bytes+offset,length);return DRIVER_OK;
}
driver_status_t port_memoria_write(uint32_t offset,const void *data,size_t length)
{
 if(offset>2048U || length>2048U-offset || (offset|length)&1U)return DRIVER_INVALID_ARG;
 const uint8_t *bytes=data;
 for(size_t i=0U;i<length;i+=2U){
  if(mem_fake_cut_words==0)return DRIVER_IO_ERROR;
  if(mem_fake_cut_words>0)mem_fake_cut_words--;
  for(unsigned j=0U;j<2U;++j){if((mem_fake_bytes[offset+i+j]&bytes[i+j])!=bytes[i+j])return DRIVER_IO_ERROR;mem_fake_bytes[offset+i+j]&=bytes[i+j];}
  mem_fake_writes++;
 }
 if(mem_fake_corrupt_write && length)mem_fake_bytes[offset]&=0xFEU;
 return DRIVER_OK;
}
driver_status_t port_memoria_erase(uint32_t offset,size_t length)
{
 if(offset>1024U || offset%1024U || length!=1024U)return DRIVER_INVALID_ARG;
 mem_fake_erases++;memset(mem_fake_bytes+offset,0xFF,mem_fake_partial_erase?512U:length);
 return mem_fake_partial_erase?DRIVER_IO_ERROR:DRIVER_OK;
}
