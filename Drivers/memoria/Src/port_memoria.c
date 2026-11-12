#include "port_memoria.h"
#include "autonode_build.h"
#include "main.h"
#include <string.h>
#define PERSIST_BASE UINT32_C(0x0800F800)
#define PERSIST_SIZE 2048U
static bool ready;
static bool range(uint32_t offset,size_t length){return length && offset<PERSIST_SIZE && length<=PERSIST_SIZE-offset;}
driver_status_t port_memoria_init(void)
{
#if AUTONODE_WOKWI
 return DRIVER_NOT_CONFIGURED;
#else
 ready=true;return DRIVER_OK;
#endif
}
driver_status_t port_memoria_read(uint32_t offset,void *data,size_t length)
{
 if(!data || !range(offset,length))return DRIVER_INVALID_ARG;
 if(!ready)return DRIVER_NOT_READY;
 memcpy(data,(const void*)(uintptr_t)(PERSIST_BASE+offset),length);return DRIVER_OK;
}
driver_status_t port_memoria_write(uint32_t offset,const void *data,size_t length)
{
 if(!data || !range(offset,length) || ((offset|length)&1U))return DRIVER_INVALID_ARG;
 if(!ready)return DRIVER_NOT_READY;
 const uint8_t *bytes=data;
 for(size_t i=0U;i<length;i+=2U)if(*(volatile const uint16_t*)(uintptr_t)(PERSIST_BASE+offset+i)!=UINT16_MAX)return DRIVER_INVALID_ARG;
 driver_status_t result=DRIVER_OK;
 if(HAL_FLASH_Unlock()!=HAL_OK){(void)HAL_FLASH_Lock();return DRIVER_IO_ERROR;}
 for(size_t i=0U;i<length;i+=2U){
  uint16_t value=(uint16_t)((uint16_t)bytes[i]|((uint16_t)bytes[i+1U]<<8));
  if(value!=UINT16_MAX && HAL_FLASH_Program(FLASH_TYPEPROGRAM_HALFWORD,PERSIST_BASE+offset+(uint32_t)i,value)!=HAL_OK){result=DRIVER_IO_ERROR;break;}
  if(*(volatile const uint16_t*)(uintptr_t)(PERSIST_BASE+offset+i)!=value){result=DRIVER_IO_ERROR;break;}
 }
 if(HAL_FLASH_Lock()!=HAL_OK)result=DRIVER_IO_ERROR;
 return result;
}
driver_status_t port_memoria_erase(uint32_t offset,size_t length)
{
 if(!range(offset,length) || offset%1024U || length%1024U)return DRIVER_INVALID_ARG;
 if(!ready)return DRIVER_NOT_READY;
 if(HAL_FLASH_Unlock()!=HAL_OK){(void)HAL_FLASH_Lock();return DRIVER_IO_ERROR;}
 FLASH_EraseInitTypeDef erase={0};uint32_t error=UINT32_MAX;
 erase.TypeErase=FLASH_TYPEERASE_PAGES;erase.PageAddress=PERSIST_BASE+offset;erase.NbPages=(uint32_t)(length/1024U);
 driver_status_t result=HAL_FLASHEx_Erase(&erase,&error)==HAL_OK && error==UINT32_MAX?DRIVER_OK:DRIVER_IO_ERROR;
 if(HAL_FLASH_Lock()!=HAL_OK)result=DRIVER_IO_ERROR;
 if(result==DRIVER_OK){for(size_t i=0U;i<length;++i)if(*(volatile const uint8_t*)(uintptr_t)(PERSIST_BASE+offset+i)!=0xFFU){result=DRIVER_IO_ERROR;break;}}
 return result;
}
