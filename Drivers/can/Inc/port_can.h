#ifndef PORT_CAN_H
#define PORT_CAN_H
#include "can_driver.h"
driver_status_t port_can_init(void);
driver_status_t port_can_send(const can_frame_t *frame);
driver_status_t port_can_receive(can_frame_t *frame);
#endif
