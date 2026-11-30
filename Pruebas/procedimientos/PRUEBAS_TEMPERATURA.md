# Lectura y prueba del NTC en PA0

> Con la etapa PA1/PWM, el ADC se centralizo en Drivers/common/Src/board_adc.c. El port del NTC delega en ese modulo. Ver [PRUEBAS_PWM_POT.md](PRUEBAS_PWM_POT.md); la conversion del NTC conserva sus parametros.

Sensor confirmado: **NTC 10 kohm a 25 C, Beta 3950, tolerancia 1%**.
Esta etapa incorpora temperatura fisica a la tarea `senales` del anteproyecto
(secciones 2.3, 2.4 y requisito R2). RPM sigue siendo simulada.

## Conexion prevista

Para un NTC de dos terminales, montar este divisor:

```text
3,3 V / VDDA --- resistencia fija 10 kohm ---+--- NTC 10k B3950 --- GND
                                          |
                                         PA0
```

Usar la alimentacion de 3,3 V de la Blue Pill y tierra comun. El NTC no tiene
polaridad. PA0 debe quedar entre 0 y 3,3 V; no alimentarlo con 5 V. Medir la
resistencia fija y registrar su valor; se propone 10 kohm de 1%. El montaje
del divisor sigue pendiente de confirmacion fisica.

Si el divisor tiene el NTC hacia 3,3 V y la resistencia fija hacia GND, cambiar
`TEMPERATURA_NTC_A_GND` a `0` antes de compilar. Para un modulo analogico confirmar
primero su circuito: esta conversion presupone un divisor sin amplificacion.

Los parametros estan en `Drivers/temperatura/Inc/temperatura_config.h`: R25,
Beta, resistencia fija, orientacion, VDDA para mostrar milivoltios y rango de
conversion de -40 a 150 C. Ese rango es del software; no establece el rango
admisible del encapsulado. La tolerancia 1% no garantiza la precision termica
del conjunto: hay que contrastarla con una referencia.

## Implementacion

`port_temperatura.c` configura PA0 analogico, ADC1 canal 0, resolucion de 12 bits,
reloj PCLK2/6 y muestreo de 239,5 ciclos. Calibra el ADC al inicio de la tarea.
Los archivos HAL ADC/ADCEx proceden del paquete local STM32Cube FW_F1 V1.8.7,
la misma version utilizada por el proyecto. El `.ioc` tambien reserva PA0/ADC1.

El driver promedia ocho conversiones y aplica el modelo Beta:

```text
Rntc = Rfija * ADC / (4095 - ADC)          [NTC hacia GND]
Tkelvin = 1 / (1 / 298,15 + ln(Rntc / R25) / Beta)
TEMP_DC = redondear((Tkelvin - 273,15) * 10)
```

Si se invierte el divisor, se invierte el cociente de resistencias. La conversion
cubre los ensayos de 85 y 105 C del anteproyecto. Cada conversion tiene timeout
de 2 ms; la primera falla termina el intento. Valores ADC <=4 o >=4091 se
rechazan antes de promediar, asi como temperaturas fuera del rango configurado.
El ADC y la conversion se ejecutan fuera de las secciones criticas.

La tarea existente mantiene prioridad Idle+3 y periodo de 100 ms mediante
`vTaskDelayUntil`. Ahora dispone de 256 palabras de pila (1024 bytes); comprobar
el margen real con HEALTH. Solo esta tarea usa el driver. El registro UART
sigue desacoplado mediante una cola sin espera del productor.

En hardware, temperatura lleva `TS=REAL`. Ante falla se conserva el ultimo valor,
se marca `TV=0` y se sigue midiendo RPM; al recuperar el sensor vuelve `TV=1`.
Si nunca hubo lectura valida el valor inicial es cero con `TV=0`. Una falla de
inicializacion requiere reiniciar tras corregir la causa; una falla de lectura
se vuelve a intentar en el ciclo siguiente.

## Cargar y observar

Compilar **Debug** en STM32CubeIDE y cargar `Debug/AutoFW1.elf` mediante ST-Link.
Abrir USART2: PA2 TX hacia RX del adaptador de 3,3 V o Raspberry, GND comun,
**115200 8N1**. Ver `Pruebas/procedimientos/PRUEBAS_UART_SENALES.md` para la conexion UART.

Ejemplo teorico a 25 C, no una captura de placa:

```text
BOOT MS=0 AutoNode iniciado PERIOD_MS=100 LED_MS=500 TEMP=NTC_PA0
DATA N=1 MS=0 TEMP_DC=250 TV=1 TS=REAL RPM=1000 RV=1 RS=SIM ADC=2048 MV=1650 TERR=0
```

