# OptiCraft Lite

Fork de [OptiCraft Heritage](https://github.com/erluza/OptiCraftHeritage) orientado a PC de bajos recursos. Motor nativo C/C++ y launcher Win32 ligero. En Windows x86 Legacy, Direct3D 9 de función fija es el renderer predeterminado; OpenGL sigue disponible como alternativa y el rasterizador por software es opcional. No necesita JVM para ejecutarse.

**Estado: v0.13.7 en desarrollo.** Las últimas ejecuciones registradas para v0.13.6 (Windows y validación portable) terminaron en fallo. Esta corrección añade pruebas automatizadas de selección de backend y habilita la CI Windows en pull requests; aún debe pasar CI y probarse en hardware real.

## Launcher

La ventana principal se organiza en **Inicio**, **Configuración** y **Acerca de**. Inicio tiene un selector de perfiles locales del launcher (por defecto, Franco), con alta y baja de nombres, y el botón Jugar. Configuración contiene el modo gráfico Automático y los cuatro perfiles manuales, además de distancia, tamaño de ventana y opciones avanzadas. Acerca de muestra la información de la compilación y permite abrir la carpeta del juego. Los perfiles locales de esta ventana no son cuentas Microsoft ni perfiles de jugador; se guardan por separado y no eliminan mundos ni credenciales.

La interfaz usa una imagen de bosque integrada como recurso del ejecutable; no hace falta distribuir una imagen de fondo suelta. La ventana nativa Win32 usa GDI/GDI+ y controles dibujados por el launcher.

## Perfiles gráficos manuales

| Perfil | Ventana inicial | Visión (bloques) | Secciones gráficas | Animaciones | Caché de geometría |
|---|---:|---:|---:|---|---:|
| Equilibrado | 960×540 | 64 | 405 | Sí | 12 MiB |
| Ligero | 640×360 | 48 | 245 | Sí | 6 MiB |
| Muy ligero | 640×360 | 32 | 125 | No | 3 MiB |
| Ultra ligero | 480×272 | 32 | 125 | No | 1 MiB |

Por defecto, el launcher usa el modo **Automático**: al iniciarse elige uno de estos cuatro perfiles según la RAM física y los procesadores lógicos detectados. La recomendación se vuelve a calcular al abrir el launcher; no mide la GPU ni garantiza FPS. Los cuatro nombres de la tabla son opciones manuales. Sus ajustes base mantienen el modo de 40 FPS, desactivan AA y luz dinámica. La distancia de visión se puede ajustar independientemente entre 32, 48 y 64 bloques (la tabla indica los valores de perfil por defecto). La ventana inicial también admite tamaños independientes de 320×240 a 1280×720; no cambia los topes internos de los ports heredados. Greedy meshing e interfaz nativa son opciones experimentales independientes en los perfiles extremos. El modo Legacy original también modifica aspectos de la simulación y generación local: usar copias de los mundos al probar.

## Renderizador en PC

En Windows x86 Legacy, si `options.txt` no contiene una preferencia `renderBackend`, el juego selecciona D3D9. El launcher fuerza `--d3d9 --require-d3d9`: si Direct3D 9 no puede inicializarse, muestra un error en lugar de cambiar de backend silenciosamente. Al ejecutar el EXE directamente, puede utilizarse OpenGL como fallback si no se solicita `--require-d3d9`. `--gl` selecciona OpenGL y `--software` el rasterizador por CPU.

## Compilar y jugar

En Windows, con Git, Python, FFmpeg y MSYS2 MinGW32 (GCC, CMake, Ninja) ya instalados, ejecutar `BUILD-AND-PLAY.bat` desde la raíz. Para instalaciones existentes, consultar la actualización incremental en la [guía de compilación](README_LOW_SPEC.md). El juego y el launcher se construyen en `bin/gcc32-legacy-release/`. Los recursos se generan localmente; no se distribuyen assets propietarios.
