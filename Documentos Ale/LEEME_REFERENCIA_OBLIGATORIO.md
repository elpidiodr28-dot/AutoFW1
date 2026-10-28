# Copia de referencia del obligatorio

Archivo: `AlarmaIncendioSimulada_referencia_2026-10-28.zip`.
Fecha de copia: 28/10/2026.
Repositorio de origen: `Obligatorio-1-Embebidos`.
Commit HEAD al copiar: `9b2418381939cc4bb2db40e6a51d65983bc471b5`.

Es una copia de los archivos locales de `AlarmaIncendioSimulada` despues del pull; incluye cualquier cambio local presente, no solamente el commit. Contiene fuentes, middleware, configuracion CubeIDE (`.project`, `.cproject`, `.settings`), IOC, linker, configuracion Wokwi, documentacion y pruebas.

Se excluyeron carpetas generadas y locales: `.git`, `Debug`, `Release`, `build`, `build-arm`, `.metadata`, `.cubeide-workspace` y `__pycache__`. Es necesario recompilar antes de simular; los informes historicos pueden referirse a binarios que no se incluyen.

## Usar en otra PC

1. Llevar este ZIP a la otra PC, o agregarlo al repositorio, hacer commit y push y descargarlo alli. Guardarlo localmente no lo sincroniza automaticamente.
2. Extraer el ZIP. En STM32CubeIDE usar **File > Import > General > Existing Projects into Workspace** y seleccionar la carpeta extraida.
3. Instalar las herramientas y paquetes STM32 que solicite el proyecto, compilar y abrir esa carpeta en VS Code con Wokwi. Revisar rutas locales de herramientas si fuera necesario.

Esta copia es una referencia del obligatorio Nucleo-C031C6; no reemplaza el firmware Blue Pill de AutoFW1 ni implementa aun las tareas nuevas de temperatura y RPM.

## Verificacion de la copia

- Archivos incluidos: 254.
- Integridad ZIP comprobada y contenido de cada archivo comparado con el origen mediante SHA-256.
- `.project` y `.cproject` presentes y XML legible.
- SHA-256 del ZIP: `76e4ff99ca3045f4d02e1ec93f6267c9c318a80f72efd3e86788286f1247b7e3`.
- No se compilo ni ejecuto esta copia durante el empaquetado.
