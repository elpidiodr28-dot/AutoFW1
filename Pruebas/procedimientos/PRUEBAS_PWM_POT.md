# Potenciometro en PA1 y PWM en PA10

## Ensayo con NTC, CAN y watchdog

Usar **AutoFW1 BluePill GDB CAN Sensores**, que carga `build/watchdog-can-sensores/AutoFW1.elf`. Este perfil se regenera con `tools/build.ps1 -Target Mcp2515 -PhysicalInputs`. Conserva el bus de 125 kbit/s y el puente UART del ensayo integrado.

1. Con el banco apagado, montar el divisor `3,3 V → 10 kΩ → PA0 → NTC 10 kΩ → GND`. Conectar los extremos del potenciómetro a 3,3 V y GND y su cursor a PA1. Dejar PA10 como salida para medición de señal.
2. Cargar el ELF. Verificar `BOOT … TEMP=NTC_PA0 MOTOR=PA1_PA10`, `TS=REAL`, `TV=1` y un `POT` que varía al girar el potenciómetro. `RS=SIM` identifica las RPM simuladas.
3. Con el NTC a temperatura ambiente, guardar un `DATA` y enviar `TEMP` desde el escáner. Calentar suavemente el NTC con los dedos, esperar el cambio, repetir `TEMP` y guardar ambas lecturas. CAN redondea la temperatura a grados enteros. Girar el potenciómetro de forma independiente y guardar `POT` y `PWM_REQ` en dos posiciones.
4. Para habilitar PA10, en la pausa inicial de la sesión GDB, en `main` antes de arrancar las tareas, ejecutar `set variable g_app_motor_enabled = 1` y continuar. Buscar `MEN=1` y comprobar que el campo `PWM` sigue al potenciómetro. Medir PA10 con el osciloscopio o analizador cuando esté disponible para verificar la señal física.

El ensayo verifica el NTC hasta la respuesta CAN y la orden de PWM en la misma imagen. Usar el perfil simulado y la evidencia anterior para el DTC de sobretemperatura y la persistencia.

Esta etapa permite probar la senal PWM sin motor ni puente H. El usuario confirmo
que todavia no dispone de esos componentes. El NTC de PA0 sigue funcionando.

## Conexion

```text
Extremo del potenciometro -------- 3,3 V de la Blue Pill
Cursor / terminal central ------- PA1
Otro extremo -------------------- GND de la Blue Pill

PA10 ---------------------------- Entrada del osciloscopio / analizador logico
GND ----------------------------- Tierra del instrumento
```

La entrada PA1 trabaja entre 0 y 3,3 V. Si se invierten los extremos del
potenciometro, se invierte el sentido de giro que aumenta el PWM.

PA10 genera una senal logica de 3,3 V usando **TIM1 canal 3**. Mantiene libres
los pines reservados para bomba PA8, LED PA9, buzzer PA6, entradas PB5/PB6/PB7,
UART PA2/PA3 y CAN PB8/PB9. El LED PA9 conserva el heartbeat de 500 ms.

## Funcionamiento

- Frecuencia fija inicial: **20 kHz**, periodo nominal de **50 microsegundos**.
- El potenciometro controla el ciclo util de 0 a 100%.
- La tarea senales actualiza la orden cada 100 ms y promedia ocho conversiones.
- Hay un margen de 32 cuentas ADC en cada extremo para alcanzar 0 y 100%.
- `g_app_motor_enabled` inicia en **false**: PA10 queda en nivel bajo hasta
  habilitar la prueba.

`Drivers/motor/Inc/motor_config.h` permite ajustar la frecuencia mediante
`MOTOR_PWM_HZ` y recompilar. El temporizador produce los pulsos por hardware,
sin una interrupcion por pulso. Solo se actualiza CCR3, con preload; el cambio
de porcentaje se aplica en el periodo siguiente sin reiniciar el contador.

