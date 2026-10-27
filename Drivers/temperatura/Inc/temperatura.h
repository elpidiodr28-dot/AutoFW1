#ifndef TEMPERATURA_H
#define TEMPERATURA_H
#include "driver_status.h"
driver_status_t temperatura_init(void);
driver_status_t temperatura_read(int16_t *deci_c);
#endif
