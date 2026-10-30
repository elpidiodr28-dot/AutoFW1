#include "temperatura.h"
#include "port_temperatura.h"
#include "temperatura_config.h"
#include <math.h>

static bool ready;
driver_status_t temperatura_init(void) {
    driver_status_t status = port_temperatura_init();
    ready = (status == DRIVER_OK);
    return status;
}
driver_status_t temperatura_read(int16_t *deci_c) {
    if (deci_c == NULL) return DRIVER_INVALID_ARG;
    temperatura_muestra_t sample;
    driver_status_t status = temperatura_sample(&sample);
    if (status == DRIVER_OK) *deci_c = sample.deci_c;
    return status;
}

driver_status_t temperatura_convertir_adc(uint16_t adc, int16_t *deci_c)
{
    if (deci_c == NULL) return DRIVER_INVALID_ARG;
    if (adc <= TEMPERATURA_ADC_MARGEN ||
        adc >= TEMPERATURA_ADC_MAX - TEMPERATURA_ADC_MARGEN) return DRIVER_IO_ERROR;
    float ratio = (float)adc / (float)(TEMPERATURA_ADC_MAX - adc);
#if !TEMPERATURA_NTC_A_GND
    ratio = 1.0f / ratio;
#endif
    float resistance = TEMPERATURA_R_FIJA_OHM * ratio;
    float inverse_k = 1.0f / 298.15f +
        logf(resistance / TEMPERATURA_NTC_R25_OHM) / TEMPERATURA_NTC_BETA_K;
    if (!isfinite(inverse_k) || inverse_k <= 0.0f) return DRIVER_IO_ERROR;
    float dc = (1.0f / inverse_k - 273.15f) * 10.0f;
    if (!isfinite(dc) || dc < (float)TEMPERATURA_MIN_DC ||
        dc > (float)TEMPERATURA_MAX_DC) return DRIVER_IO_ERROR;
    *deci_c = (int16_t)(dc >= 0.0f ? dc + 0.5f : dc - 0.5f);
    return DRIVER_OK;
}

driver_status_t temperatura_sample(temperatura_muestra_t *sample)
{
    if (sample == NULL) return DRIVER_INVALID_ARG;
    *sample = (temperatura_muestra_t){UINT16_MAX, 0U, 0};
    if (!ready) return DRIVER_NOT_READY;
    uint32_t sum = 0U;
    for (unsigned i = 0U; i < TEMPERATURA_PROMEDIO; ++i) {
        uint16_t adc;
        driver_status_t status = port_temperatura_read_adc(&adc);
        if (status != DRIVER_OK) return status;
        /* Rechazar rieles antes de promediar: no ocultar desconexiones. */
        if (adc <= TEMPERATURA_ADC_MARGEN ||
            adc >= TEMPERATURA_ADC_MAX - TEMPERATURA_ADC_MARGEN) {
            sample->adc = adc;
            sample->mv = (uint16_t)((uint32_t)adc * TEMPERATURA_VDDA_MV / TEMPERATURA_ADC_MAX);
            return DRIVER_IO_ERROR;
        }
        sum += adc;
    }
    sample->adc = (uint16_t)((sum + TEMPERATURA_PROMEDIO / 2U) / TEMPERATURA_PROMEDIO);
    sample->mv = (uint16_t)((uint32_t)sample->adc * TEMPERATURA_VDDA_MV / TEMPERATURA_ADC_MAX);
    return temperatura_convertir_adc(sample->adc, &sample->deci_c);
}
