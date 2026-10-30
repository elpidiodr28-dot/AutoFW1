#ifndef MEDICIONES_SIMULADAS_H
#define MEDICIONES_SIMULADAS_H
#include "mediciones.h"

#define SIM_TEMPERATURA_MIN_DC (-550)
#define SIM_TEMPERATURA_MAX_DC 1500
#define SIM_RPM_MAX 30000U

typedef struct { mediciones_valores_t valores; } mediciones_simuladas_t;
void mediciones_simuladas_init(mediciones_simuladas_t *sim);
bool mediciones_simuladas_leer(void *contexto, mediciones_valores_t *valores);
bool mediciones_simuladas_temperatura(mediciones_simuladas_t *sim, int32_t valor_dc);
bool mediciones_simuladas_rpm(mediciones_simuladas_t *sim, uint32_t rpm);
void mediciones_simuladas_validez(mediciones_simuladas_t *sim, bool temperatura,
                                  bool valida);
#endif
