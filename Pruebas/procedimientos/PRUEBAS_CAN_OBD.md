# CAN clásico y OBD-II en loopback

Incremento aprobado e implementado el 12/11/2026 sobre Blue Pill STM32F103C8T6.
El diseño original se conserva como nota local de desarrollo. Ver los
[resultados de software](../evidencias/2026-11-12-can-obd.md).
Esta guía documenta el ensayo previsto en loopback bxCAN. Para los resultados posteriores sobre el bus físico con MCP2515, ver [la prueba final](../../CHECKLIST_ENTREGA.md#prueba-final-de-banco-en-blue-pill) y [el alcance OBD-II por tipo de evidencia](../../docs/INSUMOS_INFORME_FINAL.md#obd-ii-en-autonode-fw).

## Qué hace y para qué sirve

OBD-II permite que un equipo de diagnóstico pregunte por el estado de la ECU:
temperatura, RPM y fallas almacenadas, y solicite borrarlas. En este proyecto,
la Blue Pill representa esa ECU. El servicio implementado es un subconjunto
de OBD-II; no constituye una certificación de compatibilidad con vehículos.

Como analogía, CAN es el transporte de correspondencia; ISO-TP es el sobre
que delimita el mensaje; OBD-II define las preguntas y respuestas; el DTC es
una anotación de falla en la ficha del equipo. El controlador CAN dentro del
STM32 prepara las tramas; un transceptor externo adapta sus señales a CAN_H
y CAN_L, como la electrónica que conecta una computadora a un cable de red.
Los pines PB8/PB9 de la Blue Pill son señales lógicas del controlador.

En loopback el controlador se entrega a sí mismo sus tramas. El firmware
incluye un pequeño solicitante de banco y la ECU en la misma placa: la
solicitud atraviesa TX, RX, transporte, tarea de diagnóstico y respuesta.
**No requiere transceptor para ese recorrido interno.** Para comunicar dos
Blue Pill por un bus CAN real hace falta un transceptor compatible por placa,
además del cableado y las terminaciones. El loopback no valida ese montaje.

## Preparación

1. Actualizar el proyecto en STM32CubeIDE con F5 y recompilar Debug. Deben
   compilarse las fuentes nuevas `isotp_sf.c`, `obd.c`, `diagnostico.c`,
   `can_tx_job.c`, `can_link.c` y `comunicaciones.c`, además de `dtc.c`.
2. Compilar el perfil bxCAN con `AUTONODE_CAN_LOOPBACK=1` para este ensayo.
   El perfil vigente por defecto deja ese valor en 0. PB8/RX y PB9/TX mantienen
   la asignación previa y la velocidad nominal es 500 kbit/s con HSI de 8 MHz.
3. Para ensayar sin NTC definir `AUTONODE_TEMP_SIMULADA=1`; opcionalmente
   `AUTONODE_MOTOR_POT=0`. Recompilar todos los archivos. Los valores iniciales
   son 85 °C y 1000 RPM. Sin simulación se necesita una adquisición NTC válida
   para que se responda a la consulta de temperatura.
4. Cargar el ELF compilado con ST-Link siguiendo
   [DEBUG_BLUEPILL.md](../../DEBUG_BLUEPILL.md). No se cargó una placa al implementar
   este incremento.
5. Para registrar evidencia, conectar PA2/TX a RX de un adaptador UART de
   3,3 V y GND común; abrir 115200, 8N1.

Observar en Expressions:

```text
g_app_can.ready
g_app_can.loopback
g_app_can.metrics
g_app_can.last_response
g_app_can.bench_pending
g_app_can.bench_status
g_app_can.bench_completed
g_app_can.bench_timeouts
g_app_can_bench_command
g_app_dtc.status
g_app_debug
g_app_simulated
```

Editar solamente controles de banco con la CPU detenida, continuar con F8 y
esperar a que `bench_pending` vuelva a cero antes de otra solicitud. No llamar
funciones FreeRTOS desde GDB con el scheduler detenido. Una pausa impide usar
ese recorrido como medición temporal continua.

## Consultas y respuestas esperadas

Escribir un valor de 1 a 5 en `g_app_can_bench_command`; la tarea lo consume
y devuelve a cero. `bench_status=0` significa respuesta observada;
`bench_completed` cuenta recorridos completos. Los valores siguientes son
vectores esperados y comprobados en host, no capturas de placa:

| Comando | Servicio | Trama enviada a 0x7E0 | Respuesta de 0x7E8 |
|---:|---|---|---|
| 1 | PIDs admitidos, 01/00 | `02 01 00 00 00 00 00 00` | `06 41 00 08 10 00 00 00` |
| 2 | Temperatura, 01/05, 85 °C | `02 01 05 00 00 00 00 00` | `03 41 05 7D 00 00 00 00` |
| 3 | RPM, 01/0C, 1000 | `02 01 0C 00 00 00 00 00` | `04 41 0C 0F A0 00 00 00` |
| 4 | DTC, 03, ninguno | `01 03 00 00 00 00 00 00` | `02 43 00 00 00 00 00 00` |
| 4 | DTC, 03, P0217 almacenado | `01 03 00 00 00 00 00 00` | `04 43 01 02 17 00 00 00` |
| 5 | Borrar DTC, 04 | `01 04 00 00 00 00 00 00` | `01 44 00 00 00 00 00 00` |

El primer byte es la longitud ISO-TP Single Frame; el resto incluye el mensaje
OBD y padding cero. El mapa `08 10 00 00` anuncia temperatura y RPM.
La temperatura usa `A−40` °C; las RPM usan `(256*A+B)/4`.
La respuesta 03 incluye el contador de DTC seguido de sus dos bytes.
105 °C produce `03 41 05 91 00 00 00 00`; 3000 RPM produce
`04 41 0C 2E E0 00 00 00`.

## Recorrido de sobretemperatura y borrado

1. Consultar temperatura, RPM y DTC con valores nominales.
2. Con temperatura simulada, poner `temperatura_dc=1050`, mantener validez
   y ejecutar continuamente. Tras la confirmación del modelo, consultar DTC:
   debe aparecer P0217. Ver umbrales y tiempos en [PRUEBAS_DTC.md](PRUEBAS_DTC.md).
3. Normalizar a 850 y consultar otra vez: la condición activa desaparece y
   P0217 sigue almacenado.
4. Enviar comando 5: primero la tarea propietaria borra el registro, publica
   estado y genera `CLEARED`; después se puede transmitir `44`. Consultar
   comando 4: ningún DTC.
5. Repetir borrado con temperatura alta: `active` permanece; hacen falta
   otros 2000 ms de muestras nuevas para volver a almacenar la falla.
6. Reiniciar después de confirmar: el DTC se pierde, porque sigue en RAM.

El evento UART `CLEARED` originado por OBD lleva su token en `REQ`.
`clear_processed/last_clear_request` del snapshot DTC conservan el significado
de la cola de borrado local; la confirmación OBD se observa en `44` y el estado.
Un logger saturado puede descartar el evento; el borrado y su respuesta no
esperan la UART. El intento de registro precede al envío, pero la línea física
UART puede salir después de la respuesta CAN.

## Límites, contadores y plazos

- Se aceptan solicitudes estándar de datos en 0x7DF y 0x7E0; 0x7E8 solo se
  observa. No se recursan las respuestas recibidas en loopback.
- Solo CAN clásico y mensajes ISO-TP Single Frame de 1 a 7 bytes. Sin
  multitrama, Flow Control, CAN FD, IDs extendidos ni respuestas negativas UDS.
- Dato inválido, de más de 300 ms, temperatura original fuera de −40..215 °C
  o RPM fuera de 0..16383: silencio y contador. Temperatura redondeada al grado
  más cercano, mitades alejándose de cero. Servicio/PID no admitido: silencio.
- Una sola solicitud pendiente; RX por cola de 8 y dos colas de diagnóstico
  de 4. La ISR retira como máximo 3 tramas; la tarea procesa lotes de hasta 8
  y se bloquea al menos un tick. Diagnóstico ejecuta una solicitud OBD cada
  100 ms, además de su trabajo DTC.
- Presupuesto del servidor de banco: 200 ms desde admisión. Un borrado vencido
  se descarta antes del efecto. Una sección crítica breve cubre lectura fresca
  del tiempo y ejecución acotada; colas, UART y publicación quedan fuera.
  Los tokens evitan que una respuesta tardía satisfaga otra solicitud.
- El solicitante interno espera hasta 500 ms desde su envío para observar la
  respuesta. Es un plazo de prueba distinto del presupuesto del servidor,
  que comienza al admitir la solicitud. No se promete cumplimiento normativo
  de todos los tiempos OBD de una ECU comercial.
- Aceptar TX en un mailbox no significa transmitirlo. Se comprueban RQCP y
  TXOK; si vence, se confirma aborto antes de reutilizar. Aborto sin finalizar
  en 10 ms deja fallo bloqueado hasta reinicio. No habilitar otra tarea ni
  notificaciones TX que consuman esos flags sin adaptar este propietario.

Se emiten `CAN` cada segundo y `CAN_REPLY` al observar una respuesta:

```text
CAN_REPLY MS=1200 ID=7E8 DLC=8 DATA=0341059100000000
```

`CAN` registra RX/TX, descartes, tramas inválidas, ocupación, vencimientos,
errores, servicios no admitidos, datos no disponibles, respuestas tardías y
margen de pila. `STATUS=0` indica driver operativo. Los valores numéricos de
`bench_status` son los de `driver_status_t`: OK=0, TIMEOUT=5, IO_ERROR=4,
BUSY=6. Consultar el enum si se amplía.

## Verificación y pendientes

```powershell
powershell -NoProfile -ExecutionPolicy Bypass -File tests/run.ps1
python -B tests/test_capture.py
```

El comprobador `tools/check_signals.py` admite los registros nuevos. Para una
captura nominal con temperatura simulada estable:

```powershell
python tools/check_signals.py --port COM5 --seconds 60 --output captura-can-obd.log --require-boot
```

Sustituir COM5 por el puerto real. El comprobador nominal espera 85 °C y
1000 RPM; guardar escenarios con cambios en archivos separados. No sustituye
la comparación de vectores ni los ensayos de sobrecarga.

Heap FreeRTOS: 11264 bytes; siete pilas: 6912 bytes. El presupuesto y los
resultados de 12 ejecutables C, 7 pruebas Python y enlace ARM de 67 fuentes
están en [la evidencia](../evidencias/2026-11-12-can-obd.md). Los dobles de
prueba no ejecutan el kernel real ni validan el bus físico.

Pendientes: ejecutar este banco en Blue Pill, medir márgenes dinámicos y
carga R8; adquirir transceptores para ensayar las dos placas en modo normal
(`AUTONODE_CAN_LOOPBACK=0`), verificar reloj y terminaciones; completar CAN FD
en la plataforma adecuada, persistencia/configuración, watchdog e integración
AutoNode HW/VirtualECU. Guardar fecha, firmware, configuración, entrada,
esperado, obtenido, captura y conclusión para cada ensayo R1–R10.
