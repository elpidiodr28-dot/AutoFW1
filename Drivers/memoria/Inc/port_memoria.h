#ifndef PORT_MEMORIA_H
#define PORT_MEMORIA_H
#include "memoria.h"
driver_status_t port_memoria_init(void);
driver_status_t port_memoria_read(uint32_t offset, void *data, size_t length);
driver_status_t port_memoria_write(uint32_t offset, const void *data, size_t length);
driver_status_t port_memoria_erase(uint32_t offset, size_t length);
#endif
