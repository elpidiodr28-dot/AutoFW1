# AutoFW1 UART y señales simuladas Implementation Plan

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:executing-plans to implement this plan task-by-task. Steps use checkbox (`- [ ]`) syntax for tracking.

**Goal:** Completar y comprobar las acciones 2 y 3 sobre el proyecto AutoFW1 existente.

**Architecture:** Conservar heartbeat y completar el port UART STM32F1. Una tarea de señales publica muestras de una fuente simulada cada 100 ms; una cola separa adquisición y registro UART. La interfaz de muestras admite fuentes reales futuras.

**Tech Stack:** C, STM32F103/Blue Pill, STM32CubeIDE, HAL STM32F1, FreeRTOS 10.3.1, ST-Link/OpenOCD, terminal USB-UART.

**Spec:** ../specs/2026-10-28-uart-senales-simuladas-design.md

**Estado:** pendiente de revisión del usuario; no se implementó firmware ni se cargó la placa al escribir este plan. Ejecución propuesta: en esta sesión por el agente principal, con una comprobación antes de avanzar de entrega.

## Global Constraints
- Trabajar en AutoFW1; Blue Pill física como banco de esta etapa.
- Conservar HSI 8 MHz, TIM2 para tick HAL, SysTick para RTOS y prioridades del clon documentado.
- Conservar CAN PB8/PB9 y pines de depuración.
- LED cada 500 ms; señales cada 100 ms con vTaskDelayUntil.
- UART propuesta: USART2 PA2/TX, 115200, 8N1, sin control de flujo.
- Fuentes simuladas identificadas como SIM; validez y updated_ms por variable.
- Registro prioridad idle+1, señales idle+3; cola de 4 eventos copiados; sin espera del productor si la cola está llena.
- No trasladar el kernel/ports STM32C0 de la alarma ni sus límites NTC.
- No declarar una prueba física aprobada a partir de un build o una prueba host.

## Review Focus
- UART ausente, con error o timeout: errores explícitos y tareas de adquisición vivas.
- Muestra inválida o sin inicializar: validez falsa, sin publicar cero como lectura válida.
- Cola de registro llena: contar descartes sin bloquear la tarea de 100 ms.
- Lectura concurrente y cambio de escenario: instantáneas coherentes, sin campos de publicaciones distintas.
- Reinicio y desbordamiento temporal: estado inicial definido y cálculo de diferencias uint32_t correcto.

## Archivos y responsabilidades
- Modify: AutoFW1.ioc, Core/Inc/stm32f1xx_hal_conf.h, Core/Src/main.c, Core/Src/stm32f1xx_hal_msp.c: configuración USART2 y arranque, conservando USER CODE.
- Modify: Drivers/uart/Src/port_uart.c: HAL STM32F1 y traducción de errores; uart.c conserva su API.
- Create: App/Inc/app_log.h, App/Src/app_log.c: cola de eventos copiados, único transmisor, formato y contadores.
- Modify: App/Src/app.c: creación ordenada de servicios y tareas.
- Create: App/Inc/signals.h, App/Src/signals.c: tarea periódica, instantánea y metadatos.
- Create: App/Inc/signals_source.h: contrato de adquisición independiente de la plataforma.
- Create: App/Inc/signals_sim.h, App/Src/signals_sim.c: valores/validez controlables y fuente simulada.
- Modify: Core/Inc/autonode_build.h: selección explícita de fuente simulada independiente de AUTONODE_WOKWI.
- Modify if needed: .cproject: fuentes/includes del módulo HAL UART en configuraciones existentes.
- Test: tests/test_uart.c, tests/test_signals.c, tests/test_app_log.c, tests/fakes/: ports UART y RTOS controlados para pruebas host.
- Modify: tests/run.sh; Create: tools/test-host.ps1: ejecución de pruebas con GCC host disponible, sin depender de hardware HAL.
- Modify: LEEME_AUTONODE.md; Create: docs/evidence/uart-senales-simuladas.md: procedimiento y resultados reales.

## Entrega 1: LED y mensaje de inicio UART

**Interfaces:**
- Consumes: driver_status_t uart_init(void); driver_status_t uart_write(const uint8_t *, size_t, uint32_t).
- Produces: bool app_log_init(void); bool app_log_startup(void); uint32_t app_log_dropped(void); void app_log_task(void *).
- La cola copia eventos con tipo y tiempo; app_log_startup no guarda punteros a texto del llamador.

