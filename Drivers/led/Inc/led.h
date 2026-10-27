#ifndef LED_H
#define LED_H
#include "driver_status.h"
driver_status_t led_init(void);
driver_status_t led_set(bool on);
driver_status_t led_toggle(void);
#endif
