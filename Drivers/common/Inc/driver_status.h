#ifndef DRIVER_STATUS_H
#define DRIVER_STATUS_H
#include <stdint.h>
#include <stdbool.h>
#include <stddef.h>
typedef enum { DRIVER_OK=0, DRIVER_INVALID_ARG, DRIVER_NOT_CONFIGURED,
 DRIVER_NOT_READY, DRIVER_IO_ERROR, DRIVER_TIMEOUT, DRIVER_BUSY } driver_status_t;
#endif
