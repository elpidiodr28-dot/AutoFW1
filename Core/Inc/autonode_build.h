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
/* Hardware: NTC real en PA0. Wokwi: conservar fuente simulada. */
#ifndef AUTONODE_TEMP_SIMULADA
#define AUTONODE_TEMP_SIMULADA 1 /* AUTONODE_WOKWI*/
#endif
/* Hardware: potenciometro PA1 y salida PWM PA10, inicialmente deshabilitada. */
#ifndef AUTONODE_MOTOR_POT
#define AUTONODE_MOTOR_POT 0 /*(!AUTONODE_WOKWI)*/
#endif
#ifndef AUTONODE_CAN_LOOPBACK
#define AUTONODE_CAN_LOOPBACK 0
#endif
#ifndef AUTONODE_WATCHDOG
#define AUTONODE_WATCHDOG (!AUTONODE_WOKWI)
#endif
#ifndef AUTONODE_CAN_MCP2515
#define AUTONODE_CAN_MCP2515 0
#endif
#if (AUTONODE_WOKWI != 0 && AUTONODE_WOKWI != 1) || \
    (AUTONODE_FREERTOS != 0 && AUTONODE_FREERTOS != 1) || \
    (AUTONODE_TEMP_SIMULADA != 0 && AUTONODE_TEMP_SIMULADA != 1) || \
    (AUTONODE_MOTOR_POT != 0 && AUTONODE_MOTOR_POT != 1) || \
    (AUTONODE_CAN_LOOPBACK != 0 && AUTONODE_CAN_LOOPBACK != 1) || \
    (AUTONODE_WATCHDOG != 0 && AUTONODE_WATCHDOG != 1) || \
    (AUTONODE_CAN_MCP2515 != 0 && AUTONODE_CAN_MCP2515 != 1)
#error "AutoNode build switches must be 0 or 1"
#endif
#if AUTONODE_CAN_MCP2515 && (AUTONODE_WOKWI || AUTONODE_CAN_LOOPBACK)
#error "The MCP2515 bank profile requires physical CAN in normal mode"
#endif
#endif
