#include "app.h"
#include "led.h"
void app_init(void) { (void)led_init(); }
/* FreeRTOS tasks are intentionally not fabricated: enable the middleware in CubeMX. */
