# Prueba CAN entre la Blue Pill y el ESP32 escáner

El ESP32 Placa 1 conserva `codigoPlaca1/codigoPlaca1.ino`. El segundo MCP2515 + TJA1050 se conecta a la Blue Pill por SPI. Los dos módulos usan cristal de 8 MHz y CAN clásico a 125 kbit/s. La Blue Pill usa una imagen de banco independiente con valores simulados para confirmar el intercambio físico. El firmware AutoFW1 completo conserva su controlador bxCAN.

Para compilar Placa 1, instalar **mcp_can 1.5.1 de Cory Fowler** desde el Gestor de bibliotecas de Arduino IDE. Esta biblioteca aporta `mcp_can.h`. [Proyecto de la biblioteca](https://github.com/coryjfowler/MCP_CAN_lib).

## Conexiones

[Diagrama eléctrico del montaje verificado](../evidencias/2026-11-28-diagrama-can-montaje-verificado.png) · [Variantes con adaptación de niveles](../evidencias/2026-11-28-diagrama-electrico-can-bluepill-esp32.png).

Con las placas apagadas, unir CAN_H con CAN_H, CAN_L con CAN_L y GND común. Colocar J1 en ambos módulos y comprobar aproximadamente 60 Ω entre H y L con el bus apagado. Alimentar cada módulo MCP2515 + TJA1050 con la fuente de 5 V utilizada en el banco.

| Blue Pill | Segundo módulo | Dirección |
| --- | --- | --- |
| PB12 | CS | Hacia el módulo |
| PB13 | SCK | Hacia el módulo |
| PB15 | SI (MOSI) | Hacia el módulo |
| PB14 | SO (MISO) | Hacia la Blue Pill |
| GND | GND | Tierra común |

Dejar `INT` libre. El montaje que funcionó conectó los cuatro pares de la tabla directamente, con PB14 como entrada SPI. Se validó esa combinación de placas y módulos en banco. Las variantes para adaptar los niveles son:

- **Con adaptador:** usar un adaptador de niveles 3,3 V ↔ 5 V apto para SPI. Pasar CS, SCK y MOSI en dirección hacia el módulo y MISO hacia la Blue Pill. Cargar `BluePill-MCP2515-adaptador.elf`.
- **Con resistencias:** si la placa usa pines PB12–PB15 tolerantes a 5 V como los del STM32F103C8, colocar una resistencia de **4,7 kΩ individual de CS, SCK y SI a +5 V**, y conectar SO a PB14 en modo entrada flotante. Cargar **`BluePill-MCP2515-pullups.elf`**, que configura las tres salidas en drenador abierto. Alimentar la Blue Pill antes de activar los 5 V del módulo y cortar los 5 V antes de apagar la Blue Pill. Confirmar que es la imagen de drenador abierto antes de conectar o alimentar el módulo. [Pinout de ST](https://www.st.com/resource/en/datasheet/stm32f103c8.pdf).

## Carga y prueba

1. Los ELF quedan en `build/mcp2515-bank/`. Para regenerarlos, ejecutar `powershell -NoProfile -ExecutionPolicy Bypass -File tools/build-mcp2515-bank.ps1` y repetir agregando `-PullUps` para la variante con resistencias.
2. En STM32CubeIDE duplicar la configuración GDB de la Blue Pill. En **Main** seleccionar el ELF de banco. En **Startup** activar **Load image** y **Load symbols**, usando el ejecutable seleccionado en Main. Usar programación por sectores y evitar el borrado masivo. El linker deja el diario de persistencia de AutoFW1 en una región separada.
3. Iniciar OpenOCD con el ST-Link y la configuración duplicada. Con ambos nodos y módulos alimentados, pulsar **F8** si GDB se detuvo en `main`. Si los 5 V del módulo se conectaron después de que la Blue Pill empezó a ejecutar, reiniciar la Blue Pill para inicializar el MCP2515 con el módulo ya alimentado. Abrir el Monitor Serie del **ESP32 escáner** a 115200 baudios y enviar `STATUS`.
4. Guardar la captura con las consultas `0x7E0` y las respuestas `0x7E8`, más una foto del cableado. Se esperan **85 °C** y **1000 RPM**. Conservar el ELF de AutoFW1 para volver a cargarlo cuando termine la prueba.

| Consulta | Respuesta esperada de 0x7E8 |
| --- | --- |
| TEMP | `03 41 05 7D 00 00 00 00` |
| RPM | `04 41 0C 0F A0 00 00 00` |

Si el escáner muestra error o timeout, revisar alimentación y los cuatro pines SPI. Como comprobación, pausar la Blue Pill y leer `bank_status` en el depurador. `1` indica que no se pudo confirmar la respuesta SPI al reinicio del MCP2515, `2` que falló la configuración o el paso a modo normal, y `3` que el módulo quedó listo. Para `bank_status=2`, leer también `bank_failed_register` (dirección del registro que falló) y `bank_readback` (valor observado).
