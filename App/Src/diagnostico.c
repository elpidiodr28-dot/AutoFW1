#include "diagnostico.h"
#include <stddef.h>
bool diagnostico_execute(dtc_t *dev, const diag_request_t *request,
                         const mediciones_muestra_t *sample, uint32_t now_ms,
                         diag_reply_t *reply, uint32_t *transition)
{
    if (transition) *transition = DTC_EVENT_NONE;
    if (!dev || !request || !sample || !reply || !transition ||
        (uint32_t)(now_ms-request->admitted_ms) >= DIAG_BUDGET_MS) return false;
    *reply = (diag_reply_t){0}; reply->token = request->token;
    reply->admitted_ms = request->admitted_ms;
    obd_context_t context = {0}; context.signals = *sample;
    context.dtc_ready = dtc_get_status(dev,&context.dtc); context.dtc_updated_ms = now_ms;
    reply->result = obd_handle(&request->pdu,&context,now_ms,&reply->pdu);
    if (reply->result == OBD_CLEAR) {
        *transition = dtc_clear(dev,now_ms);
        /* The owner must await the correlated durable commit before 44. */
        if (*transition != DTC_EVENT_CLEARED) reply->result = OBD_UNAVAILABLE;
    }
    return true;
}
