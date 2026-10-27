#ifndef CAN_DRIVER_H
#define CAN_DRIVER_H
#include "driver_status.h"
typedef struct { uint32_t id; uint8_t length; bool extended; bool fd; bool brs; uint8_t data[64]; } can_frame_t;
driver_status_t can_driver_init(void);
driver_status_t can_driver_send(const can_frame_t *frame);
driver_status_t can_driver_receive(can_frame_t *frame);
#endif
