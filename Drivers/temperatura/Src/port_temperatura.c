#include "port_temperatura.h"
#include "board_adc.h"
driver_status_t port_temperatura_init(void)
{
    return board_adc_init();
}
driver_status_t port_temperatura_read_adc(uint16_t *adc)
{
    return board_adc_read(0U, adc);
}
