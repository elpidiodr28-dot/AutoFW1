#ifndef OBD_H
#define OBD_H
#include "isotp_sf.h"
#include "dtc.h"
typedef enum { OBD_REPLY, OBD_CLEAR, OBD_BAD_REQUEST, OBD_UNSUPPORTED, OBD_UNAVAILABLE } obd_result_t;
typedef struct {
    mediciones_muestra_t signals;
    dtc_status_t dtc;
    uint32_t dtc_updated_ms;
    bool dtc_ready;
} obd_context_t;
/* Pure encoder: OBD_CLEAR is an action, not yet a positive response. */
obd_result_t obd_handle(const isotp_sf_pdu_t *request, const obd_context_t *context,
                        uint32_t now_ms, isotp_sf_pdu_t *reply);
#endif
