# Tareas 2 y 3: GPIO/UART y temperatura/RPM simuladas

> Esta guia describe la entrega anterior y se reproduce con AUTONODE_TEMP_SIMULADA=1. Hardware ahora usa el NTC real en PA0: ver [PRUEBAS_TEMPERATURA.md](PRUEBAS_TEMPERATURA.md). La pila de senales es de 256 palabras. Los incrementos DTC y CAN/OBD del 12/11/2026 usan siete pilas (6912 bytes), cinco colas y heap de 11264 bytes. Ver [PRUEBAS_DTC.md](PRUEBAS_DTC.md) y [PRUEBAS_CAN_OBD.md](PRUEBAS_CAN_OBD.md); los numeros y pendientes del cuerpo describen la entrega historica.

Implementacion del 29/10/2026 en AutoFW1. Referencia: `Documentos Ale/Anteproyecto.pdf`, secciones 2.3/2.4 y criterios R2, R8 y R9. Se revisaron los drivers LED/UART de la copia del obligatorio incluida en `Documentos Ale/Obligatorio-1-Embebidos.zip`. Se conserva el patron interfaz/port y se desacopla la salida UART mediante una cola.

## Conexion y arranque

| Funcion | Blue Pill | Conexion |
|---|---|---|
| LED integrado | PC13 | Ya esta conectado; activo bajo |
| LED de estado externo | PA9 | PA9 -> resistencia 330 ohm -> anodo LED; catodo -> GND |
| UART TX | PA2 | Raspberry GPIO15/RXD, pin fisico 10 del conector de 40 pines |
| UART RX reservado | PA3 | Raspberry GPIO14/TXD, pin fisico 8; esta entrega no interpreta comandos |
| Tierra comun | GND | Raspberry GND, por ejemplo pin fisico 6 |
| ST-Link | SWDIO/PA13, SWCLK/PA14, GND | Programacion y depuracion con alimentacion ya acordada |

UART: **115200, 8 bits, sin paridad, 1 stop, sin control de flujo**, niveles de 3,3 V. Habilitar UART en la Raspberry y liberar esos pines de la consola serial. Para observar solamente, basta PA2 -> RX y GND. Tambien sirve un adaptador USB-UART de 3,3 V. El ST-Link no sustituye la conexion UART.

No se necesitan NTC, motor ni sensor de RPM: ambas variables se generan en firmware. CAN PB8/PB9, TIM2 (tick HAL), SysTick (FreeRTOS) y los pines de depuracion se conservan. Se mantiene la configuracion de 3 bits NVIC previamente medida en la placa clon de este proyecto; no se generaliza a otras placas.

Compilar con STM32CubeIDE o, desde la carpeta AutoFW1:

```powershell
powershell -NoProfile -ExecutionPolicy Bypass -File tools/build.ps1 -Target Hardware
```

Cargar `Debug/AutoFW1.elf` con el procedimiento ST-Link ya usado. Abrir la consola UART antes de reiniciar para capturar el registro de inicio. Esta implementacion no programa la placa automaticamente.

## Resultado esperado

Los dos LED cambian cada **500 ms** (ciclo completo de encendido/apagado: 1 s). La tarea de senales usa `vTaskDelayUntil` cada **100 ms**, con prioridad Idle+3. La tarea de registro tiene prioridad Idle+1 y es la unica que transmite por UART, con timeout de 50 ms por linea.

Ejemplo ilustrativo, no una captura de hardware:

```text
BOOT MS=0 AutoNode iniciado PERIOD_MS=100 LED_MS=500
DATA N=1 MS=0 TEMP_DC=850 TV=1 TS=SIM RPM=1000 RV=1 RS=SIM
DATA N=2 MS=100 TEMP_DC=850 TV=1 TS=SIM RPM=1000 RV=1 RS=SIM
```

`TEMP_DC` esta en decimas de grado: 850 significa 85,0 C. `TV` y `RV` indican validez independiente; un valor invalido se conserva para observacion pero no debe consumirse como una lectura valida. `TS` y `RS` indican origen SIM, REAL o UNK. `MS` es la marca de publicacion de ambas variables, en ms desde el arranque del scheduler, incluso si la muestra es invalida. Antes de la primera actualizacion ambas son invalidas. `N` aumenta por actualizacion, aunque se descarte un registro. El tiempo y la secuencia son uint32_t; comparar con resta modular.

Cada 10 muestras se imprime `HEALTH`: DROP (eventos descartados por cola llena), TXERR (errores/timeouts UART), LATE (retraso maximo al inicio, ms), MISS (ciclos que no terminaron antes del periodo siguiente), HEAP (minimo heap libre, bytes) y STK (minimos libres de pila de senales/registro/LED, en palabras de 4 bytes).

