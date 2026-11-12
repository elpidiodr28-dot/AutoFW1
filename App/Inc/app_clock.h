#ifndef APP_CLOCK_H
#define APP_CLOCK_H
#include "driver_status.h"
driver_status_t app_clock_init(void);
/* One time domain, task context. Observe at least every 65535 ms on hardware. */
uint32_t app_clock_ms(void);
#endif
