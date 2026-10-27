# AutoNode FW - base de drivers

## Estado real
Proyecto de pruebas STM32F103C8T6, HSI 8 MHz. NO es la placa final STM32G491.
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
- FreeRTOS, colas, sincronización, logging, ISO-TP, OBD-II y DTC pendientes.
  Los drivers no aportan protección concurrente: definir propietarios en tareas.
- main inicializa LED y queda a la espera de la integración. No parpadea,
  no mueve motores ni ejecuta tareas. NO es firmware final operativo.

## Próximos pasos en STM32CubeIDE
1. Import > Existing Projects into Workspace > seleccionar esta carpeta.
2. Abrir IOC. Habilitar FreeRTOS y generar los archivos del middleware,
   configurar su base de tiempo HAL y comprobar los handlers de excepciones.
3. Crear tareas y comenzar por heartbeat y registro UART. Las esperas de
   aplicación usarán FreeRTOS, no HAL_Delay.
4. Acordar pines/periféricos con HW antes de implementar cada port.
5. Configurar CAN clásico y su IRQ/colas; probar con otro nodo.
6. Incorporar temperatura/RPM, potencia de motor, persistencia y watchdog.
7. Migrar a proyecto G491 generado para la placa final; no cambiar solo headers.

## Verificación
Se incluye tests/test_drivers.c y tests/run.sh para comprobaciones de validación,
estados y rechazo explícito de ports pendientes con GCC de escritorio.
No sustituyen compilación ARM ni ensayos de placa. No se dispone de CubeIDE
ni toolchain ARM en el entorno de edición; compilación completa pendiente.
