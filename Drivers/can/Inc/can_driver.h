#ifndef CAN_DRIVER_H
#define CAN_DRIVER_H
#include "driver_status.h"
typedef struct { uint32_t id; uint8_t length; bool extended; bool fd; bool brs; uint8_t data[64]; } can_frame_t;
driver_status_t can_driver_init(void);
driver_status_t can_driver_send(const can_frame_t *frame);
driver_status_t can_driver_receive(can_frame_t *frame);
typedef struct { uint32_t rx, rx_dropped, rx_rejected, errors, tx_ok, tx_errors; } can_port_stats_t;
/* send accepts into hardware; tx_result establishes completion. Task context. */
driver_status_t can_driver_receive_wait(can_frame_t *frame, uint32_t timeout_ms);
driver_status_t can_driver_tx_result(void);
driver_status_t can_driver_abort_tx(void);
driver_status_t can_driver_get_stats(can_port_stats_t *stats);
#endif
