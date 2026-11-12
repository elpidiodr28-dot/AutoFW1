# DTC de sobretemperatura: primer incremento

Implementación del 12/11/2026 para la Blue Pill actual. Referencia: anteproyecto,
§§2.3, 3.3 y criterio R5. El diseño aprobado está en
[docs/superpowers/specs/2026-11-12-dtc-sobretemperatura-design.md](docs/superpowers/specs/2026-11-12-dtc-sobretemperatura-design.md).

Se implementan detección, estado y borrado **en RAM**. El DTC se pierde al
reiniciar. El incremento siguiente del mismo día agrega P0217 y consulta/borrado
OBD-II en CAN clásico loopback: ver [PRUEBAS_CAN_OBD.md](PRUEBAS_CAN_OBD.md).
Persistencia y watchdog siguen pendientes.

## Funcionamiento

| Parámetro | Valor inicial |
|---|---:|
| Activación | Temperatura mayor que 100,0 °C |
| Confirmación | 2000 ms continuos de muestras válidas y recientes |
| Retorno a normal | Temperatura de 95,0 °C o menos |
| Antigüedad máxima / intervalo máximo entre muestras | 300 ms |
| Período de la tarea de diagnóstico | 100 ms |
| Prioridad | Idle+2 |

Los parámetros del modelo están en `dtc_default_config`, en `App/Src/dtc.c`, y
se copian al inicializar el objeto. Se modifican antes de compilar, no mediante
ediciones concurrentes del objeto de la tarea.

El modelo distingue `pending` (confirmación en curso), `active` (condición
confirmada) y `stored` (DTC retenido en RAM). Tras confirmar, una lectura de
96 °C conserva `active`; una de 95 °C lo limpia, conservando `stored`.

Antes de confirmar, temperatura de 100 °C o menos, invalidez o datos vencidos
cancelan el intento. Después de confirmar, una muestra inválida no demuestra
recuperación: conserva `active` y `stored`. Los valores de RPM no intervienen
en esta detección.

Una muestra repetida no permite completar el tiempo. El modelo usa tiempos de
adquisición y verifica su antigüedad con el reloj del consumidor. Un hueco mayor
que 300 ms reinicia la confirmación. La resta modular admite el wrap normal de
`uint32_t`; para distinguir orden se presupone que las observaciones sucesivas
están separadas por menos de `2^31` ms, aproximadamente 24,9 días. La tarea normal
observa cada 100 ms; no se promete recuperación del modelo tras una ausencia de
observación de semanas.

Al borrar, `stored` y `pending` quedan en cero. `active` conserva la condición
física hasta una recuperación válida. Si la temperatura sigue alta, el registro
solo reaparece tras otros 2000 ms de muestras nuevas posteriores al borrado.

## Preparar el firmware y observar

1. En STM32CubeIDE actualizar el proyecto con F5 y recompilar **Debug**. La
   nueva fuente `App/Src/dtc.c` debe figurar en la compilación.
2. Para recorrer los valores del perfil sin calentar el NTC, definir en los
   símbolos del compilador `AUTONODE_TEMP_SIMULADA=1`. Se puede definir también
   `AUTONODE_MOTOR_POT=0` para aislar este ensayo. Recompilar todos los archivos.
   Simulación de temperatura significa generación en el firmware de la placa;
   no requiere Wokwi.
3. Cargar el ELF recompilado mediante el procedimiento ST-Link/GDB de
   [DEBUG_BLUEPILL.md](DEBUG_BLUEPILL.md). Esta implementación no programa la
   placa automáticamente.
4. Abrir USART2 a 115200 8N1: PA2 a RX de un adaptador de 3,3 V y GND común.
5. Agregar en Expressions:

```text
g_app_dtc.ready
g_app_dtc.status.pending
g_app_dtc.status.pending_since_ms
g_app_dtc.status.active
g_app_dtc.status.stored
g_app_dtc.status.changes
g_app_dtc.clear_processed
g_app_dtc.last_clear_request
g_app_debug.dtc_stack_words
g_app_debug.dtc_clear_rejected
g_app_dtc_clear_requested
g_app_simulated.temperatura_dc
g_app_simulated.temperatura_valida
```

Con el procesador detenido se pueden editar los controles de banco, luego
continuar con F8. **No llamar funciones FreeRTOS desde GDB con el scheduler
detenido.** La pausa del depurador invalida un ensayo de continuidad temporal;
los límites de 2–2,3 s se medirán en una ejecución continua.

## Escenarios de banco pendientes

Los siguientes son resultados esperados, no mediciones de placa realizadas:

