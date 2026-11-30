# AutoNode FW: informe de avance respecto del anteproyecto

> **Revisión posterior del mismo día:** este informe describe la etapa DTC/CAN anterior al código de persistencia presente en el repositorio actual. Para el inventario actualizado, las diferencias documentales y las tareas por módulo, consultar [Estado y plan modular](PLAN_MODULAR_ANTEPROYECTO.md). Las afirmaciones siguientes sobre memoria sin implementar, DTC solo en RAM y presupuesto de tareas/heap son históricas; no describen el código actual. Sus resultados de pruebas tampoco validan automáticamente ese incremento.

Fecha de revisión: **12 de noviembre de 2026**.  
Documento base: Anteproyecto AutoNode FW: ECU de diagnóstico OBD-II (referencia local: `Documentos Ale/Anteproyecto.pdf`), entregado con fecha 10 de septiembre de 2026.
El archivo entregado por el usuario como `E-275258-0.pdf` es idéntico a esta copia del repositorio, comprobado mediante SHA-256 el 12/11/2026: `bdcbbe1d244e78f06351cb0d835b68623a2818fef3f36bc404c61371638fa65e`.  
Repositorio revisado: `AutoFW1_Drivers_Base/AutoFW1`.  
Versión base del código: `3d7decdfe84e255f3bf55f22782388292e02cdfc`, más los incrementos locales del 12/11/2026 de [DTC](../Pruebas/evidencias/2026-11-12-dtc.md) y [CAN/OBD en loopback](../Pruebas/evidencias/2026-11-12-can-obd.md).

## 1. Propósito y alcance del informe

Este informe documenta los avances existentes en el repositorio y su relación con los objetivos, módulos y criterios de aceptación del anteproyecto. Describe la implementación disponible, su funcionamiento y la evidencia conservada, e identifica las partes que todavía requieren desarrollo o validación.

El anteproyecto propone una ECU de diagnóstico sobre STM32 y FreeRTOS, con adquisición de temperatura y RPM, comunicaciones CAN/CAN FD, diagnóstico OBD-II, gestión de códigos de falla (DTC), registro, persistencia y recuperación mediante watchdog. El desarrollo actual proporciona una base de ejecución, adquisición y observación para avanzar hacia esa ECU.

La plataforma de esta etapa es una **Blue Pill STM32F103C8T6**, con reloj interno HSI de 8 MHz. La documentación del repositorio identifica STM32G491 como plataforma final prevista. Los resultados de Blue Pill corresponden a un banco de desarrollo y todavía no acreditan la integración sobre AutoNode HW.

En el informe se distinguen tres situaciones:

- **Implementado:** existe código que realiza la función descrita. Se indica por separado cómo se verificó.
- **Base o implementación parcial:** existen interfaces, configuración o parte de la función, pero falta completar el comportamiento comprometido.
- **Pendiente:** la función no está implementada o no se dispone de evidencia del ensayo requerido.

La presencia de un archivo de driver, una compilación correcta o una prueba con datos simulados no demuestra por sí sola el funcionamiento del periférico físico ni la aprobación de un requisito completo.

## 2. Resumen del avance

