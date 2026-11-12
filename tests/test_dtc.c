#include <assert.h>
#include <stdio.h>
#include "dtc.h"

static mediciones_muestra_t sample;

static dtc_t fresh(void)
{
    dtc_t dev;
    assert(dtc_init(&dev, &dtc_default_config));
    sample = (mediciones_muestra_t){0};
    sample.valores.temperatura_valida = true;
    return dev;
}

static uint32_t feed(dtc_t *dev, uint32_t ms, int16_t dc, bool valid)
{
    sample.secuencia++;
    sample.actualizado_ms = ms;
    sample.valores.temperatura_dc = dc;
    sample.valores.temperatura_valida = valid;
    return dtc_update(dev, &sample, ms);
}

static dtc_status_t state(const dtc_t *dev)
{
    dtc_status_t result;
    assert(dtc_get_status(dev, &result));
    return result;
}

static void high_until(dtc_t *dev, uint32_t start, uint32_t duration)
{
    for (uint32_t offset = 0U; offset < duration; offset += 100U)
        assert(feed(dev, start + offset, 1050, true) == DTC_EVENT_NONE);
}

static void confirm(dtc_t *dev, uint32_t start)
{
    high_until(dev, start, 2000U);
    assert(feed(dev, start + 2000U, 1050, true) == DTC_EVENT_CONFIRMED);
    assert(state(dev).active && state(dev).stored && !state(dev).pending);
}

static void test_configuration(void)
{
    dtc_t dev;
    dtc_status_t status;
    assert(!dtc_init(NULL, &dtc_default_config));
    assert(!dtc_init(&dev, NULL));
    dtc_config_t config = dtc_default_config;
    config.recovery_dc = config.activation_dc;
    assert(!dtc_init(&dev, &config));
    config = dtc_default_config;
    config.confirm_ms = 0U;
    assert(!dtc_init(&dev, &config));
    config.confirm_ms = 0x80000000U;
    assert(!dtc_init(&dev, &config));
    config = dtc_default_config;
    config.max_age_ms = 0U;
    assert(!dtc_init(&dev, &config));
    config.max_age_ms = 0x80000000U;
    assert(!dtc_init(&dev, &config));
    assert(!dtc_get_status(&dev, &status));
    assert(!dtc_get_status(NULL, &status));
    assert(!dtc_get_status(&dev, NULL));
    assert(dtc_update(NULL, NULL, 0U) == DTC_EVENT_NONE);
    assert(dtc_clear(NULL, 0U) == DTC_EVENT_NONE);
}

static void test_threshold_and_exact_duration(void)
{
    dtc_t dev = fresh();
    assert(!state(&dev).stored && !state(&dev).active && !state(&dev).pending);
    assert(feed(&dev, 0U, 850, true) == DTC_EVENT_NONE);
    assert(feed(&dev, 100U, 1000, true) == DTC_EVENT_NONE);
    assert(!state(&dev).pending);
    high_until(&dev, 200U, 2000U);
    assert(feed(&dev, 2199U, 1050, true) == DTC_EVENT_NONE);
    assert(!state(&dev).stored);
    assert(feed(&dev, 2200U, 1050, true) == DTC_EVENT_CONFIRMED);
    assert(state(&dev).active && state(&dev).stored);
    assert(feed(&dev, 2300U, 1050, true) == DTC_EVENT_NONE);
    assert(feed(&dev, 2400U, 960, true) == DTC_EVENT_NONE);
    assert(state(&dev).active);
    assert(feed(&dev, 2500U, 950, true) == DTC_EVENT_NORMAL);
    assert(!state(&dev).active && state(&dev).stored);
    assert(feed(&dev, 2600U, 850, true) == DTC_EVENT_NONE);
    assert(dtc_clear(&dev, 2700U) == DTC_EVENT_CLEARED);
    assert(!state(&dev).stored && !state(&dev).active);
}

static void test_interruptions_and_recovery(void)
{
    dtc_t dev = fresh();
    high_until(&dev, 0U, 1900U);
    assert(feed(&dev, 1900U, 1000, true) == DTC_EVENT_NONE);
    assert(!state(&dev).pending);
    high_until(&dev, 2000U, 1900U);
    assert(feed(&dev, 3900U, 1050, false) == DTC_EVENT_NONE);
    assert(!state(&dev).pending && !state(&dev).stored);
    confirm(&dev, 4000U);
    assert(feed(&dev, 6100U, 850, false) == DTC_EVENT_NONE);
    assert(state(&dev).active && state(&dev).stored);
    assert(feed(&dev, 6200U, 850, true) == DTC_EVENT_NORMAL);
    assert(state(&dev).stored);
}

