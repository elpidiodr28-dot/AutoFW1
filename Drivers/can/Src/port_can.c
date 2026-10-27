#include "port_can.h"
/* TODO hardware: no pin, sensor, bus speed or memory area is assumed. */
driver_status_t port_can_init(void) { return DRIVER_NOT_CONFIGURED; }
driver_status_t port_can_send(const can_frame_t *frame) { (void)frame; return DRIVER_NOT_CONFIGURED; }
driver_status_t port_can_receive(can_frame_t *frame) { (void)frame; return DRIVER_NOT_CONFIGURED; }
