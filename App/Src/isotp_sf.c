#include "isotp_sf.h"
#include <string.h>
bool isotp_sf_decode(const can_frame_t *frame, isotp_sf_pdu_t *pdu)
{
    if (!frame || !pdu || frame->extended || frame->fd || frame->brs || frame->id > 0x7FFU ||
        frame->length < 2U || frame->length > 8U) return false;
    uint8_t n = frame->data[0];
    if (n == 0U || n > 7U || n >= frame->length) return false;
    *pdu = (isotp_sf_pdu_t){0};
    pdu->length = n;
    memcpy(pdu->data, frame->data + 1, n);
    return true;
}
bool isotp_sf_encode(uint32_t id, const isotp_sf_pdu_t *pdu, can_frame_t *frame)
{
    if (!pdu || !frame || id > 0x7FFU || pdu->length == 0U || pdu->length > 7U) return false;
    *frame = (can_frame_t){0};
    frame->id = id; frame->length = 8U; frame->data[0] = pdu->length;
    memcpy(frame->data + 1, pdu->data, pdu->length);
    return true;
}