| Área del anteproyecto | Avance disponible | Límite actual |
|---|---|---|
| Arquitectura FreeRTOS, §§2.3 y 3.1 | Kernel integrado; tareas de señales, registro, diagnóstico, comunicaciones y heartbeat; prioridades, temporización y colas | Faltan persistencia y supervisión; validación temporal integrada pendiente |
| Adquisición y gestión de señales, §§1.5 y 3.1 | Modelo común de temperatura/RPM con origen, validez, secuencia y tiempo; temperatura mediante NTC en PA0 | RPM permanece simulada; adquisición física y exactitud térmica pendientes de ensayos documentados |
| Registro UART, §§2.4 y 3.1 | Inicio, muestras, salud, DTC, métricas CAN y respuestas; salida desacoplada mediante cola | Faltan eventos de los servicios aún no desarrollados y capturas físicas de la versión actual |
| Comunicación CAN, §3.1 | Port bxCAN, filtros, cola RX y TX confirmado/aborto; loopback predeterminado y modo normal seleccionable | Pruebas físicas de loopback y bus entre placas pendientes; no hay CAN FD en STM32F103 |
| ISO-TP, OBD-II y DTC, §3.3 | Single Frame; PIDs 00/05/0C, servicios 03/04, P0217 y borrado por tarea propietaria; retención en RAM | Subconjunto limitado; sin multitrama, persistencia ni validación física integrada |
| Configuración y persistencia, §2.5 | Parámetros de compilación e interfaces de memoria | No hay servicio de configuración persistente ni almacenamiento de DTC |
| Watchdog y recuperación, §2.4 | Detección de ciertos errores de asignación y pila | No hay supervisor de progreso ni watchdog operativo |
| Integración y validación, §6 | Pruebas de escritorio, herramientas de captura y evidencia histórica de plataforma | Pendientes los ensayos integrados y la validación sobre AutoNode HW |

Además, se incorporó una prueba de **potenciómetro y salida PWM** para explorar adquisición analógica y generación de señal. Es un desarrollo auxiliar del banco: no sustituye la medición de RPM ni constituye un requisito esencial de diagnóstico del anteproyecto.

## 3. Plataforma y organización del software

### 3.1. Estructura modular

El proyecto separa tres niveles principales:

| Nivel | Ubicación | Responsabilidad actual |
|---|---|---|
| Aplicación | `App/Inc`, `App/Src` | Crear tareas, obtener y publicar señales, preparar eventos y registrar datos |
| Drivers y adaptación al hardware | `Drivers/<módulo>/Inc`, `Drivers/<módulo>/Src` | Ofrecer interfaces y concentrar las operaciones específicas en archivos `port_*` |
| Plataforma STM32 y RTOS | `Core`, `Drivers/STM32F1xx_HAL_Driver`, `Middlewares` | Arranque, reloj, interrupciones, HAL y FreeRTOS |

El modelo de mediciones se implementa en [mediciones.h](../App/Inc/mediciones.h) y [mediciones.c](../App/Src/mediciones.c), sin dependencia directa de HAL o FreeRTOS. Recibe una función de adquisición y su contexto, lo que permite probar el modelo con fuentes de datos distintas.

CAN dispone de port bxCAN implementado, probado con dobles HAL y compilado para ARM; el recorrido de diagnóstico se puede ejecutar en loopback. Las interfaces de RPM, memoria y watchdog conservan ports pendientes que devuelven `DRIVER_NOT_CONFIGURED`; no se consideran servicios físicos operativos.

### 3.2. Arranque y depuración

El arranque configura HAL, reloj y GPIO, inicializa CAN en el perfil físico, ejecuta `app_init()` y pone en marcha el scheduler. El proyecto conserva SWD/JTAG y dispone de configuraciones de depuración mediante ST-Link, OpenOCD y GDB.

La revisión de la placa clon utilizada detectó tres bits implementados de prioridad NVIC. Se ajustaron la configuración de FreeRTOS y las prioridades correspondientes, incluida SVC en prioridad 0. Esta adaptación se documentó para esa placa concreta; requiere revisión si se cambia de microcontrolador o de placa.

Según la evidencia del **28/10/2026**, se verificaron la carga del firmware, el scheduler activo y la ejecución del heartbeat en la Blue Pill. Un watchpoint detectó cambios de PC13 en los ticks 0, 500 y 1000. La comprobación corresponde a aquella versión básica, anterior a la integración de NTC y PWM, y no mide externamente el jitter del GPIO.

Referencia: [depuración y evidencia de plataforma](../DEBUG_BLUEPILL.md).

## 4. Tareas FreeRTOS e intercambio de datos

### 4.1. Tareas implementadas

La aplicación utiliza **FreeRTOS 10.3.1**, con tick de 1 ms. La base temporal de HAL utiliza TIM2 y SysTick queda destinado al kernel.

