#include <assert.h>
#include <stdio.h>
#include "app_clock.h"
#include "board_clock.h"
static uint16_t counter;static unsigned critical;
void test_enter_critical(void){critical++;}
void test_exit_critical(void){assert(critical);critical--;}
driver_status_t board_clock_init(void){counter=65530U;return DRIVER_OK;}
uint16_t board_clock_read(void){assert(critical);return counter;}
int main(void)
{
 assert(app_clock_init()==DRIVER_OK);assert(app_clock_ms()==0U);
 counter=4U;assert(app_clock_ms()==10U);
 counter=1004U;assert(app_clock_ms()==1010U);
 /* No RTOS ticks run during the simulated erase. Time must still pass. */
 counter+=40U;assert(app_clock_ms()==1050U);
 for(unsigned i=0U;i<70000U;++i){counter=(uint16_t)(counter+100U);(void)app_clock_ms();}
 assert(app_clock_ms()==7001050U && critical==0U);
 puts("PASS: monotonic application clock, counter wrap and frozen RTOS ticks");return 0;
}
