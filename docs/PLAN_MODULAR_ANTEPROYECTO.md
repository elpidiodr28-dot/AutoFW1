# Estado del proyecto y plan de trabajo por módulos

Revisión: 12/11/2026. Base de código: `e3bd00b`.

## 1. Dónde estamos

**Ya existe una base de firmware considerable. El trabajo restante combina validación física de lo implementado, cierre de persistencia, desarrollo de supervisión/watchdog y traslado a AutoNode HW con CAN FD.** No corresponde empezar todos los módulos de cero, ni considerar terminados los que tienen pruebas de escritorio solamente.

Fuente de requisitos: Anteproyecto (referencia local: `Documentos Ale/Anteproyecto.pdf`), especialmente §§1.5, 2, 3, 5.2 y 6. Las páginas impresas 17–18 contienen R1–R10 (páginas 18–19 del archivo PDF).

Convenciones:

- **Código disponible:** se encontró implementación; no implica ejecución satisfactoria en placa.
- **Verificado en software:** hay pruebas con dobles o resultados históricos de compilación, con los límites indicados.
- **Validado en banco:** hay resultado medido, configuración y evidencia conservada de esa versión.
- **Cerrado:** cumple su aceptación y documenta limitaciones. La aceptación final debe incluir la plataforma objetivo cuando el anteproyecto lo exige.

No se encontró evidencia suficiente para declarar cerrado integralmente ninguno de R1–R10. Esto describe la evidencia disponible en el repositorio; pueden existir pruebas externas todavía sin incorporar.

### Inventario contrastado con código

| Área | Qué hay realmente | Qué falta |
|---|---|---|
| Plataforma/FreeRTOS | Tareas, colas, snapshots, hooks de error, prioridades y métricas. Arranque/heartbeat comprobados históricamente en una versión inicial | Recompilar versión actual, diez reinicios, márgenes de memoria y ensayos temporales integrados |
| Registro UART | USART2 PA2/PA3, 115200 8N1; BOOT, DATA, HEALTH, DTC, CAN, CAN_REPLY y ahora PERSIST; cola y descartes contados | Capturas físicas actuales, saturación, eventos de causa de reinicio |
| Temperatura | NTC 10k B3950 en PA0, conversión, promedio y rechazo de lecturas inválidas; alternativa simulada | Montaje comprobado, referencia/tolerancia, fallas eléctricas y recuperación documentadas |
| RPM | Modelo y valores simulados, origen/validez; interfaz de driver | `port_rpm.c` devuelve NOT_CONFIGURED. Acordar entrada con HW; implementar captura física si esa es la interfaz final |
| CAN clásico | bxCAN, RX por cola, TX confirmado/aborto, filtros y loopback seleccionable; 500 kbit/s nominales, PB8/PB9 | Ejecutar loopback en placa; después bus entre nodos con transceptores y ensayo cuantitativo R3 |
| ISO-TP/OBD | Single Frame; 01/00, 01/05, 01/0C, 03 y 04; controles de banco y pruebas | Cien secuencias físicas, casos inválidos y comprobación del comportamiento con persistencia actual |
| DTC | P0217, confirmación 2 s sobre 100 °C, recuperación a ≤95 °C, distinción activo/almacenado, borrado | Medir 2–2,3 s y recorrido completo en placa |
| Persistencia/configuración | Diario Flash de dos páginas, CRC, commit final, recuperación, tarea/colas, configuración para próximo arranque y coordinación del borrado OBD | Cerrar revisión y compilación actuales, ejecutar pruebas C, pruebas reales de reset/corte, medir pausas y actualizar guías |
| Watchdog | API/driver y hooks de errores | `port_watchdog.c` devuelve NOT_CONFIGURED; falta supervisor de progreso, refresco condicionado, causa de reset y R7 |
| CAN FD/AutoNode HW | Arquitectura de separación de ports y objetivo de integración | Implementación/port y ensayos sobre hardware adecuado; Blue Pill actual no acredita CAN FD |
| Potenciómetro/PWM | PA1 y TIM1_CH3/PA10, 20 kHz nominales, habilitación inicialmente desactivada | Medición física opcional. Es auxiliar; no mide RPM ni demuestra control de velocidad |

### Diferencias con los informes anteriores