| Tarea | Prioridad relativa a Idle | Activación | Pila reservada | Función |
|---|---:|---|---:|---|
| `comunicaciones` | +4 | Espera RX finita, lotes de hasta 8 y bloqueo de al menos un tick | 384 palabras, 1536 bytes | CAN, transporte, solicitudes/respuestas y banco interno |
| `senales` | +3 | Cada 100 ms, mediante `vTaskDelayUntil` | 256 palabras, 1024 bytes | Obtener temperatura/RPM, actualizar potenciómetro/PWM y publicar una muestra |
| `registro` | +1 | Recepción de eventos de una cola | 512 palabras, 2048 bytes | Formatear y transmitir registros UART |
| `diagnostico` | +2 | Cada 100 ms, con lote acotado de solicitudes | 192 palabras, 768 bytes | Evaluar sobretemperatura, procesar borrados y publicar estado DTC |
| `heartbeat` | +1 | Cada 500 ms, mediante `vTaskDelayUntil` | 128 palabras, 512 bytes | Alternar los LED y registrar margen de pila |

También se conserva `defaultTask`, creada mediante CMSIS-OS con reserva de 128 palabras, además de la tarea Idle del kernel. La suma de las reservas de pila de estas siete tareas es de **6912 bytes**; no incluye sus estructuras de control ni las cinco colas.

Señales, registro, diagnóstico y comunicaciones corresponden a responsabilidades propuestas en §2.3. Diagnóstico conserva la propiedad del DTC y ejecuta una solicitud OBD por ciclo de 100 ms, además de hasta cuatro borrados locales. Comunicaciones entrega solicitudes y recibe respuestas por dos colas de cuatro copias; el port tiene una cola RX de ocho. El heartbeat apoya la puesta en marcha. Supervisión y persistencia siguen pendientes.

### 4.2. Publicación coherente y cola de registro

Cada actualización de señales produce una muestra con valores, validez independiente, origen real o simulado, número de secuencia y marca temporal en milisegundos. La aplicación publica una copia protegida mediante una sección crítica breve. Los consumidores acceden con `app_get_signals()`.

La adquisición y las conversiones se realizan fuera de esa protección. El formateo de texto y la transmisión UART quedan en la tarea de registro.

La cola de registro admite **cuatro eventos completos por copia**. El productor utiliza `xQueueSend` con espera cero. Si la cola está llena, descarta el nuevo evento e incrementa el contador de descartes. La transmisión UART utiliza un timeout de **50 ms por línea**. Este diseño implementa parte del desacoplamiento y tratamiento de saturaciones previsto en §2.4.

La variable `g_app_log_delay_ms` permite introducir una demora controlada en el consumidor para ensayar saturación. Su existencia permite preparar el ensayo; falta conservar una captura física de esta prueba en la versión integrada.

Fuente principal: [aplicación y creación de tareas](../App/Src/app.c).

## 5. Adquisición y gestión de señales

### 5.1. Modelo de temperatura y RPM

Las dos variables mínimas de diagnóstico se gestionan mediante una interfaz común. La temperatura se expresa en **décimas de grado Celsius** y las RPM como un entero sin signo. Cada variable tiene su propia bandera de validez y su propio indicador de origen.

En el perfil físico predeterminado, la temperatura procede del driver del NTC y se identifica como `REAL`; las RPM proceden de la fuente simulada y se identifican como `SIM`, con valor inicial de **1000 RPM**. El valor PWM no se convierte en RPM.

La etapa totalmente simulada se conserva con `AUTONODE_TEMP_SIMULADA=1`: temperatura inicial de **85,0 °C** y RPM iniciales de **1000**. Los controles de simulación permiten preparar escenarios de 105 °C y 0/1000/3000 RPM, así como invalidez independiente y recuperación.

La muestra registra el momento de actualización o intento de adquisición. Ante una falla de lectura del NTC se conserva el último valor de temperatura, se publica como inválido y se continúa actualizando RPM. La aplicación reintenta las lecturas en ciclos posteriores; una falla de inicialización requiere corregir la causa y reiniciar.

