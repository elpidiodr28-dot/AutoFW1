# Apéndice B — Reproducción del banco de pruebas

AutoNode FW / AutoFW1. Guía basada en [APENDICE_B_REPRODUCCION_BANCO.txt](APENDICE_B_REPRODUCCION_BANCO.txt), contrastada con las fuentes y herramientas del repositorio. Todos los comandos de terminal se ejecutan desde la raíz del proyecto.

## B.1. Objetivo y alcance

Este apéndice permite compilar, cargar y probar el firmware en el banco Blue Pill STM32F103C8T6 utilizado en el proyecto. Comprende el arranque de FreeRTOS, la lectura de temperatura, el control PWM, las consultas CAN, la persistencia de un DTC y la recuperación mediante watchdog.

El banco utiliza un MCP2515 externo por SPI, con cristal de **8 MHz**, y **CAN clásico a 125 kbit/s**. La referencia funcional de la entrega es el commit `90f41a7` («Version Final», 29/11/2026). En el ZIP de código de entrega, `VERSION_ENTREGA.txt` y `MANIFIESTO_SHA256.txt` identifican su contenido exacto. CAN FD y la adaptación a AutoNode HW quedan fuera de este procedimiento.

Se emplean dos perfiles: uno con NTC y potenciómetro físicos para la demostración integrada, y otro con temperatura simulada para inducir sobretemperatura sin calentar el sensor. En ambos perfiles las RPM son simuladas. Las secuencias y valores de esta guía son **resultados esperados para la reproducción**, no resultados de una ejecución nueva. La evidencia histórica se conserva en [CHECKLIST_ENTREGA.md](../CHECKLIST_ENTREGA.md) y [Pruebas](../Pruebas/README.md).

## B.2. Elementos necesarios

| Elemento | Requisito o función |
| --- | --- |
| PC | Windows y PowerShell; STM32CubeIDE con GNU Arm Embedded y soporte STM32F1. El entorno de referencia utilizó CubeIDE 1.19.0. |
| Proyecto | AutoFW1 completo, con HAL, CMSIS y FreeRTOS incluidos. |
| ECU | Blue Pill STM32F103C8T6 y ST-Link por SWD. |
| Interfaz CAN | Dos módulos MCP2515 + TJA1050 con cristal de 8 MHz: uno para la Blue Pill y otro para el escáner. |
| Escáner | ESP32, Arduino IDE con soporte para su modelo de placa y biblioteca **mcp_can 1.5.1 de Cory Fowler**. |
| Registro UART | Adaptador USB-UART con entrada compatible con lógica de 3,3 V, o un segundo ESP32 configurado como puente UART. |
| Entradas físicas | NTC de 10 kΩ, resistencia fija de 10 kΩ y potenciómetro. |
| Montaje y medición | Cables, alimentación y osciloscopio o analizador lógico para verificar físicamente el PWM. |

El ST-Link programa y depura; USART2 requiere una conexión UART adicional para observar el registro. El escáner se carga con [codigoPlaca1/codigoPlaca1.ino](../codigoPlaca1/codigoPlaca1.ino), que incluye `SPI.h` y `mcp_can.h`. Instalar el soporte ESP32 desde el gestor de placas y la biblioteca indicada desde el gestor de bibliotecas de Arduino IDE.

[codigoPlaca2/codigoPlaca2.ino](../codigoPlaca2/codigoPlaca2.ino) es una ECU ESP32 simulada de apoyo. **No es el programa del puente UART** ni se necesita para probar la Blue Pill como ECU. No conectar otra ECU con el mismo identificador de respuesta durante este recorrido.

## B.3. Conexiones del banco

