# Persistencia de DTC y configuración en Blue Pill

Fecha: 12/11/2026. **Propuesta para revisión; no implementada ni aprobada.**
El usuario solicitó continuar con persistencia después de CAN/OBD en loopback
y eligió expresamente **Flash interna, sin agregar hardware**. La aprobación
del diseño completo sigue pendiente.

## Objetivo y estado actual

Desarrollar §§2.3–2.5 y 3.1 del anteproyecto, y preparar los ensayos R6:
guardar, confirmar, reiniciar y recuperar DTC/configuración; borrar, confirmar,
reiniciar y verificar ausencia; rechazar un registro inválido. El documento
base es `Documentos Ale/Anteproyecto.pdf`, idéntico al entregado por el usuario.

Actualmente `dtc.c` mantiene P0217 solo en RAM. Diagnóstico es su único
propietario; CAN/OBD responde 44 después del borrado en RAM, sin durabilidad.
`memoria.c` tiene API pero su port devuelve NOT_CONFIGURED. El linker utiliza
los 64 KiB completos; no existe región reservada. El último enlace de CAN
ocupa 47756 bytes de Flash y reserva 14816 bytes de RAM, incluyendo heap
FreeRTOS de 11264 bytes. No se programó una placa en esa implementación.

## Enfoques considerados

1. **Flash interna con diario de registros en dos páginas.** Recomendado para
   las Blue Pill disponibles: no necesita componentes ni pines adicionales.
   Exige reservar memoria, controlar desgaste y aceptar las pausas físicas
   de borrado. Es el enfoque elegido por el usuario para este incremento.
2. **EEPROM o FRAM externa.** Separa la escritura del almacenamiento del código
   y permite otra estrategia temporal, pero requiere elegir/adquirir memoria,
   alimentación, bus y montaje. El usuario no informó disponer de ella.

Backup registers con batería o una simulación RAM no cubren por sí solos la
conservación sin alimentación del banco solicitada. No se usarán como
sustitutos de almacenamiento no volátil.

El resto de esta propuesta concreta el enfoque 1 elegido. No
requiere nuevas librerías y conserva C, HAL STM32F1, FreeRTOS y loopback.

## Datos que se conservarán

- La presencia o ausencia de **P0217 almacenado**. `active`, `pending`,
  temporizadores y secuencias de adquisición no sobreviven al reinicio.
  Restaurar una falla almacenada no prueba que la temperatura siga alta.
- Configuración explícita: umbrales de activación/recuperación, confirmación,
  antigüedad máxima y períodos de señales/diagnóstico. Los valores iniciales
  son 1000/950 décimas, 2000/300 ms y 100/100 ms, respectivamente.
- Los períodos de esta versión deben ser 100 ms, por ser el perfil temporal
  actual. Umbrales admisibles −400..1500 décimas, recuperación menor que
  activación; confirmación 100..60000 ms; antigüedad 100..1000 ms. Una
  configuración fuera de esos límites no se almacena ni se aplica.

La configuración se lee al arrancar y se copia a los propietarios antes de
crear tareas. Una API/control de banco permite guardar una configuración
validada **para el siguiente reinicio**, con confirmación identificada; no
edita concurrentemente el modelo activo. La configuración deseada para el
próximo arranque debe acompañar las escrituras posteriores de DTC, para que
una confirmación/borrado no la reemplace por la configuración activa anterior.
No se persisten RPM, muestras periódicas, PWM, pines ni métricas temporales.

## Región y contrato del port

Reservar las dos últimas páginas de 1 KiB dentro de los **64 KiB documentados**:
`0x0800F800..0x0800FFFF`. El firmware queda limitado a los primeros 62 KiB.
El linker define límites y rechaza solapamiento; no se supone una capacidad
no documentada de 128 KiB de algunas placas clon.

`memoria_read/write/erase` trabaja con offsets 0..2047 de esa región. Validar
rangos sin overflow, alineación de escritura de dos bytes y borrado por página
completa. Nunca efectuar borrado masivo, escribir option bytes ni acceder al
resto del programa. El port conserva la propiedad exclusiva de una tarea;
desbloquea Flash para la operación y vuelve a bloquearla, también ante error.
Comprueba estado HAL y lectura de verificación. Wokwi seguirá informando
NOT_CONFIGURED para este hardware; los tests de host usan un doble explícito.

Reducir la región de código protege frente al firmware, pero no frente a un
borrado masivo mediante programador. Las pruebas R6 usan reset o corte de
alimentación **sin volver a cargar el firmware**. Documentar cómo conservar la
zona durante futuras actualizaciones y que erase-all elimina estos datos.

