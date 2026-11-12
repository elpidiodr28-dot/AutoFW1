# CAN clásico, ISO-TP Single Frame y diagnóstico OBD-II

Fecha: 12/11/2026. Estado: aprobado por el usuario e implementado en software;
ver [evidencia](../../evidence/2026-11-12-can-obd.md). Ensayo de placa pendiente.

## Objetivo y situación del banco

Continuar el desarrollo autorizado de AutoNode FW sobre la Blue Pill STM32F103C8T6 e incorporar solicitudes/respuestas de diagnóstico aprovechando las señales y el DTC en RAM existentes. Se toman como referencia §§2.2–2.4, 3.1–3.4 y requisitos R3/R4/R5/R8/R9 del anteproyecto entregado.

El usuario confirmó disponer de dos Blue Pill y, tras distinguir controlador de transceptor, aclaró que **por ahora no tiene transceptores CAN externos**. No se considera disponible un bus físico entre las placas. El incremento se desarrollará con pruebas de escritorio y modo loopback interno, dejando preparado el modo normal para un ensayo posterior con transceptor por nodo, terminaciones y configuración de reloj verificada.

La Blue Pill ofrece CAN clásico. CAN FD y la integración final sobre AutoNode HW permanecen pendientes; las capas de transporte/diagnóstico se separarán del port físico para facilitar esa migración.

## Enfoques y propuesta

1. **Integrar el port CAN, transporte y diagnóstico en AutoFW1 y ensayarlos en loopback.** Reutiliza las señales, el DTC y la infraestructura de registro. Es el enfoque propuesto para completar este incremento sobre el hardware disponible.
2. **Crear un proyecto independiente de diagnóstico.** Permitiría aislar el protocolo, pero requeriría después integrar de nuevo las tareas y estados del firmware actual. No se propone como entrega principal.
3. **Esperar al montaje físico completo o a la plataforma final.** Postergaría lógica que se puede verificar ahora. El ensayo entre placas queda separado de la implementación de software.

Se mantiene C/HAL/FreeRTOS y el proyecto actual. No se incorporan librerías de terceros ni se programa automáticamente ninguna placa. La lógica nueva se prueba con vectores independientes antes de integrarla.

## Configuración CAN del banco

- Conservar PB8/RX y PB9/TX. Frecuencia nominal propuesta: 500 kbit/s con la configuración existente de 8 MHz, prescaler 1 y 16 TQ. No representa un acuerdo nuevo con VirtualECU.
- Mantener **loopback como modo predeterminado**, seleccionable en configuración; modo normal preparado explícitamente para pruebas futuras. La inicialización/configuración HAL se conserva en una sola ubicación para evitar dos handles o configuraciones contradictorias.
- En modo normal, antes del ensayo se verificará el reloj y su tolerancia; la prueba en loopback con HSI no valida la temporización de dos nodos independientes.
- Completar filtros, arranque, notificaciones, recepción y transmisión por el port. Filtrar las solicitudes y las respuestas de banco con identificadores estándar de 11 bits: `0x7DF` (funcional), `0x7E0` (físico ECU) y `0x7E8` (respuesta ECU).
- La ISR copiará tramas a una cola fija mediante API `FromISR`. No interpretará diagnóstico ni tocará el DTC. Contar desbordamientos y errores; acotar el trabajo por interrupción a la FIFO de hardware.
- Propuesta de capacidad RX: ocho tramas por copia. Cada invocación de la ISR retirará como máximo tres tramas, sin un bucle ilimitado mientras llegan nuevas. Se rechazarán y contarán las tramas remotas RTR antes de publicarlas, porque la representación común actual solo contiene tramas de datos. Inicializar a cero el destino antes de copiar para no publicar bytes sin inicializar.
- Iniciar la recepción/notificaciones desde una tarea con el scheduler activo, después de crear la cola. Evitar activarlas antes de que FreeRTOS pueda atender sus interrupciones.
- La tarea de comunicaciones será la propietaria de transmisión. Esperas y reintentos acotados; mailbox ocupado no se considerará transmisión completada. Distinguir recepción vacía/timeout, saturación y error de periférico sin alterar los números de estados de driver ya utilizados.
- Mantener la solicitud pendiente hasta confirmar transmisión correcta por el estado/callback de finalización correspondiente, o hasta confirmar su aborto/falla. La aceptación en mailbox y el mero cambio a no pendiente no prueban éxito. Al vencer el plazo se abortará/finalizará el mailbox anterior antes de admitir otra solicitud; si no se puede confirmar su liberación, se declarará fallo y se impedirá reutilizarlo hasta recuperar el periférico. Resolución de implementación: observar RQCP/TXOK por polling, sin habilitar notificaciones TX que borren esos flags; comunicaciones conserva la propiedad exclusiva de TX. Muestrear pendiente antes de los flags evita una falsa falla si TX termina entre ambas lecturas.
- La estructura común admite CAN FD para una futura implementación, pero el port bxCAN rechazará explícitamente tramas FD; no fingirá haberlas enviado.

