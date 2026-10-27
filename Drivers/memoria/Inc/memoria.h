#ifndef MEMORIA_H
#define MEMORIA_H
#include "driver_status.h"
driver_status_t memoria_init(void);
driver_status_t memoria_read(uint32_t offset, void *data, size_t length);
driver_status_t memoria_write(uint32_t offset, const void *data, size_t length);
driver_status_t memoria_erase(uint32_t offset, size_t length);
#endif