Con el reloj actual de 8 MHz: PSC=0, ARR=399, CCR3=200 para 50%. La resolucion
fisica del ciclo util es 1/400, es decir, 0,25 puntos porcentuales. La interfaz
expresa las ordenes en milesimas (0..1000), que se redondean a esa resolucion.
En 0% la salida es baja constante; en 100% es alta constante.

PA0 y PA1 comparten ADC1 mediante `Drivers/common/Src/board_adc.c`: se calibra
una vez, se selecciona un canal por conversion y se descarta la primera lectura
despues de cambiar de canal. Un solo propietario (la tarea senales) evita que
dos handles del ADC se interfieran. Cada conversion tiene timeout de 2 ms.

## Probar desde STM32CubeIDE

1. Actualizar el proyecto con F5 en Project Explorer y compilar **Debug** para
   que el IDE incorpore los archivos nuevos de Drivers/common y Drivers/motor.
2. Iniciar OpenOCD y la sesion **AutoFW1 BluePill GDB**, como se describe en
   `DEBUG_BLUEPILL.md`. Cargar la nueva compilacion.
3. Dentro de `signals_task`, colocar un breakpoint en `enqueue_log(&event)`.
   La numeracion de linea cambio al incorporar esta etapa.
4. Agregar en Expressions:

```text
g_app_motor.adc
g_app_motor.requested_permille
g_app_motor.applied_permille
g_app_motor.enabled
g_app_motor.output_status
g_app_motor_status
g_app_motor_enabled
g_app_temperature.deci_c
g_app_temperature_status
```

Con el potenciometro aproximadamente al medio, esperar ADC cercano a 2048,
`requested_permille` cercano a 500, `applied_permille=0`, `enabled=false` y ambos
estados del motor en DRIVER_OK. Esto comprueba la lectura aun con PWM deshabilitado.

5. Con el micro detenido, editar **`g_app_motor_enabled = true`** y pulsar F8.
   En la siguiente muestra `applied_permille` debe seguir al porcentaje pedido.
6. Cambiar el potenciometro y pulsar F8 para cada nueva lectura. La temperatura
   debe seguir siendo valida y responder al NTC de forma independiente.

| Posicion | ADC aproximado | Orden PWM | Ciclo util |
|---|---:|---:|---:|
| Minimo | 0 | 0 | 0% |
| Mitad | 2048 | 500 | 50% |
| Maximo | 4095 | 1000 | 100% |

ADC=4095 es valido para el potenciometro; equivale al extremo de 100%.
Para el NTC, la misma lectura se rechaza como riel: son sensores distintos.

Para deshabilitar, editar `g_app_motor_enabled=false` y continuar hasta la
siguiente muestra. Desde otra tarea se puede usar `app_motor_set_enabled`;
el cambio se procesa en el ciclo siguiente. No llamar funciones FreeRTOS desde
la consola GDB con el scheduler detenido.

**TIM1 sigue generando el ultimo PWM mientras el micro esta detenido por el
depurador.** Mover el potenciometro durante esa pausa no actualiza la salida
hasta continuar la tarea. Esto evita que congelar el contador deje un pulso
fijo en alto; no debe interpretarse el breakpoint como una orden de parada.

## Verificar la senal fisica

Con osciloscopio o analizador logico, conectar PA10 y GND. Para observar cambios
continuos, desactivar los breakpoints y dejar ejecutar con F8.

- A 50%: periodo cercano a 50 us, 25 us alto y 25 us bajo.
- Al variar el potenciometro: cambia el ancho del pulso, manteniendo el periodo.
- A 0% o con habilitacion false: nivel bajo.
- A 100%: nivel alto; ya no se observan flancos periodicos.

Sin instrumento, Expressions comprueba la adquisicion y la orden de software;
no demuestra que la forma de onda fisica sea correcta. Un multimetro DC podria
mostrar una tension media aproximada, pero tampoco verifica frecuencia y pulsos.