Este comportamiento desarrolla la gestión de fuentes reales/simuladas prevista en §§3.3 y 3.4. La temperatura publicada también alimenta la detección local de sobretemperatura incorporada el 12/11/2026.

### 5.2. Temperatura mediante NTC

Se implementó el driver para un **NTC de 10 kΩ a 25 °C, Beta 3950**, con divisor resistivo y entrada PA0, canal 0 de ADC1. El montaje previsto es:

```text
3,3 V ── resistencia fija de 10 kΩ ──┬── NTC de 10 kΩ ── GND
                                    └── PA0
```

El driver promedia ocho conversiones y aplica el modelo Beta para obtener temperatura. Sus parámetros están centralizados en `temperatura_config.h`, incluida la orientación del divisor y el intervalo de conversión de **−40 a 150 °C**. Ese intervalo corresponde al software y no acredita el rango ni la precisión del sensor montado.

Se rechazan lecturas cercanas a los rieles del ADC (`≤4` o `≥4091`) y resultados fuera del intervalo configurado. El estado de adquisición y conversión queda disponible para el registro y la depuración.

Las pruebas de escritorio comprueban conversión, promedio, ambas orientaciones, errores, timeout y recuperación. La precisión térmica, el montaje real y los ensayos eléctricos de desconexión/cortocircuito siguen pendientes según la evidencia conservada.

Referencias: [driver de temperatura](../Drivers/temperatura/Src/temperatura.c), [parámetros](../Drivers/temperatura/Inc/temperatura_config.h) y [procedimiento de ensayo](../Pruebas/procedimientos/PRUEBAS_TEMPERATURA.md).

### 5.3. ADC compartido

Se centralizó ADC1 en [board_adc.c](../Drivers/common/Src/board_adc.c) para atender PA0 y PA1 desde la tarea de señales. El módulo mantiene un único handle, calibra durante la inicialización y selecciona el canal antes de leer. Descarta la primera conversión después de un cambio de canal y aplica un timeout de 2 ms en la espera de cada conversión.

La propiedad del ADC por una sola tarea evita que los drivers de NTC y potenciómetro se interfieran por accesos concurrentes. Se verificó la lógica de alternancia mediante un doble de HAL; la comprobación conjunta del ADC físico permanece pendiente.

## 6. GPIO, UART y observación del sistema

### 6.1. LED de actividad

El driver controla el LED integrado PC13, activo bajo, y un LED externo en PA9, activo alto. La tarea heartbeat cambia ambos estados cada **500 ms**, con un ciclo completo de un segundo.

Esta señal permite observar actividad básica. No comprueba el progreso de las otras tareas y no cumple la función del supervisor o watchdog del anteproyecto.

### 6.2. Registro UART

USART2 utiliza **PA2/TX y PA3/RX**, a **115200 baudios, 8N1**, sin control de flujo. La aplicación transmite información; no interpreta comandos recibidos.

| Registro | Contenido |
|---|---|
| `BOOT` | Inicio, período de señales, intervalo LED, fuente de temperatura y configuración PWM |
| `DATA` | Secuencia, tiempo, temperatura, RPM, origen, validez, ADC y estado de temperatura, potenciómetro y órdenes PWM |
| `HEALTH` | Descartes de cola, errores UART, retraso máximo, vencimientos de período, mínimo heap libre y márgenes de pila, incluido DTC_STK y rechazos DTC_REJECT |
| `DTC` | Confirmación, retorno a normal y borrado con estado, tiempo y último identificador de solicitud |
| `CAN` | RX/TX, errores, ocupación, descartes, plazos, respuestas tardías y pila de comunicaciones |
| `CAN_REPLY` | Tiempo, identificador, DLC y bytes de la respuesta observada en loopback |

`HEALTH` se emite al procesar muestras cuya secuencia es múltiplo de diez. La aplicación dispone así de instrumentación para evaluar el comportamiento temporal y el consumo de recursos.

