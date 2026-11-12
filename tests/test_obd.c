#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "isotp_sf.h"
#include "diagnostico.h"

static isotp_sf_pdu_t pdu(const uint8_t *data, uint8_t length)
{
    isotp_sf_pdu_t result = {0};
    result.length = length;
    memcpy(result.data, data, length);
    return result;
}

static void vector(const uint8_t *request, uint8_t n, obd_context_t *context,
                   const uint8_t expected[8])
{
    isotp_sf_pdu_t input = pdu(request, n), output;
    assert(obd_handle(&input, context, 100U, &output) == OBD_REPLY);
    can_frame_t frame;
    assert(isotp_sf_encode(0x7E8U, &output, &frame));
    assert(frame.id == 0x7E8U && frame.length == 8U && !frame.fd && !frame.extended);
    assert(memcmp(frame.data, expected, 8U) == 0);
}

int main(void)
{
    can_frame_t frame = {.id = 0x7E0U, .length = 8U, .data = {2U,1U,5U}};
    isotp_sf_pdu_t decoded;
    assert(isotp_sf_decode(&frame, &decoded) && decoded.length == 2U);
    frame.data[0] = 0U; assert(!isotp_sf_decode(&frame, &decoded));
    frame.data[0] = 8U; assert(!isotp_sf_decode(&frame, &decoded));
    frame.data[0] = 0x10U; assert(!isotp_sf_decode(&frame, &decoded));
    frame.data[0] = 7U; assert(isotp_sf_decode(&frame, &decoded));
    frame.length = 7U; assert(!isotp_sf_decode(&frame, &decoded));
    frame.length = 8U; frame.fd = true; assert(!isotp_sf_decode(&frame, &decoded));
    frame.fd = false; frame.extended = true; assert(!isotp_sf_decode(&frame, &decoded));
    assert(!isotp_sf_decode(NULL, &decoded));
    decoded.length = 8U; assert(!isotp_sf_encode(0x7E8U, &decoded, &frame));

    obd_context_t context = {0};
    context.signals.actualizado_ms = 100U;
    context.signals.valores.temperatura_valida = true;
    context.signals.valores.rpm_valida = true;
    context.signals.valores.temperatura_dc = 850;
    context.signals.valores.rpm = 1000U;
    context.dtc_ready = true;
    context.dtc_updated_ms = 100U;
    const uint8_t caps[] = {1U,0U}, temp[] = {1U,5U}, rpm[] = {1U,12U}, dtc[] = {3U};
    const uint8_t cap_bytes[8] = {6,0x41,0,8,0x10,0,0,0};
    const uint8_t temp85[8] = {3,0x41,5,0x7D,0,0,0,0};
    const uint8_t rpm1000[8] = {4,0x41,12,0x0F,0xA0,0,0,0};
    const uint8_t empty[8] = {2,0x43,0,0,0,0,0,0};
    for (unsigned i = 0U; i < 100U; ++i) {
        vector(caps,2,&context,cap_bytes); vector(temp,2,&context,temp85);
        vector(rpm,2,&context,rpm1000); vector(dtc,1,&context,empty);
    }
    context.signals.valores.temperatura_dc = 1050;
    const uint8_t temp105[8] = {3,0x41,5,0x91,0,0,0,0};
    vector(temp,2,&context,temp105);
    context.signals.valores.rpm = 3000U;
    const uint8_t rpm3000[8] = {4,0x41,12,0x2E,0xE0,0,0,0};
    vector(rpm,2,&context,rpm3000);
    context.signals.valores.rpm = 0U;
    const uint8_t stopped[8] = {4,0x41,12,0,0,0,0,0};
    vector(rpm,2,&context,stopped);
    context.dtc.stored = true;
    const uint8_t stored[8] = {4,0x43,1,2,0x17,0,0,0};
    vector(dtc,1,&context,stored);
    isotp_sf_pdu_t output, input = pdu(temp,2);
    context.signals.valores.temperatura_dc = -401;
    assert(obd_handle(&input,&context,100,&output) == OBD_UNAVAILABLE);
    context.signals.valores.temperatura_dc = 2151;
    assert(obd_handle(&input,&context,100,&output) == OBD_UNAVAILABLE);
    context.signals.valores.temperatura_dc = -395;
    assert(obd_handle(&input,&context,100,&output) == OBD_REPLY && output.data[2] == 0U);
    context.signals.valores.temperatura_dc = 2150;
    assert(obd_handle(&input,&context,100,&output) == OBD_REPLY && output.data[2] == 255U);
    context.signals.valores.temperatura_valida = false;
    assert(obd_handle(&input,&context,100,&output) == OBD_UNAVAILABLE);
    context.signals.valores.temperatura_valida = true;
    assert(obd_handle(&input,&context,401,&output) == OBD_UNAVAILABLE);
    input = pdu(rpm,2); context.signals.valores.rpm = 16384U;
    assert(obd_handle(&input,&context,100,&output) == OBD_UNAVAILABLE);
    input.data[1] = 0xFF;
    assert(obd_handle(&input,&context,100,&output) == OBD_UNSUPPORTED);
    input.length = 3;
    assert(obd_handle(&input,&context,100,&output) == OBD_BAD_REQUEST);
    input = pdu(caps,2);
    assert(obd_handle(&input,NULL,100,&output) == OBD_REPLY);

    dtc_t model; assert(dtc_init(&model,&dtc_default_config));
    model.status.stored = true; model.status.active = true;
    diag_request_t request = {.token=42U, .admitted_ms=100U, .pdu={1U,{4U}}};
    diag_reply_t reply; uint32_t transition;
    assert(!diagnostico_execute(&model,&request,&context.signals,300U,&reply,&transition));
    assert(model.status.stored); /* Expired clear has no effect. */
    assert(diagnostico_execute(&model,&request,&context.signals,299U,&reply,&transition));
    assert(reply.token == 42U && reply.result == OBD_CLEAR && reply.pdu.length == 0U);
    assert(transition == DTC_EVENT_CLEARED && !model.status.stored && model.status.active);
    request.admitted_ms = UINT32_MAX - 49U;
    model.status.stored = true;
    assert(diagnostico_execute(&model,&request,&context.signals,50U,&reply,&transition));
    assert(!model.status.stored);
    puts("PASS: ISO-TP SF, independent OBD vectors, 100 sequences and expiring clear");
    return 0;
}