- [ ] **1. Revisar la base antes de editar.** Comprobar git status en AutoFW1, instrucciones AGENTS aplicables y configuración actual. Usar aislamiento de rama/worktree al ejecutar, conservando el montaje y rutas de herramientas existentes.
- [ ] **2. Registrar build inicial.** Ejecutar `powershell.exe -NoProfile -ExecutionPolicy Bypass -File tools/build.ps1 -Target Hardware`. Guardar resultado como base; no cargar Flash todavía.
- [ ] **3. Añadir pruebas de contrato UART y registro.** Casos: init fallida mantiene NOT_READY; NULL/longitud cero rechazan argumentos; HAL_OK/HAL_TIMEOUT/HAL_ERROR se traducen correctamente; startup se encola una vez por arranque; cola llena incrementa descartes; eventos copiados sobreviven a cambios del buffer del productor. Ejecutar primero y confirmar fallos por funcionalidad ausente.
- [ ] **4. Configurar USART2 TX.** Añadir PA2 y USART2 al IOC y a la inicialización coherente con el generador. Habilitar HAL UART y su fuente en build. Definir 115200/8N1, sin flujo, TX solamente, sin cambiar relojes ni CAN.
- [ ] **5. Completar port_uart.** Mantener el contrato público. Validar conversiones de size_t a la longitud HAL y rechazar timeout infinito. La implementación de registro usa timeout finito de 20 ms para líneas de hasta 128 B. Si se requieren varias transferencias, conservar un presupuesto total de tiempo acotado.
- [ ] **6. Implementar registro.** Crear cola de 4 eventos de tamaño fijo y tarea propietaria de UART; transmitir `AutoNode iniciado\r\n` desde la tarea. Contar fallas/timeout TX aparte de descartes por cola llena. Una UART fallida no detiene heartbeat. Ninguna tarea adicional transmite directamente.
- [ ] **7. Integrar arranque.** Inicializar recursos y comprobar creación de cola/tarea. Dimensionar inicialmente pila de registro a 192 palabras y conservar heartbeat a 128; confirmar uso real antes de aceptar. No arrancar un segundo scheduler.
- [ ] **8. Ejecutar pruebas host.** `powershell.exe -NoProfile -ExecutionPolicy Bypass -File tools/test-host.ps1` con GCC host disponible (parámetro -Cc si hace falta). Todas las pruebas de UART/registro y las regresiones de drivers deben pasar; sustituir el port hardware por un fake en tests.
- [ ] **9. Compilar Hardware.** Mismo comando del paso 2. Revisar mapa, ELF, advertencias y diferencias IOC/C. Compilar Wokwi únicamente como comprobación de construcción, sin declararlo funcional.
- [ ] **10. Comprobar en banco cuando esté conectado.** Confirmar adaptador UART 3,3 V: PA2 a RX y GND común. Cargar el ELF Hardware usando la sesión existente; abrir COM 115200/8N1 sin flujo y reiniciar tres veces. Capturar un mensaje de inicio por reinicio y LED alternando cada 500 ms. No usar pausas del depurador como ensayo de tiempos.
- [ ] **11. Registrar y cerrar entrega 1.** Documentar resultados reales, modelo de adaptador, conexiones, versión/ELF y limitaciones. Punto de revisión con el usuario antes de añadir señales. Commit local al cerrar el bloque si el flujo de ejecución lo contempla; no hacer push automático.

## Entrega 2: temperatura y RPM simuladas cada 100 ms

**Interfaces y datos:**
- `signal_origin_t`: SIGNAL_ORIGIN_SIMULATED y SIGNAL_ORIGIN_REAL.
- `temperature_sample_t`: int16_t deci_c; bool valid; signal_origin_t origin; uint32_t updated_ms.
- `rpm_sample_t`: uint32_t rpm; bool valid; signal_origin_t origin; uint32_t updated_ms.
- `signals_snapshot_t`: temperature_sample_t temperature; rpm_sample_t speed; uint32_t sequence.
- `bool signals_init(void)` crea recursos/estado inicial; `void signals_task(void *)` adquiere cada 100 ms; `bool signals_get(signals_snapshot_t *)` devuelve una copia coherente.
- `bool signals_source_init(void)` y `void signals_source_read(uint32_t now_ms, signals_snapshot_t *)` forman el contrato de la fuente. Los futuros adaptadores físicos llaman a los drivers existentes sin cambiar signals_get.
- `void signals_sim_set_temperature(int16_t deci_c, bool valid)` y `void signals_sim_set_rpm(uint32_t rpm, bool valid)` cambian las entradas de la próxima adquisición. Configuración inicial: 850 y 1000, válidas. Proteger copia de configuración frente a modificaciones concurrentes.
- `bool app_log_signals(const signals_snapshot_t *)` copia la muestra en la cola de la entrega 1. No mantiene un puntero al snapshot del productor.

