#ifndef PORT_TEMPERATURA_H
#define PORT_TEMPERATURA_H
#include "temperatura.h"
driver_status_t port_temperatura_init(void);
driver_status_t port_temperatura_read(int16_t *deci_c);
#endif