`TEMP_DC=250` significa 25,0 C. `ADC` es el promedio salvo que se detecte un riel:
entonces muestra la lectura rechazada. `ADC=65535` indica adquisicion incompleta;
en ese caso `MV=0` no es una medida. `MV` es aproximado y presupone VDDA=3300 mV.
`TERR` usa `driver_status_t`: 0=OK, 1=argumento invalido, 2=no configurado,
3=no inicializado, 4=error de lectura/conversion, 5=timeout. Consumir grados
solo si `TV=1`.

En el depurador observar `g_app_temperature`, `g_app_temperature_status` y
`g_app_debug`. Desde otra tarea usar `app_get_signals` para una copia coherente.

## Ensayo de banco

1. **Referencia electrica:** reemplazar el NTC por una resistencia de 10 kohm
   hacia GND. Esperar ADC cercano a 2048, 1,65 V y 25 C. Registrar las dos
   resistencias medidas.
2. **Temperatura ambiente:** conectar el NTC, esperar equilibrio y comparar con
   un termometro colocado junto al sensor. Registrar referencia, lectura,
   diferencia, condiciones y tolerancia acordada para R2.
3. **Variacion:** calentar suavemente con los dedos. Con este montaje ADC debe
   bajar y temperatura subir; al enfriar deben volver. La mano comprueba el
   sentido de cambio, no sirve para calibrar grados.
4. **Circuito abierto:** desconectar solo el NTC, dejando la resistencia fija.
   Esperar ADC cercano a 4095, `TV=0`, `TERR=4` y avance continuo de N/MS.
5. **Entrada a GND:** unir temporalmente PA0 a GND con la resistencia fija aun
   colocada. Esperar ADC cercano a 0, `TV=0`, `TERR=4`.
6. **Recuperacion:** restaurar el divisor. La siguiente adquisicion completa debe
   recuperar `TV=1`, `TERR=0`, sin reiniciar ni invalidar RPM.
7. **Continuidad:** capturar 60 s sin detener el depurador. Exigir secuencia
   continua, intervalos de 100 +/-10 ms, DROP/TXERR/MISS en cero, LATE <=10 ms y
   margenes de pila/heap positivos en HEALTH.

Para recorrer temperaturas altas sin calentar el NTC, reemplazarlo por estas
resistencias, manteniendo la resistencia fija de 10 kohm hacia 3,3 V:

| Resistencia hacia GND | ADC teorico aproximado | Temperatura del modelo |
|---|---:|---:|
| 10 kohm | 2048 | 25,0 C |
| 3,3 kohm | 1016 | 52,2 C |
| 1,1 kohm | 406 | 84,6 C |
| 620 ohm | 239 | 104,2 C |

Esto verifica divisor/ADC/conversion; no valida la precision termica del NTC.
Usar las resistencias medidas para calcular el resultado esperado.

El comprobador admite temperatura REAL y un intervalo de aceptacion. Ejemplo
para referencia de 25 C con banda provisional de +/-2 C:

```sh
python tools/check_signals.py --port /dev/serial0 --seconds 60 --output captura-ntc.log --require-boot --temperature-source REAL --temperature-min-dc 230 --temperature-max-dc 270
python tools/check_signals.py --input captura-ntc.log --require-boot --temperature-source REAL --temperature-min-dc 230 --temperature-max-dc 270
```

La captura serial requiere pyserial; el analisis de archivos no. Abrir la
captura y reiniciar para incluir BOOT. Ajustar el intervalo a la referencia
y tolerancia del ensayo. Revisar las capturas de falla por separado: el
comprobador nominal exige `TV=1` y `TERR=0`.

## Regresion y evidencia

Para repetir la entrega de senales totalmente simuladas, definir
`AUTONODE_TEMP_SIMULADA=1` en el compilador y recompilar todo. Es independiente
de `AUTONODE_WOKWI`; en Wokwi sigue siendo el valor predeterminado. En hardware
real `app_sim_set_temperature` devuelve false; editar la temperatura en
`g_app_simulated` tampoco sustituye al NTC.

```powershell
powershell -NoProfile -ExecutionPolicy Bypass -File tests/run.ps1
python tests/test_capture.py
```

Las pruebas de host usan un doble del port ADC: conversion, ambas orientaciones,
promedio, limites, error, timeout y recuperacion. No prueban el periferico real.
Resultados en `Pruebas/evidencias/2026-10-29-temperatura.md`. Ensayos fisicos pendientes.

Conservar fecha, version, conexion, parametros, referencia, esperado, obtenido,
captura y conclusion. Los 60 s iniciales no sustituyen R8 (10 minutos con carga)
ni la validacion final en AutoNodeHW. DTC y actuadores quedan para otras etapas.
