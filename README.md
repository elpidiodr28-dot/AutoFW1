# AutoNode FW — código y pruebas

Firmware del banco Blue Pill STM32F103C8T6, con FreeRTOS, diagnóstico OBD-II sobre CAN clásico, DTC, persistencia en Flash y watchdog. El código de referencia de la entrega es el commit `90f41a7` ("Version Final", 29/11/2026). Esta organización conserva ese firmware.

## Dónde está cada cosa

| Contenido | Ubicación |
| --- | --- |
| Guía del repositorio en texto | [LEEME_REPOSITORIO.txt](LEEME_REPOSITORIO.txt) |
| Aplicación, tareas y diagnóstico | [App/](App/) |
| Plataforma STM32 y configuración FreeRTOS | [Core/](Core/) |
| Drivers propios y bibliotecas STM32 | [Drivers/](Drivers/) |
| FreeRTOS y CMSIS-RTOS | [Middlewares/](Middlewares/) |
| Escáner ESP32 y nodo simulado auxiliar | [codigoPlaca1/](codigoPlaca1/) · [codigoPlaca2/](codigoPlaca2/) |
| **Pruebas: procedimientos, resultados y evidencias** | **[Pruebas/README.md](Pruebas/README.md)** |
| Pruebas automáticas y dobles de periféricos | [tests/](tests/) |
| Compilación, OpenOCD y herramientas de banco | [tools/](tools/) |
| Configuración y compilación de la entrega | [LEEME_ENTREGA.txt](LEEME_ENTREGA.txt) |
| Alcance y resultados de cierre | [CHECKLIST_ENTREGA.md](CHECKLIST_ENTREGA.md) · [Insumos del informe](docs/INSUMOS_INFORME_FINAL.md) |
| Fuentes del informe | [docs/informe-overleaf/](docs/informe-overleaf/) |

## Código para entregar

El repositorio conserva el código y su historial. El ZIP para el profesor contiene las fuentes, bibliotecas incluidas, proyecto CubeIDE, herramientas y pruebas automáticas, junto con una guía de compilación y un manifiesto SHA-256. Se genera desde la raíz con Python 3 y Git:

```powershell
python tools/preparar_entrega.py
```

El resultado queda en `entrega/`, una carpeta local ignorada por Git. No incluye documentos personales, informes, evidencias de banco, cachés ni compilaciones anteriores. Los resultados de los ensayos se consultan en la sección [Pruebas](Pruebas/README.md). La revisión y los hashes exactos del contenido quedan registrados dentro del ZIP.

## Documentos locales

`Documentos Ale/` contiene referencias, presentaciones y material personal. `docs/superpowers/` conserva notas internas de planificación. Ambas carpetas permanecen en la computadora de trabajo y están excluidas del seguimiento de Git; no se descargan al clonar este repositorio. Las citas a esos documentos se identifican como referencias locales. El registro OBD-II usado como evidencia se conserva públicamente en [docs/evidence/registro-obd2-mac.txt](docs/evidence/registro-obd2-mac.txt).

## Cómo leer los resultados

Las guías históricas describen la versión y el montaje de cada etapa. Para el cierre de la entrega, comenzar por [Pruebas](Pruebas/README.md) y el [checklist](CHECKLIST_ENTREGA.md). Una prueba de escritorio no acredita un ensayo físico, y un procedimiento descrito no implica que se haya ejecutado. Las limitaciones y campañas pendientes se conservan en los registros.
