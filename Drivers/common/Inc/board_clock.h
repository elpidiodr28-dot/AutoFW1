#ifndef BOARD_CLOCK_H
#define BOARD_CLOCK_H
#include "driver_status.h"
/* TIM3 free-running 1-kHz counter; task context only, no timer interrupts. */
driver_status_t board_clock_init(void);
uint16_t board_clock_read(void);
#endif
