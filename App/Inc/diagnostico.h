#ifndef DIAGNOSTICO_H
#define DIAGNOSTICO_H
#include "obd.h"
#define DIAG_BUDGET_MS 200U
typedef struct { uint32_t token, admitted_ms; isotp_sf_pdu_t pdu; } diag_request_t;
typedef struct { uint32_t token, admitted_ms; obd_result_t result; isotp_sf_pdu_t pdu; } diag_reply_t;
/* Single DTC owner only. Expired requests return false without side effects. */
bool diagnostico_execute(dtc_t *dev, const diag_request_t *request,
                         const mediciones_muestra_t *sample, uint32_t now_ms,
                         diag_reply_t *reply, uint32_t *transition);
#endif