Los eventos de confirmación, retorno a normal y borrado del DTC ya se registran. Los de recuperación de watchdog siguen pendientes. La existencia de `HEALTH` tampoco demuestra por sí sola cumplimiento de los límites temporales: hace falta ejecutar y conservar los ensayos.

Referencias: [port UART](../Drivers/uart/Src/port_uart.c) y [guía de registro y señales](../Pruebas/procedimientos/PRUEBAS_UART_SENALES.md).

### 6.3. Recursos y fallas internas

El heap FreeRTOS está configurado en **11264 bytes**, también en el IOC. Las siete pilas, TCB y cinco colas de la versión CAN/OBD requieren aproximadamente 9416 bytes asignados más alineación y marcador final. El evento de registro mide 160 bytes en ARM. Se comprueban los resultados de creación de tareas y colas, y se habilitaron hooks de fallo de asignación y desbordamiento detectado de pila. El presupuesto está en [la evidencia CAN/OBD](../Pruebas/evidencias/2026-11-12-can-obd.md).

Los hooks detienen la ejecución en `Error_Handler()`. Esta detección ayuda a depurar, pero todavía no produce recuperación automática. Los márgenes reales de heap y pila de la versión integrada deben medirse en ejecución.

Fuentes: [configuración FreeRTOS](../Core/Inc/FreeRTOSConfig.h) y [hooks de error](../App/Src/app_faults.c).

### 6.4. DTC local de sobretemperatura

El módulo [dtc.c](../App/Src/dtc.c) confirma la condición después de 2000 ms continuos de muestras válidas por encima de 100 °C. El retorno a normal ocurre a 95 °C o menos. La condición activa y el DTC almacenado en RAM se mantienen por separado: normalizar la temperatura no borra el registro.

La tarea `diagnostico` es propietaria del modelo. Consume una instantánea de señales, verifica antigüedad y secuencia y publica una copia coherente del DTC. Una muestra repetida no completa la confirmación; datos inválidos, vencidos o huecos mayores de 300 ms cancelan el intento pendiente. El wrap temporal normal está cubierto por pruebas.

Los borrados se solicitan sin espera mediante una cola de cuatro identificadores, con un máximo de cuatro operaciones procesadas por ciclo. Al borrar, el DTC queda limpio en RAM y la condición física activa se conserva hasta la recuperación. Si la temperatura sigue alta, necesita otros 2000 ms de muestras posteriores al borrado para volver a almacenarse.

Se implementaron API de consulta y solicitud de borrado, controles de depurador y eventos UART. El DTC se pierde al reiniciar: todavía no hay persistencia. El incremento CAN agrega su codificación P0217 y consulta/borrado OBD-II. Las reglas locales están en [PRUEBAS_DTC.md](../Pruebas/procedimientos/PRUEBAS_DTC.md).

### 6.5. CAN, transporte y diagnóstico OBD-II

El port bxCAN utiliza el handle HAL único y comienza recepción desde una tarea, con el scheduler activo. Filtra 0x7DF/0x7E0/0x7E8, rechaza RTR y formatos incompatibles y copia hasta tres tramas por interrupción. El transmisor diferencia aceptación, confirmación TXOK y aborto; un mailbox que no libera queda bloqueado hasta reinicio. No hay espera indefinida ni procesamiento diagnóstico en ISR.

El codec ISO-TP admite solo Single Frame de 1 a 7 bytes. El servicio OBD implementa PIDs admitidos, temperatura y RPM (01/00, 01/05, 01/0C), consulta de DTC (03) y borrado (04). Solo responde con datos válidos y recientes; solicitudes no admitidas quedan sin respuesta y se cuentan. Una solicitud pendiente y tokens internos permiten descartar respuestas tardías. El presupuesto de banco es de 200 ms desde admisión, sin declararlo una garantía normativa de toda implementación OBD.

