#include <assert.h>
#include "uart.h"
#include "motor.h"
#include "temperatura.h"
#include "rpm.h"
#include "memoria.h"
#include "watchdog.h"
#include "can_driver.h"
int main(void) {
 uint8_t byte=0; int16_t temp=123; uint32_t rpm=456;
 assert(uart_init()==DRIVER_NOT_CONFIGURED);
 assert(uart_write(0,1,5)==DRIVER_INVALID_ARG);
 assert(uart_write(&byte,1,5)==DRIVER_NOT_READY);
 assert(motor_init()==DRIVER_NOT_CONFIGURED);
 assert(motor_set_duty(1001)==DRIVER_INVALID_ARG);
 assert(motor_stop()==DRIVER_NOT_READY);
 assert(temperatura_init()==DRIVER_NOT_CONFIGURED);
 assert(temperatura_read(&temp)==DRIVER_NOT_READY && temp==123);
 assert(rpm_init()==DRIVER_NOT_CONFIGURED);
 assert(rpm_read(&rpm)==DRIVER_NOT_READY && rpm==456);
 assert(memoria_init()==DRIVER_NOT_CONFIGURED);
 assert(memoria_read(UINT32_MAX,&byte,1)==DRIVER_INVALID_ARG);
 assert(memoria_erase(0,0)==DRIVER_INVALID_ARG);
 assert(watchdog_init()==DRIVER_NOT_CONFIGURED);
 assert(watchdog_refresh()==DRIVER_NOT_READY);
 assert(can_driver_init()==DRIVER_NOT_CONFIGURED);
 can_frame_t f={.id=0x800,.length=8};
 assert(can_driver_send(&f)==DRIVER_INVALID_ARG);
 f.id=0x700; f.fd=true; f.length=9;
 assert(can_driver_send(&f)==DRIVER_INVALID_ARG);
 f.length=12;
 assert(can_driver_send(&f)==DRIVER_NOT_READY);
 return 0;
}
