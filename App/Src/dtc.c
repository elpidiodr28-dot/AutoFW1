#include "dtc.h"
#include <stddef.h>

#define HALF_RANGE UINT32_C(0x80000000)

const dtc_config_t dtc_default_config = {1000, 950, 2000U, 300U};

static void cancel_pending(dtc_t *dev)
{
    dev->status.pending = false;
    dev->status.pending_since_ms = 0U;
}

static void count_change(dtc_t *dev, const dtc_status_t *before)
{
    const dtc_status_t *after = &dev->status;
    if (before->pending != after->pending || before->active != after->active ||
        before->stored != after->stored || before->pending_since_ms != after->pending_since_ms)
        dev->status.changes++;
}

bool dtc_init(dtc_t *dev, const dtc_config_t *config)
{
    if (dev == NULL) return false;
    *dev = (dtc_t){0};
    if (config == NULL || config->recovery_dc >= config->activation_dc ||
        config->confirm_ms == 0U || config->confirm_ms >= HALF_RANGE ||
        config->max_age_ms == 0U || config->max_age_ms >= HALF_RANGE) return false;
    dev->config = *config;
    dev->ready = true;
    return true;
}

uint32_t dtc_update(dtc_t *dev, const mediciones_muestra_t *sample, uint32_t now_ms)
{
    if (dev == NULL || !dev->ready) return DTC_EVENT_NONE;
    dtc_status_t before = dev->status;
    uint32_t event = DTC_EVENT_NONE;
    if (sample == NULL || (uint32_t)(now_ms - sample->actualizado_ms) > dev->config.max_age_ms) {
        cancel_pending(dev);
        goto done;
    }
    if (dev->seen) {
        uint32_t sequence_delta = sample->secuencia - dev->last_sequence;
        if (sequence_delta == 0U) goto done; /* Never confirm from a repeated sample. */
        uint32_t time_delta = sample->actualizado_ms - dev->last_sample_ms;
        if (sequence_delta >= HALF_RANGE || time_delta == 0U || time_delta >= HALF_RANGE) {
            cancel_pending(dev);
            goto done;
        }
        if (time_delta > dev->config.max_age_ms) cancel_pending(dev);
    }
    dev->seen = true;
    dev->last_sequence = sample->secuencia;
    dev->last_sample_ms = sample->actualizado_ms;
    if (dev->clear_gate) {
        uint32_t since_clear = sample->actualizado_ms - dev->cleared_ms;
        if (since_clear == 0U || since_clear >= HALF_RANGE) goto done;
        dev->clear_gate = false;
    }
    if (!sample->valores.temperatura_valida) {
        cancel_pending(dev);
        goto done;
    }
    int16_t temperature = sample->valores.temperatura_dc;
    if (dev->status.active && temperature <= dev->config.recovery_dc) {
        dev->status.active = false;
        event |= DTC_EVENT_NORMAL;
    }
    if (temperature > dev->config.activation_dc &&
        (!dev->status.active || !dev->status.stored)) {
        if (!dev->status.pending) {
            dev->status.pending = true;
            dev->status.pending_since_ms = sample->actualizado_ms;
        } else if ((uint32_t)(sample->actualizado_ms - dev->status.pending_since_ms) >=
                   dev->config.confirm_ms) {
            dev->status.active = true;
            dev->status.stored = true;
            cancel_pending(dev);
            event |= DTC_EVENT_CONFIRMED;
        }
    } else {
        cancel_pending(dev);
    }
done:
    count_change(dev, &before);
    return event;
}

uint32_t dtc_clear(dtc_t *dev, uint32_t now_ms)
{
    if (dev == NULL || !dev->ready) return DTC_EVENT_NONE;
    dtc_status_t before = dev->status;
    dev->status.stored = false;
    cancel_pending(dev);
    dev->cleared_ms = now_ms;
    dev->clear_gate = true;
    count_change(dev, &before);
    return DTC_EVENT_CLEARED;
}

bool dtc_get_status(const dtc_t *dev, dtc_status_t *status)
{
    if (dev == NULL || !dev->ready || status == NULL) return false;
    *status = dev->status;
    return true;
}