El [informe previo](INFORME_AVANCE_ANTEPROYECTO.md), el README y la guía CAN describen la etapa anterior a persistencia. El código actual ya contiene:

- [persistencia.c](../App/Src/persistencia.c), [persistencia_store.c](../App/Src/persistencia_store.c) y [port_memoria.c](../Drivers/memoria/Src/port_memoria.c).
- Región reservada `0x0800F800..0x0800FFFF`: 2 KiB de persistencia y 62 KiB de programa en el [linker](../STM32F103C8TX_FLASH.ld).
- Restauración al arranque, configuración y espera de confirmación durable antes de la respuesta positiva de borrado en [app.c](../App/Src/app.c).
- Reloj de aplicación basado en TIM3 y heap FreeRTOS de 12800 bytes. Diagnóstico reserva 256 palabras y existe una tarea adicional de persistencia de 256 palabras. Los presupuestos antiguos de siete tareas/11264 bytes ya no describen esta versión.

El diseño de persistencia todavía se titula «no implementada ni aprobada». Se trata de una inconsistencia documental, no de prueba de aprobación ni de validación. Este análisis registra el código encontrado y deja su cierre como trabajo pendiente.

El anteproyecto usa CAN clásico para el recorrido de §2.2 y menciona diagnóstico sobre CAN FD en §§3.3–3.4. Conviene registrar con el equipo cómo se resolverá esa diferencia. **CAN FD sí forma parte de los ensayos comprometidos.** Multi-Frame, UDS, Freeze Frame y control de motor no son necesarios para cerrar el mínimo.

## 2. Módulos para trabajar en charlas separadas

Cada módulo es una unidad de trabajo con su evidencia; no tiene que corresponder a una tarea FreeRTOS. Las pruebas de módulo pueden hacerse con fuentes simuladas y luego repetirse sobre la versión integrada.

### M00. Contrato de hardware y banco

**Objetivo:** fijar qué placa, componentes e interfaces se van a ensayar. Es breve, pero evita diseñar montajes incompatibles.

- Registrar inventario disponible: Blue Pill, placa final, transceptores, nodo tester (ESP32 u otro), UART, NTC, generador y osciloscopio/analizador disponibles.
- Acordar con HW entradas temperatura/RPM, alimentación, pines, memoria y CAN FD; con VirtualECU velocidades, IDs, formato y generación/captura de tráfico.
- Separar configuración «banco Blue Pill» de «plataforma final». No asumir que un ESP32 o un transceptor están disponibles por el nombre de una charla.
- Entregar tabla de conexiones acordadas y diagrama de bloques. Cierre: cada interfaz tiene una decisión o una dependencia identificada, sin inventar pines de la placa final.

**Dependencias:** ninguna. **Aceptación relacionada:** R2, R3, R10.

### M01. Plataforma, UART y captura de evidencia

**Ya hay:** arranque, scheduler, LED, registro y herramientas. Ver [DEBUG_BLUEPILL](../DEBUG_BLUEPILL.md), [pruebas UART](../Pruebas/procedimientos/PRUEBAS_UART_SENALES.md) y [check_signals.py](../tools/check_signals.py).

**Trabajo:**

1. Compilar/enlazar el estado actual, incluidas persistencia y TIM3, y guardar versión y perfil exactos.
2. Cargar y verificar BOOT, DATA, HEALTH y estado de inicialización PERSIST. Capturar 60 s nominales como comprobación inicial.
3. Ejecutar diez reinicios y comprobar inicialización y retorno a consultas; si CAN aún no está ensayado, dejar esa parte de R1 abierta.
4. Saturar controladamente el logger; comprobar incremento de descartes y continuidad de señales/comunicaciones.
5. Medir heap y pilas actuales; registrar resultados, no reutilizar tamaños de ELF antiguos.

**Diagrama/evidencia:** Blue Pill, ST-Link y UART; puntos de medida LED y UART; log original, métricas y condiciones. Osciloscopio útil para período/baudios; el log es necesario para interpretar eventos.

**Cierre:** arranque reproducible y capturas nominal/saturada, sin fallas ocultas; R1/R9 quedan acreditados solo en el alcance ensayado. **Depende de:** M00 para montaje; puede comenzar con señales simuladas.

### M02. Temperatura NTC y validez de adquisición

