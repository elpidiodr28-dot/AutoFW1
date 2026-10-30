#include <assert.h>
#include <stdio.h>
#include "uart.h"
extern driver_status_t fake_uart_init_result, fake_uart_write_result;
int main(void) {
 uint8_t data=1;
 assert(uart_write(&data,1,50)==DRIVER_NOT_READY);
 fake_uart_init_result=DRIVER_OK;
 assert(uart_init()==DRIVER_OK);
 assert(uart_write(&data,1,50)==DRIVER_OK);
 assert(uart_write(NULL,1,50)==DRIVER_INVALID_ARG);
 assert(uart_write(&data,0,50)==DRIVER_INVALID_ARG);
 assert(uart_write(&data,65536U,50)==DRIVER_INVALID_ARG);
 assert(uart_write(&data,1,0)==DRIVER_INVALID_ARG);
 assert(uart_write(&data,1,UINT32_MAX)==DRIVER_INVALID_ARG);
 fake_uart_write_result=DRIVER_TIMEOUT;
 assert(uart_write(&data,1,50)==DRIVER_TIMEOUT);
 fake_uart_write_result=DRIVER_IO_ERROR;
 assert(uart_write(&data,1,50)==DRIVER_IO_ERROR);
 fake_uart_init_result=DRIVER_IO_ERROR;
 assert(uart_init()==DRIVER_IO_ERROR);
 assert(uart_write(&data,1,50)==DRIVER_NOT_READY);
 puts("PASS: UART argumentos, estado, timeout y errores propagados");
 return 0;
}
