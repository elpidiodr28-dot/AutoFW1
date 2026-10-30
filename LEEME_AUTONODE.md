# AutoNode FW - base de drivers

Proyecto de pruebas para Blue Pill STM32F103C8T6, HSI 8 MHz, FreeRTOS 10.3.1. No es la placa final STM32G491.

Potenciometro en PA1 y PWM de frecuencia fija en PA10 (TIM1_CH3), inicialmente deshabilitado. Ver [PRUEBAS_PWM_POT.md](PRUEBAS_PWM_POT.md) para habilitarlo desde el depurador y comprobar la senal sin motor ni puente H. No se miden RPM reales en esta etapa.

Temperatura fisica incorporada en PA0 para NTC 10k B3950 (1%). Ver [PRUEBAS_TEMPERATURA.md](PRUEBAS_TEMPERATURA.md) para el divisor, observacion ADC/UART y ensayos. Hardware usa temperatura REAL y RPM SIM; la etapa anterior de simulacion se conserva mediante AUTONODE_TEMP_SIMULADA=1.

Actualizacion 29/10/2026: implementadas las tareas 2 y 3 de LED/UART y senales simuladas. Ver [PRUEBAS_UART_SENALES.md](PRUEBAS_UART_SENALES.md) para conexion, arquitectura, compilacion, escenarios, capturas y limites de validacion.

- LED integrado PC13 y LED externo PA9: cambios cada 500 ms mediante driver/port.
- USART2 PA2 TX/PA3 RX, 115200 8N1. Una tarea de registro transmite BOOT y muestras; RX queda reservado, sin comandos en esta entrega.
- Temperatura real en PA0 y RPM simulada (1000) cada 100 ms. Valores, validez, origen y tiempo de actualizacion disponibles por instantanea coherente. En modo totalmente simulado los valores iniciales son 85 C y 1000 RPM.
- Cola de registro de 4 copias, productor sin espera, descartes contados, timeout UART finito. Metricas HEALTH para retraso, vencimientos, heap y pilas.
- Heap de 6144 bytes con comprobaciones de asignacion y desbordamiento detectado de pila. Medicion final de margenes pendiente en placa.
- CAN permanece con la configuracion previa PB8/PB9 en loopback a 500 kbit/s. Los ports de captura RPM, memoria y watchdog siguen pendientes. El port motor genera solo PWM logico; la etapa de potencia queda pendiente.
- TIM2 sigue proporcionando tick HAL; SysTick queda reservado para FreeRTOS. Se conservan JTAG/SWD y los ajustes de 3 bits NVIC correspondientes al clon medido; ver [DEBUG_BLUEPILL.md](DEBUG_BLUEPILL.md).
- STM32CubeIDE Debug es la configuracion Hardware. Wokwi conserva sus limitaciones documentadas en [WOKWI.md](WOKWI.md); esta entrega se valida primero en placa fisica.

La copia del obligatorio en Documentos Ale se utiliza como referencia selectiva. La logica de alarma, bomba y buzzer no forma parte de esta etapa. El NTC utiliza conversion Beta configurable.

Las pruebas C de escritorio estan en tests y usan dobles de UART, ADC y salida de motor. No equivalen a ensayos del periferico real. Las instrucciones separan los resultados de software de las pruebas de banco aun pendientes. Conservar capturas y configuracion de cada ensayo, como solicita el anteproyecto.