## Transporte ISO-TP limitado

Implementar dirección normal sobre CAN clásico, una solicitud por vez y únicamente Single Frame: un byte PCI y de 1 a 7 bytes de carga útil. Validar tipo, longitud anunciada y longitud recibida antes de acceder a la carga. Aceptar el padding restante sin interpretarlo como parámetros y transmitir DLC 8 con padding cero.

No implementar First Frame, Consecutive Frame, Flow Control, direccionamiento extendido ni Multi-Frame. Las tramas fuera del subconjunto se rechazan con contadores, sin modificar estado ni provocar respuestas encadenadas. `0x7E8` se reserva a observación del banco y nunca se interpreta como una solicitud, incluido loopback.

## Subconjunto OBD-II

| Solicitud de servicio, sin PCI | Función | Respuesta útil propuesta |
|---|---|---|
| `01 00` | Parámetros soportados de 01 a 20 hexadecimal | `41 00 08 10 00 00`: solo PID 05 y 0C |
| `01 05` | Temperatura | `41 05 A`, con temperatura en °C = A − 40 |
| `01 0C` | RPM | `41 0C A B`, con RPM = (256 A + B) / 4 |
| `03` | DTC retenidos | `43 00` sin DTC; `43 01 02 17` con el único DTC P0217 |
| `04` | Borrado local | `44`, únicamente después de ejecutar el borrado en la tarea propietaria |

La temperatura interna está en décimas; se redondea al grado más cercano, con los medios alejándose de cero. Las RPM internas enteras se multiplican por cuatro para codificar la respuesta. Si el dato es inválido, vencido o no cabe en la codificación, no se construye una lectura ficticia ni se satura silenciosamente el valor. Se cuenta el incidente y se omite la respuesta de esa consulta según la política del banco.

Se elige P0217 como código de sobretemperatura y se codifica en dos bytes `02 17`. Esta asociación describe el significado del DTC del banco; los umbrales 100/95 °C y el tiempo de 2 s siguen siendo los parámetros académicos del anteproyecto, no una calibración de vehículo.

Solo se acepta un PID por solicitud del servicio 01, longitud útil exacta de dos bytes, y un byte útil para servicios 03/04. Una solicitud desconocida, longitud inválida o parámetro no soportado no modificará el estado y no recibirá respuesta positiva. Se documentará la política de silencio/contadores como alcance del banco; no se inventarán respuestas negativas UDS ni se afirmará conformidad integral con OBD-II.

Se verificará antigüedad de señales y del estado publicado de diagnóstico (propuesta inicial: 300 ms). Los límites codificables son −40 a 215 °C y RPM enteras de 0 a 16383. `01 00` describe capacidades y no depende de tener sensores válidos.

Los límites de temperatura se comprobarán sobre el valor original en décimas, antes del redondeo: únicamente −400 a 2150 inclusive. No se aceptará un valor fuera del intervalo solo porque redondea hacia su borde.

## Vectores de aceptación independientes

Cada respuesta sale por `0x7E8`; los bytes mostrados incluyen PCI y padding. No son capturas de placa.

| Caso | Solicitud CAN por 0x7E0 o 0x7DF | Respuesta CAN esperada |
|---|---|---|
| Capacidades | `02 01 00 00 00 00 00 00` | `06 41 00 08 10 00 00 00` |
| Temperatura 85 °C | `02 01 05 00 00 00 00 00` | `03 41 05 7D 00 00 00 00` |
| Temperatura 105 °C | Igual consulta | `03 41 05 91 00 00 00 00` |
| RPM 0 | `02 01 0C 00 00 00 00 00` | `04 41 0C 00 00 00 00 00` |
| RPM 1000 | Igual consulta | `04 41 0C 0F A0 00 00 00` |
| RPM 3000 | Igual consulta | `04 41 0C 2E E0 00 00 00` |
| Sin DTC | `01 03 00 00 00 00 00 00` | `02 43 00 00 00 00 00 00` |
| P0217 retenido | Igual consulta | `04 43 01 02 17 00 00 00` |
| Borrado procesado | `01 04 00 00 00 00 00 00` | `01 44 00 00 00 00 00 00` |

