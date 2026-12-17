# OptiCraft Lite

Fork de [OptiCraft Heritage](https://github.com/erluza/OptiCraftHeritage) orientado a PC de bajos recursos. Es un juego nativo C/C++ y no requiere una aplicación auxiliar ni una JVM. En Windows x86 Legacy, Direct3D 9 de función fija es el renderer predeterminado; OpenGL sigue disponible como alternativa y el rasterizador por software es opcional.

**Estado: v0.13.7 en desarrollo.** La compilación y las pruebas automatizadas deben verificarse antes de considerar certificada una versión; la ejecución en hardware real también requiere validación.

## Perfiles gráficos y memoria

| Perfil | Secciones gráficas | Animaciones | Caché de geometría |
|---|---:|---|---:|
| Equilibrado | 405 | Sí | 12 MiB |
| Ligero | 245 | Sí | 6 MiB |
| Muy ligero | 125 | No | 3 MiB |
| Ultra ligero | 125 | No | 1 MiB |

Los presupuestos forman parte de las optimizaciones del renderer. La distancia de visión puede ajustarse independientemente entre 32, 48 y 64 bloques. Greedy meshing e interfaz nativa son opciones experimentales; no garantizan más FPS en todas las GPU. El modo Legacy también modifica aspectos de la simulación y la generación local: usa copias de los mundos al probar.

## Renderizador en PC

En Windows x86 Legacy, si `options.txt` no contiene una preferencia `renderBackend`, el juego selecciona D3D9. Para exigirlo al iniciar, usa `--d3d9 --require-d3d9`; si no puede inicializarse, el juego muestra un error en vez de cambiar de backend silenciosamente. `--gl` selecciona OpenGL y `--software` el rasterizador por CPU.

## Compilar y jugar

En Windows, con Git, Python, FFmpeg y MSYS2 MinGW32 (GCC, CMake, Ninja) ya instalados, ejecuta `BUILD-AND-PLAY.bat` desde la raíz. Para instalaciones existentes, consulta la [guía de compilación](README_LOW_SPEC.md). El juego se construye en `bin/gcc32-legacy-release/OptiCraft.exe`. Los recursos se generan localmente; no se distribuyen assets propietarios.