La cola guarda 4 copias completas, nunca punteros a variables temporales. Si se llena, se descarta la entrada nueva y aumenta DROP. La tarea de senales no espera al registro, no formatea texto ni llama a HAL UART. Las protecciones se limitan a copias de configuracion/instantaneas. El tiempo de llegada de la linea al terminal puede variar; verificar periodicidad con MS, no con el reloj del terminal.

## Valores controlables y escenarios

Con el ST-Link, detener el micro, editar estas variables desde Expressions/Live Expressions y continuar:

```text
g_app_simulated.temperatura_dc = 1050
g_app_simulated.rpm = 3000
g_app_simulated.temperatura_valida = 0
g_app_simulated.rpm_valida = 1
```

No llamar funciones FreeRTOS desde la consola GDB con el scheduler detenido. Para pruebas automaticas desde otra tarea C, usar `app_sim_set_temperature(1050, true)` y `app_sim_set_rpm(3000, true)`, declaradas en app.h. Los setters validan temperatura entre -550 y 1500 decimas y RPM entre 0 y 30000; los cambios se reflejan en la siguiente actualizacion. Cambiar valor no implica cambiar validez sin indicarlo.

| Paso | Temperatura DC | RPM | TV | RV | Verificacion |
|---|---|---|---|---|---|
| Inicio | 850 | 1000 | 1 | 1 | Valores nominales y origen SIM |
| Sobretemperatura simulada | 1050 | 3000 | 1 | 1 | Valores exactos; aun no hay DTC |
| Motor detenido | 850 | 0 | 1 | 1 | Cero RPM sigue siendo valido |
| Falla temperatura | 850 | 1000 | 0 | 1 | Solo temperatura invalida |
| Falla RPM | 850 | 1000 | 1 | 0 | Solo RPM invalida |
| Recuperacion | 850 | 1000 | 1 | 1 | Recupera validez y siguen avanzando N/MS |

Pausar el depurador altera la continuidad temporal. Reiniciar antes de medir el ensayo nominal de 60 s; hacer los cambios de escenarios en ensayos separados.

Para simular saturacion del registro: detener, poner `g_app_log_delay_ms = 500`, continuar unos segundos y observar `g_app_debug.samples` y LED. Deben continuar mientras aumenta `g_app_debug.log_dropped`. Restablecer el control a 0 para recuperar el registro. Se limita a 2000 ms internamente. DROP es acumulativo; reiniciar antes de volver a exigir cero perdidas. Esta prueba inyecta demora en la tarea de registro; no pretende simular todas las fallas electricas UART.

## Captura y comprobacion en Raspberry

El script necesita Python 3; solo la captura serial requiere el paquete pyserial. Con el puerto configurado y el firmware cargado:

```sh
python3 tools/check_signals.py --port /dev/serial0 --seconds 60 --output captura.log --require-boot
```

Reiniciar la Blue Pill al comenzar la captura para incluir BOOT. No cambiar valores durante esos 60 s. El script comprueba al menos 500 muestras, valores 850/1000 validos, origen SIM, secuencia consecutiva, intervalos MS de 90..110 ms, LATE <=10 ms, MISS/DROP/TXERR en cero y margenes de heap/pila positivos. Una captura nominal deberia tener aproximadamente 600 muestras; conservar el archivo como evidencia.

Se puede analizar un archivo sin pyserial ni placa:

```sh
python3 tools/check_signals.py --input captura.log --require-boot
python3 tools/check_signals.py --input captura-105.log --temperature-dc 1050 --rpm 3000
```

El comprobador exige validez en estos ensayos nominales. Revisar manualmente las capturas de fallas y saturacion, donde se esperan validez 0 o descartes. No omitir esa distincion al interpretar un FAIL. El script no mide el LED ni verifica la exactitud fisica del reloj. Los 60 s iniciales no sustituyen el ensayo R8 de 10 minutos bajo carga completa del anteproyecto.

## Interfaz para fuentes reales

`mediciones.h` no depende de HAL ni FreeRTOS. `mediciones_init` recibe una funcion de lectura y su contexto; `mediciones_actualizar` publica valores, validez, origen, secuencia y marca temporal. Una fuente real futura debe convertir a las mismas unidades, declarar origen REAL y acotar su tiempo de lectura. El consumidor usa `app_get_signals`, que copia una instantanea coherente. Para migrar, cambiar la fuente inicializada en signals_task; los consumidores no necesitan saber como se obtiene el dato. Los ports de sensores reales siguen pendientes.

Si la funcion fuente falla, el modelo conserva los valores previos, invalida ambas variables y registra el momento del intento. No fabrica un cero valido. El consumidor debe verificar las banderas de validez y, cuando corresponda, la antiguedad de MS.

## Pruebas de software y recursos