static void test_repeated_stale_and_out_of_order(void)
{
    dtc_t dev = fresh();
    high_until(&dev, 0U, 1900U);
    /* A recent repeated sample cannot confirm using the consumer's clock. */
    assert(dtc_update(&dev, &sample, 2000U) == DTC_EVENT_NONE);
    assert(!state(&dev).stored);
    assert(dtc_update(&dev, &sample, 2101U) == DTC_EVENT_NONE);
    assert(!state(&dev).pending); /* 301 ms old. */
    assert(feed(&dev, 2200U, 1050, true) == DTC_EVENT_NONE);
    assert(state(&dev).pending_since_ms == 2200U);
    mediciones_muestra_t older = sample;
    older.secuencia--;
    older.actualizado_ms -= 100U;
    assert(dtc_update(&dev, &older, 2200U) == DTC_EVENT_NONE);
    assert(!state(&dev).pending);
    confirm(&dev, 2300U);

    dev = fresh();
    assert(feed(&dev, 100U, 1050, true) == DTC_EVENT_NONE);
    sample.secuencia++;
    sample.actualizado_ms = 500U; /* Timestamp in the future. */
    assert(dtc_update(&dev, &sample, 200U) == DTC_EVENT_NONE);
    assert(!state(&dev).pending);
    assert(dtc_update(&dev, NULL, 200U) == DTC_EVENT_NONE);
}

static void test_gap_and_duplicate_timestamps(void)
{
    dtc_t dev = fresh();
    high_until(&dev, 0U, 1900U);
    assert(feed(&dev, 2200U, 1050, true) == DTC_EVENT_NONE);
    assert(state(&dev).pending_since_ms == 2200U && !state(&dev).stored);
    /* A new sequence with an older or unchanged timestamp is not new evidence. */
    assert(feed(&dev, 2200U, 1050, true) == DTC_EVENT_NONE);
    assert(!state(&dev).pending);
    confirm(&dev, 2300U);
}

static void test_clear_with_active_condition(void)
{
    dtc_t dev = fresh();
    confirm(&dev, 0U);
    assert(dtc_clear(&dev, 2050U) == DTC_EVENT_CLEARED);
    assert(state(&dev).active && !state(&dev).stored && !state(&dev).pending);
    /* Reusing evidence from before the clear must not restart the timer. */
    assert(dtc_update(&dev, &sample, 2050U) == DTC_EVENT_NONE);
    assert(!state(&dev).pending);
    high_until(&dev, 2100U, 2000U);
    assert(feed(&dev, 4099U, 1050, true) == DTC_EVENT_NONE);
    assert(feed(&dev, 4100U, 1050, true) == DTC_EVENT_CONFIRMED);
    assert(state(&dev).stored);

    assert(dtc_clear(&dev, 4150U) == DTC_EVENT_CLEARED);
    assert(feed(&dev, 4200U, 960, true) == DTC_EVENT_NONE);
    assert(state(&dev).active && !state(&dev).pending && !state(&dev).stored);
    assert(feed(&dev, 4300U, 950, true) == DTC_EVENT_NORMAL);
    assert(!state(&dev).active && !state(&dev).stored);
    high_until(&dev, 4400U, 1000U);
    assert(dtc_clear(&dev, 5350U) == DTC_EVENT_CLEARED);
    assert(!state(&dev).pending);
    confirm(&dev, 5400U);
}

static void test_clear_excludes_delayed_evidence(void)
{
    dtc_t dev = fresh();
    assert(feed(&dev, 100U, 1050, true) == DTC_EVENT_NONE);
    assert(dtc_clear(&dev, 250U) == DTC_EVENT_CLEARED);
    sample.secuencia++;
    sample.actualizado_ms = 200U;
    assert(dtc_update(&dev, &sample, 260U) == DTC_EVENT_NONE);
    assert(!state(&dev).pending);
    assert(feed(&dev, 250U, 1050, true) == DTC_EVENT_NONE);
    assert(!state(&dev).pending); /* Same millisecond as the clear. */
    confirm(&dev, 300U);
}

static void test_modular_time_and_sequence(void)
{
    dtc_t dev = fresh();
    sample.secuencia = UINT32_MAX - 5U;
    confirm(&dev, UINT32_MAX - 999U);
    assert(dtc_clear(&dev, 1050U) == DTC_EVENT_CLEARED);
    confirm(&dev, 1100U);
    assert(state(&dev).changes > 0U);
    dtc_status_t before = state(&dev);
    assert(dtc_update(&dev, &sample, 3101U) == DTC_EVENT_NONE);
    assert(state(&dev).changes == before.changes);
}

int main(void)
{
    test_configuration();
    test_threshold_and_exact_duration();
    test_interruptions_and_recovery();
    test_repeated_stale_and_out_of_order();
    test_gap_and_duplicate_timestamps();
    test_clear_with_active_condition();
    test_clear_excludes_delayed_evidence();
    test_modular_time_and_sequence();
    puts("PASS: DTC thresholds, time, hysteresis, clear, stale samples and wrap");
    return 0;
}
