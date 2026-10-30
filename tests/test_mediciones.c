#include "mediciones.h"
#include "mediciones_simuladas.h"
#include <assert.h>
#include <stddef.h>
#include <stdio.h>

static bool broken_source(void *context, mediciones_valores_t *values)
{
    (void)context;
    values->rpm = 999U; /* Una lectura parcial fallida no debe publicarse. */
    return false;
}

static bool real_source(void *context, mediciones_valores_t *values)
{
    *values = *(const mediciones_valores_t *)context;
    return true;
}

static void test_measurements(void)
{
    mediciones_simuladas_t sim;
    mediciones_t dev;
    mediciones_muestra_t sample;
    mediciones_simuladas_init(&sim);
    assert(!mediciones_init(NULL, mediciones_simuladas_leer, &sim));
    assert(!mediciones_init(&dev, NULL, &sim));
    assert(mediciones_init(&dev, mediciones_simuladas_leer, &sim));
    assert(mediciones_obtener(&dev, &sample));
    assert(!sample.valores.temperatura_valida && !sample.valores.rpm_valida);
    assert(sample.secuencia == 0U && sample.actualizado_ms == 0U);
    assert(mediciones_actualizar(&dev, 100U));
    assert(mediciones_obtener(&dev, &sample));
    assert(sample.valores.temperatura_dc == 850 && sample.valores.rpm == 1000U);
    assert(sample.valores.temperatura_valida && sample.valores.rpm_valida);
    assert(sample.valores.temperatura_origen == MEDICIONES_ORIGEN_SIMULADO);
    assert(sample.valores.rpm_origen == MEDICIONES_ORIGEN_SIMULADO);
    assert(sample.secuencia == 1U && sample.actualizado_ms == 100U);
    assert(mediciones_simuladas_temperatura(&sim, 1050));
    assert(mediciones_simuladas_rpm(&sim, 3000U));
    /* Cambiar la fuente no altera la instantanea anterior hasta actualizar. */
    assert(mediciones_obtener(&dev, &sample) && sample.valores.temperatura_dc == 850);
    assert(!mediciones_simuladas_temperatura(&sim, 1501));
    assert(!mediciones_simuladas_temperatura(&sim, -551));
    assert(!mediciones_simuladas_rpm(&sim, 30001U));
    mediciones_simuladas_validez(&sim, true, false);
    assert(mediciones_actualizar(&dev, 200U));
    assert(mediciones_obtener(&dev, &sample));
    assert(sample.valores.temperatura_dc == 1050 && sample.valores.rpm == 3000U);
    assert(!sample.valores.temperatura_valida && sample.valores.rpm_valida);
    assert(sample.actualizado_ms == 200U);
    mediciones_simuladas_validez(&sim, true, true);
    mediciones_simuladas_validez(&sim, false, false);
    assert(mediciones_simuladas_rpm(&sim, 0));
    assert(mediciones_actualizar(&dev, 300U));
    assert(mediciones_obtener(&dev, &sample));
    assert(sample.valores.temperatura_valida && !sample.valores.rpm_valida);
    assert(sample.valores.rpm == 0U); /* Cero y validez son independientes. */
    mediciones_simuladas_validez(&sim, false, true);
    assert(mediciones_actualizar(&dev, UINT32_MAX - 49U));
    assert(mediciones_obtener(&dev, &sample));
    uint32_t before = sample.actualizado_ms;
    assert(mediciones_actualizar(&dev, 50U));
    assert(mediciones_obtener(&dev, &sample));
    assert((uint32_t)(sample.actualizado_ms - before) == 100U);
    assert(sample.valores.rpm_valida);
    dev.leer = broken_source;
    assert(!mediciones_actualizar(&dev, 150U));
    assert(mediciones_obtener(&dev, &sample));
    assert(!sample.valores.temperatura_valida && !sample.valores.rpm_valida);
    assert(sample.valores.rpm == 0U && sample.actualizado_ms == 150U);
    /* Una fuente real se sustituye por interfaz, sin HAL en el consumidor. */
    mediciones_valores_t real = {900, 2000U, true, true,
        MEDICIONES_ORIGEN_REAL, MEDICIONES_ORIGEN_REAL};
    assert(mediciones_init(&dev, real_source, &real));
    assert(mediciones_actualizar(&dev, 250U));
    assert(mediciones_obtener(&dev, &sample));
    assert(sample.valores.temperatura_dc == 900 && sample.valores.rpm == 2000U);
    assert(sample.valores.temperatura_origen == MEDICIONES_ORIGEN_REAL);
    assert(!mediciones_obtener(&dev, NULL));
}

int main(void)
{
    test_measurements();
    puts("PASS: muestras, validez, recuperacion, fuentes, wrap temporal");
    return 0;
}
