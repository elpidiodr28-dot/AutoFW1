#ifndef DTC_H
#define DTC_H

#include "mediciones.h"

typedef struct {
    int16_t activation_dc;
    int16_t recovery_dc;
    uint32_t confirm_ms;
    uint32_t max_age_ms;
} dtc_config_t;

extern const dtc_config_t dtc_default_config;

typedef struct {
    bool pending;
    bool active; /* Physical condition: clear does not imply recovery. */
    bool stored; /* RAM only in this increment. */
    uint32_t pending_since_ms;
    uint32_t changes;
} dtc_status_t;

enum {
    DTC_EVENT_NONE = 0U,
    DTC_EVENT_CONFIRMED = 1U,
    DTC_EVENT_NORMAL = 2U,
    DTC_EVENT_CLEARED = 4U
};

/* One owner; callers synchronize the published copy, not this object. */
typedef struct {
    dtc_config_t config;
    dtc_status_t status;
    uint32_t last_sequence;
    uint32_t last_sample_ms;
    uint32_t cleared_ms;
    bool seen;
    bool clear_gate;
    bool ready;
} dtc_t;

bool dtc_init(dtc_t *dev, const dtc_config_t *config);
/* Timestamp belongs to the sample; now_ms is used only to reject stale data.
 * Returns a transition mask. NULL/invalid/stale samples break confirmation,
 * without claiming that an already active condition has recovered. Successive
 * observations must be less than 2^31 ms apart to disambiguate modular order.
 */
uint32_t dtc_update(dtc_t *dev, const mediciones_muestra_t *sample, uint32_t now_ms);
/* RAM clear; a new confirmation requires samples strictly after now_ms. */
uint32_t dtc_clear(dtc_t *dev, uint32_t now_ms);
bool dtc_get_status(const dtc_t *dev, dtc_status_t *status);

#endif