**Ya hay:** conversión y adquisición, ADC compartido PA0/PA1 y [procedimiento](../Pruebas/procedimientos/PRUEBAS_TEMPERATURA.md).

**Trabajo:** verificar el divisor real; comparar primero con resistencias conocidas y luego con una referencia térmica; acordar tolerancia antes del ensayo; probar abierto, corto y reconexión. Comprobar origen REAL, invalidez independiente y continuidad de RPM simulada. No confundir rango numérico del software con precisión física demostrada.

**Diagrama/evidencia:** divisor 3,3 V → resistencia fija 10k → PA0 → NTC → GND; valores reales de componentes, multímetro/sonda en PA0, tabla referencia/ADC/mV/temperatura/error y UART de fallas/recuperación. Usar osciloscopio si se investiga ruido; no sustituye al termómetro.

**Cierre:** R2 de temperatura con referencia y tolerancia documentadas. **Depende de:** M01; repetir adaptación si cambia la entrada en AutoNode HW.

### M03. RPM y fuente de señal

**Ya hay:** RPM simulada y publicación común. La adquisición física está pendiente.

**Trabajo:** cerrar primero si HW entregará pulsos, una señal analógica o mensajes. Para pulsos, definir pin/timer, nivel eléctrico, pulsos por vuelta, rango y timeout de ausencia; implementar port y cálculo. Ensayar 0/1000/3000 RPM y pérdida/retorno de señal. Si se elige mantener simulación en un hito, identificarla como SIM y conservar abierta la adquisición física acordada para el final.

**Diagrama/evidencia:** fuente/generador → acondicionamiento acordado → entrada; sonda sobre la señal de entrada, frecuencia medida, cálculo de RPM y valor reportado. Para pulsos, `RPM = 60*f/pulsos_por_vuelta`. No elegir componentes de acondicionamiento sin conocer la fuente.

**Cierre:** R2 de RPM para la interfaz acordada. **Depende de:** M00/M01. **No depende de:** montar un motor o un relé.

### M04. CAN clásico: loopback y después bus físico

**Ya hay:** driver/port y [guía CAN/OBD](../Pruebas/procedimientos/PRUEBAS_CAN_OBD.md); resultados históricos de host en [evidencia CAN](../Pruebas/evidencias/2026-11-12-can-obd.md).

**Etapa A, sin transceptores:** ejecutar loopback interno en Blue Pill con la versión actual; verificar solicitudes/respuestas, contadores y ausencia de timeouts. Esto valida ejecución del recorrido interno, no CAN_H/CAN_L ni el bus entre placas.

**Etapa B, con otro nodo:** seleccionar modo normal, comprobar reloj/velocidad y transceptores compatibles; documentar terminaciones y montaje; enviar **1000 tramas a 10 tramas/s en cada sentido**, con secuencia y contenido conocidos. Son 100 s por sentido si se ejecuta secuencialmente. Comparar enviados/recibidos, duplicados y contenido, no solo ver actividad en el osciloscopio.

**Diagrama/evidencia:** controlador ↔ transceptor ↔ CAN_H/CAN_L ↔ transceptor ↔ otro nodo; alimentación, referencias, terminaciones y puntos de medida. Guardar capturas eléctricas y archivo de tramas con comparación automática o tabla de resultados.

**Cierre:** R3 clásico aprobado en el banco declarado; CAN FD permanece separado. **Depende de:** M00/M01; A puede hacerse antes de disponer del hardware de B.

### M05. ISO-TP Single Frame y diagnóstico OBD-II

**Ya hay:** codec, despachador, enlace, colas y vectores. Archivos principales: `isotp_sf.c`, `obd.c`, `diagnostico.c`, `can_link.c`, `comunicaciones.c`.

**Trabajo:** ejecutar **100 secuencias** de mapa de parámetros, temperatura, RPM y DTC, una solicitud pendiente por vez. Comparar bytes con vectores independientes; probar longitud inválida, PID no soportado, dato inválido/vencido y ausencia de efectos indebidos. Registrar plazos observados. Revisar vectores/guía del borrado porque ahora interviene la persistencia; no reproducir como actual el paso que afirma que todo DTC se pierde al reset.