## Formato del diario y recuperación

Cada página contiene 16 registros de 64 bytes; hasta 32 ubicaciones entre las
dos. Serialización explícita little-endian, sin grabar structs C ni padding.

| Offset | Campo |
|---:|---|
| 0 | Magic de 32 bits `0x4155544F` |
| 4 | Versión de 16 bits, inicialmente 1 |
| 6 | Longitud de 16 bits, 64 |
| 8 | Secuencia de 32 bits |
| 12 | Flags de 32 bits: bit 0 = P0217 almacenado; resto cero |
| 16/18 | Activación/recuperación, enteros con signo de 16 bits |
| 20/24 | Confirmación y antigüedad, 32 bits cada una |
| 28/32 | Períodos de señales/diagnóstico, 32 bits cada uno |
| 36..55 | Reservado, cero |
| 56 | CRC-32/ISO-HDLC de bytes 0..55 |
| 60 | Reservado de 16 bits, `0xFFFF` |
| 62 | Commit de 16 bits, `0xA55A`, escrito al final |

CRC: polinomio reflejado `0xEDB88320`, inicio/XOR final `0xFFFFFFFF`;
vector independiente `123456789 -> 0xCBF43926`. El marcador no basta: validar
magic, versión, tamaño, flags/reservados, CRC y límites semánticos.

Al arrancar se recorren las 32 ubicaciones y se elige la secuencia válida más
reciente mediante orden modular de 32 bits; las secuencias vigentes caben en
menos de media vuelta. Una ubicación parcialmente escrita nunca se reutiliza
sin borrar su página, aunque el commit siga vacío.

Para guardar, usar una ubicación completamente borrada y escribir cuerpo/CRC
primero; releer y verificar; escribir commit al final y validar nuevamente el
registro completo. Solo entonces notificar éxito. Cuando se agota una página,
se usa la otra; si necesita borrado, nunca borrar la que contiene el registro
válido más reciente. Un corte durante borrado/escritura conserva como opción
el registro anterior. Después del commit válido puede recuperarse el nuevo
aunque la alimentación falle antes de notificar al solicitante.

No prometer recuperación frente a daños arbitrarios de ambas páginas o
alimentación fuera de especificación. CRC y commit permiten rechazar registros
incompletos/corruptos; no son una garantía absoluta de integridad física.

Memoria vacía: valores predeterminados y evento DEFAULT_EMPTY. Sin registros
válidos en una región no vacía: predeterminados y DEFAULT_INVALID. Error de
lectura/inicialización: estado degradado explícito, sin afirmar ausencia
persistente ni escrituras exitosas. Un registro inválido se ignora si existe
otro válido anterior. No aplicar datos parcialmente válidos.

## Tareas, orden y durabilidad

La lectura/validación inicial ocurre antes de crear tareas. Diagnóstico inicia
su objeto con la configuración recuperada y restaura solo `stored`. Después,
una tarea `persistencia` Idle+1 es la única que escribe y borra. Recibe una
cola fija de cuatro imágenes completas por copia y devuelve confirmaciones
en otra cola fija de cuatro, con identificador/generación y resultado.

Diagnóstico conserva la propiedad del DTC y serializa las solicitudes de
guardar configuración con las transiciones de `stored`. La imagen incluye
ambos datos; no hay dos escritores que puedan restaurar una imagen antigua.
Las operaciones aceptadas se procesan FIFO. Una escritura redundante puede
confirmarse sin programar Flash solo si coincide con el último registro
verificado **después** de todas las operaciones anteriores aceptadas.

No guardar cada muestra ni cada cambio de `pending`/`active`. Guardar al
cambiar `stored`, al aceptar configuración nueva y, si no hay registro, al
inicializar los valores predeterminados. Contar cola llena, errores y descartes;
una solicitud rechazada o fallida no genera confirmación de éxito. El estado
deseado más reciente queda marcado como no durable y puede reintentarse de
forma acotada; no reintentar imágenes obsoletas que contradigan un borrado o
una configuración posterior. Tras un resultado de escritura incierto,
reexaminar el diario antes de elegir secuencia/ubicación para otra operación.

Las confirmaciones atrasadas actualizan solo la operación correspondiente.
Nunca asignan nuevamente `stored` desde una copia anterior. Exponer por
snapshot coherente: disponibilidad, origen de carga, generación deseada y
confirmada, estado durable/pendiente/error, descartes y margen de pila.

## Borrado OBD-II y local

