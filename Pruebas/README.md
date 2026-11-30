# Pruebas de AutoNode FW

Esta sección reúne las pruebas automáticas, los procedimientos de banco y las evidencias del proyecto. El firmware de cierre corresponde a `90f41a7` ("Version Final", 29/11/2026). Los registros anteriores conservan la fecha, el perfil y las limitaciones de su etapa.

## Resultados de cierre

- [Checklist de entrega y prueba final en Blue Pill](../CHECKLIST_ENTREGA.md): compromisos, evidencia y campañas pendientes.
- [Resultados consolidados y alcance OBD-II](../docs/INSUMOS_INFORME_FINAL.md): distingue las comprobaciones de escritorio de los ensayos físicos.
- [Watchdog con recuperación CAN](procedimientos/PRUEBAS_WATCHDOG.md#resultado-r7-en-blue-pill-del-28112026): cinco fallas inducidas y recuperación en Blue Pill.

La documentación registra intercambio CAN clásico, lectura NTC, control PWM, persistencia de DTC y recuperación por watchdog, con el alcance de cada ensayo. No acredita CAN FD ni una validación completa de todos los criterios R1–R10.

## Procedimientos por función

| Función | Procedimiento |
| --- | --- |
| UART y señales | [PRUEBAS_UART_SENALES.md](procedimientos/PRUEBAS_UART_SENALES.md) |
| Temperatura NTC | [PRUEBAS_TEMPERATURA.md](procedimientos/PRUEBAS_TEMPERATURA.md) |
| Potenciómetro y PWM | [PRUEBAS_PWM_POT.md](procedimientos/PRUEBAS_PWM_POT.md) |
| DTC: primer incremento en RAM | [PRUEBAS_DTC.md](procedimientos/PRUEBAS_DTC.md) |
| CAN/OBD-II: etapa loopback | [PRUEBAS_CAN_OBD.md](procedimientos/PRUEBAS_CAN_OBD.md) |
| CAN físico: imagen independiente de banco | [Blue Pill y ESP32 con MCP2515](procedimientos/PRUEBA_CAN_BLUEPILL_MCP2515.md) |
| Watchdog y banco integrado MCP2515 | [PRUEBAS_WATCHDOG.md](procedimientos/PRUEBAS_WATCHDOG.md) |
| Puesta en marcha y depuración | [DEBUG_BLUEPILL.md](../DEBUG_BLUEPILL.md) · [ST-Link](../docs/DEPURACION_STLINK.md) |
| Simulación y límites de Wokwi | [WOKWI.md](../WOKWI.md) |

Los procedimientos están agrupados en `Pruebas/procedimientos/` y las evidencias en `Pruebas/evidencias/`. La guía inicial de DTC describe RAM; los ensayos posteriores de Flash se consultan en los registros de retoma, el anexo de persistencia y el checklist.

## Pruebas automáticas

El código está en [tests/](../tests), con dobles de periféricos y RTOS en `tests/fakes/`. Incluye pruebas de drivers, mediciones, ADC, UART, PWM, DTC, OBD-II, CAN, persistencia y supervisión watchdog. La imagen independiente MCP2515 está en [tests/bank/](../tests/bank); no equivale al firmware integrado.

En Windows, desde la raíz del proyecto:

```powershell
powershell -NoProfile -ExecutionPolicy Bypass -File tests/run.ps1
```

Se requiere el compilador C de Visual Studio. Si corresponde, indicar `-VcVars` con la ruta de `vcvars64.bat`. Las pruebas Python se ejecutan aparte con Python 3:

```powershell
python -m unittest discover -s tests -p "test_*.py"
```

Para shell y GCC está disponible [tests/run.sh](../tests/run.sh). Los scripts son la referencia para los comandos y dependencias de cada prueba. El [README principal](../README.md#descargar-y-ejecutar-el-proyecto) explica cómo descargar, compilar, cargar y comprobar el firmware en placa.

Pasar estas pruebas comprueba el comportamiento en escritorio con sus dobles; la validación eléctrica y temporal necesita el banco físico. Los resultados históricos publicados no se presentan como ejecuciones nuevas.

## Registros y evidencias disponibles

| Fecha / etapa | Registro |
| --- | --- |
| 28/10: Wokwi | [Ensayo y límites](evidencias/2026-10-28-wokwi.md) |
| 29/10: UART | [UART y señales](evidencias/2026-10-29-uart-senales.md) |
| 29/10: temperatura | [NTC](evidencias/2026-10-29-temperatura.md) |
| 29/10: PWM | [Potenciómetro y PWM](evidencias/2026-10-29-pwm-pot.md) |
| 12/11: DTC | [Primer incremento](evidencias/2026-11-12-dtc.md) |
| 12/11: CAN y OBD-II | [Resultados de software](evidencias/2026-11-12-can-obd.md) |
| 12/11: persistencia | [Retoma y comprobaciones](evidencias/2026-11-12-retoma.md) |
| Consolidación al 28/11: OBD-II en Mac | [Registro de pruebas aportado por el equipo](evidencias/registro-obd2-mac.txt) |
| 28/11: CAN Blue Pill–ESP32 | [Registro](evidencias/2026-11-28-can-bluepill-esp32.md) · [Anexo PDF](evidencias/2026-11-28-can-bluepill-esp32.pdf) |
| 28/11: DTC y Flash en placa | [Anexo PDF](evidencias/2026-11-28-evidencia-dtc-persistencia.pdf) |
| Cierre: banco integrado y watchdog | [Checklist y transcripciones](../CHECKLIST_ENTREGA.md#prueba-final-de-banco-en-blue-pill) · [Watchdog](procedimientos/PRUEBAS_WATCHDOG.md) |

Diagramas: [montaje CAN verificado](evidencias/2026-11-28-diagrama-can-montaje-verificado.png), [alternativas eléctricas CAN](evidencias/2026-11-28-diagrama-electrico-can-bluepill-esp32.png) y [banco DTC](evidencias/2026-11-28-diagrama-electrico-banco-dtc.png).

## Registrar un nuevo ensayo

Guardar fecha, commit y perfil compilado, montaje y conexiones, entrada aplicada, resultado esperado, resultado obtenido, evidencia y conclusión. Diferenciar siempre lo observado, lo reportado por el equipo y lo que queda pendiente. Conservar el registro en `Pruebas/evidencias/` y agregarlo a este índice.
