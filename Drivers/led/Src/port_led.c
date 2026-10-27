#include "port_led.h"
#include "main.h"
/* PC13: active-low LED on the usual F103 board. Confirm on your board. */
driver_status_t port_led_init(void) { HAL_GPIO_WritePin(LED_GPIO_Port, LED_Pin, GPIO_PIN_SET); return DRIVER_OK; }
driver_status_t port_led_set(bool on) { HAL_GPIO_WritePin(LED_GPIO_Port, LED_Pin, on ? GPIO_PIN_RESET : GPIO_PIN_SET); return DRIVER_OK; }
driver_status_t port_led_toggle(void) { HAL_GPIO_TogglePin(LED_GPIO_Port, LED_Pin); return DRIVER_OK; }
