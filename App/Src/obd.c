#include "obd.h"
#include <string.h>
obd_result_t obd_handle(const isotp_sf_pdu_t *request, const obd_context_t *context,
                        uint32_t now_ms, isotp_sf_pdu_t *reply)
{
    if (!request || !reply || request->length == 0U || request->length > 7U) return OBD_BAD_REQUEST;
    *reply = (isotp_sf_pdu_t){0};
    uint8_t service = request->data[0];
    if (service == 1U) {
        if (request->length != 2U) return OBD_BAD_REQUEST;
        uint8_t pid = request->data[1];
        if (pid == 0U) {
            const uint8_t supported[6] = {0x41,0,8,0x10,0,0};
            reply->length = 6U; memcpy(reply->data,supported,6U); return OBD_REPLY;
        }
        if (pid != 5U && pid != 12U) return OBD_UNSUPPORTED;
        if (!context || (uint32_t)(now_ms-context->signals.actualizado_ms) > 300U)
            return OBD_UNAVAILABLE;
        reply->data[0] = 0x41U; reply->data[1] = pid;
        if (pid == 5U) {
            int32_t dc = context->signals.valores.temperatura_dc;
            if (!context->signals.valores.temperatura_valida || dc < -400 || dc > 2150)
                return OBD_UNAVAILABLE;
            int32_t degrees = dc >= 0 ? (dc+5)/10 : (dc-5)/10;
            reply->length = 3U; reply->data[2] = (uint8_t)(degrees+40);
        } else {
            uint32_t rpm = context->signals.valores.rpm;
            if (!context->signals.valores.rpm_valida || rpm > 16383U) return OBD_UNAVAILABLE;
            uint32_t encoded = rpm*4U;
            reply->length = 4U; reply->data[2] = (uint8_t)(encoded>>8);
            reply->data[3] = (uint8_t)encoded;
        }
        return OBD_REPLY;
    }
    if (service == 3U || service == 4U) {
        if (request->length != 1U) return OBD_BAD_REQUEST;
        if (!context || !context->dtc_ready || (uint32_t)(now_ms-context->dtc_updated_ms) > 300U)
            return OBD_UNAVAILABLE;
        if (service == 4U) return OBD_CLEAR;
        reply->length = context->dtc.stored ? 4U : 2U;
        reply->data[0] = 0x43U;
        if (context->dtc.stored) {
            reply->data[1] = 1U; reply->data[2] = 2U; reply->data[3] = 0x17U;
        }
        return OBD_REPLY;
    }
    return OBD_UNSUPPORTED;
}