El borrado se entrega por cola a la tarea propietaria. Una sección crítica acotada cubre tiempo fresco, comprobación de plazo y efecto sobre el modelo; publicación, log y colas quedan fuera. La respuesta 44 solo se construye tras ejecutar el borrado. Borrar una condición todavía activa no elimina la temperatura alta ni impide su posterior reconfirmación.

El control `g_app_can_bench_command` permite consultar y borrar mediante tramas que atraviesan el loopback interno, sin transceptor externo. Eso implementa el recorrido de software, pero aún no hay evidencia de ejecución de esta versión en placa. El modo normal exige transceptores, terminaciones y validación del reloj. Procedimiento, vectores y límites: [PRUEBAS_CAN_OBD.md](../Pruebas/procedimientos/PRUEBAS_CAN_OBD.md).

## 7. Prueba auxiliar de potenciómetro y PWM

Se incorporó lectura del potenciómetro por **PA1/ADC1 canal 1** y generación de PWM por **PA10/TIM1 canal 3**. La tarea de señales promedia ocho lecturas, calcula la orden y actualiza el ciclo útil cada 100 ms.

La frecuencia configurada es **20 kHz**, con ciclo útil de 0 a 100 %. La interfaz expresa órdenes de 0 a 1000. Con el reloj actual, el temporizador utiliza PSC=0 y ARR=399, por lo que la resolución física nominal del ciclo útil es de 0,25 puntos porcentuales.

El PWM comienza deshabilitado mediante `g_app_motor_enabled=false`, con orden aplicada cero. Se puede habilitar desde el depurador o mediante `app_motor_set_enabled()`. Si falla la adquisición, el software solicita parada; el resultado de la orden también se registra.

Esta etapa genera una señal lógica. No hay evidencia de conexión o ensayo con motor, puente H ni sensor de giro. La frecuencia y forma de onda en PA10 requieren comprobación con instrumento. Además, TIM1 conserva el último PWM durante una pausa del depurador: detener la CPU no equivale a solicitar parada.

En relación con el anteproyecto, aporta experiencia de ADC, temporización por hardware y registro de estados. No demuestra control de velocidad ni añade control de actuadores al alcance esencial comprometido.

Referencias: [procedimiento de potenciómetro/PWM](../Pruebas/procedimientos/PRUEBAS_PWM_POT.md) y [lógica de adquisición y control](../Drivers/motor/Src/motor_pot.c).

## 8. Trazabilidad con los criterios R1–R10

Los criterios se resumen de §§5.2 del anteproyecto, páginas impresas 17–18. **Ninguno se declara aprobado de forma integral en este informe**: los avances parciales y sus evidencias se indican a continuación.

