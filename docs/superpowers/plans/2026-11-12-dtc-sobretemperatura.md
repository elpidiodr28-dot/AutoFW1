# DTC de sobretemperatura: plan de implementación

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:executing-plans to implement this plan task-by-task. Steps use checkbox (`- [ ]`) syntax for tracking.

**Goal:** Implementar el primer incremento aprobado de DTC sobre Blue Pill.

**Architecture:** Modelo C independiente de HAL/RTOS y una tarea propietaria Idle+2. Solicitudes de borrado por cola acotada, publicación por copia breve y eventos UART a través del logger existente.

**Tech Stack:** C11, STM32F103/HAL, FreeRTOS 10.3.1, MSVC y GCC ARM.

**Spec:** `docs/superpowers/specs/2026-11-12-dtc-sobretemperatura-design.md`, aprobada por el usuario el 12/11/2026.

## Global Constraints

- Activación por encima de `1000` décimas; retorno en `950` o menos; confirmación `2000 ms`; antigüedad máxima `300 ms`.
- Condición activa y DTC almacenado independientes; borrado sin persistencia en este incremento.
- Sin nuevos pines ni dependencias; preservar NTC, PWM, UART y perfiles existentes.
- Una misma muestra no confirma por reevaluación; tiempos modulares `uint32_t`.
- No programar placa ni declarar ensayos físicos realizados.

## Review Focus

- Muestras viejas, repetidas o fuera de orden no deben completar una confirmación: pruebas del modelo.
- Borrado con temperatura alta exige evidencia nueva durante 2000 ms: pruebas del modelo y adaptación.
- Borrados en ráfaga no deben monopolizar CPU ni esperar al logger: prueba de cola llena y presupuesto por ciclo.
- La nueva tarea y eventos deben caber en RAM y exponer su margen: verificar heap reservado y enlace ARM.
- UART debe conservar DATA/HEALTH y fechar eventos cuando ocurren, no cuando se transmiten: prueba de adaptación y captura Python.

## Task 1: modelo C y pruebas temporales

**Files:** crear `App/Inc/dtc.h`, `App/Src/dtc.c`, `tests/test_dtc.c`; modificar `tests/run.ps1`, `tests/run.sh`.

**Interfaces:** `bool dtc_init(dtc_t *, const dtc_config_t *)`; `uint32_t dtc_update(dtc_t *, const mediciones_muestra_t *, uint32_t ahora_ms)`; `uint32_t dtc_clear(dtc_t *, uint32_t ahora_ms)`; `bool dtc_get_status(const dtc_t *, dtc_status_t *)`. Eventos por máscara: CONFIRMED, NORMAL y CLEARED.

- [x] Escribir pruebas de límites, confirmación a 1999/2000 ms, histéresis, invalidez, vencimiento, huecos, borrado alto/normal, duplicados, orden y wrap.
- [x] Compilar y observar fallo por API todavía inexistente.
- [x] Implementar modelo, comprobar resultados y agregarlo a ambos runners.

## Task 2: tarea, cola, instantáneas y UART

**Files:** modificar `App/Inc/app.h`, `App/Src/app.c`, `Core/Inc/FreeRTOSConfig.h` si el presupuesto lo exige; crear `tests/test_app_dtc.c` y dobles RTOS mínimos en `tests/fakes/rtos/`.

**Interfaces:** `bool app_get_dtc(app_dtc_snapshot_t *)`; `bool app_dtc_request_clear(uint32_t request_id)` (aceptación sin espera). `app_dtc_snapshot_t` incluye estado, fecha, cantidad de borrados procesados e identificador del último. Variable de banco de borrado reservada a pruebas con depurador.

- [x] Escribir prueba de integración para arranque, cola llena, snapshots, borrado y salida UART; observar fallo antes de agregar la API.
- [x] Agregar tarea Idle+2 con ciclo máximo 100 ms y procesamiento acotado de cuatro solicitudes por ciclo. Publicar antes de registrar cada transición.
- [x] Ampliar logger con eventos DTC y preservar el formato anterior de muestras/HEALTH. Exponer pila de diagnóstico mediante campo separado.
- [x] Ejecutar pruebas de integración y regresión.

## Task 3: enlace y documentación

**Files:** crear `PRUEBAS_DTC.md`, `docs/evidence/2026-11-12-dtc.md`; actualizar `LEEME_AUTONODE.md`, informe de avance y estado del diseño/plan.

- [x] Compilar y enlazar todas las fuentes ARM de forma aislada, revisar advertencias, tamaño y uso estático de pila; comprobar ramas simuladas pertinentes.
- [x] Revisar cambios contra diseño; ejecutar regresión C/Python y comprobaciones documentales.
- [x] Documentar comandos, estados y UART; distinguir resultados de host/compilación de ensayos de placa pendientes.

## Registro de ejecución

- Ruling: ejecución directa en el checkout autorizado, conservando los cambios documentales existentes, sin commits automáticos ni operaciones en Git remoto; el usuario aprobó implementar en este proyecto.
- Ruling: el plan desarrolla el diseño ya aprobado y se ejecuta sin otro ciclo de aprobación, conforme a la autorización explícita del usuario.
- Baseline previo: siete ejecutables C y cinco pruebas Python aprobados antes de iniciar cambios.
- Task 1: complete. RED: `dtc.h` inexistente al compilar la prueba. GREEN: MSVC `/W4 /WX`, `test_dtc.exe`, salida 0.
- Task 2: RED: APIs/snapshot DTC inexistentes y comprobador Python rechazando líneas DTC. GREEN parcial: `test_app_dtc.exe` salida 0 y seis pruebas Python aprobadas; regresión completa pendiente.
- Ruling: heap FreeRTOS de 7680 bytes para 5376 bytes de pilas de seis tareas, seis TCB, dos colas y metadatos; el presupuesto anterior de 6144 bytes resulta insuficiente para las nuevas reservas. Se comprobará con los tamaños ARM y el enlace; margen dinámico pendiente en placa.
- Ruling: se conserva el orden STK de las tres tareas previas y se añaden DTC_STK/DTC_REJECT como campos separados; el comprobador acepta y valida los eventos DTC nuevos y sigue aceptando capturas históricas.
- Task 2: complete. `tests/run.ps1` salida 0: nueve ejecutables aprobados; `python -B tests/test_capture.py`: seis pruebas aprobadas.
- Task 3: enlace ARM de 61 fuentes aprobado sin advertencias; text/data/bss 36844/132/10380. Prueba de tamaños ARM: TCB 84, Queue 72, evento 76 bytes; reservas estimadas de heap 6480 bytes más alineación/marcador final.
- Final review: revisión independiente `review_dtc`, sin problemas bloqueantes. Se documentó el supuesto de observación separada por menos de media vuelta del contador; el muestreo periódico atraviesa el wrap correctamente según las pruebas.
- Task 3: complete. Documentación, enlace, presupuesto de memoria y revisión independiente terminados. La validación de placa permanece expresamente pendiente y no se realizaron commits, push ni programación de Flash.
