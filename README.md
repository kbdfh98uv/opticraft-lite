# OptiCraft Lite

Fork de [OptiCraft Heritage](https://github.com/erluza/OptiCraftHeritage) orientado exclusivamente a PCs de bajos recursos con Windows o Linux. Es un juego nativo C/C++ y no requiere una aplicación auxiliar ni una JVM. En Windows x86 Legacy, Direct3D 9 de función fija es el renderer predeterminado; OpenGL sigue disponible como alternativa y el rasterizador por software es opcional.

**Versión de referencia:** se conserva la versión `1.2.5` heredada de OptiCraft Heritage. Este fork no mantiene una numeración de versiones propia. La compilación y las pruebas automatizadas deben verificarse antes de considerar certificada una revisión; la ejecución en hardware real también requiere validación.

## Presupuestos gráficos D3D9

El motor permite seleccionar cuatro niveles de memoria con la variable de entorno `OPTICRAFT_D3D9_PROFILE` (valores `0` a `3`). Cada nivel ajusta los buffers y la caché de geometría. Los niveles 2 y 3 también limitan el área interna de renderizado a 640×360 y 480×272, respectivamente; no cambian el tamaño de la ventana. Sin la variable, se conserva el tamaño nativo y se usa el presupuesto predeterminado.

| Nivel | Buffer dinámico | Caché | Lote máx. | Entradas de caché |
|---:|---:|---:|---:|---:|
| 0 | 512 KiB | 12 MiB | 3 MiB | 12 |
| 1 | 256 KiB | 6 MiB | 2 MiB | 8 |
| 2 | 128 KiB | 3 MiB | 1 MiB | 6 |
| 3 | 128 KiB | 1 MiB | 512 KiB | 4 |

Greedy meshing y el renderizado de interfaz nativa son opciones experimentales independientes; no garantizan más FPS en todas las GPU. El modo Legacy también modifica aspectos de la simulación y la generación local: usa copias de los mundos al probar.

## Renderizador en PC

En Windows x86 Legacy, si `options.txt` no contiene una preferencia `renderBackend`, el juego selecciona D3D9. Para exigirlo al iniciar, usa `--d3d9 --require-d3d9`; si no puede inicializarse, el juego muestra un error en vez de cambiar de backend silenciosamente. `--gl` selecciona OpenGL y `--software` el rasterizador por CPU.

## Compilar

### Windows

Con Git, Python, FFmpeg y MSYS2 MinGW32 (GCC, CMake, Ninja) instalados, ejecuta `BUILD-AND-PLAY.bat` desde la raíz. La guía de [compilación](README_LOW_SPEC.md) incluye el modo portable, actualización y diagnóstico. El perfil Legacy genera `bin/gcc32-legacy-release/OptiCraft.exe`.

### Linux

Instala CMake, Ninja, GCC/G++, OpenGL y las dependencias X11/ALSA de GLFW. Desde la raíz:

```sh
python3 scripts/build_low_spec_proto.py
cmake --preset linux-release
cmake --build --preset linux-release --parallel 2
```

El ejecutable queda en `bin/Release/OptiCraft`. Para compilar el perfil Legacy de 32 bits se requiere GCC multilib y bibliotecas de sistema de 32 bits; consulta `linux32-legacy-release` en `CMakePresets.json`.

Las optimizaciones preservadas y sus límites están descritos en [Arquitectura y optimizaciones PC](docs/ARCHITECTURE.md). Los recursos se generan localmente; no se distribuyen assets propietarios.