## Integración y propiedad del estado

Crear una tarea `comunicaciones`, prioridad Idle+4, con recepción por eventos y espera finita para informar progreso aun sin tráfico. Procesar como máximo ocho tramas por lote y bloquear al menos un tick entre lotes cuando siga habiendo trabajo, incluso si se trata de tráfico inválido. Los reintentos TX también bloquearán en vez de girar activamente; `taskYIELD` por sí solo no da paso a prioridades inferiores. La tarea no ejecutará conversiones ADC ni modificará el modelo DTC.

Las solicitudes de diagnóstico pasarán por una cola fija de cuatro elementos a `diagnostico` (Idle+2), que conserva la propiedad exclusiva del DTC. Se procesará como máximo una solicitud OBD por ciclo, intercalada con la evaluación periódica de temperatura. Las respuestas volverán por otra cola de cuatro elementos a comunicaciones. Cada entrada llevará token y fecha/plazo por copia; la cola no contendrá punteros a buffers temporales.

El borrado OBD se ejecutará dentro de esa tarea propietaria, publicará el estado e intentará encolar el evento antes de devolver la respuesta positiva `44`. Si el logger está lleno, contará el descarte; no se promete que el texto haya sido transmitido para poder responder. No se equiparará aceptación en cola con borrado finalizado. Se mantendrá la API de borrado de banco existente, sin depender de su último identificador para confirmar una solicitud OBD.

La tarea propietaria comprobará el plazo inmediatamente antes de ejecutar un borrado. Una solicitud ya vencida se descarta sin ejecutar `dtc_clear`. Resolución de implementación: sección crítica breve para lectura fresca del tiempo y dispatch puro/acotado, evitando una preempción entre validación y efecto; publicación, logging y colas quedan fuera. Si el borrado se ejecutó a tiempo y luego venció la respuesta, se conserva el estado obtenido y se descarta la respuesta tardía, sin revertir el borrado. La confirmación usará el token de la solicitud OBD y no el contador de cambios del modelo.

Una solicitud tendrá identificador interno único y un vencimiento. La respuesta se correlacionará antes de transmitir; una respuesta tardía no se atribuirá a una solicitud posterior. Propuesta de plazo del banco: 200 ms, que deberá medirse y ajustarse con justificación; no se presenta como plazo normativo del protocolo. La política inicial admite una solicitud pendiente, conforme al perfil R4.

Los tokens serán `uint32_t`, omitiendo cero al incrementar, y solo se compararán contra la solicitud pendiente; los plazos se evaluarán con resta modular e intervalos menores que media vuelta. Si llega otra solicitud mientras hay una pendiente o una transmisión por finalizar, se descarta y cuenta como ocupación, sin reemplazar la anterior ni ejecutar sus efectos. El plazo se inicia al admitir la solicitud de entrada; la inyección de banco tendrá además su propio estado de envío para distinguir el generador del respondedor en loopback.

La saturación o falla UART no bloqueará adquisición, diagnóstico ni respuestas CAN. Se conservarán los registros actuales y se agregarán contadores de RX, TX, descartes, solicitudes inválidas/no soportadas y timeouts, junto con margen de pila de comunicaciones. Los registros adicionales usarán el logger.

Se medirá el presupuesto estático de heap/pilas/colas antes de cerrar el incremento. Cualquier ampliación de heap se justificará con tamaños ARM y enlace dentro de los 20 KiB de RAM; los márgenes dinámicos requieren placa.

## Banco sin transceptores y ensayos posteriores

Preparar controles de banco para inyectar solicitudes mediante el periférico en loopback y observar la última respuesta y contadores desde GDB/UART, sin ejecutar funciones FreeRTOS desde GDB con el scheduler detenido. La respuesta del loopback se reconocerá como respuesta y no como una nueva consulta.

Estos controles permitirán más adelante usar una Blue Pill como ECU y la otra como generador/observador en modo normal. No se desarrollará un scanner general. El intercambio externo, terminaciones y niveles se documentarán cuando se seleccione el transceptor; no se conectarán directamente los GPIO como si fueran CAN_H/CAN_L.

