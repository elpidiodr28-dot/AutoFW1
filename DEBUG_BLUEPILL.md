# Depuracion de Blue Pill y trabajo sin placa

## Diagnostico del 28/10/2026

Se revisaron el anteproyecto y las dos guias del profesor en `Documentos Ale/`.
Las guias describen dos entornos distintos:

- `Guia FreeRTOS en Wokwi.zip`: usa Nucleo-C031C6 virtual para evitar una
  limitacion del emulador Cortex-M3 con FreeRTOS. No incorpora CAN.
- `Guia_HW_Debug_FreeRTOS_BluePill.pdf`: usa Blue Pill fisica y ST-Link.
  Los cambios a 3 bits de prioridad corresponden al clon medido por el profesor.
  En esta sesion se midio tambien la placa conectada: coincide en 3 bits.

El proyecto tenia `SYS = No_Debug` y llamaba a
`__HAL_AFIO_REMAP_SWJ_DISABLE()`. Se cambio a JTAG (5 pins) en el IOC y a
`__HAL_AFIO_REMAP_SWJ_ENABLE()` en `HAL_MspInit()`, conservando SWD y JTAG.
PA13, PA14, PA15, PB3 y PB4 quedan reservados para depuracion. CAN sigue
en PB8/PB9 y el LED en PC13.

El ST-Link V2 inicialmente detectaba alimentacion pero fallaba con
`init mode failed (unable to connect to the target)`. Arrancar con BOOT0=1 y
BOOT1=0 recupero el acceso. La escritura `0xFF` en una prioridad NVIC se leyo
como `0xE0`, confirmando 3 bits; se restauro el valor original antes de continuar.

Tambien se encontro SVC configurada en prioridad 5. Al arrancar la primera tarea,
BASEPRI valia `0x60`, bloqueando SVC (`SHPR2=0xA0000000`). El micro entraba en
HardFault en `svc 0`, con `HFSR=0x40000000` y `CFSR=0`. Cambiar solo la prioridad
de SVC a 0 desde GDB permitio ejecutar heartbeat y avanzar el tick. Se guardo
esa correccion en codigo e IOC.

Configuracion final para **la placa clon medida**, no para cualquier STM32F103:

| Parametro | Valor |
| --- | --- |
| CMSIS `__NVIC_PRIO_BITS` y respaldo `configPRIO_BITS` | 3 |
| `configLIBRARY_LOWEST_INTERRUPT_PRIORITY` | 7 |
| `configLIBRARY_MAX_SYSCALL_INTERRUPT_PRIORITY` | 3 |
| SVC | 0 |
| PendSV, SysTick y tick HAL TIM2 | 7 |
| CAN RX0 | 5, compatible con llamadas FromISR |

## Resultados comprobados en placa

- Compilacion Hardware final: CubeIDE 1.19.0, GCC ARM 13.3, 0 errores y
  0 advertencias. Carga de Flash verificada por OpenOCD: `Verified OK`.
- Arranque con BOOT0=0 y BOOT1=0: GDB se detuvo en `main` y en `heartbeat`.
- Scheduler activo (`xSchedulerRunning=1`), 3 tareas creadas (incluida Idle),
  2232 bytes libres del heap de FreeRTOS en la medicion inicial.
- Un watchpoint de hardware sobre GPIOC BSRR detecto cambios de PC13:
  ticks 0, 500 y 1000, con ODR 0x0, 0x2000 y 0x0. Son intervalos de 500 ticks;
  no se realizo una medicion externa de jitter o del reloj.
- Se probo `.vscode/launch.json` mediante el adaptador real de C/C++ de VS Code
  (OpenDebugAD7/DAP): carga, parada en `main`, breakpoint en `heartbeat` y lectura
  de `xSchedulerRunning=1`. Se cerraron las sesiones de prueba dejando el firmware
  ejecutandose. No se automatizo la interfaz grafica del editor.

SHA256 del ELF probado:
`1F6D74DB331B7CC41B678EBFD92A27E6E58A072C5CF882D8DFE9D145D8984C56`.
Logs locales en `build/hardware-probe.log`, `build/hardware-fault-registers.log`,
`build/hardware-svc-experiment.log`, `build/hardware-build.log`,
`build/hardware-flash.log`, `build/hardware-final-verification.log` y
`build/dap-verification.json`. `build/` esta excluida de Git; este resumen conserva
la evidencia esencial para el equipo. CAN TX/RX y Wokwi siguen pendientes.

