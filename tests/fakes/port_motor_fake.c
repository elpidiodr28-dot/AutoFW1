#include "port_motor.h"
#include "port_motor_pot.h"

driver_status_t fake_motor_init_status = DRIVER_NOT_CONFIGURED;
driver_status_t fake_motor_write_status = DRIVER_OK;
driver_status_t fake_motor_stop_status = DRIVER_OK;
driver_status_t fake_motor_adc_status = DRIVER_OK;
driver_status_t fake_motor_adc_init_status = DRIVER_OK;
uint16_t fake_motor_adc = 2048U, fake_motor_duty;
unsigned fake_motor_reads, fake_motor_fail_at, fake_motor_stops;

driver_status_t port_motor_init(void) { return fake_motor_init_status; }
driver_status_t port_motor_set_duty(uint16_t duty)
{
    if (fake_motor_write_status == DRIVER_OK) fake_motor_duty = duty;
    return fake_motor_write_status;
}
driver_status_t port_motor_stop(void)
{
    ++fake_motor_stops;
    if (fake_motor_stop_status == DRIVER_OK) fake_motor_duty = 0U;
    return fake_motor_stop_status;
}
driver_status_t port_motor_pot_init(void) { return fake_motor_adc_init_status; }
driver_status_t port_motor_pot_read_adc(uint16_t *adc)
{
    ++fake_motor_reads;
    if (fake_motor_reads == fake_motor_fail_at) return DRIVER_TIMEOUT;
    if (fake_motor_adc_status != DRIVER_OK) return fake_motor_adc_status;
    *adc = fake_motor_adc;
    return DRIVER_OK;
}
