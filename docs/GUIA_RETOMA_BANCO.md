# Retoma de AutoNode FW: montaje, pruebas y evidencia

Fecha: 14/11/2026. Fuentes revisadas: Anteproyecto.pdf (objetivos, arquitectura y
R1–R10, páginas 18–19 del PDF), plan modular, evidencia de retoma y código del
commit `499fe28e432dd8de14272a1681342e7825d6afe4`.

Esta guía documenta el banco Blue Pill previsto por el código. El inventario
actual del usuario y sus pruebas externas aún deben confirmarse. No identifica
los conectores físicos de un ST-Link o transceptor sin conocer su modelo.
No se cargó firmware ni se efectuaron mediciones físicas durante esta revisión.

Verificación ejecutada el 14/11/2026: 16 ejecutables C aprobados (salida 0),
8 pruebas Python aprobadas y compilación Hardware con enlace correcto,
0 errores y 0 advertencias. Tamaños: text=56108, data=132, bss=16496 bytes.
SHA256 del ELF generado:
`CFAEA3EC975E46A41BC5F06B81DDD97D8DE948D6F0A4BA37C1DADA65FE1778C9`.
Durante clean hubo un aviso de permiso al eliminar el ELF previo; el enlace
posterior finalizó correctamente. Estos resultados son de software; los ciclos
de reset y cortes de las pruebas C usan dobles y no son mediciones en placa.

## 1. Estado y orden de continuación

| Módulo | Estado encontrado | Próximo paso |
|---|---|---|
| M00 | Interfaces Blue Pill definidas parcialmente; banco real sin inventario confirmado | Anotar modelos, alimentación, instrumentos y acuerdos con HW |
| M01 | FreeRTOS, UART, métricas y herramientas implementados; arranque histórico de versión inicial | Cargar versión actual y guardar captura de 60 s, luego diez reinicios |
| M02 | NTC PA0 implementado y probado con dobles | Resistencias de referencia, NTC, abierto/corto y recuperación |
| M03 | RPM simulada; port físico devuelve NOT_CONFIGURED | Acordar señal, niveles, pulsos/vuelta, pin y timeout antes de implementar |
| M04 | CAN clásico y loopback implementados | Loopback en placa; después bus con otro controlador CAN |
| M05 | OBD 01/00, 01/05, 01/0C, 03 y 04; ISO-TP Single Frame | Cien secuencias físicas y solicitudes inválidas |
| M06 | P0217, confirmación e histéresis implementados | Medir confirmación 2–2,3 s, recuperación y borrado |
| M07 | Diario Flash, CRC, recuperación, configuración y confirmaciones implementados | Revisar/cerrar incremento y ejecutar diez ciclos físicos |
| M08 | Sin supervisor funcional; port watchdog devuelve NOT_CONFIGURED | Diseñar e implementar; luego cinco fallas con recuperación ≤5 s |
| M09 | Port AutoNode HW/CAN FD pendiente | Confirmar MCU y nodo FD, portar y ensayar |
| M10 | Instrumentación disponible, aceptación integrada pendiente | Diez minutos a diez consultas/s, repetir con DTC y Flash |

Implementado no significa validado en placa. Ningún módulo se declara cerrado
integralmente por esta revisión. Orden propuesto: M00/M01 → M04 loopback →
M02/M06 → cierre M07 → M04 bus/M05 → M08 → M03/M09 → M10.
Resolver interfaces y disponibilidad de M03/M09 desde el comienzo.

El [plan modular](PLAN_MODULAR_ANTEPROYECTO.md) detalla las aceptaciones.
Las guías CAN y DTC y el informe anterior contienen descripciones previas a
persistencia: no usar como comportamiento actual la afirmación de que el DTC
siempre se pierde al reset. Heap actual: 12800 bytes. Flash persistente:
`0x0800F800..0x0800FFFF`; programa limitado a 62 KiB.

## 2. M00: completar antes de alimentar

Registrar placa/MCU y revisión, ST-Link y etiquetas de pines, USB-UART y nivel
lógico, transceptor CAN y alimentación/VIO, tipo de adaptador CAN, segundo nodo,
NTC, resistencias, multímetro, termómetro y osciloscopio/analizador disponibles.
Registrar también pruebas ya hechas, versión y capturas existentes.

Un adaptador llamado «CAN a TTL» necesita identificación: puede ser solo un
transceptor o un equipo con controlador y protocolo serial. No asumir que
puede generar solicitudes CAN desde una terminal UART.