| ID | Criterio comprometido | Avance y evidencia disponible | Trabajo necesario para acreditarlo |
|---|---|---|---|
| R1 | Diez reinicios normales en placa objetivo, inicialización correcta y retorno a consultas | Arranque y heartbeat verificados históricamente en Blue Pill; verificaciones de creación y hooks incorporados | Ensayar diez reinicios de la versión integrada sobre la plataforma objetivo y comprobar atención de consultas |
| R2 | Valores del perfil correctos; origen y validez; referencia y tolerancia para señales físicas | Modelo de señales, simulación, NTC y pruebas de escritorio implementados | Documentar ensayos del perfil, referencia/tolerancia del NTC y entradas acordadas con HW; RPM continúa simulada |
| R3 | CAN clásico y CAN FD: 1000 tramas a 10 tramas/s en cada sentido, sin pérdidas, duplicados ni alteraciones | Port clásico RX/TX implementado; pruebas con dobles HAL y modo loopback preparado | Ensayar bus físico en ambos modos con parámetros/capturas; CAN FD requiere la plataforma adecuada |
| R4 | Cien secuencias de consultas de parámetros, temperatura, RPM y DTC; solicitudes inválidas controladas | Subconjunto OBD/Single Frame implementado, vectores independientes y cien secuencias en host aprobadas | Ejecutar secuencias sobre banco físico y plataforma objetivo con capturas; acordar transporte final |
| R5 | Confirmación de sobretemperatura tras 2 s, entre 2 y 2,3 s; retorno, conservación y borrado | Modelo, tarea, P0217, consulta y borrado OBD en RAM; pruebas de plazos y adaptación aprobadas | Medir tiempos y escenarios en placa; persistencia y recorrido completo pendientes |
| R6 | Diez ciclos de persistencia y borrado con reinicio; recuperación de configuración y rechazo de registro inválido | Interfaz de memoria y parámetros de compilación | Implementar almacenamiento, integridad, confirmaciones y recuperación; ensayar reinicios |
| R7 | Cinco suspensiones de una tarea supervisada y recuperación en máximo propuesto de 5 s | Hooks de detección de ciertos errores internos | Implementar supervisor y watchdog; registrar causa, reinicio y recuperación |
| R8 | Diez minutos con 10 solicitudes/s y logging, período de 100 ms, retraso máximo de 10 ms y fin antes del siguiente ciclo; repetir con DTC/persistencia | Planificación periódica y métricas `LATE`, `MISS`, `DROP`, heap y pila | Ejecutar el ensayo completo con comunicaciones, diagnóstico y escrituras; conservar máximos y capturas |
| R9 | Registros de inicio, falla, borrado y reinicio con tiempo/tipo; sin pérdidas nominales y saturación controlada | `BOOT`, `DATA`, `HEALTH`, `DTC`, `CAN`, `CAN_REPLY`, cola acotada y descartes contados; pruebas con dobles aprobadas | Capturar el comportamiento físico nominal/saturado e incorporar los eventos de servicios pendientes |
| R10 | Recorrido completo de diagnóstico, DTC, persistencia y borrado con banco reproducible y evidencia sobre AutoNode HW | Guías de pruebas y comprobador de capturas disponibles | Completar servicios e integración, fijar interfaces y ejecutar la demostración con VirtualECU o banco equivalente |

El ensayo incremental de 60 s descrito en las guías sirve para verificar esta etapa, pero no sustituye los diez minutos bajo carga completa exigidos por R8.

## 9. Verificaciones y evidencia disponible

### 9.1. Verificación repetida para este informe

El 12/11/2026 se ejecutaron la regresión de escritorio y las pruebas nuevas, y se compiló el firmware con los incrementos DTC y CAN/OBD:

| Comando | Resultado | Alcance |
|---|---|---|
| `powershell -NoProfile -ExecutionPolicy Bypass -File tests/run.ps1` | Aprobado: 12 ejecutables, salida final 0; MSVC `/W4 /WX` | Regresión previa, codec/OBD, plazos/borrado, port HAL, ciclo TX, cien secuencias e integración cooperativa |
| `python -B tests/test_capture.py` | Aprobado: 7 pruebas | Registros sintéticos de señales, PWM, DTC y CAN; rechazo de errores contemplados |
| Compilación ARM aislada | Aprobada: 67 fuentes y enlace, sin errores ni advertencias | Firmware integrado; ramas normal/loopback, Wokwi y simulación; análisis estático de memoria |

Las pruebas de escritorio no ejecutan el scheduler sobre la Blue Pill ni validan niveles eléctricos, exactitud del sensor, temporización física o comunicación con otro nodo. Se recompiló y enlazó el firmware ARM integrado de forma aislada. No se programó ni ensayó una placa durante esta implementación.

### 9.2. Evidencia histórica conservada

