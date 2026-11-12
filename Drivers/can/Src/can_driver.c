#include "can_driver.h"
#include "port_can.h"
static bool ready;
driver_status_t can_driver_init(void) {
driver_status_t status = port_can_init(); ready = (status == DRIVER_OK); return status;
}
driver_status_t can_driver_send(const can_frame_t *frame) {
if (!frame) return DRIVER_INVALID_ARG;
if (frame->id > (frame->extended ? 0x1FFFFFFFu : 0x7FFu) || frame->length > 64 || (!frame->fd && (frame->length > 8 || frame->brs))) return DRIVER_INVALID_ARG;
if (frame->fd && frame->length > 8 && frame->length != 12 && frame->length != 16 && frame->length != 20 && frame->length != 24 && frame->length != 32 && frame->length != 48 && frame->length != 64) return DRIVER_INVALID_ARG;
if (!ready) return DRIVER_NOT_READY;
return port_can_send(frame);
}
driver_status_t can_driver_receive(can_frame_t *frame) {
if (!frame) return DRIVER_INVALID_ARG;
if (!ready) return DRIVER_NOT_READY;
return port_can_receive(frame);
}
driver_status_t can_driver_receive_wait(can_frame_t *frame, uint32_t timeout_ms) {
if (!frame || timeout_ms > 1000U) return DRIVER_INVALID_ARG;
if (!ready) return DRIVER_NOT_READY;
return port_can_receive_wait(frame, timeout_ms);
}
driver_status_t can_driver_tx_result(void) { return ready ? port_can_tx_result() : DRIVER_NOT_READY; }
driver_status_t can_driver_abort_tx(void) { return ready ? port_can_abort_tx() : DRIVER_NOT_READY; }
driver_status_t can_driver_get_stats(can_port_stats_t *stats) {
if (!stats) return DRIVER_INVALID_ARG;
return port_can_get_stats(stats);
}
