#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include "temperatura.h"
#include "temperatura_config.h"

extern driver_status_t fake_temperature_init_status, fake_temperature_read_status;
extern uint16_t fake_temperature_adc;
extern unsigned fake_temperature_reads, fake_temperature_fail_at;
extern bool fake_temperature_alternate;

static void conversion(uint16_t adc, int expected)
{
#if !TEMPERATURA_NTC_A_GND
    adc = (uint16_t)(4095U - adc);
#endif
    int16_t dc = -1234;
    assert(temperatura_convertir_adc(adc, &dc) == DRIVER_OK);
    assert(abs(dc - expected) <= 2); /* Cuantizacion de ADC y redondeo. */
}

int main(void)
{
    int16_t dc = 123;
    temperatura_muestra_t sample;
    assert(temperatura_read(NULL) == DRIVER_INVALID_ARG);
    assert(temperatura_sample(NULL) == DRIVER_INVALID_ARG);
    assert(temperatura_read(&dc) == DRIVER_NOT_READY && dc == 123);
    assert(temperatura_sample(&sample) == DRIVER_NOT_READY && sample.adc == UINT16_MAX);
    assert(temperatura_convertir_adc(2048U, NULL) == DRIVER_INVALID_ARG);
    /* Vectores del modelo B3950, R25=Rdiv=10k; incluyen 85 y 105 C. */
    conversion(3156U, 0);
    conversion(2048U, 250);
    conversion(1081U, 500);
    conversion(401U, 850);
    conversion(234U, 1050);
    conversion(3740U, -200);
    for (unsigned adc = 0U; adc <= 4095U; ++adc) {
        driver_status_t status = temperatura_convertir_adc((uint16_t)adc, &dc);
        if (status == DRIVER_OK) assert(dc >= -400 && dc <= 1500);
    }
    const uint16_t invalid[] = {0U, 4U, 4091U, 4095U, UINT16_MAX};
    for (unsigned i = 0U; i < sizeof(invalid) / sizeof(invalid[0]); ++i) {
        dc = 123;
        assert(temperatura_convertir_adc(invalid[i], &dc) == DRIVER_IO_ERROR && dc == 123);
    }
    fake_temperature_init_status = DRIVER_OK;
    assert(temperatura_init() == DRIVER_OK);
    fake_temperature_adc = 2047U;
    fake_temperature_alternate = true;
    assert(temperatura_sample(&sample) == DRIVER_OK);
    assert(sample.adc == 2048U && sample.mv >= 1649U && sample.mv <= 1651U);
    assert(sample.deci_c == 250 && fake_temperature_reads == 8U);
    fake_temperature_alternate = false;
    fake_temperature_adc = 0U;
    assert(temperatura_sample(&sample) == DRIVER_IO_ERROR && sample.adc == 0U);
    fake_temperature_adc = 4095U;
    assert(temperatura_sample(&sample) == DRIVER_IO_ERROR && sample.adc == 4095U);
    dc = 123;
    assert(temperatura_read(&dc) == DRIVER_IO_ERROR && dc == 123);
    fake_temperature_adc = 2048U;
    fake_temperature_fail_at = fake_temperature_reads + 3U;
    assert(temperatura_sample(&sample) == DRIVER_TIMEOUT && sample.adc == UINT16_MAX);
    assert(temperatura_read(&dc) == DRIVER_OK && dc == 250); /* Recuperacion. */
    fake_temperature_read_status = DRIVER_IO_ERROR;
    assert(temperatura_read(&dc) == DRIVER_IO_ERROR && dc == 250);
    fake_temperature_init_status = DRIVER_IO_ERROR;
    assert(temperatura_init() == DRIVER_IO_ERROR);
    assert(temperatura_read(&dc) == DRIVER_NOT_READY && dc == 250);
    puts("PASS: NTC conversion, promedio, fallas y recuperacion");
    return 0;
}
