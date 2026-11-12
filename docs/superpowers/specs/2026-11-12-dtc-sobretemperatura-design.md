# Gestión de sobretemperatura y DTC en Blue Pill

Fecha: 12/11/2026. Estado: aprobado por el usuario e implementado; pruebas de software y compilación ARM verificadas. Ensayos físicos pendientes. Ver [evidencia](../../evidence/2026-11-12-dtc.md).

## Objetivo y alcance

Incorporar al firmware Blue Pill la detección de sobretemperatura y el estado de un DTC, siguiendo §§2.3, 3.3 y 5.2/R5 del anteproyecto entregado (`E-275258-0.pdf`, idéntico a `Documentos Ale/Anteproyecto.pdf`). Es el primer incremento de la implementación solicitada. El usuario confirmó continuar sobre la Blue Pill actual.

El incremento debe producir código ejecutable, pruebas automatizadas y un procedimiento reproducible de observación. No permite declarar aprobados R4, R5, R6 o R10 en su totalidad: diagnóstico externo y persistencia se incorporarán después.

## Enfoques

1. **Módulo C de DTC y una tarea propietaria en el firmware actual.** Permite probar tiempos, estados y borrado en escritorio y consumir las mediciones existentes. Recomendado para avanzar en Blue Pill y reutilizar la lógica al migrar.
2. **Desarrollar primero comunicaciones y hacer depender la detección del tráfico.** Retrasa una función ya especificada y podría vincular indebidamente la confirmación a la cantidad de consultas. Descartado para este incremento.
3. **Migrar antes a STM32G491.** Requiere una plataforma distinta; no corresponde a la elección actual del usuario.

La implementación mantiene C, HAL STM32F1 y FreeRTOS. No incorpora dependencias externas ni cambia los pines existentes.

## Reglas del modelo

- Temperatura en décimas de grado Celsius. Parámetros iniciales: activación por encima de `1000`, retorno a normal en `950` o menos, confirmación `2000 ms`.
- Estados separados: confirmación pendiente, condición activa y DTC almacenado en RAM. Al arrancar, los tres están desactivados.
- Una primera muestra válida por encima del umbral inicia la confirmación. Una muestra posterior por encima del umbral confirma si transcurrieron al menos 2000 ms continuos.
- Antes de la confirmación, una temperatura de 1000 o menos cancela el intento. Una lectura inválida o vencida también lo cancela: no permite acreditar continuidad de sobretemperatura.
- Tras confirmar, la condición activa permanece hasta una muestra válida de 950 o menos. Las lecturas inválidas no demuestran recuperación y conservan la condición activa.
- Una vez confirmada la falla, el DTC queda almacenado en RAM aunque la temperatura vuelva a normal.
- El borrado limpia el DTC y reinicia la confirmación. Si la temperatura sigue alta, necesita otro intervalo completo de 2000 ms para volver a almacenarlo; no reaparece de inmediato a partir de la condición activa anterior.
- La condición física activa y el registro almacenado siguen siendo conceptos separados al borrar. Una condición activa solo retorna a normal mediante una muestra válida de 950 o menos.
- Se utilizan restas modulares de `uint32_t` para tolerar el desbordamiento del tiempo. Los intervalos configurados deben ser menores que media vuelta del contador.
- Una misma muestra no se procesa como nueva repetidamente. La antigüedad se evalúa además del indicador de validez. Propuesta técnica: antigüedad máxima de 300 ms para esta etapa, configurable y documentada como decisión del banco.
- Un intervalo entre muestras mayor que esa antigüedad máxima rompe la confirmación continua, incluso si la siguiente muestra llega válida y alta.
- El modelo no asigna todavía una codificación OBD-II al DTC; esta se fijará junto con los formatos del servicio de diagnóstico.

## Integración FreeRTOS

La tarea `diagnostico`, de prioridad Idle+2 y espera máxima de 100 ms, será la única propietaria del modelo. Obtendrá una copia mediante `app_get_signals()` y evaluará la antigüedad de la muestra.

Una cola acotada por copia recibirá solicitudes de borrado desde otras tareas. La API indicará si aceptó la solicitud; aceptación no equivaldrá a finalización ni a persistencia. No se llamará a estas funciones desde una ISR o desde GDB con el scheduler detenido.

Se publicará una instantánea coherente con condición activa, DTC almacenado, confirmación pendiente y contador de cambios. Habrá una API de consulta y variables de observación en el depurador. Las secciones críticas se limitarán a copiar el estado.

La tarea enviará eventos de transición a la cola de registro existente, sin espera. El logger emitirá eventos con tipo y tiempo para confirmación, retorno a normal y borrado. Se preservarán los registros actuales de señales y salud; los descartes seguirán contándose.

Se comprobarán el resultado de creación de la tarea y su cola, el uso total reservado y el margen de pila. No se reutilizará como evidencia de recursos la medición de una versión anterior. El tamaño final de la reserva se justificará con compilación y observación; los márgenes dinámicos quedarán pendientes si no se ejecuta placa.

## Archivos previstos

- `App/Inc/dtc.h` y `App/Src/dtc.c`: modelo puro sin dependencia de HAL o FreeRTOS.
- `App/Inc/app.h` y `App/Src/app.c`: tarea propietaria, solicitud de borrado, consulta coherente y eventos UART.
- `tests/test_dtc.c`: secuencias temporales y de errores con tiempo controlado.
- `tests/run.ps1` y `tests/run.sh`: incorporación de las nuevas pruebas a la regresión.
- `PRUEBAS_DTC.md`: instrucciones y límites de los ensayos.
- `docs/evidence/2026-11-12-dtc.md`: resultados efectivamente obtenidos y pendientes.

Si separar la integración en un archivo dedicado evita sobrecargar `app.c`, se hará manteniendo estas responsabilidades y APIs explícitas. Los cambios de configuración necesarios se limitarán a este incremento.

## Verificación necesaria

1. Normal a 85 °C: no hay confirmación ni DTC.
2. Temperatura exactamente a 100 °C: no inicia confirmación; 105 °C sí la inicia.
3. Exposición de 1999 ms: no confirma; a 2000 ms, con muestras continuas válidas, confirma. No se usa cantidad de consultas como reloj.
4. Descenso o invalidez antes del vencimiento: cancela y exige un nuevo intervalo completo.
5. Histéresis: tras confirmar, 96 °C conserva la condición activa; 95 °C la normaliza y conserva el DTC.
6. Borrado en condición normal: elimina el DTC en RAM; borrado en condición alta: nueva detección solo tras 2000 ms de evidencia continua nueva.
7. Lecturas repetidas, vencidas, saltos temporales y desbordamiento `uint32_t`: comportamiento según las reglas anteriores.
8. Regresión completa de pruebas C y Python y compilación ARM del perfil físico, si las herramientas disponibles lo permiten.
9. Procedimiento de banco con temperatura simulada controlable, UART y snapshots, distinguiendo resultados de escritorio y resultados de placa.

La prueba de reinicio conservando DTC corresponde al incremento de persistencia. En esta etapa el registro se pierde al reiniciar, y debe quedar expresamente documentado.

## Secuencia posterior

Después de este incremento: transporte/diagnóstico y CAN clásico; persistencia con integridad y confirmación; supervisor/watchdog; integración y ensayos de carga. Se conservará el diagnóstico independiente del tipo de controlador CAN para facilitar el port a la plataforma final. CAN FD requiere implementación y validación en hardware compatible y continúa siendo parte del alcance esencial final.