Realizar las conexiones con las placas apagadas y mantener GND común. Consultar el [diagrama del montaje verificado](../Pruebas/evidencias/2026-11-28-diagrama-can-montaje-verificado.png) y las [condiciones eléctricas del MCP2515](../Pruebas/procedimientos/PRUEBA_CAN_BLUEPILL_MCP2515.md#conexiones) antes de alimentar.

### Programación y SPI

| Equipo | Pin de la placa | Conexión | Dirección |
| --- | --- | --- | --- |
| Blue Pill / ST-Link | PA13 | SWDIO | Depuración |
| Blue Pill / ST-Link | PA14 | SWCLK | Depuración |
| Blue Pill / ST-Link | GND | GND | Referencia común |
| Blue Pill / MCP2515 ECU | PB12 | CS | Hacia el módulo |
| Blue Pill / MCP2515 ECU | PB13 | SCK | Hacia el módulo |
| Blue Pill / MCP2515 ECU | PB14 | SO / MISO | Hacia la Blue Pill |
| Blue Pill / MCP2515 ECU | PB15 | SI / MOSI | Hacia el módulo |
| ESP32 escáner / MCP2515 | GPIO5 | CS | Hacia el módulo |
| ESP32 escáner / MCP2515 | GPIO18 | SCK | Hacia el módulo |
| ESP32 escáner / MCP2515 | GPIO19 | SO / MISO | Hacia el ESP32 |
| ESP32 escáner / MCP2515 | GPIO23 | SI / MOSI | Hacia el módulo |

La Blue Pill utiliza SPI2. Dejar `INT` de su MCP2515 sin conectar. Alimentar la Blue Pill según la fuente y el ST-Link del montaje; para arrancar desde Flash, colocar `BOOT0=0` y `BOOT1=0`.

### Bus CAN y alimentación

Unir `CAN_H` con `CAN_H`, `CAN_L` con `CAN_L` y las tierras de ambos nodos. Los módulos del banco se alimentaron a **5 V**. `J1` habilita la terminación de **120 Ω** en cada extremo; con el bus apagado, la resistencia equivalente esperada entre CAN_H y CAN_L es aproximadamente **60 Ω**.

La conexión SPI directa funcionó con los módulos específicos del banco; ese resultado no garantiza compatibilidad de niveles con otros módulos. Las variantes con adaptación de niveles y salidas en drenador abierto se describen en la guía de conexiones. Sus ELF pertenecen a la **imagen independiente de banco**, y no deben confundirse con el firmware integrado de este apéndice ni con su configuración eléctrica.

### Entradas y PWM

```text
3,3 V -> resistencia de 10 kΩ -> PA0 -> NTC de 10 kΩ -> GND

Potenciómetro: extremos a 3,3 V y GND; cursor a PA1.
PA10 -> entrada del osciloscopio o analizador; GND común.
```

PA10 es una salida lógica de PWM. La prueba no requiere motor ni puente H.

### Registro UART

| Blue Pill | Adaptador USB-UART |
| --- | --- |
| PA2 / TX de USART2 | RX compatible con lógica de 3,3 V |
| GND | GND |

Configurar **115200 baudios, 8 bits, sin paridad y 1 bit de parada (8N1)**. No hace falta conectar PA3 para recibir registros.

En el puente ESP32 del banco, PA2 se conectó a GPIO25, configurado como RX de una UART a 115200 8N1 y reenviado al puerto USB. Si no se dispone de ese programa de puente, utilizar el adaptador USB-UART.

## B.4. Importación y compilación

1. Extraer el proyecto. La raíz debe contener `.project`, `.cproject`, `AutoFW1.ioc`, `STM32F103C8TX_FLASH.ld` y las carpetas `App`, `Core` y `tools`.
2. En STM32CubeIDE seleccionar **File → Import → General → Existing Projects into Workspace** e importar AutoFW1 desde esa carpeta, sin copiarlo a otra ubicación. No hace falta regenerarlo desde el `.ioc`.
3. Abrir PowerShell en la raíz y compilar el perfil elegido.

**Banco con entradas físicas:**

```powershell
powershell -NoProfile -ExecutionPolicy Bypass -File tools/build.ps1 -Target Mcp2515 -PhysicalInputs
```

**Banco con temperatura simulada:**

```powershell
powershell -NoProfile -ExecutionPolicy Bypass -File tools/build.ps1 -Target Mcp2515
```

| Perfil | ELF generado | Sesión GDB |
| --- | --- | --- |
| MCP2515, NTC y potenciómetro físicos | `build/watchdog-can-sensores/AutoFW1.elf` | AutoFW1 BluePill GDB CAN Sensores |
| MCP2515 y temperatura simulada; potenciómetro deshabilitado | `build/watchdog-can/AutoFW1.elf` | AutoFW1 BluePill GDB CAN Watchdog |
| Hardware / bxCAN, otro montaje | `Debug/AutoFW1.elf` | Fuera de este recorrido MCP2515 |

Si CubeIDE está instalado fuera de `C:/ST`, agregar el argumento siguiente al comando de compilación:

```text
-CubeIDE "C:/ruta/STM32CubeIDE"
```

La ruta debe contener `headless-build.bat`. También puede definirse `STM32CUBEIDE_HOME` con esa ubicación. `-Target Hardware` selecciona bxCAN; para este banco conservar `-Target Mcp2515`.

El script hace una compilación limpia y copia el ELF a la carpeta del perfil. Compilar antes de depurar: las sesiones del banco no recompilan automáticamente al iniciar Debug. Ambos perfiles MCP2515 habilitan el watchdog; `-PhysicalInputs` selecciona `AUTONODE_TEMP_SIMULADA=0` y `AUTONODE_MOTOR_POT=1`.

## B.5. Carga y puesta en marcha

1. Conectar el ST-Link. Para la configuración **ST-Link Negro** del proyecto, iniciar OpenOCD en una segunda consola y dejarla abierta:

   ```powershell
   powershell -NoProfile -ExecutionPolicy Bypass -File tools/start-openocd.ps1
   ```

   El script también acepta `-CubeIDE`. Para el **ST-Link Azul**, seguir [DEPURACION_STLINK.md](DEPURACION_STLINK.md) y su configuración específica.

2. En **Run → Debug Configurations → GDB Hardware Debugging** seleccionar la sesión correspondiente al perfil de la tabla anterior.
3. En **Main**, revisar el proyecto AutoFW1 y la ruta del ELF. En **Debugger**, ajustar la ruta local de `arm-none-eabi-gdb` y conectar a `localhost:3333`. Las rutas de herramientas en los `.launch` pueden requerir adaptación a la instalación propia.
4. En **Startup**, habilitar **Load image** y **Load symbols**. Conservar la programación por sectores: un borrado completo elimina el diario de persistencia.
5. Iniciar **Debug**. Si se detiene en `main`, pulsar **F8 / Resume**. Evitar puntos de interrupción permanentes durante las mediciones.
6. Abrir el monitor UART a 115200 8N1. Deben aparecer `BOOT`, `WATCHDOG` con `EVENT=ARMED`, `DATA` periódicos y reportes `HEALTH`, `CAN` y `PERSIST`.

| Perfil | Identificación esperada |
| --- | --- |
| Entradas físicas | `BOOT`: `TEMP=NTC_PA0 MOTOR=PA1_PA10`; `DATA`: `TS=REAL TV=1` con NTC válido y `RS=SIM` para RPM. |
| Temperatura simulada | 85 °C y 1000 RPM iniciales; temperatura y RPM de origen simulado. |

Si existe un DTC de un ensayo previo, puede recuperarse al arrancar. Registrar el estado inicial de `PERSIST` antes de interpretar el resultado.

## B.6. Consulta de temperatura por CAN

1. Abrir `codigoPlaca1/codigoPlaca1.ino` en Arduino IDE, seleccionar el modelo de ESP32 y su puerto, compilar y cargar el escáner con las dependencias de B.2.
2. Abrir su monitor serie a **115200 baudios**, con terminación de línea habilitada (`LF` o `CR`).
3. Esperar `Escaner OBD-II listo` y enviar `TEMP`.
4. Comprobar una solicitud con ID `0x7E0` y una respuesta con ID `0x7E8`, DLC 8. En el perfil simulado se espera:

   ```text
   Solicitud: 02 01 05 00 00 00 00 00
   Respuesta: 03 41 05 7D 00 00 00 00
   Lectura:   85 °C
   ```

En el perfil físico la temperatura corresponde al NTC. Calentarlo suavemente con los dedos, esperar nuevas muestras y repetir `TEMP`; comparar con `DATA`. El escáner expresa grados enteros y `DATA` utiliza décimas de grado.

| Comando | Acción del escáner |
| --- | --- |
| `HELP` | Mostrar los comandos disponibles. |
| `TEMP` | Consultar temperatura, servicio `01`, PID `05`. |
| `RPM` | Consultar las RPM simuladas, servicio `01`, PID `0C`. |
| `STATUS` | Solicitar temperatura y RPM de forma secuencial. |

Enviar un comando por vez y esperar su finalización. El escáner espera hasta 500 ms por cada respuesta. **No incorpora comandos para leer o borrar DTC mediante los servicios `03` y `04`**; el recorrido de B.8 utiliza el depurador y UART.

## B.7. Potenciómetro y salida PWM

1. Utilizar el perfil físico y girar el potenciómetro. En `DATA` deben variar `POT` y `PWM_REQ`. La orden va de 0 a 1000: 500 representa 50 %.
2. El PWM inicia deshabilitado. Reiniciar la sesión y, en la parada inicial en `main`, ejecutar en la **consola GDB**:

   ```gdb
   set variable g_app_motor_enabled = 1
   continue
   ```

3. Comprobar `MEN=1`, `MERR=0` y `MOUTERR=0`. `PWM` debe seguir la orden.
4. Medir PA10 con GND común. La frecuencia nominal es **20 kHz**, con período de **50 µs**. A mitad de recorrido se espera aproximadamente 50 % de ciclo útil. En 0 % la salida es baja y en 100 % es alta constante.

`g_app_motor_enabled` es una variable global inicializada en cero por el arranque; `app_init()` no sobrescribe la habilitación escrita en `main`. La tarea de señales la lee en cada muestra cuando `AUTONODE_MOTOR_POT=1`. En el perfil simulado, modificar esta variable no habilita el módulo de potenciómetro/PWM que quedó excluido por configuración.

UART y Expressions comprueban la orden de software; la forma de onda se verifica con el instrumento. Mientras el procesador está pausado, el temporizador mantiene el último PWM y no actualiza la orden al mover el potenciómetro. Al reiniciar, la habilitación vuelve a cero. Para deshabilitar sin reiniciar, escribir lo siguiente en una pausa GDB y continuar hasta la siguiente muestra:

```gdb
set variable g_app_motor_enabled = 0
continue
```

## B.8. DTC de sobretemperatura y persistencia

Usar el perfil MCP2515 con temperatura simulada. Este ensayo modifica el DTC guardado en Flash; registrar primero su estado inicial. Los umbrales siguientes corresponden a la configuración predeterminada: más de 100 °C durante 2000 ms continuos de muestras válidas, y retorno a normal a 95 °C o menos. El firmware también recupera configuración desde Flash: si previamente se modificó, revisar `g_app_config_active.dtc` antes de aplicar estos valores.

1. En la pausa inicial en `main`, ejecutar:

   ```gdb
   set variable g_app_simulated.temperatura_dc = 1050
   set variable g_app_simulated.temperatura_valida = 1
   continue
   ```

2. Dejar ejecutar sin pausas durante varios segundos. Observar la activación del DTC de sobretemperatura P0217 y esperar la confirmación de escritura: un nuevo reporte `PERSIST` con `READY=1`, `STATUS=0`, `STORED=1` y la secuencia `SEQ` correspondiente. Si el DTC ya estaba guardado, no se exige un incremento por volver a activar la misma condición; para reproducir una nueva escritura, partir de un borrado confirmado. `g_app_dtc.status.stored` refleja el estado del diagnóstico en RAM y por sí solo no confirma la escritura en Flash.
3. Apagar y encender la Blue Pill, retirando todas sus fuentes de alimentación y evitando que las conexiones auxiliares la mantengan alimentada. **No borrar ni reprogramar la Flash** durante esta comprobación. En el arranque, `PERSIST` debe recuperar `STORED=1` y la secuencia guardada. La temperatura simulada vuelve al valor inicial de 85 °C.
4. Con temperatura normal, solicitar el borrado. Si se perdió GDB al apagar, reconectar con **Load image desactivado** y los símbolos del mismo ELF. En una pausa breve ejecutar:

   ```gdb
   set variable g_app_dtc_clear_requested = 1
   continue
   ```

5. Esperar que el firmware procese la solicitud y que `PERSIST` publique una nueva secuencia con `READY=1`, `STORED=0` y `STATUS=0`. Apagar y encender otra vez, sin reprogramar, y comprobar que el estado recuperado conserva `STORED=0` y esa secuencia.

| Variable en Expressions | Uso |
| --- | --- |
| `g_app_dtc.status.active` | Condición de sobretemperatura activa. |
| `g_app_dtc.status.stored` | Estado retenido por diagnóstico en RAM. |
| `g_app_dtc.clear_processed` | Solicitudes locales de borrado procesadas; no confirma por sí sola la escritura. |
| `g_app_persist.durable` | Confirma que la generación deseada coincide con la guardada correctamente. |
| `g_app_persist.metrics.sequence` | Secuencia del diario Flash. |

El linker reserva **2 KiB**, de `0x0800F800` a `0x08010000` (límite superior excluido), para persistencia. Conservar `STM32F103C8TX_FLASH.ld` y evitar el borrado masivo. Restaurar **Load image** antes de una carga posterior de otro perfil.

No llamar funciones FreeRTOS desde GDB con el planificador detenido. Las pausas sirven para editar los controles, pero no permiten medir el tiempo de confirmación del DTC. El borrado por GDB y UART no demuestra un recorrido físico de consulta/borrado por CAN con los servicios `03`/`04`.

## B.9. Recuperación mediante watchdog

Puede utilizarse cualquiera de los perfiles MCP2515. Primero verificar el arranque, varias muestras `DATA` y una consulta `TEMP` correcta.

1. Reiniciar la sesión GDB y quitar puntos de interrupción permanentes. En la pausa inicial, antes de que arranquen las tareas, ejecutar:

   ```gdb
   tbreak app_watchdog_task
   continue
   ```

2. Cuando se alcance el punto temporal, ejecutar:

   ```gdb
   set variable g_app_watchdog_test_stall = 1
   continue
   ```

3. La tarea de señales consume el control y se suspende. Guardar por UART la secuencia esperada siguiente; los puntos suspensivos representan campos o tiempos variables, no una captura nueva:

   ```text
   WATCHDOG ... EVENT=INJECTED MISSING=0x01
   WATCHDOG ... EVENT=STALLED MISSING=0x01
   BOOT ... RESET=IWDG
   WATCHDOG ... EVENT=ARMED MISSING=0x00
   DATA N=1 ...
   ```

4. Enviar `TEMP` después del nuevo arranque y comprobar una respuesta CAN válida. En el perfil físico, comprobar además que reaparece una muestra válida del NTC.

`app_watchdog_init()` limpia `g_app_watchdog_test_stall`; por eso la inyección se configura al llegar a `app_watchdog_task`, después de la inicialización. El supervisor comprueba progreso cada **100 ms** y deja de refrescar el IWDG si una tarea alcanza **500 ms** sin progreso. El IWDG tiene un tiempo nominal de **1 s**, dependiente del LSI. Una pausa del procesador no sustituye esta inyección: el driver congela el IWDG durante depuración.

### Medición con un mismo reloj

Cerrar ambos monitores serie y ejecutar el registrador **antes de inducir la falla**:

```powershell
powershell -NoProfile -ExecutionPolicy Bypass -File tools/check-watchdog-can.ps1 -BridgePort COM5 -ScannerPort COM6 -Cycles 5
```

| Argumento o salida | Significado |
| --- | --- |
| `-BridgePort COM5` | Reemplazar por el puerto que recibe USART2 de la Blue Pill. Puede ser el puente ESP32 o el adaptador USB-UART. |
| `-ScannerPort COM6` | Reemplazar por el puerto del ESP32 escáner; debe ser distinto del anterior. |
| `-Cycles 5` | Repetir cinco inyecciones, una por ciclo. Usar `-Cycles 1` para una demostración individual. |
| `build/watchdog-can/r7-*.log` | Registro de ambos puertos y marcas de recepción en la PC, también al utilizar el perfil físico. |

Dejar el firmware ejecutándose hasta que el registrador muestre `LISTO`, que confirma UART y una respuesta `TEMP`. Luego reiniciar la sesión e inducir la falla mediante el punto temporal. Esperar `RESULTADO` antes de reiniciar e inyectar el siguiente ciclo.

El registrador comprueba `INJECTED`, un arranque `RESET=IWDG` y una lectura `Temperatura: ... C` decodificada por el escáner tras enviar una consulta posterior al arranque. El escáner valida identificador, servicio y PID antes de imprimir esa lectura. El criterio del registrador es recuperar la respuesta dentro de **5000 ms**. Revisar también las tramas y los eventos del archivo guardado.

Las marcas son de recepción en la PC. `MS` del firmware vuelve a comenzar tras el reinicio: no restar una marca anterior al reinicio de otra posterior para calcular el intervalo total.

## B.10. Comprobaciones sin placas

Las pruebas de escritorio revisan la lógica con dobles de periféricos y RTOS. En Windows, instalar las herramientas de compilación C de Visual Studio y ejecutar:

```powershell
powershell -NoProfile -ExecutionPolicy Bypass -File tests/run.ps1
```

El script busca Visual Studio 2022 Community. Para otra instalación, agregar:

```text
-VcVars "C:/ruta/VC/Auxiliary/Build/vcvars64.bat"
```

Con Python 3, ejecutar aparte:

```powershell
python -m unittest discover -s tests -p "test_*.py"
```

También existe [tests/run.sh](../tests/run.sh) para shell y GCC. Estas pruebas verifican software de escritorio; el cableado, las señales eléctricas y la recuperación física se comprueban con el banco. Esta guía no atribuye resultados nuevos a esos comandos.

## B.11. Resolución de problemas y registro de resultados

| Síntoma | Comprobación |
| --- | --- |
| No aparece el ELF | Revisar salida de compilación, ruta de CubeIDE y perfil. Los ejecutables se generan localmente y no se presuponen incluidos en el ZIP. |
| Debug no conecta | Revisar alimentación, BOOT0/BOOT1, SWDIO, SWCLK, GND, ST-Link y GDB. Mantener una sola instancia de OpenOCD en el puerto 3333. Consultar `DEBUG_BLUEPILL.md`. |
| UART no muestra datos | Revisar puerto, 115200 8N1, PA2 hacia RX y GND común. Cerrar el monitor antes de abrir ese puerto con el registrador. |
| CAN muestra error o timeout | Revisar alimentación de ambos módulos, SPI, CAN_H/CAN_L, terminaciones, cristal de 8 MHz y 125 kbit/s. Confirmar el ELF MCP2515 integrado. |
| NTC inválido | Revisar el divisor de PA0 y el perfil `-PhysicalInputs`. |
| PWM permanece en cero | Revisar `MEN`, `g_app_motor_enabled`, el perfil físico y los estados de error. |
| No se conserva el DTC | Esperar la confirmación `PERSIST` antes de cortar alimentación; comprobar que no hubo borrado completo ni cambios del linker. |
| Pausa de depuración con comportamiento inesperado | Reiniciar la sesión y repetir con el punto temporal del procedimiento de watchdog. |

Por cada ensayo guardar: revisión del código o identificación del ZIP, perfil, ELF, montaje, puertos serie, acción aplicada, resultado esperado, resultado obtenido y registro UART/CAN. Identificar las capturas nuevas con fecha. Comparar los resultados obtenidos con los criterios anteriores sin dar por realizado un ensayo por el solo hecho de estar descrito.

### Referencias internas

| Documento | Contenido |
| --- | --- |
| [README](../README.md) y [LEEME_ENTREGA.txt](../LEEME_ENTREGA.txt) | Preparación y compilación. |
| [DEBUG_BLUEPILL.md](../DEBUG_BLUEPILL.md) y [DEPURACION_STLINK.md](DEPURACION_STLINK.md) | Programación y depuración. |
| [PRUEBA_CAN_BLUEPILL_MCP2515.md](../Pruebas/procedimientos/PRUEBA_CAN_BLUEPILL_MCP2515.md) | Conexiones y variantes eléctricas; imagen independiente de banco. |
| [PRUEBAS_PWM_POT.md](../Pruebas/procedimientos/PRUEBAS_PWM_POT.md) | Entradas físicas y PWM. |
| [PRUEBAS_WATCHDOG.md](../Pruebas/procedimientos/PRUEBAS_WATCHDOG.md) | Inyección, recuperación y resultados históricos. |
| [CHECKLIST_ENTREGA.md](../CHECKLIST_ENTREGA.md) | Ciclo físico de DTC/Flash y alcance de los ensayos. |
| [Diagrama CAN](../Pruebas/evidencias/2026-11-28-diagrama-can-montaje-verificado.png) | Montaje verificado. |
| [Evidencia DTC/persistencia](../Pruebas/evidencias/2026-11-28-evidencia-dtc-persistencia.pdf) | Ensayo Flash. |

Si se usa el ZIP de código de entrega, los documentos y evidencias se consultan por separado en [Pruebas del repositorio](https://github.com/elpidiodr28-dot/AutoFW1/tree/main/Pruebas).
