#include "port_motor_pot.h"
#include "board_adc.h"
driver_status_t port_motor_pot_init(void) { return board_adc_init(); }
driver_status_t port_motor_pot_read_adc(uint16_t *adc) { return board_adc_read(1U, adc); }