## 3. Conexiones previstas y puntos de medida

```text
PC USB ── ST-Link                   Blue Pill del banco
          SWDIO ────────────────── PA13
          SWCLK ────────────────── PA14
          GND ──────────────────── GND ───── USB-UART GND
          NRST (si disponible) ──── NRST
          referencia de tensión: según modelo del programador

PC USB ── USB-UART RX ◄──────────── PA2 / USART2 TX   [TP2]
          TX: sin conectar para la captura

Una fuente acordada ────────────── alimentación de la placa
                                  3V3 ────────────── [TP1]
                                  PC13 LED ───────── [TP3]

M02, con alimentación desconectada al montar:
3V3 ── R fija 10 kΩ ──┬── NTC 10 kΩ B3950 ── GND
                      └── PA0                       [TP4]
Primera prueba: sustituir NTC por otra resistencia de 10 kΩ medida.

M04 loopback: no necesita cables CAN ni transceptor.

M04 bus externo, solo después de identificar los módulos:
PB9 CAN_TX ──► TXD transceptor A       transceptor B ── controlador tester
PB8 CAN_RX ◄── RXD transceptor A
               CAN_H ═════════════════ CAN_H           [TP5]
               CAN_L ═════════════════ CAN_L           [TP6]
               GND ─────────────────── GND
          120 Ω entre H/L en cada extremo físico del bus
```

Confirmar pinout real; las etiquetas de ST-Link clon pueden variar. Elegir una
sola fuente de alimentación: no unir salidas de fuentes. Si la placa se alimenta
por USB, no añadir una salida 3V3 del programador; conectar la referencia de
tensión si el modelo la requiere. UART y PA0 usan niveles de 3,3 V.

| Punto | Instrumento/objetivo | Esperado, sin medir todavía |
|---|---|---|
| TP1 3V3–GND | Multímetro | Alimentación nominal de 3,3 V; anotar valor real |
| TP2 PA2–GND | UART/analizador | 115200, 8N1; bit nominal 8,68 µs |
| TP3 PC13 | LED/analizador | Cambios cada 500 ms; LED activo bajo |
| TP4 PA0–GND | Multímetro y ADC | Con dos 10 kΩ iguales: VDDA/2, ADC ≈2048, ≈25 °C |
| TP5/TP6 | Sonda adecuada al bus | Captura H/L y decodificación; límites según transceptor confirmado |

Las masas de sondas van a GND, no a CAN_L. En un bus convencional de dos
terminaciones de 120 Ω se espera aproximadamente 60 Ω entre H/L sin alimentar;
comprobar si los módulos ya incorporan terminación. Para modo normal confirmar
reloj real y compatibilidad de nodos: el código usa HSI de 8 MHz y configura
500 kbit/s nominales; loopback no demuestra exactitud frente a otro nodo.
PA10 es PWM auxiliar y no se necesita para estas pruebas. Mantener
`g_app_motor_enabled=false`; PA1 puede quedar fuera del ensayo sin validar PWM.

## 4. M01: preparar, cargar y capturar

1. Fotografiar placa y cableado sin alimentar, completar inventario y verificar
   continuidad de masa y ausencia de cortos. Confirmar que es la placa adecuada:
   la configuración NVIC de este repositorio corresponde al clon previamente
   medido; otra placa requiere verificar compatibilidad según DEBUG_BLUEPILL.md.
2. Montar ST-Link y UART según el esquema, BOOT0=0 y BOOT1=0. Para el perfil
   Hardware actual montar también el divisor PA0 con resistencias de referencia.
   Así se obtiene una temperatura válida sin calentar el sensor.
3. Compilar desde la raíz:

   ```powershell
   powershell.exe -NoProfile -ExecutionPolicy Bypass -File tools/build.ps1 -Target Hardware
   Get-FileHash Debug/AutoFW1.elf -Algorithm SHA256
   git rev-parse HEAD
   git status --short
   ```

   Perfil actual: WOKWI=0, TEMP_SIMULADA=0, MOTOR_POT=1, CAN_LOOPBACK=1.
   Un ensayo con temperatura simulada exige otro perfil explícito, recompilar
   todo y registrar sus macros/hash; Wokwi no sustituye este ensayo en placa.
4. En CubeIDE seguir [DEPURACION_STLINK](DEPURACION_STLINK.md): iniciar un único
   servidor, elegir ST-Link Negro o Azul según el disponible, abrir
   `AutoFW1 BluePill GDB` y cargar `Debug/AutoFW1.elf`. Conservar salida de
   programación/verificación. Continuar con F8 y quitar breakpoints antes de medir.
