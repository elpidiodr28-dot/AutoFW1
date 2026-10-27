#include "memoria.h"
#include "port_memoria.h"
static bool ready;
driver_status_t memoria_init(void) {
driver_status_t status = port_memoria_init(); ready = (status == DRIVER_OK); return status;
}
driver_status_t memoria_read(uint32_t offset, void *data, size_t length) {
if (!data || !length || length > UINT32_MAX - offset) return DRIVER_INVALID_ARG;
if (!ready) return DRIVER_NOT_READY;
return port_memoria_read(offset, data, length);
}
driver_status_t memoria_write(uint32_t offset, const void *data, size_t length) {
if (!data || !length || length > UINT32_MAX - offset) return DRIVER_INVALID_ARG;
if (!ready) return DRIVER_NOT_READY;
return port_memoria_write(offset, data, length);
}
driver_status_t memoria_erase(uint32_t offset, size_t length) {
if (!length || length > UINT32_MAX - offset) return DRIVER_INVALID_ARG;
if (!ready) return DRIVER_NOT_READY;
return port_memoria_erase(offset, length);
}