```powershell
powershell -NoProfile -ExecutionPolicy Bypass -File tests/run.ps1
python tests/test_capture.py
```

En Linux con GCC, `sh tests/run.sh` ejecuta las pruebas C. El UART de host es un doble de prueba; no valida los niveles electricos ni la inicializacion del periferico. Las pruebas del modelo cubren estados iniciales, limites, validez independiente, recuperacion, fallo parcial de fuente, cambio a una fuente real de prueba y desbordamiento temporal. El comprobador se prueba con registros sinteticos, no se presentan como evidencia de placa.

Se reserva heap FreeRTOS de **6144 bytes**: las pilas solicitadas suman 4352 bytes (registro 512 palabras, senales 192, heartbeat/default/Idle 128 cada una); el resto cubre TCB, cola y metadatos del asignador. Esto reemplaza los 4096 previos, insuficientes para esas reservas. El minimo libre y los margenes de pila se deben confirmar en placa con HEALTH. Se habilitan deteccion de desbordamiento de pila y hook de fallo de asignacion; detienen la ejecucion ante un error detectado. No hay mediciones de recursos en hardware para esta version todavia.

## Referencia UART para el informe final

La salida de AutoFW1 usa USART2 a 115200, 8N1. `MS` está en milisegundos y vuelve a empezar en cada arranque. Para cronometrar un reinicio se usa el reloj común del registrador en la PC.

| Línea | Cuándo aparece y qué significa |
| --- | --- |
| `BOOT` | Identifica el perfil cargado, los períodos de señales y del LED, la frecuencia nominal del PWM y la causa de reinicio. `RESET=IWDG` confirma un reinicio por watchdog y `RESET_FLAGS` muestra el registro de causas en hexadecimal. |
| `DATA` | Muestra periódica. `N` es la secuencia. `TEMP_DC` está en décimas de °C, `TV` indica validez y `TS` indica origen. `RPM`, `RV` y `RS` dan velocidad, validez y origen de RPM. `ADC` y `MV` son la lectura y tensión del NTC, `TERR` su estado. `POT` es la lectura ADC del potenciómetro. `PWM_REQ` y `PWM` son los ciclos útiles pedido y aplicado, de 0 a 1000. `MEN` habilita la salida. `MERR` y `MOUTERR` indican el estado de la función y de su salida. |
| `HEALTH` | Resumen cada diez muestras. Incluye descartes del registro (`DROP`), fallos de transmisión UART (`TXERR`), demora máxima observada (`LATE`), sobrepasos de período (`MISS`), mínimo de heap libre en bytes y margen de pila en palabras. `STK` corresponde a señales, registro y LED. `DTC_STK` y `DTC_REJECT` resumen diagnóstico. |
| `CAN` | Resumen periódico con tramas recibidas y transmisiones confirmadas. Incluye descartes, tramas inválidas, solicitudes no atendidas, errores, tiempos agotados, margen de pila de comunicaciones y estado general. Su `TXERR` pertenece a CAN. |
| `CAN_REPLY` | Traza de una respuesta recibida por la propia Blue Pill al actuar como solicitante en el modo de prueba. Registra identificador, longitud y bytes. En el banco con escáner externo, la evidencia equivalente se lee en su monitor. |
| `DTC` | Cambios del diagnóstico P0217. `EVENT` distingue confirmación, retorno a normal y borrado. `ACTIVE` indica si la falla está activa, `STORED` si el diagnóstico la conserva y `PENDING` si espera confirmación. |
| `PERSIST` | Lectura del diario Flash al arrancar y resultados de operaciones. `SEQ` identifica el registro, `SAVED` cuenta escrituras confirmadas desde el arranque y `STORED` indica el DTC persistido. `ORIGIN` describe la carga inicial (0 válido, 1 vacío, 2 inválido, 3 no disponible). `READY` indica que el servicio está disponible. |
| `WATCHDOG` | Eventos de supervisión. `ARMED` indica que el IWDG está activo, `INJECTED` que se solicitó la falla de banco y `STALLED` que faltó progreso. `MISSING` es la máscara de tareas (0x01 señales, 0x02 comunicaciones, 0x04 diagnóstico). |

Para una captura breve del informe bastan `BOOT`, las muestras `DATA` que muestran cada cambio y los eventos del ensayo correspondiente. Los campos internos de cola, pila y ADC pueden quedar en el anexo técnico. Una mejora futura sería ofrecer un modo de registro resumido, con métricas detalladas bajo demanda. [Implementación de los registros](../../App/Src/app.c).

## Alcance

Estas tareas cubren observabilidad y senales simuladas. No implementan diagnostico OBD-II, DTC, CAN adicional, persistencia, watchdog ni sensores reales. No se reutiliza la LUT NTC del obligatorio limitada a 80 C para los escenarios de 85/105 C.