5. Identificar el COM del USB-UART; cerrar otras terminales sobre ese puerto.
   Crear carpeta de evidencia, por ejemplo `Pruebas/evidencias/2026-11-14-banco/`.
   El capturador necesita pyserial; no instalar nada si ya está disponible.
6. Ejecutar el siguiente ejemplo, sustituyendo COM5. Los límites 20–30 °C son
   una ventana inicial para las resistencias, no una tolerancia térmica acreditada:

   ```powershell
   python tools/check_signals.py --port COM5 --seconds 60 --output docs/evidence/2026-11-14-banco/m01-uart.log --require-boot --temperature-source REAL --temperature-min-dc 200 --temperature-max-dc 300
   ```

7. Al aparecer «Capturando», pulsar RESET una vez para incluir BOOT. No detener
   CPU ni cambiar entradas durante los 60 s. Guardar salida del comprobador.
   Si falla, conservar igualmente el log; no cambiar límites para ocultar fallas.
8. Revisar BOOT, DATA, HEALTH, CAN y PERSIST. Esperado: temperatura REAL válida,
   RPM=1000 SIM, muestras cada 100 ms, márgenes de pila positivos y ausencia de
   errores/descartes nominales. Registrar métricas reales. Un BOOT que declara
   inicio no demuestra por sí solo integridad de Flash ni durabilidad.
9. Repetir diez reinicios en archivos separados; anotar arranque y consulta
   posterior de cada intento. Hasta ensayar consultas queda abierta esa parte
   de R1. Sesenta segundos no sustituyen los diez minutos de R8.

## 5. Siguientes ensayos

- **M04-A:** observar `g_app_can.ready`, `loopback`, métricas y
  `g_app_can_bench_command`. Usar comandos 1 (mapa), 2 (temperatura), 3 (RPM),
  4 (DTC), esperando fin de cada solicitud. Cambiar solo el control de banco
  con CPU detenida y continuar; esto no sirve para medir latencia continua.
  Para 1000 RPM se espera `04 41 0C 0F A0 00 00 00` en ID 0x7E8.
  La temperatura será la del divisor, no los 85 °C del ejemplo simulado.
  No usar comando 5 de borrado sin registrar previamente el estado persistente.
- **M02:** sustituir resistencias por NTC, comparar contra termómetro con
  tolerancia acordada; ensayar abierto, corto a GND y recuperación. Esperado:
  TV=0 ante entrada inválida, RPM continúa. No inyectar 5 V en PA0.
- **M06/M07:** con fuente controlada, probar 85/105 °C, confirmación 2–2,3 s,
  recuperación a ≤95 °C y conservación de P0217. Esperar confirmación durable
  antes de reset; ejecutar diez ciclos guardar/reset/consultar y
  borrar/reset/consultar. No recargar firmware entre ciclos ni borrar toda
  Flash: se perdería el diario. La respuesta OBD 44 depende de confirmación
  de persistencia; la guía antigua de borrado solo en RAM está desactualizada.
- **M04-B/M05:** identificar transceptores/tester y cerrar cableado; luego
  1000 tramas a 10/s por sentido y cien secuencias OBD con comparación de bytes.
  Loopback no acredita bus externo ni CAN FD.

## 6. Registro reutilizable por ensayo

Copiar esta ficha para cada escenario y adjuntar archivos originales.

| Campo | Registro |
|---|---|
| ID / módulo / requisito | Pendiente |
| Fecha/hora y operador | Pendiente |
| Placa, MCU, instrumentos y referencias | Pendiente |
| Commit, cambios locales, perfil, hash ELF | Pendiente |
| Alimentación, componentes medidos, foto del montaje | Pendiente |
| Entrada aplicada y procedimiento | Pendiente |
| Resultado esperado y tolerancia previa | Pendiente |
| Resultado realmente medido | **NO MEDIDO** |
| Archivo UART/CAN/foto/oscilograma | Pendiente |
| Tiempo, errores, descartes, mínimos heap/pila | **NO MEDIDO** |
| Conclusión / limitaciones / próxima acción | Pendiente de ensayo |

Usar «no medido» para una prueba no ejecutada, «no aplica» solo con motivo y
«falló» cuando la medición incumpla el criterio. No completar obtenido copiando
el valor esperado. Conservar también capturas fallidas y su diagnóstico.