## Verificación y cierre

- Pruebas del codec ISO-TP: longitudes 0/1/7/8, PCI inválido, truncado, padding, FD y formato extendido rechazados para este perfil.
- Pruebas OBD con los vectores anteriores, límites de cuantización, datos inválidos/vencidos y consultas desconocidas sin mutación del DTC.
- Pruebas del port con doble HAL: filtros, arranque, mailbox ocupado, timeout/errores, ISR y desbordamiento RX, sin sustituir ensayo físico.
- Pruebas de integración: cien secuencias del subconjunto, borrado confirmado por la tarea propietaria, borrado vencido sin efecto, timeout y respuesta tardía, TX abortada antes de reutilizar el mailbox, cola llena y logger saturado; la detección DTC continúa siendo temporal, no depende de consultas. Incluir tráfico RX continuamente disponible para comprobar bloqueo entre lotes y progreso de señales/diagnóstico.
- Regresión C/Python, compilación ARM y ramas de loopback/normal/Wokwi. Conservar la configuración anterior y toda la evidencia local existente.
- Guía de loopback, guía futura entre dos Blue Pill, tabla de bytes y resultados efectivamente obtenidos. No declarar R3/R4/R8/R10 físicos aprobados por pruebas de host.

## Archivos y límites

Las unidades nuevas se separarán en `App/Inc` y `App/Src` para transporte Single Frame, servicio OBD y adaptación de comunicaciones. El port CAN se completará bajo `Drivers/can`; su configuración, pruebas y dobles tendrán archivos dedicados. Se actualizarán `app.c`, configuración de compilación/IOC y runners solo donde lo requiera la integración, conservando el modelo DTC ya verificado.

El runner de host actualmente compila los ports CAN reales y espera que estén sin configurar; al completar el port se incorporará un doble CAN explícito para esa regresión. Se extenderá el harness de adaptación que hoy presupone cuatro tareas/cuatro colas, conservando sus pruebas de DTC, saturación y formatos UART.

No forman parte de este incremento persistencia, watchdog, RPM físicas, CAN FD, nuevos sensores, Multi-Frame, VIN ni servicios UDS. Persistencia y supervisión siguen como bloques posteriores del alcance esencial.

## Fuentes técnicas consultadas

Las fuentes de implementación y fabricante sirven para cerrar este subconjunto y sus vectores; no sustituyen los textos normativos completos ni acreditan certificación.

- [Linux Kernel: ISO-TP](https://docs.kernel.org/networking/iso15765-2.html): separación de transporte, dirección y Single Frame/Multi-Frame.
- [Elm Electronics: ELM327, datasheet](https://www.elmelectronics.com/wp-content/uploads/2016/07/ELM327DS.pdf), apartado de headers: identificadores de solicitud/respuesta de 11 bits y ejemplos de consultas.
- [python-OBD, comandos](https://github.com/brendan-w/python-OBD/blob/master/obd/commands.py), [decodificadores](https://github.com/brendan-w/python-OBD/blob/master/obd/decoders.py) y [CAN](https://github.com/brendan-w/python-OBD/blob/master/obd/protocols/protocol_can.py): contraste independiente de servicios, conversión y conteo DTC sobre CAN. No se copiará código de esa biblioteca ni se añadirá como dependencia.
- [Ford: tabla de códigos OBD-II](https://performanceparts.ford.com/Download/BOSS302SPDFs/2012_BOSS302S_OBDII_codes.pdf): asociación P0217 con sobretemperatura de refrigerante.
- [ST: bxCAN en modo normal](https://community.st.com/stm32-mcus-60/using-can-bxcan-in-normal-mode-with-stm32-microcontrollers-part-1-151183) y [ST: loopback](https://community.st.com/stm32-mcus-60/guide-to-can-bxcan-can2-0-configuration-in-loop-back-mode-on-stm32-mcus-146788): separación controlador/transceptor, configuración e independencia del transceptor en loopback.

## Revisión del diseño

Revisión independiente del 12/11/2026: vectores consistentes y ningún dato adicional del usuario necesario para preparar el software. Se incorporaron sus observaciones sobre expiración del borrado, finalización/aborto TX, progreso bajo saturación, rechazo RTR y alcance del logging sin espera. El usuario aprobó este diseño y su implementación en loopback. La implementación y revisión posterior están documentadas en la evidencia enlazada al inicio.
