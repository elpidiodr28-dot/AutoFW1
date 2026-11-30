# Temperatura real en PA0: verificaciones de software

Fecha: 29/10/2026 (America/Montevideo).
Plataforma de compilacion: Windows, STM32CubeIDE 1.19.0 y GNU Tools for STM32
13.3.rel1. Destino: STM32F103C8T6, configuracion Debug, HSI 8 MHz, FreeRTOS.

Sensor informado por el usuario: NTC 10k, Beta 3950, tolerancia 1%.
Divisor previsto: 3,3 V -> resistencia fija 10k -> PA0 -> NTC -> GND.
Montaje y referencia de temperatura aun no verificados fisicamente.

## Resultados

| Comprobacion | Resultado | Limite de lo verificado |
|---|---|---|
| `tests/run.ps1` | PASS | Drivers, modelo de mediciones, UART y NTC en host con MSVC `/W4 /WX` |
| Conversion NTC | PASS | Vectores a -20, 0, 25, 50, 85 y 105 C; ambas orientaciones del divisor |
| Adquisicion mediante doble ADC | PASS | Promedio, rieles, salida preservada ante error, timeout parcial, recuperacion y fallo de inicializacion |
| `python tests/test_capture.py` | PASS, 3 casos | Registros sinteticos SIM/REAL, rango de temperatura, continuidad, fallas de ADC/validez y HEALTH |
| ARM Debug completo | PASS, sin errores ni advertencias | Compilacion y enlace con archivos HAL ADC/ADCEx FW_F1 V1.8.7 |
| Ramas de simulacion | PASS | Comprobacion de compilacion con `AUTONODE_TEMP_SIMULADA=1` y con `AUTONODE_WOKWI=1`, `-Wall -Wextra -Werror` |

Salida de `arm-none-eabi-size Debug/AutoFW1.elf`:

```text
text    data    bss     dec     hex
30660   120     8704    39484   9a3c
```

El enlace usa `-lm` y operaciones de punto flotante por software. Pila de la
tarea senales aumentada de 192 a 256 palabras. Heap FreeRTOS conservado en
6144 bytes. Los margenes dinamicos deben medirse mediante HEALTH en la placa.

El lanzador headless inicial no pudo escribir su configuracion Eclipse en el
perfil de usuario. Se utilizo una configuracion temporal escribible para
regenerar los makefiles; luego se compilo Debug con el `make.exe` y GCC de
CubeIDE incluidos explicitamente en PATH. Los registros locales de compilacion
estan en `build/temperature-build.log` y `build/temperature-build-final.log`.
No fue necesario modificar el script de compilacion del proyecto.

## Evidencia pendiente

No se cargo firmware ni se obtuvieron capturas del ADC/UART de la placa durante
esta implementacion. Estos resultados no prueban exactitud, periodo fisico,
calibracion ADC, pila/heap bajo ejecucion ni fallas electricas reales.

Ejecutar `Pruebas/procedimientos/PRUEBAS_TEMPERATURA.md` y registrar cada ensayo:

| Ensayo | Entrada / referencia | Esperado | Obtenido / captura | Estado |
|---|---|---|---|---|
| Divisor con dos resistencias de 10k | Resistencias medidas | ADC ~2048, ~25 C | Pendiente | Pendiente |
| NTC a temperatura ambiente | Termometro y tolerancia acordada | Dentro de tolerancia | Pendiente | Pendiente |
| Variacion suave | Dedos / enfriamiento | Cambio de sentido correcto | Pendiente | Pendiente |
| NTC desconectado | Resistencia fija presente | ADC ~4095, TV=0 | Pendiente | Pendiente |
| PA0 a GND | Resistencia fija presente | ADC ~0, TV=0 | Pendiente | Pendiente |
| Reconectar NTC | Divisor normal | TV=1 sin reinicio; RPM valida | Pendiente | Pendiente |
| Captura nominal 60 s | Referencia estable | Periodo, secuencia y HEALTH correctos | Pendiente | Pendiente |

R2 requiere documentar referencia y tolerancia fisicas. R8 y la validacion
integrada del anteproyecto permanecen pendientes de sus cargas completas.
