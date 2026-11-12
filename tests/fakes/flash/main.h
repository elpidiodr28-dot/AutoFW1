#ifndef TEST_FLASH_MAIN_H
#define TEST_FLASH_MAIN_H
#include <stdint.h>
#include <stddef.h>
typedef enum {HAL_OK,HAL_ERROR,HAL_BUSY,HAL_TIMEOUT} HAL_StatusTypeDef;
typedef struct {uint32_t TypeErase,PageAddress,NbPages,Banks;} FLASH_EraseInitTypeDef;
#define FLASH_TYPEPROGRAM_HALFWORD 1U
#define FLASH_TYPEERASE_PAGES 2U
#define FLASH_BANK_1 1U
HAL_StatusTypeDef HAL_FLASH_Unlock(void);
HAL_StatusTypeDef HAL_FLASH_Lock(void);
HAL_StatusTypeDef HAL_FLASH_Program(uint32_t type,uint32_t address,uint64_t data);
HAL_StatusTypeDef HAL_FLASHEx_Erase(FLASH_EraseInitTypeDef *init,uint32_t *error);
#endif