OpenOCD informo identificador `0x10010414` y 256 KiB de Flash. Esto no identifica
por si solo el fabricante del clon. Se mantuvo el linker conservador del proyecto
(64 KiB de Flash y 20 KiB de RAM); no se ampliaron las regiones de memoria.

## Recuperar el acceso si el firmware cargado deshabilita SWD

Seguir la seccion 4 de la guia de hardware:

1. Terminar Debug/OpenOCD y desconectar la alimentacion. Si solo estan conectados
   Blue Pill y ST-Link, desenchufar el USB del ST-Link del PC y cualquier USB o
   fuente adicional de la Blue Pill. Los cables entre ambas placas pueden quedar
   conectados; quitar solo 3,3 V no garantiza aislarla de otras conexiones activas.
2. Poner BOOT0=1 y BOOT1=0. Volver a alimentar reinicia el micro; no hace falta
   encontrar ni pulsar el boton RESET despues de este corte de alimentacion.
3. Conectar el depurador: ahora arranca la ROM y no el firmware de Flash.
4. Comprobar los bits de prioridad y compilar la configuracion correspondiente.
5. Cargar el ELF corregido para Hardware.
6. Terminar Debug, desconectar la alimentacion y volver a BOOT0=0, BOOT1=0.
7. Alimentar, pulsar RESET y comprobar que se puede depurar otra vez.

## Comprobar prioridades antes de ajustar FreeRTOS

Con el micro detenido, guardar el byte original de prioridad de una IRQ externa
en `0xE000E400`, escribir `0xFF`, leerlo y restaurar inmediatamente el original.
No hacer esta prueba con la aplicacion ejecutandose.

- Lectura `0xF0`: 4 bits implementados; requiere una configuracion distinta de
  la de este clon, coherente en CMSIS, FreeRTOS y prioridades.
- Lectura `0xE0`: 3 bits implementados; coincide con el proyecto actual:
  CMSIS y FreeRTOS=3, lowest=7, max syscall=3, tick/PendSV=7 y SVC=0.
- Otro resultado: investigar antes de cambiar el kernel.

No deshabilitar `configASSERT` para ocultar una discrepancia de prioridades.
Al regenerar CubeMX, revisar especialmente el header CMSIS y el respaldo
`configPRIO_BITS`: el generador puede volver a introducir el valor 4 del STM32
original. El IOC conserva JTAG, SVC=0 y las prioridades editables del kernel.

## Compilar y depurar

```powershell
powershell.exe -NoProfile -ExecutionPolicy Bypass -File tools/build.ps1 -Target Hardware
```

### Desde VS Code

1. Conectar la placa con BOOT0=0, BOOT1=0 y ST-Link/SWD.
2. Usar las extensiones C/C++ y Wokwi solo cuando corresponda a cada entorno.
   Para ST-Link basta C/C++; no hace falta Cortex-Debug.
3. Detener otras sesiones Wokwi/OpenOCD/CubeIDE Debug que ocupen el puerto 3333.
   La compilacion headless tampoco debe coincidir con CubeIDE editando el proyecto.
4. En Run and Debug elegir **AutoNode: Blue Pill (ST-Link)** y pulsar F5.
5. Aceptar las tres rutas propuestas si se usa esta instalacion de CubeIDE 1.19.0.
   En otro PC, indicar sus rutas de GDB ARM, OpenOCD y carpeta `st_scripts`.
   Si CubeIDE no esta en `C:/ST`, definir tambien `STM32CUBEIDE_HOME` para compilar.
6. La tarea compila Hardware; el depurador carga el ELF y se detiene en `main`.
   Poner un breakpoint en `App/Src/app.c`, linea de `led_toggle()`, y continuar
   con F5 para detenerse dentro de la tarea FreeRTOS. F10 avanza por lineas.
7. En Watch se pueden inspeccionar `xTickCount`, `xSchedulerRunning` y
   `uxCurrentNumberOfTasks`. Desactivar el breakpoint y continuar para ver el LED.

### Desde STM32CubeIDE

La sesion **STM32 C/C++ Application** rechazo la placa con
`Could not verify ST device!`, tanto con el servidor de ST como despues de
seleccionar OpenOCD. OpenOCD si reconocia el micro; la sesion especializada del
IDE abortaba luego. Usar la sesion generica **GDB Hardware Debugging** indicada
en la guia del profesor. No se modifican los ejecutables de ST ni se falsean
identificadores del dispositivo.

