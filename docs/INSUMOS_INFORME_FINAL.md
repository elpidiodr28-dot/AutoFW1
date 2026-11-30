# Insumos para el informe final de AutoNode FW

Revisión del 28/11/2026. El banco de cierre fue una Blue Pill STM32F103C8T6 con dos ESP32, una como escáner CAN y otra como puente UART. En el firmware integrado se comprobó la lectura real del NTC por CAN, la orden de PWM desde el potenciómetro y la recuperación de CAN tras un reinicio por watchdog. La prueba de retención y borrado del DTC en Flash se hizo en una pasada aparte. La integración con la placa AutoNode HW queda para el lunes. [Checklist y capturas transcritas](../CHECKLIST_ENTREGA.md#prueba-final-de-banco-en-blue-pill) · Anteproyecto (referencia local: `Documentos Ale/Anteproyecto.pdf`).

## Anteproyecto y estado de entrega

La sección 5.1 pide ocho entregables. El repositorio reúne el código fuente y el proyecto de compilación (1 y 2), implementaciones de adquisición, CAN, diagnóstico y servicios (4 a 6) y registros de pruebas (7). Esta revisión aporta material a la descripción de arquitectura (3). La demostración con el banco equivalente avanza el entregable 8. El cuadro de abajo aplica los criterios R1–R10 de las páginas impresas 17 y 18.

| Criterio | Resultado disponible | Qué falta para el criterio completo |
| --- | --- | --- |
| R1. Inicio y FreeRTOS | Arranque comprobado en Blue Pill, con tareas, UART y respuesta CAN. Hay reinicios por corte de alimentación y por watchdog en ensayos separados. | Diez reinicios normales en la placa objetivo, con respuesta después de cada uno y control de fallas de pila. |
| R2. Señales | Temperatura simulada de 85 y 105 °C. NTC real de 27 a 32 °C por CAN al calentarlo con los dedos. Pote real por ADC y PWM aplicado de 0 %, 35,9 % y 100 % según UART, con captura eléctrica provisional cerca de 20,1 kHz. RPM simuladas. | Ensayar el perfil completo de valores y comparar la lectura física con una referencia y tolerancia acordadas. Confirmar la interfaz de RPM física con AutoNode HW. |
| R3. CAN y CAN FD | CAN clásico físico a 125 kbit/s en el banco. La imagen independiente respondió temperatura y RPM. AutoFW1 integrado respondió `TEMP` con el mismo tipo de módulo. | Campaña de 1000 tramas por sentido a 10 tramas/s, contrastando pérdidas, duplicados y contenido. CAN FD quedó fuera de esta entrega. |
| R4. Diagnóstico | Subconjunto implementado con ISO-TP Single Frame. Hay 100 secuencias con vectores independientes en host y prueba física de `TEMP` en AutoFW1. El escáner también verificó RPM contra la imagen de banco independiente. | Completar en el banco físico las 100 secuencias, incluyendo mapa de PIDs, RPM, DTC y solicitudes inválidas o no soportadas. |
| R5. P0217 | Se confirmó tras 2004 ms desde la primera muestra simulada a 105 °C. A 85 °C volvió a normal y el registro histórico se conservó. Se verificó el borrado con temperatura normal. | Capturar el pulso que dura menos de 2 s y el borrado con sobretemperatura todavía presente, seguido de reconfirmación. |
| R6. Persistencia | Se verificó un ciclo físico de guardar, cortar alimentación, recuperar, borrar y volver a arrancar. El journal tiene versión, CRC y marca de confirmación. Hay pruebas de configuración e integridad en host. | Completar los diez ciclos físicos del criterio y verificar en placa la configuración persistente y la recuperación frente a un registro de prueba inválido. |
| R7. Watchdog | **Verificado en Blue Pill.** Cinco fallas inducidas recuperaron CAN entre 1408 y 1423 ms. Una pasada adicional con NTC real recuperó la consulta a los 1414 ms. | Conservar los registros como evidencia del banco y volver a comprobar el arranque y el servicio si cambia la plataforma. |
| R8. Tiempo real | Muestreo de 100 ms y métricas de retraso, sobrepaso, heap y pila. Se capturaron intervalos de 98 a 102 ms en un arranque corto. | Dos ensayos de diez minutos con 10 solicitudes/s y registro activo, uno con cambios DTC y escrituras Flash. Verificar retraso de inicio ≤10 ms y finalización antes de la siguiente activación. |
| R9. Registro | UART con marcas de tiempo y eventos de arranque, DTC, borrado y reinicio. Durante la integración del MCP2515 se observaron líneas truncadas. Se espació el sondeo CAN y una captura posterior mostró líneas completas y `DROP=0 TXERR=0`. | Saturar el registro de forma controlada en placa y demostrar que aumenta el contador mientras siguen la adquisición y CAN. Medir el escenario nominal bajo la carga prevista. |
| R10. Integración | Demostración física con escáner equivalente, NTC, pote y recuperación de consultas en AutoFW1. La persistencia y el borrado se comprobaron físicamente por depurador y UART. | Evidencia del recorrido completo de lectura y borrado de DTC por CAN en la misma pasada, con versión y montaje. Integración en AutoNode HW. |

[Evidencia OBD de escritorio](../Pruebas/evidencias/2026-11-12-can-obd.md) · [Banco CAN físico inicial](../Pruebas/evidencias/2026-11-28-can-bluepill-esp32.md) · [Ensayo Flash](../Pruebas/evidencias/2026-11-28-evidencia-dtc-persistencia.pdf) · [Campaña R7](../Pruebas/procedimientos/PRUEBAS_WATCHDOG.md#resultado-r7-en-blue-pill-del-28112026).

### Cambio de alcance de CAN FD

En §2.2 del anteproyecto se describe el recorrido OBD-II sobre CAN clásico y un ensayo FD separado. En §§3.2–3.4, CAN FD aparece en el alcance esencial y también como transporte del diagnóstico. R3 pide una campaña propia para FD. El informe debe conservar estas referencias y explicar la decisión de la entrega. La puesta a punto de CAN clásico tomó más tiempo de lo previsto, la Blue Pill trabaja con CAN clásico y la placa de AutoNode HW estuvo disponible recién en las últimas semanas. Se priorizó validar el recorrido clásico y se dejó CAN FD como extensión. ISO-TP Multi-Frame, parámetros adicionales y Freeze Frame sí aparecen como funcionalidades no comprometidas en §3.5. Anteproyecto (referencia local: `Documentos Ale/Anteproyecto.pdf`) · [Decisión de alcance](../Pruebas/evidencias/2026-11-28-can-bluepill-esp32.md#decisión-de-alcance-sobre-can-fd).

## OBD-II en AutoNode FW

OBD-II es el diagnóstico a bordo del vehículo. Permite que un equipo externo consulte datos y códigos de falla de una ECU. En AutoNode FW usamos ese modelo de consulta y respuesta para probar una ECU académica sin depender de un vehículo. El escáner ESP32 envía una consulta, la Blue Pill toma el dato de la aplicación y devuelve una trama que el escáner interpreta. El proyecto implementa el subconjunto de servicios de la tabla, a 125 kbit/s en el banco, con el alcance y los tiempos de un montaje académico. [SAE J1979](https://saemobilus.sae.org/standards/j1979_202505-e-e-diagnostic-test-modes) · [ISO 15765-4, diagnóstico sobre CAN](https://www.iso.org/standard/78384.html).

CAN lleva la trama entre los nodos. ISO-TP indica cómo transportar su contenido. OBD-II define qué se pide y qué significa la respuesta. En nuestro Single Frame el primer byte indica cuántos bytes de aplicación siguen, con un máximo de siete. Los ceros restantes completan la trama de ocho bytes que usa el banco. La petición directa usa el identificador de 11 bits `0x7E0` y la respuesta usa `0x7E8`. El firmware admite también consultas a `0x7DF`. En la Blue Pill, el módulo externo MCP2515 se comunica por SPI y el TJA1050 conecta con el par CAN_H/CAN_L. [ISO 15765-2, transporte DoCAN](https://www.iso.org/standard/84211.html) · [Códec Single Frame](../App/Src/isotp_sf.c) · [Enlace CAN](../App/Src/can_link.c) · [Montaje](../Pruebas/procedimientos/PRUEBA_CAN_BLUEPILL_MCP2515.md).

| Servicio | Qué hace AutoFW1 | Evidencia disponible |
| --- | --- | --- |
| `01 00` | Publica el mapa de PIDs admitidos, temperatura y RPM. | Vectores en host. |
| `01 05` | Consulta temperatura. El escáner calcula `A − 40` °C. | Banco integrado, 85 °C simulados y 27–32 °C con NTC. |
| `01 0C` | Consulta RPM. El escáner calcula `(256 × A + B) / 4`. | Host para AutoFW1 y 1000 RPM en la imagen independiente de banco. |
| `03` | Lee el DTC guardado. En nuestro vector se responde con `43` y, si corresponde, el P0217 codificado. | Vectores en host. El almacenamiento del DTC se verificó aparte por UART. |
| `04` | Solicita el borrado. La aplicación envía `44` tras recibir confirmación de Flash dentro del plazo interno de diagnóstico de 200 ms. | Flujo comprobado en host y borrado persistente en placa por depurador, con captura CAN externa pendiente. |

[Implementación OBD](../App/Src/obd.c) · [Lógica de borrado y confirmaciones](../App/Src/app.c#L455) · [Vectores con bytes y longitudes](../Pruebas/procedimientos/PRUEBAS_CAN_OBD.md#consultas-y-respuestas-esperadas).

Ejemplo de la prueba física con el NTC a 27 °C.

```text
ESP32 → Blue Pill   0x7E0  02 01 05 00 00 00 00 00
Blue Pill → ESP32   0x7E8  03 41 05 43 00 00 00 00
```

`02` anuncia dos bytes de aplicación. `01` pide un dato actual y `05` identifica temperatura. En la respuesta, `03` anuncia tres bytes de aplicación, `41` confirma el servicio, `05` identifica el mismo PID y `43` hexadecimal equivale a 67 decimal. El escáner resta 40 y muestra 27 °C. Tras tocar el sensor, el dato cambió a `48` hexadecimal y el escáner mostró 32 °C. [Captura transcrita de la prueba final](../CHECKLIST_ENTREGA.md#prueba-final-de-banco-en-blue-pill).

### Pruebas del compañero

El [registro entregado por el compañero](../Pruebas/evidencias/registro-obd2-mac.txt) distingue la evidencia histórica del 12/11 de los ensayos posteriores en Mac. El 20/11 ejecutó 100 secuencias con cuatro vectores por secuencia, por un total de 400 comparaciones de respuestas en software. El bucle de `tests/test_obd.c` incluye mapa de PIDs, temperatura, RPM y lectura sin DTC. La lectura con P0217 y el borrado se verificaron en casos adicionales.

El ensayo de borrado falló al principio porque el programa de prueba atendía comunicaciones cada 100 ms y la respuesta llegaba al plazo límite. Tras ajustar esa frecuencia, el compañero reportó que pasaron `test_obd` y `test_app_dtc`. El segundo comprobó, con CAN y Flash simulados, la lectura de P0217, el borrado confirmado con `44` y la ausencia del código tras un reinicio simulado. El registro del programador acredita una carga en Blue Pill, y el parpadeo se reportó por separado. En esa sesión no quedó una captura de un escáner externo.

Para el informe, el DTC conservado y borrado tras cortar alimentación se respalda con el ensayo físico posterior por depurador y UART. El paso que sigue pendiente es registrar el recorrido físico mediante `03`, `04`, respuesta `44` y nueva consulta tras reiniciar. La foto de osciloscopio de la presentación carece de identificación de canales y de una trama decodificada asociada. [Anexo físico de DTC y Flash](../Pruebas/evidencias/2026-11-28-evidencia-dtc-persistencia.pdf).

## Por qué usamos FreeRTOS

La ECU tiene que actualizar las señales cada 100 ms, atender mensajes CAN cuando llegan, detectar fallas y escribir en Flash o UART. Elegimos FreeRTOS para dar a cada trabajo su frecuencia, prioridad y forma de espera. En este STM32 de un solo núcleo, el planificador ejecuta la tarea lista de mayor prioridad. Cuando una tarea espera una cola, una notificación o un vencimiento, se bloquea y permite que otra avance. El proyecto habilita preempción, usa un tick de 1 ms y aprovecha `vTaskDelayUntil` para sostener el período de las tareas cíclicas. El período de adquisición y el plazo de una consulta OBD son parámetros distintos. [Planificador FreeRTOS](https://developer.freertos.org/Documentation/02-Kernel/02-Kernel-features/01-Tasks-and-co-routines/04-Task-scheduling) · [Configuración local](../Core/Inc/FreeRTOSConfig.h).

### Tareas y prioridades efectivas

Las prioridades son relativas a Idle, nivel 0. Los valores de las seis tareas propuestas en §2.3 coinciden con el código. La aplicación agregó el LED de actividad y CubeIDE conserva un hilo generado de arranque sin lógica funcional. Los números de la tabla pertenecen al planificador de tareas. Las interrupciones tienen su propia escala.

| Tarea | Prioridad | Activación | Motivo de la prioridad |
| --- | ---: | --- | --- |
| Supervisión | +5 | Cada 100 ms. | Verifica progreso de comunicaciones, señales y diagnóstico y refresca el watchdog si avanzan. Trabaja brevemente y vuelve a esperar. |
| Comunicaciones | +4 | Espera acotada y hasta ocho recepciones por pasada. El MCP2515 se sondea por SPI. | Atiende CAN con poca demora y cede CPU entre pasadas. El filtro, los lotes acotados y los contadores permiten observar sobrecarga. |
| Señales | +3 | Cada 100 ms. | Lee el NTC y el potenciómetro cuando están habilitados y publica una instantánea coherente. Necesita una cadencia estable para el diagnóstico. |
| Diagnóstico | +2 | Notificaciones y evaluación periódica de 100 ms. | Es el dueño del estado DTC. Responde a consultas con la muestra publicada y delega el trabajo de Flash. |
| Persistencia | +1 | Cola de solicitudes, con una espera acotada. | Serializa el guardado y confirma el resultado sin ocupar al diagnóstico durante la escritura. Las pausas de Flash se evalúan aparte. |
| Registro | +1 | Espera bloqueado hasta que haya eventos UART. | La salida serie puede tardar. Una cola acotada permite a los productores continuar y contar los descartes cuando se llena. |
| LED de actividad | +1 | Cada 500 ms cambia de estado. | Indicador visual que comparte el nivel de las tareas auxiliares. |
| `defaultTask` | +3 | Bucle con `osDelay(1)`. | Hilo generado por CubeIDE. Su prioridad es la asignación de `osPriorityNormal` de la capa CMSIS y carece de trabajo de aplicación. |

[Creación de tareas](../App/Src/app.c#L551) · [Hilo generado](../Core/Src/main.c#L118) · [Conversión de prioridades CMSIS](../Middlewares/Third_Party/FreeRTOS/Source/CMSIS_RTOS/cmsis_os.c#L103) · Anteproyecto, §2.3 (referencia local: `Documentos Ale/Anteproyecto.pdf`).

### Colas, notificaciones y acceso a recursos

- **Colas de FreeRTOS.** Hay seis colas de cuatro elementos en el perfil MCP2515. Se usan para el registro, los comandos locales de borrado o configuración, solicitudes y respuestas de diagnóstico, y operaciones y confirmaciones de Flash. Llevan copias de los mensajes. La cola del registro admite envíos sin espera. Cuando se satura se incrementa `DROP`. Flash tiene su propia cola y controla la confirmación de cada operación. [Registro y comandos](../App/Src/app.c) · [Comunicaciones](../App/Src/comunicaciones.c) · [Persistencia](../App/Src/persistencia.c) · [FreeRTOS Queues](https://www.freertos.org/Documentation/02-Kernel/02-Kernel-features/02-Queues-mutexes-and-semaphores/01-Queues).
- **Notificaciones directas.** Comunicaciones y persistencia pueden despertar a diagnóstico mediante `xTaskNotifyGive`. Diagnóstico espera en `ulTaskNotifyTake` hasta el próximo evento o evaluación. La notificación avisa. El contenido se conserva en la cola correspondiente. [Código de diagnóstico](../App/Src/app.c) · [Documentación de notificaciones](https://github.com/FreeRTOS/FreeRTOS-Website-Content/blob/main/content/en-us/Documentation/02-Kernel/02-Kernel-features/03-Direct-to-task-notifications/01-Task-notifications.md).
- **Secciones críticas breves y un responsable por periférico.** `taskENTER_CRITICAL` y `taskEXIT_CRITICAL` protegen copias de instantáneas, contadores y operaciones breves que deben ser coherentes. Señales controla el ADC compartido entre NTC y pote, registro controla UART y persistencia controla Flash. La tarea de comunicaciones controla el SPI del MCP2515. La transmisión UART y la escritura Flash se hacen fuera de las secciones críticas de aplicación. [ADC compartido](../Drivers/common/Src/board_adc.c) · [Port MCP2515](../Drivers/can/Src/port_can_mcp2515.c).
- **Semáforos y mutex.** La aplicación y los ports del banco no crean semáforos ni mutex. El soporte de mutex está habilitado en `FreeRTOSConfig.h`. Las colas, las notificaciones, la asignación de periféricos y las secciones críticas cortas cubren la coordinación del proyecto. Tampoco se crean temporizadores de software de FreeRTOS ni grupos de eventos. El PWM y el IWDG usan periféricos de hardware. [Configuración](../Core/Inc/FreeRTOSConfig.h) · [Mecanismos de coordinación de FreeRTOS](https://docs.aws.amazon.com/freertos/latest/userguide/inter-task-coordination.html).
- **Interrupciones de CAN según el perfil.** El anteproyecto plantea recibir por interrupción. El port bxCAN coloca hasta tres tramas por callback en una cola RX de ocho elementos con `xQueueSendFromISR`. El perfil MCP2515 probado deja libre `INT` y usa sondeo SPI desde comunicaciones. Después del sondeo se usan las mismas colas de aplicación. Esta diferencia debe figurar al describir el banco. [Port bxCAN](../Drivers/can/Src/port_can.c) · [Port MCP2515](../Drivers/can/Src/port_can_mcp2515.c).

Durante la integración se vieron líneas UART cortadas y aumento de `TXERR`. Se aumentó el intervalo de sondeo de MCP2515 cuando lo permitía el plazo de espera para dejar CPU a la tarea de registro. Una captura posterior mostró `DROP=0 TXERR=0`. Este caso permite explicar por qué importan tanto la prioridad como el tiempo que la tarea permanece lista. La campaña de carga prevista en R8 queda abierta. [Registro de la integración](../Pruebas/procedimientos/PRUEBAS_WATCHDOG.md#ensayo-integrado-con-dos-esp32).

### Cuándo incorporar semáforos y mutex

En el diseño actual alcanzó con asignar cada periférico a una tarea, pasar los mensajes por colas y avisar con notificaciones directas cuando había trabajo para diagnóstico. Usamos secciones críticas breves para las copias de estado compartido. Con esa organización, agregar un semáforo o un mutex habría duplicado mecanismos que ya resolvían esas necesidades.

- **Semáforo binario para recepción CAN por interrupción.** Hoy la tarea de comunicaciones sondea el MCP2515. Si se conecta su salida `INT` a una interrupción de la Blue Pill, la rutina podría dar un semáforo binario para despertar a comunicaciones. La tarea leería por SPI y atendería todas las causas pendientes del módulo. El semáforo sería un aviso de trabajo y las tramas seguirían en el controlador hasta que se lean. Una notificación directa también sería una opción para ese aviso, ya que hay una sola tarea receptora. En ambos casos, se conservaría una espera acotada para informar progreso al supervisor aunque el bus esté en silencio. [Semáforos binarios de FreeRTOS](https://github.freertos.org/Documentation/02-Kernel/02-Kernel-features/02-Queues-mutexes-and-semaphores/02-Binary-semaphores).
- **Mutex para compartir SPI2 con memoria externa.** Si en una ampliación se agrega una memoria Flash SPI para almacenar eventos y dos tareas acceden al mismo SPI2, un mutex protegería cada transacción. Así comunicaciones y persistencia podrían usar sus propios pines de selección sin intercalar transferencias. Si comunicaciones espera mientras persistencia usa el bus, la herencia de prioridad de FreeRTOS ayuda a que persistencia termine y libere SPI. La espera del borrado o de la escritura interna de la Flash quedaría fuera del mutex. [Mutexes de FreeRTOS](https://github.freertos.org/Documentation/02-Kernel/02-Kernel-features/02-Queues-mutexes-and-semaphores/04-Mutexes).

## Material que acompaña al informe

- [Glosario UART](../Pruebas/procedimientos/PRUEBAS_UART_SENALES.md#referencia-uart-para-el-informe-final) para explicar cada tipo de línea y elegir los campos del cuerpo y del anexo.
- [Propuesta de motor DC de 9 V y medición de RPM](../Pruebas/procedimientos/PRUEBAS_PWM_POT.md#motor-y-puente-h-siguiente-etapa) como trabajo futuro.
- La sección 4.3 del anteproyecto contiene los roles previstos. En el informe conviene completar qué hizo efectivamente cada integrante y qué se trabajó en conjunto, a partir de sus registros y la confirmación del equipo. Anteproyecto, pp. 15–16 (referencia local: `Documentos Ale/Anteproyecto.pdf`).
- Para AutoNode HW, guardar modelo de MCU, pines, versión del firmware, arranque UART y primera consulta CAN si el bus queda operativo. Las fotos de PWM de PA10 y las de CAN documentan señales distintas. [Checklist de integración](../CHECKLIST_ENTREGA.md#cierre-hasta-la-entrega).

### Orden de redacción y evidencias

| Sección del informe | Qué cuenta | Qué mostrar |
| --- | --- | --- |
| Objetivo y alcance | Qué diagnóstico resuelve AutoNode FW y cómo se armó un banco independiente del vehículo. | Describir los roles de la Blue Pill, el escáner ESP32 y el puente UART. Mostrar el diagrama del tramo CAN y explicar qué placa lee los sensores. [Montaje CAN verificado](../Pruebas/evidencias/2026-11-28-diagrama-can-montaje-verificado.png). |
| Arquitectura y decisiones | Cómo se reparten las tareas en FreeRTOS, quién accede a cada periférico y cómo circula una consulta. | Usar el cuadro de prioridades y el ejemplo de `TEMP` de este documento. Referir al glosario para las demás líneas UART. |
| Proceso de integración | Primero arranque y depuración por ST-Link con lectura UART a través del puente ESP32, después CAN entre ESP32, luego la imagen CAN de banco en Blue Pill y, por último, el MCP2515 con AutoFW1 completo. | Usar el [anexo CAN](../Pruebas/evidencias/2026-11-28-can-bluepill-esp32.pdf) para el banco inicial. Explicar el ajuste del sondeo SPI al detectar registros UART truncados en el firmware integrado. [Registro del ajuste](../Pruebas/procedimientos/PRUEBAS_WATCHDOG.md#ensayo-integrado-con-dos-esp32). |
| Resultados de banco | Demostrar el cambio de 27 a 32 °C por CAN, el PWM dirigido por el pote y el reinicio con recuperación de la consulta. | Una trama `TEMP`, dos o tres muestras UART del pote y la tabla de cinco ciclos. La pasada final con NTC tardó 1,414 s. [Prueba final](../CHECKLIST_ENTREGA.md#prueba-final-de-banco-en-blue-pill) · [Cinco ciclos del watchdog](../Pruebas/procedimientos/PRUEBAS_WATCHDOG.md#resultado-r7-en-blue-pill-del-28112026). |
| Diagnóstico y persistencia | Mostrar cómo se confirma P0217, se conserva en Flash y se borra. | Usar el [anexo de DTC y Flash](../Pruebas/evidencias/2026-11-28-evidencia-dtc-persistencia.pdf) para el ensayo físico, y el [registro del compañero](../Pruebas/evidencias/registro-obd2-mac.txt) para la lectura y el borrado con CAN y Flash simulados. |
| Cambios de alcance y cierre | Explicar la decisión sobre CAN FD, los criterios abiertos y qué se comprobó en AutoNode HW. | Usar el cuadro R1–R10 de este documento. Añadir al cerrar la integración la versión cargada, el arranque UART y la captura CAN que se obtenga. |

En el cuerpo del informe alcanza con una captura o un extracto representativo por resultado. Dejar las transcripciones largas, los diagramas de cableado y las capturas adicionales en los anexos. La foto provisional de PA10 acompaña al PWM. La página 3 del anexo CAN queda reservada para una captura de ese bus.