Conservar el borrado lógico del DTC y su regla de nueva confirmación tras
otro intervalo `confirm_ms` de muestras posteriores, 2000 ms por defecto.
Una configuración restaurada distinta también se aplica a esa reconfirmación.
Comprobar el plazo antes del efecto en
RAM, como en la etapa CAN. El borrado no elimina la configuración guardada.

**Cambio respecto de CAN/OBD:** construir la respuesta positiva `44` únicamente
después de una confirmación de persistencia correlacionada. Aceptar una
solicitud en cola o limpiar RAM no basta. Si la cola rechaza o la escritura
falla, no emitir éxito; registrar el resultado y conservar el estado no
durable. Tras fallo puede reaparecer al reiniciar el DTC del último registro
válido: eso debe quedar visible, sin inventar respuestas negativas UDS.

Mantener inicialmente el presupuesto de banco de 200 ms desde admisión.
Medirlo con el reloj de aplicación independiente de los ticks descrito abajo,
también durante borrado Flash; no ampliar silenciosamente esos 200 ms.
Solicitud ya vencida antes de ejecución: sin efecto. Una operación admitida
y comenzada puede terminar después: la durabilidad conseguida no se revierte,
pero una confirmación tardía no genera respuesta ni satisface otra solicitud.
Este plazo se mide en el banco y no se presenta como garantía normativa OBD.

Diagnóstico necesita despertar por confirmaciones, no esperar siempre otros
100 ms: usar notificación de tarea con espera hasta la siguiente evaluación
periódica. Procesar lotes acotados y bloquear al menos un tick bajo tráfico
continuo. Mantener la evaluación de temperatura con vencimiento propio de
100 ms y no hacer depender su progreso de consultas o escrituras.

La API de borrado local mantiene el significado de aceptación en cola; su
contador de borrados RAM no se redefine como escritura terminada. La nueva
API/snapshot identifica por separado el resultado durable. Los controles de
banco permiten guardar configuración y consultar ese estado sin llamar
funciones FreeRTOS desde GDB con el scheduler detenido.

## Tiempo real, desgaste y recursos

ST documenta programación de 16 bits en hasta 70 microsegundos y borrado de
página en hasta 40 ms. Durante operación Flash se detienen accesos a esa
memoria, incluyendo instrucciones/ISR allí residentes. **Una tarea Idle+1 no
evita esa pausa.** Usar diario reduce la frecuencia de borrados; no los elimina
ni acredita el retraso de 10 ms de R8 durante una rotación.

No mantener secciones críticas durante Flash ni UART. Acotar operaciones y
errores; no crear reintentos infinitos. Los ticks HAL/FreeRTOS pueden perder
resolución durante un borrado. Para que eso no convierta una respuesta tardía
en aparentemente vigente, reservar **TIM3**, actualmente sin uso en el código
del banco, como contador libre de 16 bits a 1 kHz, sin IRQ ni pines. Mantener
TIM2 para HAL, SysTick para FreeRTOS y TIM1 para PWM.

Una API monotónica de aplicación lee TIM3 y extiende su contador mediante
resta modular y una sección crítica breve. Debe observarse al menos una vez
por vuelta de 65536 ms; las tareas activas lo hacen cada 100 ms o menos.
Los borrados de 40 ms caben en ese supuesto. Una pausa del sistema de más de
una vuelta queda fuera del contrato; no se usará para afirmar continuidad.
Congelar TIM3 al detener el depurador; los ensayos temporales se hacen sin
breakpoints. No presentar ese contador como RTC ni hora absoluta.

Usar ese mismo dominio temporal para marcas de muestras, DTC, admisión,
tokens/plazos de diagnóstico, transmisiones, persistencia y eventos; nunca
comparar una marca TIM3 con otra basada en ticks. Los períodos de espera del
RTOS siguen usando ticks, pero la tardanza de señales se compara también con
su vencimiento monotónico para que una pausa Flash quede visible. En host
inyectar el reloj de forma explícita. Wokwi sin Flash conserva un fallback
de ticks identificado; no demuestra el contrato temporal físico de TIM3.

Registrar duración/rotaciones e indicar que latencia y continuidad CAN
requieren además instrumentación externa. Esta implementación de banco
desarrolla R6, **sin declarar R8 aprobado** durante borrados. Si se exige ese
límite sin excepciones, el almacenamiento externo o una estrategia específica
de ejecución desde RAM deben resolverse antes de la aceptación temporal final.

