# Verificacion de tareas 2 y 3 - 29/10/2026

Proyecto: AutoFW1_Drivers_Base/AutoFW1. Plataforma de compilacion: STM32F103C8T6, Hardware Debug, HSI 8 MHz; CubeIDE 1.19.0 / GCC ARM 13.3, -O0.

- Compilacion final: 0 errores, 0 advertencias. Log en build/tareas-2-3-build.log.
- ELF: Debug/AutoFW1.elf.
- SHA-256: b56cc5f19e1f900ff03c6141f3e00cc481db1c5adecb65c6cd251548fd20224f.
- Tamano GNU size: text 23576, data 108, bss 8644 bytes. Flash text+data: 23684 bytes; RAM data+bss: 8752 bytes, incluido heap FreeRTOS de 6144. Reservas adicionales del linker: heap C 512 y pila principal 1024 bytes.
- Handlers SVC, PendSV, SysTick y TIM2 y hooks malloc/stack comprobados como simbolos fuertes unicos en el ELF.
- tests/run.ps1: pruebas C de drivers existentes, modelo de mediciones y UART aprobadas con MSVC C11 /W4 /WX. UART de host sustituido por doble configurable; no se ejecuta HAL en escritorio.
- tests/test_capture.py: 2 pruebas aprobadas, incluyendo registros sinteticos correctos y rechazo de saltos, invalidez, origen incorrecto, retraso y descartes. No son capturas fisicas.
- Uso estatico de pila reportado por GCC para app.c: logger 352 B, signals_task 88 B, heartbeat 24 B por frame; no incluye todos los callees ni equivale a marcas de agua de ejecucion.

Pendiente: carga y ejecucion en Blue Pill, observacion LED y BOOT, escenarios 85/105 C y 0/1000/3000 RPM, fallas y recuperacion, captura nominal 60 s, saturacion y medicion de margenes reales de heap/pila. No se programo hardware. No se regenero el proyecto con CubeMX; el IOC se actualizo como configuracion de referencia, manteniendo inicializacion UART en el port.

El ensayo R8 completo de 10 minutos bajo carga de CAN/diagnostico/persistencia del anteproyecto aun no corresponde a estas dos tareas. Ver PRUEBAS_UART_SENALES.md para repetir los ensayos incrementales.
