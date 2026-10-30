#include "mediciones.h"
#include <stddef.h>

bool mediciones_init(mediciones_t *dev, mediciones_leer_t leer, void *contexto)
{
    if (dev == NULL || leer == NULL) return false;
    *dev = (mediciones_t){0};
    dev->leer = leer;
    dev->contexto = contexto;
    return true;
}

bool mediciones_actualizar(mediciones_t *dev, uint32_t ahora_ms)
{
    if (dev == NULL || dev->leer == NULL) return false;
    mediciones_valores_t siguiente = dev->muestra.valores;
    bool leida = dev->leer(dev->contexto, &siguiente);
    if (!leida) {
        siguiente = dev->muestra.valores;
        siguiente.temperatura_valida = false;
        siguiente.rpm_valida = false;
    }
    dev->muestra.valores = siguiente;
    dev->muestra.actualizado_ms = ahora_ms;
    dev->muestra.secuencia++;
    return leida;
}

bool mediciones_obtener(const mediciones_t *dev, mediciones_muestra_t *muestra)
{
    if (dev == NULL || dev->leer == NULL || muestra == NULL) return false;
    *muestra = dev->muestra;
    return true;
}