La confirmación a RAM se conserva aunque falle el almacenamiento y no se
silencia la detección por errores de persistencia. La respuesta OBD solo
declara éxito durable si hubo confirmación dentro del presupuesto observado.
Sin registro nuevo confirmado antes de un corte puede recuperarse el anterior.

Se comprobarán Flash restante tras reservar 2 KiB, pilas de ocho tareas y siete
colas con ABI ARM. Propuesta inicial de pila de persistencia: 256 palabras;
medir frames y justificar cualquier ampliación del heap antes de cerrar.
Los 10000 ciclos de borrado mínimos del componente documentado no se
interpretarán como vida útil garantizada del clon del banco. No grabar por
cada consulta ni por cada muestra.

## Validación requerida

- CRC con vector independiente; bytes exactos del registro, campos inválidos,
  versiones desconocidas, configuración inválida y ausencia de datos.
- Diez ciclos en host de guardar/confirmar/reiniciar/consultar y
  borrar/confirmar/reiniciar/ausencia; restauración de configuración distinta.
- Cortes simulados en cada medio-word del cuerpo/commit y durante rotación;
  siempre recuperar anterior o nuevo válido, nunca una imagen parcial.
- Diario lleno, slots parcialmente escritos, wrap de secuencia, error HAL,
  readback fallido, cola llena, operación duplicada y confirmaciones tardías.
- Wrap de TIM3, lectura concurrente y borrado simulado que avanza el reloj
  de aplicación mientras los ticks quedan congelados: no enviar 44 después
  del presupuesto de 200 ms ni usar datos vencidos como recientes.
- Confirmación antigua seguida de borrado: el antiguo nunca restaura P0217.
  Guardar configuración y después DTC no revierte la configuración nueva.
- Integración CAN/OBD: 44 solo tras commit verificado; fallo o vencimiento sin
  éxito; consultas y detección continúan; ningún acceso Flash desde ISR.
- Dobles para el port Flash real: límites, alineación, unlock/lock y errores.
  Conservar regresión anterior, ejecutar tests C/Python y enlazar ARM dentro
  de 62 KiB/20 KiB. Probar ramas Hardware/Wokwi.
- Guía y evidencia separan software de banco: diez ciclos físicos R6,
  recuperación tras corte, estado tras borrado/reinicio, capturas y medición
  temporal pendientes hasta ejecutarlos en placa. No programar hardware
  automáticamente ni declarar R1–R10 físicos aprobados por tests de host.

## Fuera del incremento y decisiones del implementador

No incluye watchdog, CAN FD, EEPROM externa, cambio de placa, programación
remota, persistencia de todas las señales ni un sistema general de archivos.
Actualizar guías, informe de avance y pruebas del parser UART con eventos
de carga/escritura/error, sin cambiar el significado de registros anteriores.

El implementador decide nombres de APIs, serialización auxiliar, distribución
de módulos y capacidades adicionales de pruebas dentro de estos contratos.
Los cambios temporales mayores o de almacenamiento se documentan antes de
implementarlos. Sin commits/push automáticos; preservar el trabajo local.

## Referencias técnicas

- [ST PM0075](https://www.st.com/resource/en/programming_manual/pm0075-stm32f10xxx-flash-memory-microcontrollers-stmicroelectronics.pdf): páginas, programación de medio-word, bloqueo de lecturas y control de Flash.
- [ST DS5319, STM32F103x8/xB](https://www.st.com/resource/en/datasheet/stm32f103rb.pdf), tablas 28/29: tiempos y resistencia de Flash. Aplicación al banco sujeta a verificación del clon.
- [ST, Getting started with TIM](https://wiki.st.com/stm32mcu/wiki/Getting_started_with_TIM): contador con reloj interno, prescaler y congelamiento durante depuración; ajustar al TIM3 del STM32F103 usando la HAL incluida.
- HAL incluida: `stm32f1xx_hal_flash.c`, `stm32f1xx_hal_flash_ex.c`;
  `STM32F103C8TX_FLASH.ld`; anteproyecto §§2.3–2.5 y R6/R8.

## Revisión previa a implementación

Revisión independiente del 12/11/2026: aclarados los dos puntos necesarios
para planificar. La reconfirmación usa `confirm_ms` configurado; el presupuesto
de 200 ms debe conservar el tiempo transcurrido durante Flash. La elección
técnica TIM3 evita basarse solo en ticks que pueden perderse. La selección
del almacenamiento fue confirmada por el usuario durante esa revisión.
La segunda lectura independiente confirmó que no quedan preguntas
imprescindibles para planificar; la aprobación del usuario sigue pendiente.
