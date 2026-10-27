#ifndef AUTONODE_BUILD_H
#define AUTONODE_BUILD_H
/* Hardware is the default. Set AUTONODE_WOKWI=1 only for simulation. */
#ifndef AUTONODE_WOKWI
#define AUTONODE_WOKWI 0
#endif
/* Generated FreeRTOS middleware is integrated into this project. */
#ifndef AUTONODE_FREERTOS
#define AUTONODE_FREERTOS 1
#endif
#if (AUTONODE_WOKWI != 0 && AUTONODE_WOKWI != 1) || \
    (AUTONODE_FREERTOS != 0 && AUTONODE_FREERTOS != 1)
#error "AutoNode build switches must be 0 or 1"
#endif
#endif
