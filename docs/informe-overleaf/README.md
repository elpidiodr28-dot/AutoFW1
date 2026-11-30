# AutoNode FW en Overleaf

Subí el archivo `AutoNode-FW-Overleaf-Esqueleto.zip` en **New Project → Upload Project**. El archivo principal es `main.tex` y el compilador es **pdfLaTeX**. La carátula conserva los integrantes y docentes del anteproyecto. Los capítulos están en `Capitulos/` y el proyecto contiene sus figuras y anexos.

## Cómo continuar la redacción

Trabajar capítulo por capítulo sobre el mismo proyecto permite mantener los nombres, las referencias cruzadas y la explicación de cada prueba. Antes de ampliar una sección, revisar qué versión del firmware y qué montaje respaldan la afirmación. Usar una captura o un extracto breve en el capítulo y remitir al anexo para la evidencia completa. El informe de FireGuard sirve de referencia por su redacción directa, su nivel de detalle y la forma de introducir las figuras después de presentar el problema.

## Esquema para una versión de unas 50 páginas

La distribución cuenta la carátula, el índice, las referencias y los anexos. Es una guía editorial. La extensión de cada capítulo depende del material disponible.

| Sección | Páginas | Qué desarrollar |
| --- | ---: | --- |
| Carátula, resumen e índice | 4 | Mantener la carátula y agregar, al terminar, un resumen de la necesidad, el alcance y el principal resultado. |
| Introducción | 2 | Presentar Automotive Lab y explicar con el ejemplo de sobretemperatura por qué se necesita un nodo reproducible. |
| Objetivos y alcance | 3 | Mantener el objetivo general y los ocho objetivos específicos. Usar la tabla de cumplimiento y explicar el cambio de alcance de CAN FD. |
| Arquitectura del sistema | 7 | Ampliar la comparación entre plataformas, el mapa de interfaces y los apartados de señales, comunicaciones, ISO-TP, OBD-II, DTC, persistencia, UART y supervisión. Incorporar un diagrama del borrado y sus confirmaciones si ayuda a explicar el recorrido. |
| Tareas y coordinación en FreeRTOS | 4 | Desarrollar las prioridades, los períodos, las colas y el acceso a periféricos. Usar el ajuste de sondeo CAN como ejemplo de la interacción entre prioridades y tiempos de espera. |
| Proceso de desarrollo e integración | 5 | Reconstruir los hitos desde la puesta en marcha de Blue Pill hasta el banco integrado. Completar las contribuciones efectivas, las revisiones cruzadas y los ajustes al reparto inicial. |
| Pruebas y resultados | 9 | Describir medio, versión, entrada, condición de aceptación y resultado. Mostrar una evidencia representativa de CAN/NTC, PWM, DTC/Flash, UART y watchdog. Incorporar resultados de escritorio y los límites de alcance de cada ensayo. |
| Conclusiones y trabajo futuro | 2 | Volver al objetivo general y explicar qué pudo demostrarse con el banco. Relacionar el trabajo futuro con las campañas abiertas y con AutoNode HW. |
| Referencias | 1 | Registrar fuentes técnicas y documentos del equipo usados en el texto. |
| Anexos | 13 | Reunir entregables, matriz R1–R10, configuraciones, diagramas eléctricos, tramas, registros y capturas. |
| **Total orientativo** | **50** | |

## Fuentes de trabajo en el repositorio

- **Objetivos y criterios.** El anteproyecto, §§1.4–1.5, 3.2–3.5, 5.1–5.2 y 6.3. El cuadro R1–R10 está en las páginas impresas 17–18. Usar el §4.3 como propuesta original de roles. Anteproyecto (referencia local: `Documentos Ale/Anteproyecto.pdf`)
- **Introducción y presentación.** El guion aporta el contexto, la necesidad y el recorrido conceptual. La presentación describe un punto anterior a los ensayos físicos de cierre. Guion de estudio (referencia local: `Documentos Ale/AutoNode_FW_Guion_de_estudio.pdf`) · Presentación (referencia local: `Documentos Ale/AutoNode_FW_presentacion_20_min_con_CAN.pdf`)
- **Arquitectura y tareas.** Contrastar los nombres, prioridades e interfaces con el código y con la configuración del perfil ensayado. El plan modular, el informe de avance y las guías registran decisiones de etapas anteriores. [Código de aplicación](../../App/Src/app.c) · [Configuración FreeRTOS](../../Core/Inc/FreeRTOSConfig.h) · [Plan modular](../PLAN_MODULAR_ANTEPROYECTO.md) · [Informe de avance](../INFORME_AVANCE_ANTEPROYECTO.md) · [Guía de retoma](../GUIA_RETOMA_BANCO.md)
- **Pruebas y resultados.** El checklist y los insumos consolidados sirven de índice hacia los ensayos, las guías individuales y los registros. El registro Mac respalda los vectores y el borrado con CAN y Flash simulados. El anexo CAN registra los PIDs de la imagen independiente. El ciclo de Flash en placa tiene observación por UART y borrado desde el depurador. [Checklist](../../CHECKLIST_ENTREGA.md) · [Insumos](../INSUMOS_INFORME_FINAL.md) · [Registro OBD-II en Mac](Recursos/registro-obd2-mac.txt) · [Evidencia CAN](Recursos/evidencia-can.pdf) · [Evidencia Flash](Recursos/evidencia-dtc-flash.pdf) · [Watchdog](../../Pruebas/procedimientos/PRUEBAS_WATCHDOG.md)
- **Puesta en marcha y simulación.** Las guías de depuración y Wokwi permiten reconstruir las dificultades iniciales y explicar por qué los resultados de escritorio se complementaron con un banco físico. [Depuración Blue Pill](../../DEBUG_BLUEPILL.md) · [Ensayo Wokwi](../../Pruebas/evidencias/2026-10-28-wokwi.md)

## Antes de cerrar el informe

- Confirmar con el equipo quién implementó, ensayó y revisó cada módulo. Registrar los trabajos compartidos y cualquier cambio respecto de los roles del anteproyecto. Hay un comentario en la sección de organización para incorporar esa información.
- Incorporar el resultado de la integración sobre AutoNode HW si se documenta. Registrar el modelo y montaje utilizado, la imagen cargada, el arranque y el tráfico obtenido. Actualizar objetivos, resultados y matriz de aceptación con el alcance del ensayo.
- Agregar la captura de osciloscopio CAN cuando se disponga de una toma con canales y escalas identificados. La página 3 del anexo fuente está reservada para ella. Al actualizar el archivo, incluir esa página en el comando `includepdf` de `Apendices/04-evidencias.tex`.
- Completar cada registro de prueba con fecha, versión o perfil, montaje, entradas, resultado esperado, resultado obtenido y conclusión. Las pruebas no realizadas permanecen abiertas en el anexo de aceptación.
