#ifndef PORT_CAN_H
#define PORT_CAN_H
#include "can_driver.h"
driver_status_t port_can_init(void);
driver_status_t port_can_send(const can_frame_t *frame);
driver_status_t port_can_receive(can_frame_t *frame);
driver_status_t port_can_receive_wait(can_frame_t *frame, uint32_t timeout_ms);
driver_status_t port_can_tx_result(void);
driver_status_t port_can_abort_tx(void);
driver_status_t port_can_get_stats(can_port_stats_t *stats);
#endif