**Diagrama/evidencia:** secuencia tester → CAN → SF → diagnóstico → señales/DTC → respuesta; tráfico decodificado y tabla solicitud/esperado/obtenido/tiempo. No hace falta un nuevo circuito si se reutiliza el banco CAN.

**Cierre:** R4 en banco. **Depende de:** M04; el cierre del borrado durable depende de M07. Multi-Frame no es una tarea faltante del alcance esencial.

### M06. DTC de sobretemperatura

**Ya hay:** modelo y tarea propietaria; [guía DTC](../Pruebas/procedimientos/PRUEBAS_DTC.md) y [evidencia histórica](../Pruebas/evidencias/2026-11-12-dtc.md).

**Trabajo:** aplicar 85/105 °C con fuente controlada; comprobar que menos de 2 s no confirma, y que confirma entre **2 y 2,3 s desde la primera muestra alta**. Volver a 85 °C: desaparece condición activa pero se conserva DTC. Probar borrado con condición ausente/presente, nueva confirmación, muestra inválida y datos vencidos. Separar confirmación local, respuesta OBD y escritura durable.

**Diagrama/evidencia:** estados normal/pendiente/activo/almacenado y cronograma entrada → primera muestra alta → confirmación → recuperación → borrado. Logs y tráfico con el mismo dominio temporal; medir sin detener CPU con breakpoints. GPIO de instrumentación si hace falta una referencia externa.

**Cierre:** R5 y transición OBD comprobados. **Depende de:** M01; puede empezar con simulación; combinar con M02/M05/M07 para el cierre integrado.

### M07. Persistencia y configuración

**Ya hay código**, además de pruebas `test_persistencia_store.c`, `test_memoria_port.c`, `test_persistencia.c`, `test_app_clock.c` e integración en `test_app_dtc.c`. No hay una evidencia física de este incremento que permita cerrarlo.

**Trabajo:**

1. Revisar y ejecutar pruebas actuales, compilar ARM y verificar reserva de Flash y presupuesto de RAM. Actualizar diseño/guía y documentar comportamiento real.
2. Probar configuración para siguiente arranque, recuperación de DTC y rechazo de registro inválido; confirmar que borrados posteriores conservan la configuración solicitada.
3. Ejecutar **10 ciclos** de guardar → confirmar → reiniciar → consultar y borrar → confirmar → reiniciar → verificar ausencia. Reiniciar sin recargar firmware; un borrado masivo del programador elimina la región persistente.
4. Probar interrupción de escritura/rotación de manera separada, recuperando anterior o nuevo registro válido; no confundir cortes simulados en host con prueba física.
5. Verificar que `44` se emite solo tras confirmación durable correlacionada y vigente; probar fallo/cola llena/confirmación tardía sin falso éxito.
6. Medir duración de escrituras/borrados y su efecto en señales/CAN. Una tarea de baja prioridad no elimina las pausas de la Flash interna; decidir con mediciones si esta estrategia permite R8 o debe cambiarse para la plataforma final.

**Diagrama/evidencia:** mapa de memoria, secuencia diagnóstico → cola → Flash → confirmación → respuesta; logs PERSIST/CAN, contenido recuperado y tiempos externos cuando corresponda.

**Cierre:** R6 con evidencia; limitación temporal resuelta o registrada para M10. **Depende de:** M01/M06; para validación OBD, M05.

### M08. Supervisión, watchdog y recuperación

**Pendiente de implementación funcional.** Los hooks que terminan en Error_Handler y el LED heartbeat no supervisan el progreso de las otras tareas.

**Trabajo:** definir tareas críticas y contadores de progreso/vencimientos; crear supervisor breve y periódico; refrescar watchdog solo si hay progreso; configurar port y recoger causa del reset. Partir de metas del anteproyecto (supervisión 100 ms, ausencia de progreso 500 ms, watchdog alrededor de 1 s), ajustadas y justificadas para el hardware real. Comunicaciones debe informar progreso aunque no reciba solicitudes.

**Prueba:** cinco suspensiones controladas de una tarea supervisada, manteniendo activo al supervisor; medir desde inyección hasta retorno a consultas, máximo propuesto **5 s**. Comprobar recuperación de configuración/DTC y log de causa.

**Diagrama/evidencia:** tareas → supervisor → refresco condicionado → watchdog → reset; cronograma de cada intento, BOOT/causa y consulta posterior.

