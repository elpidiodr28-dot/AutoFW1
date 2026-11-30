# AutoNode FW - base de drivers

> Documento histórico de las primeras etapas. Para la organización actual, consultar [README.md](README.md); para el alcance de cierre, [Pruebas](Pruebas/README.md) y [CHECKLIST_ENTREGA.md](CHECKLIST_ENTREGA.md). Las notas de pendientes que siguen corresponden a sus fechas originales.

Estado revisado y próximo trabajo: [plan modular respecto del anteproyecto](docs/PLAN_MODULAR_ANTEPROYECTO.md). Incluye un módulo por charla, pruebas, diagramas y evidencia de cierre. El código actual ya incluye persistencia en Flash; las notas históricas siguientes sobre DTC solo en RAM, memoria pendiente y tamaños de heap/tareas corresponden a la etapa anterior. El nuevo incremento requiere completar su validación.

Informe de avance al 12/11/2026: [implementacion actual y trazabilidad con el anteproyecto](docs/INFORME_AVANCE_ANTEPROYECTO.md). Incluye arquitectura, funciones incorporadas, evidencia disponible y pendientes para R1-R10.

Proyecto de pruebas para Blue Pill STM32F103C8T6, HSI 8 MHz, FreeRTOS 10.3.1. No es la placa final STM32G491.

Actualizacion 12/11/2026: CAN clasico en loopback, ISO-TP Single Frame y subconjunto OBD-II: PIDs admitidos, temperatura, RPM, consulta P0217 y borrado confirmado por la tarea diagnostico. Controles de banco y registros CAN/CAN_REPLY. Ver [PRUEBAS_CAN_OBD.md](Pruebas/procedimientos/PRUEBAS_CAN_OBD.md) y [evidencia de software](Pruebas/evidencias/2026-11-12-can-obd.md). Pruebas de placa, bus externo, CAN FD, persistencia y watchdog pendientes.

El DTC de sobretemperatura permanece en RAM. Confirma tras 2 s por encima de 100 C y retorna a normal a 95 C o menos; conserva el DTC hasta borrarlo. Ver [PRUEBAS_DTC.md](Pruebas/procedimientos/PRUEBAS_DTC.md) y [evidencia del primer incremento](Pruebas/evidencias/2026-11-12-dtc.md).

Potenciometro en PA1 y PWM de frecuencia fija en PA10 (TIM1_CH3), inicialmente deshabilitado. Ver [PRUEBAS_PWM_POT.md](Pruebas/procedimientos/PRUEBAS_PWM_POT.md) para habilitarlo desde el depurador y comprobar la senal sin motor ni puente H. No se miden RPM reales en esta etapa.

Temperatura fisica incorporada en PA0 para NTC 10k B3950 (1%). Ver [PRUEBAS_TEMPERATURA.md](Pruebas/procedimientos/PRUEBAS_TEMPERATURA.md) para el divisor, observacion ADC/UART y ensayos. Hardware usa temperatura REAL y RPM SIM; la etapa anterior de simulacion se conserva mediante AUTONODE_TEMP_SIMULADA=1.

Actualizacion 29/10/2026: implementadas las tareas 2 y 3 de LED/UART y senales simuladas. Ver [PRUEBAS_UART_SENALES.md](Pruebas/procedimientos/PRUEBAS_UART_SENALES.md) para conexion, arquitectura, compilacion, escenarios, capturas y limites de validacion.

- LED integrado PC13 y LED externo PA9: cambios cada 500 ms mediante driver/port.
- USART2 PA2 TX/PA3 RX, 115200 8N1. Una tarea de registro transmite BOOT y muestras; RX queda reservado, sin comandos en esta entrega.
- Temperatura real en PA0 y RPM simulada (1000) cada 100 ms. Valores, validez, origen y tiempo de actualizacion disponibles por instantanea coherente. En modo totalmente simulado los valores iniciales son 85 C y 1000 RPM.
- Cola de registro de 4 copias, productor sin espera, descartes contados, timeout UART finito. Metricas HEALTH para retraso, vencimientos, heap y pilas.
- Heap de 11264 bytes: las siete pilas reservan 6912 bytes; se incluyen cinco colas y los TCB. Comprobaciones de asignacion y desbordamiento detectado de pila; margenes dinamicos pendientes en placa. HEALTH agrega DTC_STK y DTC_REJECT; CAN informa la pila de comunicaciones.
- CAN PB8/PB9 en loopback a 500 kbit/s nominales: port bxCAN operativo, RX por cola y TX con confirmacion/aborto. No requiere transceptor para loopback interno; el bus entre dos placas si necesita uno por nodo. Los ports de captura RPM, memoria y watchdog siguen pendientes. El port motor genera solo PWM logico; la etapa de potencia queda pendiente.
- TIM2 sigue proporcionando tick HAL; SysTick queda reservado para FreeRTOS. Se conservan JTAG/SWD y los ajustes de 3 bits NVIC correspondientes al clon medido; ver [DEBUG_BLUEPILL.md](DEBUG_BLUEPILL.md).
- STM32CubeIDE Debug es la configuracion Hardware. Wokwi conserva sus limitaciones documentadas en [WOKWI.md](WOKWI.md); esta entrega se valida primero en placa fisica.

La copia del obligatorio en Documentos Ale se utiliza como referencia selectiva. La logica de alarma, bomba y buzzer no forma parte de esta etapa. El NTC utiliza conversion Beta configurable.

Las pruebas C de escritorio estan en tests y usan dobles de UART, ADC, CAN, colas/tareas y salida de motor. Pasan 12 ejecutables C y 7 pruebas Python; el firmware ARM enlaza 67 fuentes. No equivalen a ensayos del periferico real. Las instrucciones separan los resultados de software de las pruebas de banco aun pendientes. Conservar capturas y configuracion de cada ensayo, como solicita el anteproyecto.