- [ ] **12. Añadir pruebas de datos y tiempo.** Antes de primera muestra, ambas variables inválidas. Para entradas 850/1000 y now_ms=100, comprobar valores, origen SIM, validez y updated_ms=100. Repetir a 200 y verificar sequence. Probar 1050 C décimas, RPM 0/1000/3000, validez independiente, recuperación y consulta con NULL. Probar diferencias de tiempo a través del wrap de uint32_t. Ejecutar y confirmar fallo inicial.
- [ ] **13. Implementar fuente simulada.** Crear el contrato y setters anteriores, sin HAL ni dependencias del sensor NTC. Seleccionar esta fuente con una macro propia de señales, separada de AUTONODE_WOKWI. No modificar los ports reales pendientes para que aparenten éxito.
- [ ] **14. Implementar publicación.** Adquirir a una estructura local y publicar valor/metadatos/sequence en una protección breve. signals_get copia toda la estructura bajo la misma protección. Cada campo inválido conserva valid=false; el texto UART lo identifica como INVALID en lugar de un cero válido.
- [ ] **15. Añadir tarea periódica.** Prioridad idle+3, pila inicial 128 palabras, vTaskDelayUntil de 100 ms; primera adquisición al iniciar la tarea y siguientes en su calendario. Tomar el tiempo dentro de la tarea, fuera de las pausas del terminal. La adquisición y publicación no esperan a UART.
- [ ] **16. Integrar con registro.** app_log_signals encola una copia sin bloquear. Formato con enteros, sin printf de float, incluyendo secuencia, t_ms y valor/valid/origin/updated_ms por variable. Formatear en registro con buffer de hasta 128 B, comprobar truncamiento y retorno UART. Probar que ninguna línea válida excede el límite.
- [ ] **17. Probar concurrencia y saturación.** Con RTOS/port controlados, forzar cola llena y fallo UART; comprobar incremento de contadores y que las actualizaciones siguen con períodos de 100 ms. Inyectar cambios de entrada entre publicaciones y verificar que cada snapshot tiene una única sequence y metadatos coherentes. Repetir pruebas de entrega 1.
- [ ] **18. Compilar y medir recursos.** Build Hardware, revisión del mapa y medición de heap mínimo/pilas en ejecución. Las pilas iniciales son hipótesis; ajustar con evidencia. Si no hay margen, revisar tamaños/objetos antes de cambiar heap o linker. Mantener 64 KiB Flash y 20 KiB RAM conservadores del proyecto.
- [ ] **19. Validar escenarios en placa.** Captura de 60 s sin breakpoints durante la medición; verificar marcas de actualización de 100 ms, retraso máximo y ausencia de pérdidas nominales. Inyectar 85/105 C y 0/1000/3000 RPM, invalidez individual y recuperación. Probar saturación controlada de registro y continuidad de LED/señales. Los setters pueden utilizarse con GDB en ensayo funcional separado; las pausas no cuentan como medición temporal.
- [ ] **20. Guardar evidencia y revisar.** Capturas, configuración, hash ELF, heap/pilas, contadores y resultados esperados/obtenidos. Actualizar LEEME indicando qué es SIM y qué falta para señales reales. Marcar acciones 2 y 3 completas únicamente cuando sus criterios físicos estén comprobados. Mantener pendiente la validación final R8 bajo carga completa del anteproyecto.

## Reutilización del ZIP
Consultar separación driver/port y patrón de transmisión desacoplada. No copiar BSP Nucleo, HAL STM32C0, prioridades, código de alarma o parches Wokwi. Su temperatura limitada a 80 C no cubre los ensayos AutoNode.

## Revisión del plan realizada
Cobertura: mensaje de inicio, LED, fuente controlable, validez/origen/tiempo, adquisición de 100 ms, copia coherente, desacoplamiento UART, pruebas host y banco físico. Los cinco riesgos de Review Focus tienen comprobaciones en los pasos 3, 12 y 17. Interfaces y unidades se conservan entre tareas. Las pruebas físicas y recursos son pendientes reales, no resultados afirmados.