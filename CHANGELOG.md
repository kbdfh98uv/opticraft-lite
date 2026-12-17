# Historial de cambios

Cambios acumulados de OptiCraft Lite. Los informes individuales previos permanecen en el historial Git; las instrucciones vigentes están en [compilación](README_LOW_SPEC.md), [arquitectura](docs/ARCHITECTURE.md) y [validación](docs/VALIDATION.md).

## 0.13.7 — selección D3D9 predeterminada y validación previa a merge

- Windows x86 Legacy selecciona D3D9 por defecto cuando no existe una preferencia guardada. Los builds PC que no soportan D3D9 conservan OpenGL como valor predeterminado.
- Launcher: nombres genéricos Equilibrado, Ligero, Muy ligero y Ultra ligero; se conservan las cuatro configuraciones, sus índices guardados y la compatibilidad de preferencias. README y arquitectura quedan sincronizados, y CTest comprueba nombres y parámetros.
- Launcher: Automático pasa a ser el modo predeterminado para instalaciones nuevas y elige dinámicamente uno de los cuatro perfiles mediante RAM física y procesadores lógicos. Las preferencias antiguas con índices 0–3 siguen siendo perfiles manuales; se elimina el botón redundante Usar sugerido.
- Interfaz principal rediseñada con páginas Inicio, Configuración y Acerca de; selector de nombres locales con alta/baja, botón Jugar y acceso rápido a Opciones.
- Fondo forestal empaquetado en el ejecutable mediante recurso RCDATA, sin imagen suelta en la instalación. Barra de título propia, pestañas, controles e interruptores dibujados con Win32/GDI/GDI+.
- CMake incorpora el recurso de imagen y enlaza GDI+, AlphaBlend y OLE. La compilación Windows de esta versión queda pendiente de los workflows de CI.
- Añadidas pruebas CTest para verificar la selección predeterminada y la normalización de una petición D3D9 en perfiles Legacy y Standard.
- La CI Windows x86 se ejecuta también en pull requests hacia main.
- Eliminada la referencia obsoleta al submódulo quirc, que no es utilizado ni restaurado por el build PC de Lite.
- Documentados el orden de selección del backend y el estado fallido de la CI anterior, sin atribuir causas no observadas.
- Añadido `BUILD-PORTABLE-WINDOWS.bat`: prepara MSYS2 en un área temporal, verifica el SHA-256 del archivo oficial, compila Windows x86 con un solo trabajo, ejecuta CTest y comprobaciones de inicio, y elimina los intermediarios al terminar. La ruta aún necesita una ejecución en Windows real; no se declara compilación certificada.
- Corregida la versión del manifiesto del empaquetador para que identifique los paquetes como v0.13.7.
- El helper portable ahora admite directamente el ZIP de la rama: no necesita `.git` ni Git instalado en Windows, y prepara el staging fuera de la carpeta extraída. Git se usa únicamente dentro del MSYS2 temporal para restaurar dependencias.

## 0.13.6 — diagnóstico nativo y reducción de dependencias retro

- XP/98: excluye Mbed TLS, CA bundle compilado y Discord IPC del perfil experimental; el transporte de juego de red no se elimina y la edición normal conserva las integraciones.
- Win98: solicita i686/x87 sin SSE/SSE2 en los flags C/C++ y en la compilación del juego. El wrapper ya no reemplaza estos flags por SSE2. No garantiza la ISA del CRT o de bibliotecas precompiladas; sigue requiriendo toolchain compatible.
- Nuevo diagnóstico C Win32 ANSI/GDI independiente de GLFW y del juego: ventana, patrón de prueba, eventos, redimensionado, salida por temporizador y códigos de error. Seis escenarios host simulados pasan Release y ASan/UBSan; no se ha ejecutado ni compilado el PE real.
- Auditor PE32: cierre recursivo de imports directos y condicionales, resolución de exports reenviados por nombre/ordinal, detección de ciclos y DLL de paquete opcionales. Seis suites sintéticas pasan. No equivale a validar un cargador real.
- Prueba de servicios opcionales retro: no TLS/Discord incluso con ID configurado. Sin medición de FPS ni certificación de Windows.

## 0.13.5 — preparación específica de XP y Windows 98 SE (experimental)

- Nuevo perfil Win98 x86: rutas ANSI, operaciones de archivos/directorios Win32 antiguas, detección de memoria con APIs opcionales y carga de Direct3D 9 bajo demanda. No se requiere PSAPI ni d3d9.dll como imports directos desde nuestro backend retro.
- El backend ANSI evita sobrescribir destinos en MoveFileA, rechaza rutas no representables y no devuelve listados parciales. Corregida una fuga de handle en la implementación Unicode y una de objetos File en mkdirs.
- Pruebas host del backend real con Win32 simulado y de selección de estadísticas de memoria. No se ha compilado ni ejecutado el EXE retro. GLFW, CRT, otras dependencias y el requisito SSE2 siguen siendo barreras especialmente para Win98.

## 0.13.4 — primera base de Windows retro (experimental)

