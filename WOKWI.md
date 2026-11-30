# AutoNode: Blue Pill y heartbeat

## Prueba realizada en Wokwi el 28/10/2026

GDB conecta y se detiene en `main`, pero el firmware **no arranca FreeRTOS en
el simulador**. Primero entra en `Error_Handler` durante `HAL_RCC_ClockConfig`.
Un sondeo adicional con instrucciones ejecutadas por la CPU simulada dio
BASEPRI=0 tras escribir 0x60 y prioridad NVIC=0 tras escribir 0xFF. El port
ARM_CM3 requiere esas operaciones; no se deshabilitaron sus verificaciones.
Ver [evidencia y limites](Pruebas/evidencias/2026-10-28-wokwi.md).

Para repetir el diagnostico:

1. Detener la simulacion anterior.
2. Ejecutar la tarea **AutoNode: build Wokwi** desde VS Code. Ahora usa un perfil
   CubeIDE independiente llamado **Wokwi**; genera objetos en `Wokwi/` y copia
   el ELF a `build/wokwi/AutoFW1.elf`. No reemplaza `Debug/AutoFW1.elf`.
3. F1 > **Wokwi: Start Simulator and Wait for Debugger**.
4. En Run and Debug seleccionar **AutoNode: Blue Pill (Wokwi - diagnostico)**
   y pulsar F5. Se usa GDB ARM en el puerto **3334**, distinto de ST-Link/OpenOCD.
5. Se detendra en `main`; al continuar se captura el fallo en `Error_Handler`.
   Un breakpoint en `main` no demuestra que el scheduler funcione.

La compilacion debe preceder al inicio del simulador para que el ELF cargado
coincida con los simbolos del depurador. Por eso esta sesion no ejecuta una tarea
de compilacion automaticamente al pulsar F5. Para placa fisica seguir usando el
perfil **Debug** y sus sesiones ST-Link; sus ajustes no se cambiaron en esta prueba.

## Revision del 28/10/2026

La guia del profesor distingue Wokwi con Nucleo-C031C6 de la depuracion fisica
de Blue Pill con ST-Link. Describe una limitacion del emulador Cortex-M3 al
arrancar FreeRTOS; el heartbeat de Blue Pill en Wokwi sigue sin verificarse.
No se debe interpretar la compilacion exitosa como una prueba del simulador.
CAN tampoco tiene soporte documentado en Wokwi para esta placa.

Se corrigio `No_Debug`/`SWJ_DISABLE` para conservar JTAG y SWD en la placa
fisica. Ver [DEBUG_BLUEPILL.md](DEBUG_BLUEPILL.md) para los resultados actuales,
la recuperacion de acceso y la distincion entre pruebas simuladas y de CAN real.
Se midio la placa conectada: NVIC `0xFF` se lee `0xE0` (3 bits). Se ajustaron
CMSIS/FreeRTOS a 3 bits, lowest=7, max syscall=3, tick/PendSV=7 y SVC=0.
El firmware Hardware se cargo y verifico: scheduler activo, breakpoint en heartbeat
y cambios de PC13 en ticks 0/500/1000. Se probo tambien el adaptador de depuracion
de VS Code con la nueva configuracion ST-Link de `.vscode/launch.json`.
Estos valores corresponden al clon medido; otra placa requiere comprobar su NVIC.

## Registro historico (26/10/2026, anterior al ajuste del clon)

Git estaba limpio antes de editar. Se conservaron drivers, pines, reloj y bloques
USER CODE. La configuración original omitía
App como fuente y los includes de los drivers: corregidos en Debug y Release.

El artefacto real es AutoFW1.elf: .project define AutoFW1 y .cproject utiliza
artifactName=${ProjName}, artifactExtension=elf. CubeIDE genera Debug/AutoFW1.elf.
La tarea Wokwi copia su resultado a build/wokwi/AutoFW1.elf; ambos campos de
wokwi.toml apuntan a ese ELF (STM32 admite ELF directamente).

Se encontró CubeIDE 1.19.0 en C:/ST/STM32CubeIDE_1.19.0/STM32CubeIDE y GCC ARM
13.3 incluido en sus plugins. Se compilaron Debug Hardware y Wokwi con el builder
original: ambas terminaron con 0 errores y 0 advertencias. No se compiló Release.
Estas compilaciones incluyen FreeRTOS 10.3.1 y la tarea de heartbeat activa.
No se ejecutó el simulador ni se probó una placa. No se encontró Wokwi CLI ni
una extensión Wokwi en la carpeta habitual de extensiones de VS Code.

## Periféricos y CAN

Fuente oficial consultada:
https://docs.wokwi.com/parts/board-stm32-bluepill

Confirma Cortex-M3, SysTick, GPIO, USART, I2C, SPI, TIM1/2/3/4, CRC, EXTI, RCC,
AFIO y WWDG; ADC y DBG parciales. DMA, IWDG, PWR y RTC no implementados.
CAN no figura como soportado: no se considera simulado.
El LED integrado está conectado a PC13; no se agregaron componentes externos.
Soporte del periférico no significa que su port propio ya esté implementado.

Confirmado en main.c y AutoFW1.ioc: HSI/APB1=8 MHz, prescaler=1, loopback,
BS1=13 TQ, BS2=2 TQ. SJW=1 TQ estaba en C y se explicitó en el IOC.
8 MHz / (1 * (1+13+2)) = 500 kbit/s. RX0 está habilitada con prioridad 5/0
tanto en IOC como en stm32f1xx_hal_msp.c; el handler llama HAL_CAN_IRQHandler.
Con NVIC_PRIORITYGROUP_4 no hay bits efectivos de subprioridad.

