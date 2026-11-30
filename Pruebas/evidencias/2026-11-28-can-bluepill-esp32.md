# CAN físico entre la Blue Pill y el ESP32

**Fecha:** 28/11/2026  
**Objetivo:** comprobar que el ESP32 escáner puede consultar temperatura y RPM a la Blue Pill por el bus CAN físico.

[Anexo PDF con la foto, la captura serie y los diagramas para el informe](2026-11-28-can-bluepill-esp32.pdf) · [Diagrama del montaje verificado para insertar en el informe](2026-11-28-diagrama-can-montaje-verificado.png).

Esta captura corresponde a la primera imagen independiente. Después se integró MCP2515 en AutoFW1 y se verificó `TEMP` con NTC real y recuperación por watchdog. [Prueba de cierre con el firmware integrado](../../CHECKLIST_ENTREGA.md#prueba-final-de-banco-en-blue-pill).

## Montaje y alcance

- ESP32 Placa 1 como escáner con `codigoPlaca1/codigoPlaca1.ino` y monitor serie a 115200 baudios.
- Blue Pill como ECU con una imagen de banco que usa un MCP2515 externo por SPI. Responde con 85 °C y 1000 RPM fijas. En este punto del desarrollo, el firmware completo usaba bxCAN.
- Dos módulos MCP2515 + TJA1050 con cristal de 8 MHz, CAN clásico en modo normal a 125 kbit/s y J1 colocado en ambos extremos según el montaje informado.
- En el montaje exitoso, la Blue Pill se conectó directamente a su módulo por SPI, sin adaptador de niveles ni resistencias adicionales en esas señales. Los puentes J1 corresponden a la terminación del bus CAN. El ELF exacto queda por confirmar. [Cableado y variantes de banco](../procedimientos/PRUEBA_CAN_BLUEPILL_MCP2515.md).

## Resultados

El ESP32 envió consultas estándar de ocho bytes a `0x7E0` y recibió respuestas a `0x7E8`. Para cada consulta encontró el PID solicitado y decodificó el valor esperado.

| Consulta | Respuesta esperada | Valor decodificado |
| --- | --- | --- |
| Temperatura `01/05` | `03 41 05 7D 00 00 00 00` | 85 °C |
| RPM `01/0C` | `04 41 0C 0F A0 00 00 00` | 1000 RPM |

Salida compartida por el equipo:

```text
Esperando comando...
TX >> ID: 0x7E0 | DLC: 8 | DATA: 02 01 05 00 00 00 00 00
RX << ID: 0x7E8 | DLC: 8 | DATA: 04 41 0C 0F A0 00 00 00
RX << ID: 0x7E8 | DLC: 8 | DATA: 03 41 05 7D 00 00 00 00
Temperatura: 85 C
TX >> ID: 0x7E0 | DLC: 8 | DATA: 02 01 0C 00 00 00 00 00
RX << ID: 0x7E8 | DLC: 8 | DATA: 03 41 05 7D 00 00 00 00
RX << ID: 0x7E8 | DLC: 8 | DATA: 04 41 0C 0F A0 00 00 00
RPM: 1000.00
```

Antes de la respuesta esperada se observó una trama del otro PID en cada consulta. El escáner siguió esperando hasta recibir el PID correcto. La captura carece de marcas de tiempo y no permite atribuir el origen o la demora de esas tramas. Para revisar ese punto conviene conservar una captura desde el arranque y enviar `TEMP` y `RPM` por separado, con unos segundos entre ellas.

En la captura gráfica posterior, la temperatura se leyó correctamente y antes de la respuesta de RPM aparecieron dos tramas de temperatura. La captura del monitor y la foto del montaje se incorporaron al PDF.

## Captura de osciloscopio pendiente

**Lunes 30/11/2026.** Cuando el equipo comparta la captura, incorporarla en la página 3 del PDF. Conservar la imagen original y anotar qué canales se midieron, la referencia, la escala de tensión, la base de tiempo y el comando enviado. El banco opera a 125 kbit/s, con un período nominal de bit de 8 µs.

## Alcance para el informe

La captura demuestra intercambio físico en ambos sentidos con la Blue Pill, CAN clásico y dos consultas de diagnóstico con respuestas correctas. La campaña R3 de 1000 tramas por sentido y la validación completa R4 siguen abiertas. CAN FD quedó fuera de esta entrega.

### Decisión de alcance sobre CAN FD

El anteproyecto preveía usar CAN clásico en la placa de pruebas y CAN FD en la placa de AutoNode HW. CAN FD aparece en el alcance esencial y tiene una prueba de aceptación propia como parte de R3. Durante el curso ajustamos el alcance de la entrega y priorizamos completar un intercambio CAN clásico entre la Blue Pill y el ESP32. Anteproyecto, §§1.5 y 3.2 y cuadro de aceptación de §5.2 (referencia local: `Documentos Ale/Anteproyecto.pdf`).

La puesta a punto de CAN clásico llevó más tiempo del previsto. La Blue Pill STM32F103C8T6, que usamos como banco durante el desarrollo, solo admite CAN clásico con su controlador interno. Recién tuvimos acceso a la placa de AutoNode HW en las últimas semanas del curso. Con el tiempo restante priorizamos documentar y validar el montaje disponible. La implementación y la validación de CAN FD quedaron fuera de esta entrega.

Con más tiempo nos habría interesado retomar CAN FD en la placa de AutoNode HW. El primer paso sería configurar su controlador FDCAN, verificar el transceptor y conectar un segundo nodo compatible. Después repetiríamos las consultas de diagnóstico y comprobaríamos la transmisión y recepción con tramas FD. CAN FD permite llevar hasta 64 bytes de datos por trama y usar una velocidad mayor en la fase de datos. Eso ampliaría el margen para futuros mensajes de diagnóstico. [Bosch, CAN FD](https://www.bosch-semiconductors.com/products/ip-modules/can-protocols/can-fd/) · [ST, introducción a FDCAN](https://www.st.com/resource/en/application_note/dm00625700-fdcan-peripheral-on-stm32-devices-stmicroelectronics.pdf).
