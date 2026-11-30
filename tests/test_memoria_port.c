#ifndef _WIN32
#define _GNU_SOURCE
#endif
#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "port_memoria.h"
#include "main.h"
#ifdef _WIN32
#include <windows.h>
#else
#include <sys/mman.h>
#endif
static bool locked=true,fail_program,corrupt_program,fail_erase,fail_unlock;
static uint8_t *const region=(uint8_t*)(uintptr_t)0x0800F800U;
HAL_StatusTypeDef HAL_FLASH_Unlock(void){if(fail_unlock)return HAL_ERROR;locked=false;return HAL_OK;}
HAL_StatusTypeDef HAL_FLASH_Lock(void){locked=true;return HAL_OK;}
HAL_StatusTypeDef HAL_FLASH_Program(uint32_t type,uint32_t address,uint64_t data)
{
    assert(!locked && type == FLASH_TYPEPROGRAM_HALFWORD &&
           address >= 0x0800F800U && address < 0x08010000U);
    if (fail_program) {
        return HAL_ERROR;
    }
    *(uint16_t *)(uintptr_t)address = corrupt_program ? 0U : (uint16_t)data;
    return HAL_OK;
}
HAL_StatusTypeDef HAL_FLASHEx_Erase(FLASH_EraseInitTypeDef *init,uint32_t *error)
{assert(!locked && init->TypeErase==FLASH_TYPEERASE_PAGES && init->PageAddress>=0x0800F800U && init->NbPages<=2U);
 *error=UINT32_MAX;if(fail_erase)return HAL_ERROR;memset((void*)(uintptr_t)init->PageAddress,0xFF,init->NbPages*1024U);return HAL_OK;}
int main(void)
{
#ifdef _WIN32
 void *mapped=VirtualAlloc((void*)(uintptr_t)0x08000000U,65536U,MEM_RESERVE|MEM_COMMIT,PAGE_READWRITE);
#else
 void *mapped=mmap((void*)(uintptr_t)0x08000000U,65536U,PROT_READ|PROT_WRITE,MAP_PRIVATE|MAP_ANONYMOUS, -1,0);
#endif
 assert(mapped==(void*)(uintptr_t)0x08000000U);memset(mapped,0xA5,65536U);memset(region,0xFF,2048U);
 assert(port_memoria_init()==DRIVER_OK);uint16_t data=0x1234U,out=0U;
 assert(port_memoria_write(2047U,&data,2U)==DRIVER_INVALID_ARG);
 assert(port_memoria_write(0U,&data,1U)==DRIVER_INVALID_ARG);
 assert(port_memoria_erase(1U,1024U)==DRIVER_INVALID_ARG);
 assert(port_memoria_erase(1024U,2048U)==DRIVER_INVALID_ARG);
 assert(port_memoria_write(0U,&data,2U)==DRIVER_OK && locked);
 assert(port_memoria_read(0U,&out,2U)==DRIVER_OK && out==0x1234U);
 assert(port_memoria_write(0U,&data,2U)==DRIVER_INVALID_ARG);
 fail_program=true;assert(port_memoria_write(2U,&data,2U)==DRIVER_IO_ERROR && locked);fail_program=false;
 corrupt_program=true;assert(port_memoria_write(2U,&data,2U)==DRIVER_IO_ERROR && locked);corrupt_program=false;
 fail_erase=true;assert(port_memoria_erase(0U,1024U)==DRIVER_IO_ERROR && locked);fail_erase=false;
 assert(port_memoria_erase(0U,1024U)==DRIVER_OK && locked && region[0]==0xFFU && region[1023]==0xFFU);
 fail_unlock=true;assert(port_memoria_write(0U,&data,2U)==DRIVER_IO_ERROR && locked);
 assert(*((uint8_t*)mapped+0xF7FFU)==0xA5U);
#ifdef _WIN32
 assert(VirtualFree(mapped,0,MEM_RELEASE));
#else
 assert(munmap(mapped,65536U)==0);
#endif
 puts("PASS: real Flash port bounds, alignment, readback, errors and relock");return 0;
}
