# AutoFW1: UART y señales simuladas

Fecha: 2026-10-28. Estado: propuesta para revisión; firmware sin modificar.

## Objetivo
Completar las acciones 2 (LED y salida UART) y 3 (temperatura/RPM simuladas) dentro de AutoFW1, ejecutado en la Blue Pill física. El anteproyecto de Documentos Ale/ es la referencia de alcance. Simular las variables significa generarlas en firmware; no depende de Wokwi.

## Base comprobada por inspección
- Proyecto STM32F103, HSI/APB1/APB2 de 8 MHz, FreeRTOS y heartbeat PC13 cada 500 ms.
- DEBUG_BLUEPILL.md registra una prueba física previa de heartbeat y unos 2232 B libres de heap. No se ha repetido en esta planificación.
- uart_init/uart_write existen, pero port_uart devuelve DRIVER_NOT_CONFIGURED; HAL_UART_MODULE_ENABLED está desactivado.
- Temperatura y RPM tienen interfaces con ports pendientes. No hay tarea de señales ni metadatos de muestra.
- CAN está en PB8/PB9 y se conservan los pines de depuración. El proyecto registra limitaciones de Wokwi con este port FreeRTOS.

## Enfoques considerados y recomendación
1. Completar AutoFW1: aprovecha su base Blue Pill y evita una segunda aplicación que después habría que integrar. Recomendado, consistente con el enfoque aceptado en la conversación.
2. Crear otra aplicación de laboratorio: útil para aislar una falla puntual; duplicaría configuración e integración si fuera el desarrollo principal.
3. Usar la alarma como aplicación principal: requiere cambiar plataforma y retirar lógica ajena a AutoNode. El ZIP se conserva como referencia selectiva.

## Entrega 1: LED y UART
- Conservar heartbeat PC13, con cambios cada 500 ms.
- Propuesta técnica: USART2 en PA2/TX, 115200, 8N1, sin control de flujo; solo transmisión en esta etapa. PA2 está libre en el IOC inspeccionado. Confirmar su disponibilidad en el montaje antes de conectar.
- Completar el port STM32F1, manteniendo el contrato uart_init/uart_write y errores explícitos.
- Emitir una vez por arranque: AutoNode iniciado. Solo anunciar UART disponible si la inicialización tuvo éxito.
- La salida de registro será propiedad de una tarea de prioridad idle+1, con cola de 4 eventos de tamaño fijo, contador de descartes y esperas acotadas. No guardar punteros a buffers temporales.
- El port puede transmitir con HAL y timeout finito desde registro; las tareas de señales no llaman a HAL_UART_Transmit. No se exige TX por IRQ/DMA para esta entrega.
- Hardware: adaptador USB-UART con señales de 3,3 V, PA2 a RX del adaptador y GND común. ST-Link se usa para programación/depuración, con la alimentación ya acordada para la placa. No se requiere conectar TX del adaptador ni implementar RX.

## Entrega 2: gestión de señales
- Tarea de señales prioridad idle+3, período de 100 ms con vTaskDelayUntil.
- Cada variable expone valor, validez, origen y updated_ms. Temperatura en décimas de grado con int16_t; RPM con uint32_t. Marcas de tiempo uint32_t en ms desde el arranque.
- updated_ms representa cuándo se obtuvo/publicó esa muestra, incluso si es inválida; no es la fecha de la última lectura válida. Antes de la primera actualización, valid=false.
- Fuente simulada inicial: 85,0 C y 1000 RPM. Valores controlables mediante funciones C, aptas para pruebas y escenarios seleccionables; no hace falta recepción de comandos UART.
- Ensayos: temperaturas 85,0 y 105,0 C; RPM 0, 1000 y 3000; validez independiente para cada variable; recuperación posterior.
- Separar adquisición de publicación. El consumidor usa una instantánea común sin saber si la fuente es simulada o real. La implementación real futura llama a los drivers existentes; no declarar implementados los ports pendientes.
- Copiar configuración/instantánea con protección breve. Nunca formatear ni transmitir dentro de esa protección.
- Enviar un evento con copia de la muestra por actualización; registro formatea unidades, validez, origen y tiempo. Cola llena descarta el nuevo evento y aumenta el contador; la adquisición continúa.
- Medir período usando la marca temporal de la tarea, no la hora de llegada al terminal. Comparaciones de tiempo deben tolerar desbordamiento uint32_t.

## Límites y reutilización
- El ZIP aporta patrones de drivers/ports y transmisión desacoplada, no configuración STM32F1 lista para copiar.
- No reutilizar su LUT NTC limitada a 80 C para ensayos AutoNode de 85/105 C.
- No incluir comandos de alarma, bomba, buzzer ni adaptaciones del kernel para Wokwi.
- No implementar CAN, OBD-II, DTC, persistencia, watchdog o sensores reales en estas dos entregas.
- No crear otro proyecto, alterar pines de CAN/depuración ni programar la placa durante la preparación del plan.

## Criterios de aceptación
1. Build Hardware sin errores; revisar advertencias. Código e IOC coherentes.
2. LED alterna cada 500 ms y terminal recibe un mensaje de inicio por reinicio.
3. Actualización de señales cada 100 ms; comprobar durante una captura inicial de 60 s que no se omiten activaciones y medir retraso máximo (meta inicial: <=10 ms).
4. UART muestra valores, origen y validez correctos en los escenarios acordados; una falla no aparece como cero válido.
5. Saturación inducida de registro aumenta el contador sin detener heartbeat ni señales; después se recupera.
6. Medir heap mínimo libre y marcas de agua de pila antes de cerrar la entrega. Dimensionar con las mediciones; no aumentar heap a ciegas.
7. Guardar configuración, versión, entradas, resultados y límites. La prueba inicial de 60 s no sustituye el ensayo R8 del anteproyecto de 10 minutos bajo carga completa.

## Decisiones pendientes del banco
Confirmar disponibilidad/modelo del adaptador USB-UART y conexión física a PA2. Esto no impide preparar código y pruebas de lógica, pero sí condiciona la validación del terminal real.