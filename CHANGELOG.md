# Historial de cambios

Cambios acumulados de OptiCraft Lite. Los informes individuales previos permanecen en el historial Git; las instrucciones vigentes están en [compilación](README_LOW_SPEC.md), [arquitectura](docs/ARCHITECTURE.md) y [validación](docs/VALIDATION.md).

## 0.10.0 — recomendación de hardware y compactación

- Launcher: muestra RAM y procesadores lógicos, botón de perfil sugerido conservador, confirmación antes de sobrescribir telemetría y evita escrituras de opciones idénticas.
- Self-test del launcher verifica preferencias y recomendación en vez de devolver éxito incondicionalmente.
- Greedy experimental: compacta caras supervivientes en bloques contiguos, conserva orden y bytes y no redimensiona si no se elimina ninguna.
- Recompilación incremental con nombre estable RECOMPILAR.bat; alias anterior conservado.
- 2/2 pruebas locales dirigidas a los cambios; 1.200 comparaciones adicionales de compactación. Sin nueva medición física.

## 0.9.0 — launcher y estado D3D9

- Launcher OptiCraft Lite: conserva las cuatro casillas y el perfil entre arranques, con lectura compatible del archivo anterior.
- Modo Rendimiento opcional (fpsLimit=0); 40 FPS sigue siendo el ajuste inicial.
- Evita desvinculaciones de textura redundantes y reintenta una vinculación fallida, sin marcar éxito cuando falla el driver.
- Flood fill Legacy: vecinos comprobados directamente sin construir dos arrays temporales por celda. 12/12 pruebas portables; mejora temporal frente a 0.8 dentro de la variación de las mediciones. Sin nueva prueba física.

## 0.8.0 — terreno y visibilidad

- Oclusión CPU con semillas fronterizas, terminación temprana y cola sin inicialización redundante.
- Greedy: selección previa de materiales y caja de recorrido ajustada; pruebas diferenciales contra v0.7.
- Preset MinGW32 conserva política CMake 3.5 y módulos C++ desactivados, corrección de compilación observada con GCC 16.2.
- Recompilación incremental sin reinstalar dependencias.

## 0.7.0 — diagnóstico y telemetría

- BUILD-AND-PLAY, diagnóstico --d3d9-smoke, VERIFY-D3D9 y captura FPS/frametimes/memoria.
- Reporte temporal, comprobaciones PE32 e imports, hashes y CI Windows sin recursos propietarios.
- Ejecución Windows posterior registrada por el usuario; no certificación de hardware mínimo u online.

## 0.6.0 — geometría y resolución independiente

- Geometría compacta indexada, cuatro vértices por cara.
- Greedy meshing e interfaz nativa experimentales, independientes y opt-in.
- Restauración automática de dependencias desde revisión upstream exacta y workflow Windows manual.

## 0.5.0 — resolución y protocolos

- Límite de framebuffer PS2/PSP, cursor coherente, menos resets.
- Restauración offline de dependencias verificadas; generación de proto.pak (27 tablas).
- Empaquetado local con comprobaciones básicas y distinción de paquete sin recursos.

## 0.4.0 — texturas y streaming

- Atlas de 16 bits selectivos con fallback de 32 bits, gestión segura de estados y actualizaciones.
- Conversión directa de mallas dinámicas, caché de píxeles Legacy acotada.
- Preflight y CI portable.

## 0.3.0 — almacenamiento del terreno

- Planos nibble uniformes compactos sin cambiar formatos de guardado o red.
- Conversión directa de mallas retenidas y menos cálculos de normales.

## 0.2.0 — backend D3D9

- Ring dinámico NOOVERWRITE/DISCARD, límites de hardware, cache por perfil, invalidación y reset seguro.

## 0.1.0 — base LowSpec

- Launcher Win32, cuatro perfiles, D3D9 obligatorio, ventana inicial, cuadrícula gráfica variable.
- Preset Legacy x86/SSE2, conservación de opciones ajenas, pruebas iniciales de perfiles.
