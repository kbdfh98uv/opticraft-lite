# OptiCraft Lite

Fork de [OptiCraft Heritage](https://github.com/erluza/OptiCraftHeritage) orientado a PC de bajos recursos. Motor nativo C/C++ y launcher Win32 ligero. En Windows x86 Legacy, Direct3D 9 de función fija es el renderer predeterminado; OpenGL sigue disponible como alternativa y el rasterizador por software es opcional. No necesita JVM para ejecutarse.

**Estado: v0.13.7 en desarrollo.** Las últimas ejecuciones registradas para v0.13.6 (Windows y validación portable) terminaron en fallo. Esta corrección añade pruebas automatizadas de selección de backend y habilita la CI Windows en pull requests; aún debe pasar CI y probarse en hardware real.

## Perfiles

| Perfil | Ventana inicial | Visión (bloques) | Secciones gráficas | Animaciones | Caché de geometría |
|---|---:|---:|---:|---|---:|
| Equilibrado | 960×540 | 64 | 405 | Sí | 12 MiB |
| PC antigua | 640×360 | 48 | 245 | Sí | 6 MiB |
| PS2 | 640×360 | 32 | 125 | No | 3 MiB |
| PSP extremo | 480×272 | 32 | 125 | No | 1 MiB |

PS2 y PSP son nombres de perfiles de PC, no emuladores. Los cuatro perfiles usan el modo de 40 FPS por defecto; el launcher permite elegir el modo Rendimiento del motor sin esa espera específica, desactivan AA y luz dinámica. El launcher muestra una sugerencia conservadora basada en RAM física y procesadores lógicos, sin medir la GPU. La distancia de visión se puede ajustar independientemente entre 32, 48 y 64 bloques (la tabla indica los valores de perfil por defecto). La ventana inicial también admite tamaños independientes de 320×240 a 1280×720; no cambia los topes internos de PS2/PSP. Greedy meshing e interfaz nativa son opciones experimentales independientes en los perfiles extremos. El modo Legacy original también modifica aspectos de la simulación y generación local: usar copias de los mundos al probar.

## Renderizador en PC

En Windows x86 Legacy, si `options.txt` no contiene una preferencia `renderBackend`, el juego selecciona D3D9. El launcher fuerza `--d3d9 --require-d3d9`: si Direct3D 9 no puede inicializarse, muestra un error en lugar de cambiar de backend silenciosamente. Al ejecutar el EXE directamente, puede utilizarse OpenGL como fallback si no se solicita `--require-d3d9`. `--gl` selecciona OpenGL y `--software` el rasterizador por CPU.

## Compilar y jugar

En Windows, con Git, Python, FFmpeg y MSYS2 MinGW32 (GCC, CMake, Ninja) ya instalados, ejecutar `BUILD-AND-PLAY.bat` desde la raíz. Para instalaciones existentes, consultar la actualización incremental en la [guía de compilación](README_LOW_SPEC.md). El juego y el launcher se construyen en `bin/gcc32-legacy-release/`. Los recursos se generan localmente; no se distribuyen assets propietarios.

El multijugador y la autenticación Microsoft del upstream se conservan. Su funcionamiento real con servidores y cuentas todavía requiere verificación; no se promete compatibilidad universal.

## Documentación

- [Compilación, instalación y actualización](README_LOW_SPEC.md)
- [Arquitectura y optimizaciones](docs/ARCHITECTURE.md)
- [Validación, rendimiento y próximos objetivos](docs/VALIDATION.md)
- [Historial de cambios](CHANGELOG.md)
- [Documentación original de Heritage](docs/UPSTREAM.md), referencia histórica para consolas, recursos y protocolos; las instrucciones específicas de Lite prevalecen.

## Objetivos de hardware (no certificados)

Windows x86, SSE2, Intel Atom N270 / GMA 950, equipo con 512 MB de RAM y 30 FPS sostenidos. No se garantiza compatibilidad con XP/7 ni esos requisitos hasta realizar pruebas físicas. Las optimizaciones se medirán con recorridos reproducibles, no con FPS de menú.

## Licencia

Conservar los avisos del proyecto original y de terceros: [LICENSE](LICENSE). Proyecto independiente, no afiliado a Mojang ni Microsoft. No subir mundos, cuentas, tokens, cachés de assets ni paquetes de recursos propietarios al repositorio.
