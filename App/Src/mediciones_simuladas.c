#include "mediciones_simuladas.h"
#include <stddef.h>

void mediciones_simuladas_init(mediciones_simuladas_t *sim)
{
    if (sim != NULL)
        sim->valores = (mediciones_valores_t){850, 1000U, true, true,
            MEDICIONES_ORIGEN_SIMULADO, MEDICIONES_ORIGEN_SIMULADO};
}

bool mediciones_simuladas_leer(void *contexto, mediciones_valores_t *valores)
{
    if (contexto == NULL || valores == NULL) return false;
    *valores = ((mediciones_simuladas_t *)contexto)->valores;
    return true;
}

bool mediciones_simuladas_temperatura(mediciones_simuladas_t *sim, int32_t valor_dc)
{
    if (sim == NULL || valor_dc < SIM_TEMPERATURA_MIN_DC ||
        valor_dc > SIM_TEMPERATURA_MAX_DC) return false;
    sim->valores.temperatura_dc = (int16_t)valor_dc;
    return true;
}

bool mediciones_simuladas_rpm(mediciones_simuladas_t *sim, uint32_t rpm)
{
    if (sim == NULL || rpm > SIM_RPM_MAX) return false;
    sim->valores.rpm = rpm;
    return true;
}

void mediciones_simuladas_validez(mediciones_simuladas_t *sim, bool temperatura,
                                  bool valida)
{
    if (sim == NULL) return;
    if (temperatura) sim->valores.temperatura_valida = valida;
    else sim->valores.rpm_valida = valida;
}