- Preset XP x86 separado, excluye SDL3 y OpenAL Soft del grafo de compilación; conserva teclado/ratón, pierde mandos y sonido deliberadamente. Ahorra el worker de música y su ring, y no registra metadatos de audio.
- Audita imports PE32 por nombre/ordinal, incluidos delay imports, y puede compararlos con DLL x86 de una instalación de referencia legítima.
- Pruebas dirigidas del backend real silenciado y de entrada sin SDL; auditor probado con PE sintéticos. Sin compilación ni ejecución real de XP; Windows 95/98 y 3.1 siguen requiriendo un port distinto.

## 0.13.3 — recuperación D3D9 y compilación Windows

- Prueba de creación HAL con parámetros independientes: si el driver rechaza AA o el formato de profundidad preferido, se intenta sin AA y con D16 compatible. Prioridad al procesamiento de vértices por hardware; no se repiten flags de hardware en GPU sin HW T&L.
- Evita reiniciar el dispositivo perdido con un framebuffer de tamaño cero y conserva parámetros de reset ante modificaciones del driver.
- Mallas: lectura segura de vértices incluso sin alineación; elimina la comprobación de LineLoop por vértice en geometría normal. Convierte una sola vez cada vértice de un LineLoop y copia los extremos compartidos.
- Reutiliza las herramientas nativas en RECOMPILAR, conserva packs ya instalados en BUILD-LOW-SPEC y sincroniza etiqueta del launcher/manifiesto.
- Validación dirigida del backend mediante mocks y políticas portables; no equivale a compilar ni ejecutar en Windows. Sin medición nueva de FPS.

## 0.13.2 — alineación 2D y robustez del muestreo

- Compensa medio píxel en proyecciones ortográficas D3D9 para alinear la rasterización 2D con OpenGL; conserva perspectiva y profundidad.
- Invalida la proyección al cambiar el viewport, incluido el framebuffer de GUI nativa.
- Sincroniza filtros al editar una textura enlazada simultáneamente en dos etapas y reintenta errores de muestreo.
- Pruebas locales: proyección (49 tamaños) y backend de texturas pasan Release y ASan/UBSan; contexto D3D9 mock pasa Release. No hay nueva captura Windows.

## 0.13.1 — corrección de estados de muestreo D3D9

- Guarda los filtros y direcciones por textura y los restaura al cambiar de textura, también para tiles repetibles. Evita que una fuente herede el filtrado del panorama. Prueba mock de alternancia añadida; validación visual Windows pendiente.

## 0.13.0 — visibilidad, interfaz y correcciones de arranque

- Visibilidad Legacy: una única tabla de opacidad/visita, eliminando un acceso por vecino; 2.696 comparaciones exactas, incluidas opacidades no binarias. Microbenchmark Release local: mediana 570,248 → 305,062 ms (46,5% menos tiempo; 21.568 cálculos por ejecución).
- Launcher: colores nativos de Windows, versión visible, botón Abrir carpeta, errores de arranque y códigos de salida, protección contra fallo del monitor y fallo al guardar preferencias.
- CI PSP: restauración de dependencias fijadas y detección del gestor apk/apt-get en la imagen del SDK; pendiente de compilar.
- Prueba dirigida de visibilidad aprobada en Release y ASan/UBSan. Sin nueva medición de FPS ni compilación Win32 local.

## 0.12.0 — ventana configurable y búsqueda de texturas

- Launcher: seis tamaños de ventana más valor de perfil; conserva preferencias anteriores, distribuye controles en una ventana de menor altura y restaura ajustes de perfil con Usar sugerido.
- D3D9 greedy: índice directo de 256 IDs para el atlas activo, con invalidación al borrar y limpiar texturas. Desvinculación fallida al borrar una textura se reintenta mediante la caché de estado.
- Windows x86: CI automática filtrada por rutas y cancelación de ejecuciones antiguas; continúa generando paquetes sin assets. Corregida la ruta del script PSP en CI y su raíz de fuentes; port aún sin certificar.
- Pruebas dirigidas: 2/2 Release y 2/2 ASan/UBSan; 1.792 configuraciones y pruebas mock de múltiples atlas, límite de 256 tiles, borrado, reintento y recreación. Sin nueva prueba física.

## 0.11.0 — distancia personalizada y copia de texturas

- Launcher: selección de distancia de visión independiente (según perfil, 32, 48 o 64 bloques), con persistencia compatible con preferencias anteriores y resumen efectivo.
- Usar sugerido vuelve a la distancia del perfil; no cambia las ventanas de caché y descarga de chunks.
- D3D9 greedy: copia por filas para tiles de 16 píxeles de ancho en BGRA32 y precálculo de columnas para otros tamaños y ARGB4444; se conserva nearest-neighbour, pitch y formato.
- Pruebas dirigidas de preferencias, copia y backend D3D9 simulado: 3/3 Release y ASan/UBSan; 256 configuraciones y 324 casos diferenciales. La CI completa de v0.10 terminó correctamente en Release y sanitizadores.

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
