#include "main.h"
#include "FreeRTOS.h"
#include "task.h"
void vApplicationMallocFailedHook(void) { Error_Handler(); }
void vApplicationStackOverflowHook(TaskHandle_t task, char *name)
{
    (void)task; (void)name; Error_Handler();
}
