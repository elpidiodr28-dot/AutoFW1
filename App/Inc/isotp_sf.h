#ifndef ISOTP_SF_H
#define ISOTP_SF_H
#include "can_driver.h"
typedef struct { uint8_t length; uint8_t data[7]; } isotp_sf_pdu_t;
bool isotp_sf_decode(const can_frame_t *frame, isotp_sf_pdu_t *pdu);
bool isotp_sf_encode(uint32_t id, const isotp_sf_pdu_t *pdu, can_frame_t *frame);
#endif
