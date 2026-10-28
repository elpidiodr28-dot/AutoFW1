# AutoNode FW - base de drivers

## Estado real
Proyecto de pruebas STM32F103C8T6, HSI 8 MHz. NO es la placa final STM32G491.
FreeRTOS 10.3.1 y el heartbeat PC13 ya están incorporados. Ver [WOKWI.md](WOKWI.md)
para configuración, resultados de compilación y pasos de simulación.
El ZIP original solo ejecutaba parpadeo PC13; Proyecto/ contenía código de alarma
para STM32C0, no incluido en las rutas de compilación. No contenía FreeRTOS.

Se retiraron de esta copia Proyecto/ (bomba, botón, buzzer, protocolo de alarma,
configuración y tareas antiguas) y Debug/ (binarios anteriores). El ZIP original
no se modificó. Se incorporaron App/ y drivers con interfaz y port separados.
Rutas de includes y fuentes actualizadas para Debug y Release.
Se conservó el nombre del IOC y artefactos configurados para no romper CubeMX.

## Qué funciona y qué está pendiente
- LED: port HAL para el label LED de PC13, activo bajo; confirmar polaridad.
- UART, CAN, temperatura, RPM, motor, memoria y watchdog: interfaces y
  validaciones implementadas. Los ports son PENDIENTES y devuelven
  DRIVER_NOT_CONFIGURED; init nunca anuncia éxito sin hardware implementado.
- Una operación sin init exitoso devuelve DRIVER_NOT_READY.
- No se inventaron pines, calibración, baudrate, sensor, driver de potencia ni
  sectores Flash. Una lectura fallida no proporciona una medida válida.
- CAN tiene formato común clásico/FD; F103 solo permitirá clásico. El port
  para G491 debe implementarse con FDCAN al migrar. receive es no bloqueante
  en su contrato: debe devolver NOT_READY si no hay trama.
- Acceso a memoria por offsets: el port debe validar capacidad y alineación,
  reservar región en linker y proteger el firmware. No hay persistencia real aún.
- Motor: consigna 0..1000 por mil; no se conecta directamente al micro.
- UART: timeout expresado en ms; falta configurar periférico y port.
- FreeRTOS integrado con CMSIS v1, port GCC ARM_CM3 y heap_4 de 4096 bytes.
  TIM2 proporciona el tick HAL; SysTick queda reservado para FreeRTOS.
  Colas de aplicación, sincronización, logging, ISO-TP, OBD-II y DTC pendientes.
  Los drivers no aportan protección concurrente: definir propietarios en tareas.
- main inicializa LED y crea heartbeat antes de arrancar el scheduler.
  La tarea alterna PC13 cada 500 ms mediante el driver existente y vTaskDelay.
  El heartbeat se verificó por GDB en la Blue Pill física el 28/10: PC13 cambió
  en ticks 0/500/1000. En Wokwi GDB alcanza main, pero el arranque falla y el
  sondeo CPU no conserva BASEPRI ni la prioridad NVIC escrita; ver [WOKWI.md](WOKWI.md).
  Ver [DEBUG_BLUEPILL.md](DEBUG_BLUEPILL.md)
  para los 3 bits NVIC medidos en este clon y la configuración ST-Link de VS Code.

## Próximos pasos en STM32CubeIDE
1. Import > Existing Projects into Workspace > seleccionar esta carpeta.
2. FreeRTOS ya está habilitado en el IOC y sus archivos están incluidos.
   Al regenerar, conservar USER CODE, CMSIS v1 y TIM2 como base de tiempo HAL.
3. Compilar y probar el heartbeat siguiendo WOKWI.md. Después incorporar registro
   UART; las esperas de aplicación usarán FreeRTOS, no HAL_Delay.
4. Acordar pines/periféricos con HW antes de implementar cada port.
5. Completar el port CAN y las colas. CAN clásico ya está configurado en loopback
   a 500 kbit/s, RX0 en prioridad 5/0; probarlo en placa física.
6. Incorporar temperatura/RPM, potencia de motor, persistencia y watchdog.
7. Migrar a proyecto G491 generado para la placa final; no cambiar solo headers.

## Verificación
Se incluye tests/test_drivers.c y tests/run.sh para comprobaciones de validación,
estados y rechazo explícito de ports pendientes con GCC de escritorio.
No sustituyen compilación ARM ni ensayos de placa. Se compilaron las variantes
Debug Hardware y Wokwi con CubeIDE 1.19.0 y GCC ARM 13.3: 0 errores y 0 advertencias.
Se verificaron el ELF y sus handlers; no se ejecutó Wokwi ni se probó la placa.
CAN no tiene soporte confirmado en Wokwi. Consultar WOKWI.md para los límites.