| Fecha | Referencia | Resultado documentado y alcance |
|---|---|---|
| 28/10/2026 | [Depuración Blue Pill](../DEBUG_BLUEPILL.md) | Carga, arranque FreeRTOS y heartbeat comprobados en la versión básica de plataforma |
| 28/10/2026 | [Ensayo Wokwi](../Pruebas/evidencias/2026-10-28-wokwi.md) | Llegada a `main`; error de reloj antes de crear tareas y limitaciones observadas de BASEPRI/NVIC; no se validó FreeRTOS en ese modelo |
| 29/10/2026 | [UART y señales simuladas](../Pruebas/evidencias/2026-10-29-uart-senales.md) | Compilación ARM y pruebas de escritorio aprobadas; ensayos de placa de esa entrega pendientes |
| 29/10/2026 | [Temperatura](../Pruebas/evidencias/2026-10-29-temperatura.md) | Compilación ARM y pruebas del NTC con dobles aprobadas; montaje y precisión física pendientes |
| 29/10/2026 | [Potenciómetro/PWM](../Pruebas/evidencias/2026-10-29-pwm-pot.md) | Compilación ARM y pruebas de lógica aprobadas; validación eléctrica de PA10 pendiente |
| 12/11/2026 | [DTC de sobretemperatura](../Pruebas/evidencias/2026-11-12-dtc.md) | Modelo, tarea, colas y UART con pruebas de escritorio y compilación ARM aprobadas; DTC en RAM, validación física pendiente |
| 12/11/2026 | [CAN/OBD loopback](../Pruebas/evidencias/2026-11-12-can-obd.md) | Port clásico, Single Frame, servicios OBD, borrado asíncrono y banco interno verificados en software; ensayos físicos pendientes |

Los resultados de octubre son históricos; los de DTC y CAN/OBD corresponden a los incrementos del 12/11/2026. La evidencia DTC conserva tamaños y contadores de su primera entrega, reemplazados para el estado actual por la evidencia CAN/OBD. Varios informes remiten a logs y binarios dentro de `build/`, carpeta excluida de Git; esos archivos no se consideran garantizados al clonar el repositorio.

### 9.3. Herramientas de ensayo

Se dispone de scripts de compilación, pruebas C de escritorio y un comprobador Python de capturas UART. Este último puede capturar desde un puerto serial o analizar un archivo y comprobar secuencia, intervalo de muestras, valores, origen, validez, estados de adquisición y métricas de salud, según sus opciones.

Las guías indican cómo observar las variables con el depurador, provocar escenarios y registrar resultados. Para las nuevas evidencias se mantiene el criterio de §6.3: objetivo, configuración, entradas, esperado, obtenido y conclusión, junto con fecha, versión del firmware y captura asociada.

## 10. Pendientes y decisiones que permanecen abiertas

Los principales desarrollos pendientes son CAN FD, persistencia del DTC, configuración persistente, almacenamiento no volátil, supervisión/watchdog e integración con el banco y AutoNode HW. CAN clásico, Single Frame y el subconjunto OBD ya están implementados para el banco loopback. A esos desarrollos se suman las pruebas físicas de todas las funciones existentes, incluido loopback y comunicación entre placas.

El documento base mantiene una diferencia: **§2.2 describe el recorrido por CAN clásico**, mientras que **§§3.3 y 3.4 sitúan el diagnóstico esencial sobre CAN FD**. Para esta etapa el usuario aprobó expresamente CAN clásico en loopback sobre Blue Pill. Esa decisión permite desarrollar el software; no elimina el compromiso CAN FD ni cierra el acuerdo de transporte final con el equipo.

También permanecen por confirmar las interfaces finales con HW y VirtualECU: entradas físicas de temperatura/RPM, memoria, pines, transceptores, velocidades, identificadores, formatos y herramientas del banco. La adquisición NTC y el PWM actuales corresponden a decisiones del banco Blue Pill.

La documentación anterior conserva descripciones de etapas previas: la guía UART incluye temperatura simulada y una reserva histórica de pila de señales menor; la guía del NTC describe su incorporación antes de centralizar ADC1. Para conocer el estado integrado de esta revisión se tomaron como referencia el código actual, `autonode_build.h` y las actualizaciones de las guías de temperatura/PWM.

El avance acreditable es una base modular con ejecución FreeRTOS comprobada en una versión inicial de placa, adquisición/observación y DTC local implementados, y verificaciones de software disponibles. La aceptación de la ECU completa queda sujeta al desarrollo y a los ensayos R1–R10 detallados en este informe.
