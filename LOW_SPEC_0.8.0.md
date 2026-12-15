# LowSpec 0.8.0 — reconstrucción de terreno

Base: v0.7.0. La captura de usuario registra un mundo survival nuevo según su descripción; el CSV no distingue menús, carga y gameplay. Entre 12 y 25 s: 513 presentaciones correctas, 39.495 FPS, p99 27.477 ms, máximo muestreado de 91.758 MiB de working set. El perfil configura un límite de 40 FPS; el FPS global no mide rendimiento de un mundo de forma aislada.

- Oclusión CPU: visita únicamente celdas fronterizas como semillas; una componente de aire conectada a las seis caras demuestra visibilidad completa y permite detener la búsqueda. Cola sin inicialización redundante, todas sus entradas se escriben antes de leer. Matriz de visibilidad idéntica a v0.7.0.
- Greedy: descarta texturas cuya cantidad de caras elegibles no permite alcanzar el ahorro mínimo, antes de ordenar; limita el recorrido de la cuadrícula a la caja de las caras presentes. Resultado byte a byte idéntico en los casos diferenciales. Continúa siendo experimental.
- Preset GCC32 Legacy: conserva las opciones CMake que permitieron configurar correctamente en Windows (política 3.5 y módulos C++ desactivados).
- No se cambian perfiles, resolución, distancia, mundo, formatos, red, autenticación ni límite de FPS. La simulación Legacy anterior sigue teniendo sus propias diferencias respecto a la edición normal.

## Validación

Linux Release: 12/12 CTest. 4.800 comparaciones greedy (240 mallas × 5 umbrales × 4 límites de materiales), 1.348 casos de visibilidad (aleatorios y estructurados). Referencia: código 0.7.0, incluido solo en los tests. Microbenchmarks locales de una ejecución Release: greedy 194.487 → 173.814 ms (4.800 planes, 240 muestras × 20); visibilidad 727.015 → 343.806 ms (10.784 cálculos, 1.348 muestras × 8). No equivalen a FPS ni a tiempos por chunk en Windows. No se recompiló el juego Windows aquí. Online sin nueva prueba.

## Actualizar una instalación ya compilada

Cerrar juego/launcher, guardar copia de los EXE y de los mundos. Extraer el ZIP de actualización en la raíz de la v0.7.0, conservar las carpetas external, build, bin y los recursos. Ejecutar RECOMPILAR-0.8.0.bat desde PowerShell. El script no reinstala herramientas ni ejecuta el restaurador de dependencias. Reutiliza la caché de CMake y Ninja. Si hay cambios de configuración, Ninja puede reconstruir otros archivos. El kit completo sigue disponible para instalaciones nuevas. Comparar con el mismo mundo/recorrido y captura (calentamiento 60 s, registro 120 s), con greedy tanto habilitado como deshabilitado.

Sanitizadores: compilación completada, primeras 9 pruebas superadas; la ejecución completa excedió el límite de tiempo de esta sesión. No se certifica 12/12 bajo sanitizadores.
