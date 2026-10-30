#include "port_temperatura.h"

driver_status_t fake_temperature_init_status = DRIVER_NOT_CONFIGURED;
driver_status_t fake_temperature_read_status = DRIVER_OK;
uint16_t fake_temperature_adc = 2048U;
unsigned fake_temperature_reads;
unsigned fake_temperature_fail_at;
bool fake_temperature_alternate;

driver_status_t port_temperatura_init(void)
{
    return fake_temperature_init_status;
}

driver_status_t port_temperatura_read_adc(uint16_t *adc)
{
    ++fake_temperature_reads;
    if (fake_temperature_fail_at == fake_temperature_reads) return DRIVER_TIMEOUT;
    if (fake_temperature_read_status != DRIVER_OK) return fake_temperature_read_status;
    *adc = (uint16_t)(fake_temperature_adc +
        (fake_temperature_alternate ? fake_temperature_reads % 2U : 0U));
    return DRIVER_OK;
}