| Escenario | Entrada o acción | Resultado esperado |
|---|---|---|
| Inicio | 850 décimas, válida | `ready=1`, sin condición activa ni DTC |
| Umbral exacto | 1000 décimas | No inicia confirmación |
| Falla sostenida | 1050 décimas, ejecución continua | Confirmación tras 2000 ms desde la primera muestra alta aceptada |
| Interrupción antes de confirmar | 1050 y luego 850 o invalidez antes de 2 s | Cancela; el siguiente intento necesita 2 s completos |
| Histéresis | Después de confirmar, 960 y luego 950 | A 960 sigue activa; a 950 retorna a normal, conservando el DTC |
| Borrado normal | Con temperatura normal, poner `g_app_dtc_clear_requested=true` y continuar | Aumenta `clear_processed`; `stored=0`, `last_clear_request=0` |
| Borrado con falla presente | Con temperatura alta y DTC confirmado, solicitar borrado | `stored=0`, `active=1`; nuevo intento de 2 s con muestras posteriores al borrado |
| Recuperación tras dato inválido | Invalidar y restaurar la fuente | No confirma con datos inválidos; recupera el procesamiento sin reiniciar |
| Reinicio | Reiniciar después de confirmar | El DTC en RAM se pierde; persistencia todavía pendiente |

Para medir una exposición menor a 2 s o una confirmación sin detener el reloj,
usar una secuencia automática desde una tarea del banco que llame
`app_sim_set_temperature()`, con esperas medidas. Editar con breakpoints sirve
para observar estados, pero no sustituye ese ensayo temporal. Con NTC real,
comparar contra una referencia y la tolerancia del montaje antes de evaluar R5.

## API para otras tareas

- `app_get_dtc(&snapshot)` copia una instantánea. Comprobar `snapshot.ready`.
- `app_dtc_request_clear(request_id)` devuelve `true` si la cola aceptó la
  solicitud. No indica que el borrado ya terminó ni que se guardó en memoria.
- Para correlacionar una solicitud individual, conservar el contador previo y
  esperar que `clear_processed` cambie y `last_clear_request` coincida con el
  identificador. Mantener una sola solicitud pendiente si se requiere esa
  confirmación mediante snapshot; con varias se publica el último identificador.
- La cola admite cuatro identificadores por copia. Si está llena se devuelve
  `false` y aumenta `dtc_clear_rejected`. La tarea procesa hasta cuatro por
  ciclo, sin esperar al logger.
- El control del depurador encola el identificador reservado de banco `0` y
  vuelve a `false` al ser aceptado. Las tareas pueden usar identificadores no
  nulos para distinguir sus solicitudes.

## Eventos UART

Ejemplo ilustrativo de formato, no captura física:

```text
DTC MS=2000 EVENT=CONFIRMED ACTIVE=1 STORED=1 PENDING=0 CHG=2 REQ=0
DTC MS=2100 EVENT=NORMAL ACTIVE=0 STORED=1 PENDING=0 CHG=3 REQ=0
DTC MS=2200 EVENT=CLEARED ACTIVE=0 STORED=0 PENDING=0 CHG=4 REQ=42
```

`MS` es el momento de procesar la transición, aunque la cola demore su
transmisión. La duración de confirmación se calcula con las marcas de las
muestras. `CHG` cuenta cambios del estado del modelo; un borrado sin cambio de
estado igualmente emite `CLEARED`. `REQ` refleja el último identificador de
borrado procesado; solo `CLEARED` confirma esa operación.

Los registros `DATA` conservan su formato. `HEALTH` mantiene `STK` con el orden
señales/registro/LED y agrega `DTC_STK` (palabras libres mínimas de la tarea de
diagnóstico) y `DTC_REJECT` (rechazos de la cola de borrado). En un evento
`CLEARED` originado por OBD, `REQ` identifica su token; los contadores del
snapshot para la cola de borrado local no cambian con ese recorrido.

El comprobador `tools/check_signals.py` admite las líneas DTC y verifica su
formato y coherencia básica. No reemplaza las pruebas de la máquina de estados.
Para una captura nominal de 60 s con temperatura simulada estable a 85 °C:

```sh
python tools/check_signals.py --port /dev/serial0 --seconds 60 --output captura-dtc-nominal.log --require-boot
```

No aplicar el comprobador nominal de 85 °C a un archivo con cambios a 105 °C.
Conservar esos escenarios en registros separados. Una ráfaga de cuatro
borrados puede saturar la cola de registro compartida de cuatro eventos;
`DROP` contabiliza las pérdidas y el snapshot sigue actualizándose. No se
declara pérdida de adquisición ni éxito de un registro UART descartado.

## Verificaciones de software y memoria

```powershell
powershell -NoProfile -ExecutionPolicy Bypass -File tests/run.ps1
python -B tests/test_capture.py
```

El runner C incorpora el modelo DTC y una prueba de adaptación con dobles
cooperativos de tareas/colas/UART. Esos dobles no ejecutan el kernel real ni
validan prioridades, exclusión mutua o temporización física.

La tarea de diagnóstico reserva 192 palabras (768 bytes). Tras incorporar CAN,
las siete pilas, incluidas default e Idle, suman 6912 bytes. El heap FreeRTOS
actual es de 11264 bytes, también reflejado en el IOC. El presupuesto vigente
está en [la evidencia CAN/OBD](docs/evidence/2026-11-12-can-obd.md); la
[evidencia DTC](docs/evidence/2026-11-12-dtc.md) conserva los valores históricos
del primer incremento.
Los márgenes dinámicos de todas las tareas deben comprobarse en placa.

Para cada ensayo guardar fecha, firmware, configuración, origen de las señales,
entrada, esperado, obtenido, captura y conclusión. R5 físico, R8 bajo carga
completa y R10 integrado siguen pendientes de los ensayos correspondientes.