**Cierre:** R7, eventos de reinicio de R9. **Depende de:** M01 y contratos de progreso de tareas; M07 para comprobar estado recuperado.

### M09. AutoNode HW y CAN FD

**Pendiente de integración/implementación específica.** No se acredita con el loopback bxCAN de la Blue Pill.

**Trabajo:** portar reloj, drivers, interrupciones y almacenamiento al hardware acordado; revisar prioridades, RAM/pilas y adquisición; implementar CAN FD con nodo compatible y parámetros nominal/data documentados. Repetir **1000 tramas a 10 tramas/s por sentido**, sin pérdidas/duplicados/alteraciones. Resolver por escrito el recorrido de diagnóstico final y repetir pruebas afectadas por la migración.

**Diagrama/evidencia:** placa final, transceptor y nodo FD reales; longitudes y velocidades utilizadas, captura de tráfico y resultados comparados.

**Cierre:** R3 FD y base de aceptación en plataforma objetivo. **Depende de:** M00 y disponibilidad de HW/nodo compatible; aprovechar lógica de M02–M08 sin suponer equivalencia de ports.

### M10. Tiempo real e integración final

**Ya hay:** métricas y planificación; falta evidencia integrada.

**Trabajo:** ejecutar **10 min con 10 solicitudes/s y logging**, una pendiente por vez según el perfil, y repetir con cambios DTC y escrituras persistentes. Comprobar período de señales 100 ms, retraso de inicio máximo 10 ms y finalización antes del siguiente ciclo; conservar máximos, desbordamientos, pérdidas y mínimos de heap/pila. Incluir rotaciones Flash, no solo escrituras en slots vacíos. No declarar R8 cumplido usando únicamente timestamps de un reloj que pudiera ocultar las pausas.

Ejecutar recorrido completo: consulta nominal → falla → DTC → confirmación persistente → reinicio → lectura → borrado confirmado → reinicio → ausencia. Usar VirtualECU o banco equivalente y conservar evidencia sobre AutoNode HW.

**Diagrama/evidencia:** banco completo; GPIO/analizador para inicio/fin de tareas si se necesita instrumentación; logs UART y CAN sincronizables, versión y configuración reproducibles. Diferenciar resultados Blue Pill y resultados finales.

**Cierre:** R8/R10, revisión final R1–R9 y documentación de entrega. **Depende de:** módulos esenciales anteriores; preparar herramienta de captura antes.

### MA. Potenciómetro/PWM (auxiliar opcional)

Ver [guía PWM](../Pruebas/procedimientos/PRUEBAS_PWM_POT.md). Si resulta útil para aprender o generar señal, medir PA10 a 20 kHz, duty 0/50/100 %, habilitación y continuidad del NTC en PA0. Entregar esquema PA1/PA10 y oscilogramas. No convertirlo en requisito de motor, relé, puente H o lazo de velocidad: no forman parte del mínimo de diagnóstico. Los JPEG aportados son referencia de presentación, no esquemas aprobados para este firmware.

## 3. Orden recomendado

1. **M00 + M01:** inventario, interfaces y versión actual funcionando con captura.
2. **M04-A:** CAN loopback en placa. Es el siguiente ensayo acotado más directo para la comunicación ya implementada.
3. **M02 + M06:** temperatura y DTC con evidencia, empezando con simulación controlada cuando convenga.
4. **M07:** cerrar persistencia existente antes de construir más funciones sobre su comportamiento.
5. **M04-B + M05:** bus físico y diagnóstico desde otro nodo, cuando estén los componentes.
6. **M08:** implementar y ensayar supervisión/watchdog.
7. **M03 + M09:** entrada RPM acordada y traslado a HW/CAN FD. Cerrar acuerdos y conseguir disponibilidad desde el comienzo, aunque la implementación llegue después.
8. **M10:** aceptación integrada y entrega.

Este orden organiza dependencias; no obliga a esperar por transceptores para ensayar NTC, DTC, persistencia o watchdog. Evitar ampliar el motor/PWM antes de cerrar el mínimo esencial.

## 4. Matriz de cierre del anteproyecto

