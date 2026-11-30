# AutoNode FW — código y pruebas

Firmware del banco Blue Pill STM32F103C8T6, con FreeRTOS, diagnóstico OBD-II sobre CAN clásico, DTC, persistencia en Flash y watchdog. El código de referencia de la entrega es el commit `90f41a7` ("Version Final", 29/11/2026). Esta organización conserva ese firmware.

## Dónde está cada cosa

| Contenido | Ubicación |
| --- | --- |
| Guía del repositorio en texto | [LEEME_REPOSITORIO.txt](LEEME_REPOSITORIO.txt) |
| Aplicación, tareas y diagnóstico | [App/](App) |
| Plataforma STM32 y configuración FreeRTOS | [Core/](Core) |
| Drivers propios y bibliotecas STM32 | [Drivers/](Drivers) |
| FreeRTOS y CMSIS-RTOS | [Middlewares/](Middlewares) |
| Escáner ESP32 y nodo simulado auxiliar | [codigoPlaca1/](codigoPlaca1) · [codigoPlaca2/](codigoPlaca2) |
| **Pruebas: procedimientos, resultados y evidencias** | **[Pruebas/README.md](Pruebas/README.md)** |
| Pruebas automáticas y dobles de periféricos | [tests/](tests) |
| Compilación, OpenOCD y herramientas de banco | [tools/](tools) |
| Configuración y compilación de la entrega | [LEEME_ENTREGA.txt](LEEME_ENTREGA.txt) |
| Alcance y resultados de cierre | [CHECKLIST_ENTREGA.md](CHECKLIST_ENTREGA.md) · [Insumos del informe](docs/INSUMOS_INFORME_FINAL.md) |
| Fuentes del informe | [docs/informe-overleaf/](docs/informe-overleaf) |

## Descargar y ejecutar el proyecto