## Registro UART

USART2 conserva PA2 TX, GND comun, 115200 8N1. BOOT incluye `PWM_HZ=20000`.
DATA agrega estos campos:

| Campo | Significado |
|---|---|
| POT | ADC del potenciometro; 65535 si no se completo la lectura |
| PWM_REQ | Orden que pide el potenciometro, 0..1000 |
| PWM | Orden aplicada, 0..1000; 65535 si no se pudo confirmar |
| MEN | Habilitacion de la prueba, 0 o 1 |
| MERR | Resultado de la adquisicion/control; 0=OK |
| MOUTERR | Resultado de la orden de salida o parada; 0=OK |

Una falla de lectura solicita PWM=0 y se reintenta el siguiente ciclo. Una falla
de inicializacion requiere corregir su causa y reiniciar. El pot desconectado
puede dejar PA1 flotante: los timeouts no detectan todas las fallas de cableado.

Ejemplo de captura nominal con NTC entre 20 y 40 C y PWM habilitado cerca de 50%:

```sh
python tools/check_signals.py --port /dev/serial0 --seconds 60 --output captura-pwm.log --require-boot --temperature-source REAL --temperature-min-dc 200 --temperature-max-dc 400 --motor-pot --duty-min 450 --duty-max 550
```

El comprobador valida registros y coherencia de las ordenes, no mide PA10.
Los campos `RPM` y `RS=SIM` siguen representando la fuente simulada anterior
(1000 RPM inicialmente); **no representan las RPM del motor**.

## Motor y puente H: siguiente etapa

Como extensión del proyecto, montar un motor DC de 9 V y usar el potenciómetro como acelerador. El PWM de PA10 sería la señal de mando de un driver de potencia con entrada compatible con 3,3 V. El driver alimentaría el motor desde una fuente de 9 V adecuada a su corriente de arranque. Para medir el giro, se podría usar un sensor Hall con un imán en el eje o un sensor óptico. Si el sensor entrega una cantidad conocida de pulsos por vuelta, un temporizador puede medir la frecuencia y calcular `RPM = 60 × pulsos por segundo / pulsos por vuelta`. Ese valor se podría publicar en UART y en el PID OBD de RPM. [Hoja de datos del STM32F103, §5.3.13](https://www.st.com/resource/en/datasheet/stm32f103c8.pdf).

La frecuencia inicial de 20 kHz queda pendiente de confirmar con el controlador
y motor elegidos. PA10 ira a una entrada PWM/enable de la etapa de potencia,
con niveles logicos compatibles; no se conecta un motor directamente al GPIO.

El puente H conmuta una fuente externa adecuada al motor: no eleva por si mismo
los 3,3 V. Para un unico sentido tambien puede utilizarse una etapa con MOSFET
y proteccion de la carga inductiva; un puente H incorpora transistores de
potencia y permite controlar el sentido. La seleccion y conexion concreta
requieren modelo, tension y corriente del motor, incluida la de arranque/bloqueo.

El porcentaje PWM no determina por si solo las RPM: dependen de la alimentacion
y la carga. Para medirlas o regularlas a una consigna se necesitara un sensor de
giro o realimentacion. No se implemento una conversion ficticia de porcentaje
PWM a RPM medidas.

## Verificacion de software

`tests/run.ps1` cubre conversion ADC/PWM, extremos, habilitacion, fallas,
recuperacion, calculo del temporizador y ADC compartido. `tests/test_capture.py`
cubre capturas sinteticas. Compilacion ARM aislada y resultados en
`Pruebas/evidencias/2026-10-29-pwm-pot.md`. La validacion electrica en PA10 sigue pendiente.

Para desactivar esta etapa al repetir pruebas anteriores, definir
`AUTONODE_MOTOR_POT=0` y recompilar. En Wokwi esta etapa queda desactivada por
defecto; esto no valida el simulador ni sus perifericos.
