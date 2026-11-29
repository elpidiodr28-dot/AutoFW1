# Watchdog y recuperación en Blue Pill

El perfil Hardware de AutoFW1 habilita el IWDG del STM32F103. El supervisor de FreeRTOS revisa cada 100 ms que las tareas de señales, diagnóstico y comunicaciones hayan completado un ciclo en los últimos 500 ms. La tarea de comunicaciones informa progreso también cuando el bus está en silencio. Si una tarea supera el límite, el supervisor deja de refrescar el IWDG hasta el reinicio. El tiempo nominal del IWDG es de 1 s y depende del reloj LSI. [Manual RM0008 de ST](https://www.st.com/resource/en/reference_manual/rm0008-stm32f101xx-stm32f102xx-stm32f103xx-advanced-arm-based-32-bit-mcus-stmicroelectronics.pdf).

El arranque registra `RESET=IWDG` si el STM32 informa un reinicio por el watchdog independiente. Los indicadores de reinicio se leen y se limpian en cada arranque. El perfil Wokwi omite el supervisor de hardware.

## Conexiones y carga

- Blue Pill por ST-Link para alimentación de 3,3 V y depuración SWD.
- Para el registro UART, el puente ESP32 que ya se usó en la prueba de persistencia. Conectar PA2/TX de la Blue Pill a GPIO25/RX del puente y unir GND. Abrir el monitor de Arduino IDE a 115200 baudios, 8N1.
- Cargar `build/watchdog/AutoFW1.elf` desde una copia de la configuración GDB. Seleccionar ese archivo en **Main** y habilitar **Load image** y **Load symbols**. Usar programación por sectores para conservar el diario Flash. Como alternativa, compilar el perfil Hardware del proyecto y usar el ELF de esa compilación.
- El ELF preparado se compiló en una copia temporal. Si CubeIDE muestra **No source available**, se puede continuar con **Expressions** y el monitor serie. Una compilación local del perfil Hardware permite depurar con las rutas del proyecto abierto.

## Una falla inducida

1. Desde GDB, reanudar con **F8** y verificar `BOOT`, una línea `WATCHDOG` con `EVENT=ARMED` y varias líneas `DATA`. Dejar correr al menos 5 s con el banco en silencio para comprobar que el supervisor sigue refrescando.
2. Volver a iniciar la sesión GDB y quitar puntos de interrupción permanentes para que la placa vuelva a correr por sí sola después del reinicio. En la pausa inicial, antes de que arranquen las tareas, ejecutar `tbreak app_watchdog_task` y luego `continue` en la consola GDB.
3. Cuando se alcance el punto de interrupción temporal, ejecutar `set variable g_app_watchdog_test_stall = 1` y luego `continue`. La tarea de señales consume ese control y se suspende. El supervisor sigue corriendo. Medir el tiempo desde la inyección con una referencia externa continua si se quiere incluir el reinicio.
4. Guardar la secuencia de UART. Estos son los mensajes esperados, con tiempos que se completarán en banco:

```text
WATCHDOG MS=... EVENT=INJECTED MISSING=0x01 STATUS=0
WATCHDOG MS=... EVENT=STALLED MISSING=0x01 STATUS=5
BOOT MS=... AutoNode iniciado ... RESET=IWDG RESET_FLAGS=...
WATCHDOG MS=... EVENT=ARMED MISSING=0x00 STATUS=0
DATA N=1 MS=... TEMP_DC=850 ... RPM=1000 ...
```

Si no aparece la recuperación, guardar la salida y el valor de `g_app_watchdog` después de pausar. La máscara `0x01` corresponde a señales, `0x02` a comunicaciones y `0x04` a diagnóstico. Comprobar también el margen de heap en `HEALTH`.

Este primer ensayo comprueba reinicio y vuelta a publicar muestras. La campaña R7 con CAN se registra más abajo.

## Ensayo integrado con dos ESP32

- Cargar `build/watchdog-can/AutoFW1.elf` desde **AutoFW1 BluePill GDB CAN Watchdog**, que selecciona ese archivo para la imagen y los símbolos. Esta variante usa AutoFW1 con watchdog y un MCP2515 por SPI2, cristal de 8 MHz, CAN clásico a 125 kbit/s. Se genera con `tools/build.ps1 -Target Mcp2515`.
- Mantener el puente UART en PA2 y GPIO25. La otra ESP32 conserva `codigoPlaca1` y su módulo. Conectar el segundo módulo a PB12–PB15 de la Blue Pill, dejar INT libre y conservar la terminación del montaje CAN verificado. [Cableado](docs/PRUEBA_CAN_BLUEPILL_MCP2515.md#conexiones).
- Antes de inyectar una falla, dejar correr el firmware y enviar `TEMP` desde el monitor del escáner. Esperar respuesta `0x7E8` y lectura de 85 °C. Si falla, guardar la salida del escáner y una línea `CAN` del puente UART. Los símbolos GDB `mcp2515_failed_register` y `mcp2515_readback` registran el último desacuerdo de configuración.
- Una vez confirmada la consulta inicial, guardar marcas de tiempo de ambos puertos con el mismo reloj de la PC. Registrar la inyección por UART, `RESET=IWDG` y la primera respuesta válida del escáner a una consulta posterior. Para medir R7, repetir cinco veces con una sola solicitud pendiente por vez.

**Intento previo a la carga del ELF integrado.** El puente UART mostró `EVENT=ARMED MISSING=0x00 STATUS=0` y `CAN … RX=0 TX=0 … STATUS=0`. El escáner inicializó su MCP2515, pero dos consultas `TEMP` terminaron en `ERROR: No se pudo transmitir`. GDB ubicó `port_can_init` en `port_can.c`, el port bxCAN.

**Consulta confirmada con el ELF integrado.** GDB ubicó `port_can_init` en `port_can_mcp2515.c`, línea 107. En la salida compartida, después de dos errores de transmisión apareció una consulta `TEMP` exitosa.

```text
TX >> ID: 0x7E0 | DLC: 8 | DATA: 02 01 05 00 00 00 00 00
RX << ID: 0x7E8 | DLC: 8 | DATA: 03 41 05 7D 00 00 00 00
Temperatura: 85 C
```

**Registro UART truncado en el ensayo integrado.** La captura del puente mostró mensajes pegados y cortados. Entre `HEALTH MS=25934` y `HEALTH MS=31937`, `TXERR` subió de 221 a 271 y `DROP` de 90 a 112. El firmware agrega `CRLF` al final de cada mensaje. Se recompiló el ELF integrado con hasta 3 ms de espera entre sondeos SPI del MCP2515 cuando hay tiempo disponible, para que la tarea de registro pueda transmitir. Falta comprobar en placa que el contador `TXERR` se mantenga estable y que `TEMP` siga respondiendo.

**Retoma con el ELF recompilado.** Se recibió una línea `DATA` completa y el escáner volvió a obtener `0x7E8` con 85 °C. En un intento posterior con **Suspend**, OpenOCD informó `external reset detected` y perdió el estado de pausa. El equipo observó que `DATA` volvió a `N=1` y obtuvo dos respuestas `TEMP` de 85 °C. En ese intento queda por confirmar la causa con `BOOT … RESET=IWDG`. Tampoco se midió el tiempo total. Para reproducir la inyección, usar el punto de interrupción temporal al arranque y guardar ambos registros.

### Reinicio por IWDG y recuperación CAN confirmados

En la captura de la versión integrada, antes de la falla el registro UART mostró `HEALTH MS=62934 DROP=0 TXERR=0`. Se indujo la suspensión de señales, el supervisor la detectó 498 ms después según las marcas del mismo arranque y el siguiente `BOOT` confirmó el reinicio por IWDG. La línea CAN que se estaba enviando quedó cortada al reiniciar. Después se retomaron las muestras y el escáner recibió otra respuesta a `TEMP`.

```text
WATCHDOG MS=63131 EVENT=INJECTED MISSING=0x01 STATUS=0
CAN MS=63506 RX=1 TX=1 DROP=0 BAD=0 BUSY=0 TIMEOUT=0 TXERR=0 RXERR=0 UNSUP=0 UNAV=0 LATE=0 QDROP=0 STK=258 STATUS=0
WATCHDOG MS=63629 EVENT=STALLED MISSING=0x01 STATUS=5
BOOT MS=46 AutoNode iniciado PERIOD_MS=100 LED_MS=500 TEMP=SIM MOTOR=OFF PWM_HZ=20000 RESET=IWDG RESET_FLAGS=20000000
WATCHDOG MS=29 EVENT=ARMED MISSING=0x00 STATUS=0
DATA N=1 MS=31 TEMP_DC=850 TV=1 TS=SIM RPM=1000 RV=1 RS=SIM ...
TX >> ID: 0x7E0 | DLC: 8 | DATA: 02 01 05 00 00 00 00 00
RX << ID: 0x7E8 | DLC: 8 | DATA: 03 41 05 7D 00 00 00 00
Temperatura: 85 C
CAN MS=18136 RX=1 TX=1 DROP=0 BAD=0 BUSY=0 TIMEOUT=0 TXERR=0 RXERR=0 ...
```

Las tres capturas se compartieron en el chat y la transcripción queda en el repositorio. `CAN MS=18136` es un reporte periódico de contadores y muestra que para ese momento ya se había procesado una consulta después del reinicio. La campaña cronometrada se hizo en una pasada posterior.

### Medición de cinco ciclos con el mismo reloj

1. Dejar el puente UART y el escáner CAN como en el ensayo comprobado. Identificar los dos puertos COM en Arduino IDE y cerrar los monitores para liberar los puertos.
2. Desde la raíz del proyecto, ejecutar este comando con los COM reales. El registrador envía `TEMP` al escáner, espera que termine cada comando y guarda ambos puertos. Las marcas de tiempo son de recepción en la PC. Entre la inyección y el arranque detectado espera por UART y retoma las consultas tras `RESET=IWDG`.

```powershell
powershell -NoProfile -ExecutionPolicy Bypass -File tools/check-watchdog-can.ps1 -BridgePort COM5 -ScannerPort COM6
```

3. Al ver `LISTO`, reiniciar la sesión **AutoFW1 BluePill GDB CAN Watchdog** y provocar la suspensión desde el punto temporal `tbreak app_watchdog_task`. Esperar `RESULTADO` antes de volver a iniciar la sesión y repetir.
4. Guardar `build/watchdog-can/r7-*.log`. Por ciclo, el registrador comprueba `INJECTED`, `RESET=IWDG` y una respuesta `TEMP` a una consulta enviada después del arranque. Marca `PASS` si el intervalo medido es de hasta 5000 ms. Si un resultado queda cerca del límite, repetir con marcas de tiempo en el propio banco para reducir la incertidumbre de los puertos serie.

### Resultado R7 en Blue Pill del 28/11/2026

El ensayo con AutoFW1, MCP2515 a 125 kbit/s y señales simuladas pasó los cinco ciclos. El puente UART estaba en COM5 y el escáner en COM6. En cada ciclo se capturaron la inyección, la detección del bloqueo, un `BOOT` con `RESET=IWDG` y una respuesta `0x7E8` de 85 °C a la primera consulta enviada tras confirmar el arranque. Estas marcas de recepción pertenecen al mismo reloj de la PC.

| Ciclo | Inyección (ms) | Arranque IWDG (ms) | Respuesta CAN decodificada (ms) | Intervalo (ms) |
| --- | ---: | ---: | ---: | ---: |
| 1 | 51306 | 52681 | 52729 | 1423 |
| 2 | 208008 | 209381 | 209429 | 1421 |
| 3 | 260570 | 261947 | 261990 | 1420 |
| 4 | 297535 | 298895 | 298943 | 1408 |
| 5 | 318607 | 319981 | 320027 | 1420 |

**Resultado 5/5 dentro de 5000 ms.** Máximo de 1423 ms. El primer intento de captura, con el puente desconectado, se descartó. El registro válido también contiene un arranque `RESET=IWDG` entre los ciclos 2 y 3 a los 231541 ms, sin un evento `INJECTED` registrado para asociarlo a un ciclo medido.

Registro original `build/watchdog-can/r7-20261128-191751-954.log`. SHA-256 `CBA5D6D3DC448C1DB9BAD47971B29809E47DEA80BC9889737DC3C916979D06FC`.

## Resultado de banco del 28/11/2026

Se hizo un ensayo físico con la Blue Pill, ST-Link, STM32CubeIDE y el monitor serie de Arduino IDE. El equipo dejó correr el firmware con el watchdog armado y reportó que no se reinició durante ese control. Antes de la recarga se registraron muestras hasta `DATA N=1751 MS=175032`. En un intento previo, **Suspend** dejó la sesión de OpenOCD desincronizada. El ensayo de inyección se completó con el punto de interrupción temporal en `app_watchdog_task`.

```text
BOOT MS=11754 AutoNode iniciado PERIOD_MS=100 LED_MS=500 TEMP=SIM MOTOR=OFF PWM_HZ=20000 RESET=OTHER RESET_FLAGS=10000000
PERSIST MS=0 GEN=0 REQ=0 SEQ=3 SAVED=0 ERR=0 REJECT=0 ACK_WAIT=0 DUR_MS=0 STK=0 STATUS=0 ORIGIN=0 STORED=0 READY=1
WATCHDOG MS=11747 EVENT=ARMED MISSING=0x00 STATUS=0
WATCHDOG MS=11750 EVENT=INJECTED MISSING=0x01 STATUS=0
WATCHDOG MS=12246 EVENT=STALLED MISSING=0x01 STATUS=5
BOOT MS=39 AutoNode iniciado PERIOD_MS=100 LED_MS=500 TEMP=SIM MOTOR=OFF PWM_HZ=20000 RESET=IWDG RESET_FLAGS=20000000
PERSIST MS=0 GEN=0 REQ=0 SEQ=3 SAVED=0 ERR=0 REJECT=0 ACK_WAIT=0 DUR_MS=0 STK=0 STATUS=0 ORIGIN=0 STORED=0 READY=1
WATCHDOG MS=29 EVENT=ARMED MISSING=0x00 STATUS=0
DATA N=1 MS=32 TEMP_DC=850 TV=1 TS=SIM RPM=1000 RV=1 RS=SIM ADC=65535 MV=0 TERR=2 POT=65535 PWM_REQ=0 PWM=0 MEN=0 MERR=2 MOUTERR=2
```

El supervisor registró la falta de progreso de la tarea de señales 496 ms después de la inyección, según las marcas del mismo arranque. El siguiente arranque confirmó la causa `IWDG`, volvió a armar el watchdog y publicó muestras simuladas. El contador `MS` se reinicia y cada línea registra su propio momento, así que las marcas de ambos arranques no permiten medir el tiempo total de recuperación. La secuencia de persistencia siguió en `SEQ=3` antes y después.

**Capturas aportadas para el informe.** En el chat quedaron la vista **Expressions** con `g_app_watchdog_test_stall=true` y la salida del monitor serie. La captura del monitor es la evidencia principal del reinicio y la recuperación. La de **Expressions** ilustra cómo se indujo la falla. La transcripción anterior queda en el repositorio.
