# Depuracion de Blue Pill

Ambas opciones usan el mismo debugger: **AutoFW1 BluePill GDB**, con
`Debug/AutoFW1.elf` y build **Debug**, conectado a `localhost:3333`.
Ejecutar solamente un servidor OpenOCD a la vez.

## STLink Negro

- External Tools: **AutoFW1 STLink Negro**.
- OpenOCD incluido en CubeIDE; transporte `dapdirect_swd`, 1000 kHz.
- Configuracion: `tools/openocd-bluepill.cfg`.
- Conexion, carga y depuracion comprobadas en la placa.

## STLink Azul

- External Tools: **AutoFW1 STLink Azul**.
- xPack OpenOCD 0.12.0-3 portable, con sus propios scripts.
- Transporte `hla_swd`, 100 kHz.
- Configuracion: `tools/openocd-bluepill-azul.cfg`.
- CPUTAPID configurado en `0x2ba01477`, el identificador SWD observado
  en esta placa con ambos programadores.
- Conexion, carga y depuracion comprobadas en la placa: parada al inicio,
  reanudacion con F8 y pausa durante la ejecucion de FreeRTOS.

La distribucion se obtiene de la publicacion oficial:
https://github.com/xpack-dev-tools/openocd-xpack/releases/tag/v0.12.0-3

Los binarios estan en `tools/.local/` y no se versionan. En otra copia del
repositorio se instalan desde PowerShell con:

```powershell
powershell.exe -NoProfile -ExecutionPolicy Bypass -File tools/install-openocd-azul.ps1
```

El instalador comprueba el SHA256 del archivo descargado. Para verificar la
configuracion sin conectar a la placa:

```powershell
powershell.exe -NoProfile -ExecutionPolicy Bypass -File tools/start-openocd-azul.ps1 -CheckConfig
```

## Cambiar de programador

1. Terminar la sesion de GDB y detener la consola del servidor OpenOCD anterior.
2. Conectar el programador elegido directamente al USB y a la Blue Pill,
   con BOOT0 en 0.
3. Refrescar el proyecto en CubeIDE con F5 si las entradas nuevas no aparecen.
4. Ejecutar su entrada en Run > External Tools. Si no aparece en el menu,
   buscarla en External Tools Configurations > Programs.
5. Esperar `Listening on port 3333 for gdb connections`.
6. Iniciar AutoFW1 BluePill GDB.
