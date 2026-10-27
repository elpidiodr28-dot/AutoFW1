#include "led.h"
#include "port_led.h"
static bool ready;
driver_status_t led_init(void) {
driver_status_t status = port_led_init(); ready = (status == DRIVER_OK); return status;
}
driver_status_t led_set(bool on) {
if (!ready) return DRIVER_NOT_READY;
return port_led_set(on);
}
driver_status_t led_toggle(void) {
if (!ready) return DRIVER_NOT_READY;
return port_led_toggle();
}