Se prepararon dos accesos compartidos:

1. En el Project Explorer seleccionar AutoFW1 y pulsar F5 para actualizar los
   archivos nuevos.
2. **Run > External Tools > External Tools Configurations > Program >
   AutoFW1 OpenOCD Server > Run**. Esperar en la consola
   `Listening on port 3333 for gdb connections`.
3. **Run > Debug Configurations > GDB Hardware Debugging >
   AutoFW1 BluePill GDB > Debug**. Aceptar el cambio de perspectiva si lo solicita.
4. Debe detenerse en `main`; continuar con F8 hasta el breakpoint de heartbeat.

El servidor usa `tools/start-openocd.ps1` y `tools/openocd-bluepill.cfg` con la
interfaz DAP y SWD probadas a 1000 kHz (el ST-Link V2 selecciona 950 kHz).
La secuencia de la configuracion generica se probo con GDB: carga del ELF,
parada en `main`, parada en `heartbeat` y `xSchedulerRunning=1`; la comprobacion
de la interfaz de CubeIDE queda a cargo del inicio manual de esta nueva sesion.
Registro local: `build/cubeide-generic-test.log`.

En otra instalacion, definir `STM32CUBEIDE_HOME` si corresponde y ajustar
**Debugger > GDB Command** de la sesion generica a su `arm-none-eabi-gdb.exe`.
Antes de iniciar, cerrar otras sesiones que usen el ST-Link o el puerto 3333.
Al terminar Debug, comprobar que la consola del servidor tambien finaliza;
si sigue activa, detenerla con su boton rojo Terminate. Si el enlace queda sin
responder, cerrar las sesiones y reconectar el USB del ST-Link antes de reintentar.

Usar `Debug/AutoFW1.elf` y ST-Link/SWD. Colocar puntos de
interrupcion en `main`, `xPortStartScheduler` y `heartbeat`. Si se detiene en
un assert de `port.c`, registrar el punto y la lectura del NVIC antes de editar.
La tarea heartbeat debe alternar PC13 cada 500 ms despues de arrancar el kernel.
El perfil **Wokwi** ahora compila en `Wokwi/` y publica su ELF en `build/wokwi/`;
el perfil **Debug** sigue siendo el de la placa fisica. Wokwi excluye la
inicializacion CAN mediante `AUTONODE_WOKWI=1`. Mantener seleccionada la
configuracion Debug en las sesiones de hardware.

El OpenOCD incluido aqui se probo con `interface/stlink-dap.cfg` y transporte
`dapdirect_swd`. La combinacion heredada `interface/stlink.cfg`/`hla_swd` fallo
por recursion entre los scripts instalados antes de acceder al dispositivo.

## Desarrollo independiente entre integrantes

La placa fisica valida el periférico CAN y el comportamiento temporal sobre
el micro objetivo. Wokwi no documenta soporte CAN para Blue Pill:
https://docs.wokwi.com/parts/board-stm32-bluepill

Para trabajar sin placa, la propuesta es conservar una logica de aplicacion
comun y conectarla a un port de prueba que inyecte y capture tramas en memoria.
Eso permite probar solicitudes y respuestas, colas, senales y DTC. Esas pruebas
no verifican el periférico CAN, transceptor, bus ni sus tiempos.

El equipo prefiere conservar Blue Pill como unica placa de esta etapa. No se
creara un proyecto Nucleo. Renode incluye un modelo STM32F103/Blue Pill y es un
candidato para investigar, pero todavia no esta instalado ni probado con este
ELF. Su modelo predeterminado tiene 4 bits NVIC y relojes distintos; no basta
con cargar el ELF de este clon sin ajustar y verificar la plataforma. Tampoco
se da por probado CAN: el modelo base consultado no lo instancia.

Fuentes oficiales para esa investigacion:
https://renode.readthedocs.io/en/latest/introduction/supported-boards.html
https://github.com/renode/renode/blob/master/platforms/cpus/stm32f103.repl

La prueba posterior de Wokwi alcanzo `main` mediante GDB pero fallo en la
inicializacion del reloj. Las instrucciones CPU del sondeo tampoco conservaron
BASEPRI ni la prioridad NVIC escrita. Ver [evidencia de la prueba](Pruebas/evidencias/2026-10-28-wokwi.md).
FreeRTOS y CAN siguen sin validarse en Wokwi. Las pruebas de logica con tramas
en memoria pueden complementar los ensayos fisicos sin cambiar la placa.
