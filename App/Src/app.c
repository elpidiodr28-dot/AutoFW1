#include "app.h"
#include "led.h"
#include "main.h"
#include "autonode_build.h"
#if AUTONODE_FREERTOS
#include "FreeRTOS.h"
#include "task.h"

static void heartbeat(void *argument)
{
    (void)argument;
    for (;;) {
        if (led_toggle() != DRIVER_OK) Error_Handler();
        vTaskDelay(pdMS_TO_TICKS(500));
    }
}
#endif

void app_init(void)
{
    if (led_init() != DRIVER_OK) Error_Handler();
#if AUTONODE_FREERTOS
    /* Called once before the generated scheduler starts. Stack size is in words. */
    if (xTaskCreate(heartbeat, "heartbeat", 128, NULL,
                    tskIDLE_PRIORITY + 1, NULL) != pdPASS) Error_Handler();
#endif
}