| Requisito | Módulos responsables | Evidencia que todavía debe quedar |
|---|---|---|
| R1 | M01, M09, M10 | 10 reinicios de versión integrada, consultas posteriores y estado de tareas |
| R2 | M02, M03, M09 | Perfil simulado y entradas físicas acordadas con referencia, tolerancia, origen y validez |
| R3 | M04, M09 | 1000 tramas a 10/s por sentido, clásico y FD por separado |
| R4 | M05 | 100 secuencias físicas, vectores independientes y casos inválidos |
| R5 | M06 | Cronología de confirmación 2–2,3 s, recuperación y borrados |
| R6 | M07 | 10 ciclos guardar/borrar/reiniciar; configuración e integridad |
| R7 | M08 | 5 fallos inducidos, causa y retorno a consultas ≤5 s |
| R8 | M10 con M07/M09 | 10 min por escenario, 10 solicitudes/s, tardanza ≤10 ms y fin antes del siguiente ciclo |
| R9 | M01, M06, M07, M08, M10 | Logs de eventos y reinicio; cero pérdidas nominales y saturación controlada |
| R10 | M09, M10 | Demostración completa repetible y evidencia sobre AutoNode HW |

Las cantidades y tiempos son metas propuestas del anteproyecto. Si se ajustan tras medir, registrar motivo y acuerdo; no cambiarlos silenciosamente para hacer pasar el ensayo.

## 5. Cómo llevar cada charla y su documentación

Crear una carpeta por módulo bajo `docs/modulos/Mxx-nombre/` cuando se empiece a trabajar, con:

- `README.md`: objetivo, requisito, estado, decisiones, interfaces, versión y límites.
- `montaje.md` y diagrama: componentes/pines reales, alimentación, masas, instrumentos y puntos de medida, como nivel de claridad de los JPEG de referencia.
- `pruebas.md`: ID de ensayo, preparación, entradas, esperado, aceptación y pasos reproducibles.
- `evidencia/`: capturas originales UART/CAN, fotos y oscilogramas con escalas; exportaciones de instrumentos cuando existan.
- `resultados.md`: obtenido, comparación, conclusión, problemas y qué queda abierto; texto técnico que luego pueda incorporarse al informe.

Cada ensayo debe indicar fecha, commit y cambios locales relevantes, perfil de compilación, placa, conexiones, instrumentos/configuración, entrada, esperado, obtenido y archivos de evidencia. Una captura ilustrativa o una forma de onda esperada no se etiqueta como medición real. Conservar evidencia final fuera de `build/`, que no se versiona.

Una charla de módulo puede comenzar copiando esto:

> Trabajemos el módulo Mxx de docs/PLAN_MODULAR_ANTEPROYECTO.md. Primero revisá el código y la evidencia actuales de ese módulo. Ayudame a cerrar sus tareas pendientes, preparar un diagrama del montaje real con componentes, pines y puntos de medida, ejecutar las pruebas posibles y dejar procedimiento, resultados y texto para documentar. Distinguí esperado de medido. Al cerrar, actualizá el estado y las dependencias del módulo. Hardware e instrumentos disponibles: [completar].

Al terminar cada charla: registrar qué cambió, qué pasó, evidencia enlazada, limitaciones y siguiente acción. Revisar este plan al cambiar de hardware o estrategia de persistencia.

## 6. Alcance de esta revisión

- Se leyeron el anteproyecto, los dos ejemplos gráficos, fuentes propias, guías, pruebas y evidencias del repositorio.
- `python -B tests/test_capture.py`: **8 pruebas aprobadas** en esta revisión; usan registros sintéticos.
- `tests/run.ps1`: **no ejecutó la suite C** porque no se encontró `vcvars64.bat` en la ruta predeterminada de Visual Studio. Tampoco apareció una instalación bajo las rutas estándar inspeccionadas. Se debe indicar una ruta válida o preparar otro compilador/runner antes de afirmar una regresión actual aprobada.
- No se recompiló ARM ni se programó/ensayó hardware en esta revisión. Las compilaciones y pruebas C anteriores se citan como evidencia histórica, sin extenderlas al código de persistencia actual.
- No se encontró `CONTEXTO_PRUEBA_CAN_ESP32.txt` entre los archivos accesibles del repositorio. Por eso no se da por realizado ningún ensayo CAN con ESP32 a partir del título de la pestaña abierta.
- Este trabajo es diagnóstico y planificación: no modifica el firmware ni acredita aprobación de diseños anteriores.