AUTONODE_WOKWI=0 es hardware por defecto. Con =1, MX_CAN_Init retorna antes
de acceder a CAN: significa periférico omitido, no inicialización exitosa.
El port CAN sigue devolviendo DRIVER_NOT_CONFIGURED. No se inventan tramas.
Loopback, filtros, TX/RX, IRQ y errores CAN requieren placa física y completar
el port. Loopback interno no valida el bus externo: este requiere transceptor,
terminación y otro nodo, con una configuración normal separada y justificada.

## FreeRTOS incorporado con CubeMX

Se ejecutó el CubeMX 6.15.0 integrado en CubeIDE, en una copia temporal del
proyecto, conservando sus bloques USER CODE. Se incorporaron los fuentes
generados y el middleware real del paquete STM32Cube FW_F1 V1.8.7 instalado.
Los 30 archivos del middleware coinciden byte por byte con ese paquete.
No hay que generar ni descargar el kernel para compilar esta versión.

El lanzador CubeMX separado de Eclipse eligió EWARM para sus archivos de IDE.
Se conservaron .project/.cproject de CubeIDE y se integró el port oficial
GCC/ARM_CM3 del mismo paquete, sin modificarlo. El IOC final conserva
TargetToolchain=STM32CubeIDE y UnderRoot=true. Los registros temporales de
generación están en build/cubemx-generate.log, excluidos de Git.

Configuración incorporada el 26/10, antes del ajuste del clon:

- CMSIS v1, kernel FreeRTOS 10.3.1, asignación dinámica y heap_4 de 4096 bytes.
- Tick RTOS de 1000 Hz y planificación preventiva.
- SysTick, SVC y PendSV pertenecen al port ARM_CM3 mediante FreeRTOSConfig.h;
  no hay handlers vacíos o duplicados en stm32f1xx_it.c.
- TIM2 genera el tick HAL de 1 ms. Se reservó este timer para separar ambos
  ticks; HSI/APB1 siguen en 8 MHz y los pines no cambiaron.
- NVIC de 4 bits y configLIBRARY_MAX_SYSCALL_INTERRUPT_PRIORITY=5, compatible
  con CAN RX0 en 5/0. Las futuras llamadas al RTOS desde IRQ deben ser FromISR.
- app_init() crea heartbeat una vez antes de osKernelStart(). La tarea default
  generada se bloquea con osDelay(1). Los errores de creación se comprueban.

AUTONODE_FREERTOS=1 ya está habilitado. App/Src/app.c inicializa el driver LED,
comprueba errores y alterna PC13 cada 500 ms con vTaskDelay (ciclo de 1 segundo).
No usa HAL_Delay ni espera activa para el heartbeat. El enlace de ambas variantes
contiene la tarea, el scheduler, vTaskDelay y los cuatro handlers esperados.

Para futuras regeneraciones, abrir el IOC desde CubeIDE y mantener Keep User
Code, CMSIS_V1 y SYS > Timebase Source = TIM2. Revisar después el diff, el retorno
condicionado de MX_CAN_Init y las rutas de App/drivers/Middlewares en ambas
configuraciones. No agregar un segundo arranque del scheduler.

Pendiente en ejecución: observar PC13 y medir heap libre y marcas de agua de
stack. La compilación y el examen del ELF no validan el funcionamiento temporal.

## Procedimiento inicial de Wokwi (historico; fallo observado arriba)

1. Abrir esta carpeta raíz en VS Code. Instalar Wokwi for VS Code y completar
   su activación si la solicita. Guía: https://docs.wokwi.com/vscode/getting-started
2. FreeRTOS ya está integrado y habilitado; no hace falta completar pasos manuales.
3. Terminal > Run Task > AutoNode: build Wokwi. También se puede ejecutar:
   `powershell.exe -NoProfile -ExecutionPolicy Bypass -File tools/build.ps1 -Target Wokwi`
4. Verificar compilación exitosa y build/wokwi/AutoFW1.elf actualizado.
5. F1 > Wokwi: Start Simulator. Observar PC13 alternando cada 500 ms.
   Registrar el resultado real: esta revisión todavía no ejecutó el simulador.
6. Para placa usar AutoNode: build Hardware (o -Target Hardware); cargar
   Debug/AutoFW1.elf desde CubeIDE. No cargar el ELF de build/wokwi en la placa.

Las tareas utilizan CubeIDE headless y su make/GCC, no otro sistema de build.
Se hace cleanBuild para evitar mezclar objetos con macros distintas. No ejecutar
CubeIDE y estas tareas simultáneamente sobre el proyecto. Cada compañero puede
definir STM32CUBEIDE_HOME si instaló CubeIDE fuera de C:/ST; no compartir rutas
personales. El workspace headless está en TEMP, fuera del proyecto.

Configuración oficial de rutas/ELF y comando de inicio:
https://docs.wokwi.com/vscode/project-config

.gitignore excluye productos y datos locales; conserva .project, .cproject,
.ioc, .mxproject, .settings, linker, fuentes y tareas compartidas.
LEEME_AUTONODE.md resume el proyecto; este archivo detalla la integración y sus pruebas.