El firmware se ejecuta en una Blue Pill STM32F103C8T6. Para reproducir el banco de cierre se necesitan además el ST-Link, los módulos MCP2515 y el ESP32 escáner. Sin placas se pueden ejecutar las [pruebas de escritorio](#pruebas-sin-placa).

### 1. Descargar

En GitHub, seleccionar **Code → Download ZIP** y extraer el archivo. También se puede clonar con Git:

```powershell
git clone https://github.com/elpidiodr28-dot/AutoFW1.git
cd AutoFW1
```

En los pasos siguientes, abrir PowerShell en la carpeta que contiene `.project`, `AutoFW1.ioc` y `tools/`. Si se descargó el ZIP desde GitHub, normalmente se llama `AutoFW1-main`.

### 2. Preparar las herramientas e importar

Instalar **STM32CubeIDE con soporte STM32F1 y GNU Arm Embedded**. La configuración de referencia del banco usa CubeIDE 1.19.0 en Windows. Los scripts siguientes utilizan Windows PowerShell. HAL, CMSIS y FreeRTOS están incluidos en el repositorio; las herramientas de compilación y programación se instalan aparte.

En STM32CubeIDE, seleccionar **File → Import → General → Existing Projects into Workspace**, elegir la carpeta descargada e importar el proyecto **AutoFW1**. Usar esa misma carpeta, sin copiar el proyecto a otra ubicación, para que las compilaciones y la depuración apunten a los mismos archivos. No hace falta regenerar el proyecto desde el `.ioc` para compilarlo.

### 3. Compilar el perfil del banco

Para el banco integrado con **MCP2515, NTC y potenciómetro físicos**, ejecutar desde la raíz:

```powershell
powershell -NoProfile -ExecutionPolicy Bypass -File tools/build.ps1 -Target Mcp2515 -PhysicalInputs
```

La salida es `build/watchdog-can-sensores/AutoFW1.elf`. El script busca CubeIDE en `C:/ST/`; si está instalado en otra ubicación, agregar `-CubeIDE "C:/ruta/STM32CubeIDE"`, indicando la carpeta que contiene `headless-build.bat`.

Otros perfiles disponibles:

| Perfil | Argumentos de `tools/build.ps1` | ELF generado |
| --- | --- | --- |
| MCP2515 con temperatura simulada y potenciómetro deshabilitado | `-Target Mcp2515` | `build/watchdog-can/AutoFW1.elf` |
| bxCAN del STM32 | `-Target Hardware` | `Debug/AutoFW1.elf` |

El perfil bxCAN utiliza otro controlador y montaje; para reproducir el banco de cierre con MCP2515, usar el primer comando. La [guía de entrega](LEEME_ENTREGA.txt) detalla los perfiles.

### 4. Conectar las placas y cargar el firmware

Con las placas apagadas, seguir los [diagramas del banco](Pruebas/evidencias/2026-11-28-diagrama-can-montaje-verificado.png) y las [condiciones de conexión del MCP2515](Pruebas/procedimientos/PRUEBA_CAN_BLUEPILL_MCP2515.md#conexiones). El banco usa cristal de 8 MHz y CAN clásico a 125 kbit/s. La guía de conexión también describe una imagen independiente de prueba; en este recorrido se carga el ELF integrado generado en el paso 3.

| Conexión | Pines de Blue Pill |
| --- | --- |
| ST-Link / SWD | PA13 SWDIO, PA14 SWCLK y GND; alimentación de Blue Pill según la [guía de depuración](DEBUG_BLUEPILL.md) |
| MCP2515 por SPI2 | PB12 CS, PB13 SCK, PB14 MISO, PB15 MOSI |
| Sensor y control | PA0 NTC, PA1 potenciómetro, PA10 PWM |
| Registro UART | PA2 TX, PA3 RX, 115200 baudios, 8N1 |

Para la configuración **ST-Link Negro**, abrir otra consola PowerShell en la raíz y dejar corriendo OpenOCD:

```powershell
powershell -NoProfile -ExecutionPolicy Bypass -File tools/start-openocd.ps1
```

Si CubeIDE está en otra ruta, este script también acepta `-CubeIDE`. Para el **ST-Link Azul**, seguir la [guía específica](docs/DEPURACION_STLINK.md); requiere la instalación local de OpenOCD indicada allí.

En STM32CubeIDE, abrir **Run → Debug Configurations → GDB Hardware Debugging** y seleccionar **AutoFW1 BluePill GDB CAN Sensores**. Revisar:

- **Main:** proyecto `AutoFW1` y ejecutable `build/watchdog-can-sensores/AutoFW1.elf`.
- **Debugger:** ruta de `arm-none-eabi-gdb` de la instalación propia y conexión a `localhost:3333`. El archivo `.launch` conserva la ruta de la computadora del banco y puede necesitar este ajuste.
- **Startup:** carga de imagen y símbolos habilitada. Mantener la programación por sectores si se quiere conservar el diario Flash; el borrado completo elimina los datos persistidos.

Conectar el ST-Link, iniciar **Debug** y pulsar **F8 / Resume** si se detiene en `main`. La configuración evita compilar automáticamente antes de depurar; primero hay que generar el perfil con el comando del paso 3. Para detalles y diagnóstico de conexión, consultar [DEBUG_BLUEPILL.md](DEBUG_BLUEPILL.md).

### 5. Comprobar el arranque y la respuesta CAN

El registro UART necesita un adaptador compatible o el puente ESP32 del banco, con GND común. Abrir su monitor a **115200 baudios, 8N1** y comprobar el mensaje `BOOT` y las líneas de datos. La conexión ST-Link por sí sola no muestra ese registro UART.

Para consultar por CAN, compilar y cargar [codigoPlaca1/codigoPlaca1.ino](codigoPlaca1/codigoPlaca1.ino) en el ESP32 escáner con Arduino IDE, soporte ESP32 y la biblioteca **mcp_can 1.5.1 de Cory Fowler**. Conectar su MCP2515 al mismo bus según el diagrama y abrir su monitor serie. Enviar `TEMP`: se espera una respuesta `0x7E8` y una lectura correspondiente al NTC. Guardar las salidas y el perfil utilizado.

Los procedimientos completos y los resultados de banco están en [Pruebas](Pruebas/README.md). Compilar correctamente no sustituye las comprobaciones de conexión, arranque y respuesta física.

### Pruebas sin placa

Para probar la lógica en escritorio, instalar Visual Studio con las herramientas de compilación C y ejecutar desde la raíz:

```powershell
powershell -NoProfile -ExecutionPolicy Bypass -File tests/run.ps1
```

El ejecutor busca por defecto Visual Studio 2022 Community. Para otra instalación, agregar `-VcVars "C:/ruta/VC/Auxiliary/Build/vcvars64.bat"`. Las pruebas Python se ejecutan aparte con Python 3:

```powershell
python -m unittest discover -s tests -p "test_*.py"
```

También existe [tests/run.sh](tests/run.sh) para shell y GCC. Estas pruebas utilizan dobles de periféricos y RTOS; sus resultados corresponden a software de escritorio. El [índice de pruebas](Pruebas/README.md) distingue esa evidencia de los ensayos de placa.

## Código para entregar

El repositorio conserva el código y su historial. El ZIP para el profesor contiene las fuentes, bibliotecas incluidas, proyecto CubeIDE, herramientas y pruebas automáticas, junto con una guía de compilación y un manifiesto SHA-256. Se genera desde la raíz con Python 3 y Git:

```powershell
python tools/preparar_entrega.py
```

El resultado queda en `entrega/`, una carpeta local ignorada por Git. No incluye documentos personales, informes, evidencias de banco, cachés ni compilaciones anteriores. Los resultados de los ensayos se consultan en la sección [Pruebas](Pruebas/README.md). La revisión y los hashes exactos del contenido quedan registrados dentro del ZIP.


## Cómo leer los resultados

Las guías históricas describen la versión y el montaje de cada etapa. Para el cierre de la entrega, comenzar por [Pruebas](Pruebas/README.md) y el [checklist](CHECKLIST_ENTREGA.md). Una prueba de escritorio no acredita un ensayo físico, y un procedimiento descrito no implica que se haya ejecutado. Las limitaciones y campañas pendientes se conservan en los registros.
