# Persistencia Blue Pill Implementation Plan

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:executing-plans to implement this plan task-by-task. Steps use checkbox (`- [ ]`) syntax for tracking.

**Goal:** Conservar P0217/configuración en Flash interna y confirmar el borrado OBD después de verificar su durabilidad.
**Architecture:** Diario de imágenes completas en dos páginas, port Flash acotado, reloj monotónico TIM3 y tarea persistencia FIFO. Diagnóstico conserva la propiedad del DTC y correlaciona confirmaciones sin restaurar imágenes antiguas.
**Tech Stack:** C11, HAL STM32F1, FreeRTOS, MSVC, GCC ARM, Python.
**Spec:** `docs/superpowers/specs/2026-11-12-persistencia-design.md`, aprobado por el usuario.

## Global Constraints

- Región exclusiva `0x0800F800..0x0800FFFF`, dos páginas de 1024 bytes; firmware 62 KiB y RAM 20 KiB.
- Registros LE de 64 bytes, CRC-32/ISO-HDLC y commit 0xA55A al final; conservar último válido durante rotación.
- Guardar solo stored/configuración; estado físico y temporizadores se reinician. Configuración guardada se aplica al reiniciar.
- Default 1000/950, confirmación 2000 ms, antigüedad 300 ms, períodos fijos 100 ms. Rangos según diseño.
- Cola de operaciones y confirmaciones: cuatro copias cada una; persistencia Idle+1, pila inicial 256 palabras; sin Flash en ISR/sección crítica.
- TIM3 libre 1 kHz/16 bits extendido; mismo dominio de tiempo de aplicación, sin modificar TIM2/SysTick/TIM1.
- Borrado OBD 44 solo tras commit verificado y antes de 200 ms; sin UDS negativo inventado ni rollback tardío.
- Preservar cambios locales, sin commits/push ni programación automática de hardware. R8 físico sigue pendiente.

## Review Focus

- Reset/corte en medio de cada half-word o erase: recuperar anterior/nuevo válido; nunca reusar slot parcialmente escrito.
- Resultado incierto/readback fallido: escanear antes de otra escritura, no borrar la única copia vigente.
- Confirmación antigua tras clear/configuración nueva: no restaurar stored ni sobrescribir configuración futura.
- Cola llena/confirmación tardía: ninguna respuesta 44 prematura, ninguna operación reportada como durable si fue rechazada.
- Tick congelado durante Flash: plazos/antigüedad/tardanza usan reloj monotónico común y el límite de 200 ms no se alarga.

## Task 1: diario y recuperación

**Files:** crear `App/Inc/persistencia_store.h`, `App/Src/persistencia_store.c`, `tests/test_persistencia_store.c`, `tests/fakes/port_memoria_fake.c` y su header.
**Interfaces:** `app_config_t`, `persist_image_t`, `persist_store_t`; `app_config_valid`, `persist_crc32`, `persist_record_encode/decode`, `persist_store_load/save`, consumen API `memoria_*` existente.

- [ ] Escribir tests: vector CRC 123456789, bytes de registro/configuración inválida, vacío/corrupto, diez ciclos, 80 cambios con rotaciones, cortes en cada half-word, erase parcial, wrap de secuencia y readback fallido.
- [ ] Ejecutar tests RED por API ausente; implementar serialización/scan/append/rotación y deduplicación solo contra imagen verificada.
- [ ] Ejecutar GREEN del diario; asegurar configuración distinta sobrevive cambios de DTC.

## Task 2: port Flash y reloj

**Files:** completar `Drivers/memoria/Src/port_memoria.c`, reservar linker; crear `App/Inc/app_clock.h`, `App/Src/app_clock.c`, `Drivers/common/Inc/board_clock.h`, `Drivers/common/Src/board_clock.c`, `tests/test_memoria_port.c`, `tests/test_app_clock.c` y dobles HAL.
**Interfaces:** `board_clock_init/read`, `app_clock_init/ms`; port Flash conserva offsets/driver_status existentes. `app_clock_ms` es el dominio compartido de marcas/plazos.

- [ ] Tests RED de rangos/alineación/unlock-lock/errores/readback y contador wrap/ticks congelados.
- [ ] Implementar port dentro de límites linker, TIM3 sin IRQ/pines y extensión temporal protegida; fallback Wokwi identificado.
- [ ] Tests GREEN y comprobación ARM estricta de ambos ports.

## Task 3: servicio asíncrono e integración

**Files:** crear `App/Inc/persistencia.h`, `App/Src/persistencia.c`, `tests/test_persistencia.c`; modificar app/DTC/diagnóstico/comunicaciones y dobles RTOS.
**Interfaces:** boot image, operaciones/confirmaciones con generación y cookie, API de guardar configuración para reinicio, snapshot/control de banco y función de despertar diagnóstico. `diagnostico_execute` retorna intención CLEAR sin construir 44; propietario realiza borrado y solicita durabilidad.

- [ ] Tests RED de FIFO, colas llenas, resultados inciertos, ACK antiguo, config futura y bloqueo cuando confirmaciones están llenas.
- [ ] Implementar tarea única de Flash, confirmaciones no descartadas, eventos/pila y recuperación inicial antes de tareas.
- [ ] Integrar owner: generación deseada, reintento acotado solo de imagen actual, CLEAR lógico y cookie OBD; ACK no muta DTC. API local mantiene contador RAM.
- [ ] Notificación despierta diagnóstico; evaluación periódica con plazo propio, lotes acotados y bloqueo por tick. Usar reloj común en señales/OBD/DTC/CAN/logs.
- [ ] Tests de flujo 44 después de commit, fail/late sin 44, restauración/configuración, carga RX y formatos históricos.

## Task 4: validación y documentación

- [ ] Integrar nuevos tests en runners C y parser UART Python; ejecutar regresión completa.
- [ ] Enlazar ARM con límite 62 KiB; medir tamaños/pilas/colas/heap y ramas Hardware/Wokwi.
- [ ] Revisión independiente final y corrección de problemas materiales con RED/GREEN.
- [ ] Crear guía y evidencia de persistencia, actualizar informe/LEEME y guías que cambian de estado; comprobar vínculos y diff.

## Registro y preflight

- Ejecución directa en el checkout actual: el usuario aprobó implementar; no se solicita otro permiso de plan/metodología. No se altera Git ni se crean commits.
- Task1→Task2: diario consume offsets 0..2047, writes pares y erase de1024; port implementa exactamente ese contrato.
- Task1→Task3: imágenes completas incluyen configuración deseada para el próximo reinicio; no se usan snapshots de configuración activa para sobrescribirla.
- Task2→Task3: todas las marcas de aplicación pasan al mismo reloj; ticks quedan para esperas de RTOS, nunca se comparan con TIM3.
- Task3→Task4: el nuevo resultado CLEAR deja de implicar 44 inmediato; actualizar pruebas puras y de integración y documentar cambio durable.
