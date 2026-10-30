#ifndef MEDICIONES_H
#define MEDICIONES_H

#include <stdbool.h>
#include <stdint.h>

typedef enum {
    MEDICIONES_ORIGEN_DESCONOCIDO, MEDICIONES_ORIGEN_SIMULADO,
    MEDICIONES_ORIGEN_REAL
} mediciones_origen_t;

typedef struct {
    int16_t temperatura_dc; /* Decimas de grado Celsius; 253 = 25,3 C. */
    uint32_t rpm;
    bool temperatura_valida;
    bool rpm_valida;
    mediciones_origen_t temperatura_origen;
    mediciones_origen_t rpm_origen;
} mediciones_valores_t;

typedef struct {
    mediciones_valores_t valores;
    uint32_t actualizado_ms; /* Tiempo desde el arranque, modulo 2^32. */
    uint32_t secuencia;
} mediciones_muestra_t;

/* true: lectura completada, con validez independiente para cada variable.
 * false: fallo de la fuente; conservar valores e invalidar ambas variables.
 * Una fuente real debe respetar estas unidades y acotar su tiempo de lectura.
 */
typedef bool (*mediciones_leer_t)(void *contexto, mediciones_valores_t *valores);

typedef struct {
    mediciones_leer_t leer;
    void *contexto;
    mediciones_muestra_t muestra;
} mediciones_t;

/* Una sola tarea es propietaria del objeto y de la fuente. */
bool mediciones_init(mediciones_t *dev, mediciones_leer_t leer, void *contexto);
bool mediciones_actualizar(mediciones_t *dev, uint32_t ahora_ms);
bool mediciones_obtener(const mediciones_t *dev, mediciones_muestra_t *muestra);

#endif
