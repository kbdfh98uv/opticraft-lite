# OptiCraft Heritage — LowSpec 0.8.0 (desarrollo)

Ver [LOW_SPEC_0.8.0.md](LOW_SPEC_0.8.0.md) para optimización de reconstrucción del terreno y actualización incremental.

Ver [LOW_SPEC_0.7.0.md](LOW_SPEC_0.7.0.md) para BUILD-AND-PLAY.bat, diagnóstico D3D9, captura y reporte de rendimiento, y matriz de aceptación física.

Ver [LOW_SPEC_0.6.0.md](LOW_SPEC_0.6.0.md) para geometría indexada, greedy, GUI nativa y construcción automática.

See [LOW_SPEC_0.5.0.md](LOW_SPEC_0.5.0.md) for render caps, protocol pack and dependency restoration.

See [LOW_SPEC_0.4.0.md](LOW_SPEC_0.4.0.md) for compact textures, dynamic uploads and validation.

See [LOW_SPEC_0.3.0.md](LOW_SPEC_0.3.0.md) for terrain and D3D9 changes.

See [LOW_SPEC_0.2.0.md](LOW_SPEC_0.2.0.md) for the new D3D9 optimizations and validation.
Fork experimental de la fuente suministrada. Objetivo: Windows x86/SSE2, Direct3D 9 nativo, sin JVM, Electron ni navegador para el launcher. Los perfiles son inspirados en PS2 y PSP; no representan una emulación ni una certificación en dichas consolas.

## Cambios

- `gcc32-legacy-release` habilita ahora `PC_LEGACY_BUILD`, antes desactivado en el preset. Reutiliza el pipeline fijo D3D9 y las optimizaciones del perfil Legacy original.
- Launcher Win32 independiente (`tools/low-spec-launcher`), cuatro perfiles, persistencia del último perfil y botón JUGAR. Oculta su ventana hasta que termine el juego. Exige D3D9 y ajusta el tamaño inicial del framebuffer mediante la ventana. No instala ni descarga el juego, no solicita contraseñas.
- Aplica opciones de renderizado conservando las restantes líneas de `options.txt`, incluidas teclas, nombre y servidor. Guarda `options.low-spec.bak` una vez; para restaurar, cierra el juego y copia ese archivo sobre `options.txt`. No borra mundos, `servers.dat` ni `accounts.nbt`.
- Nueva cuadrícula horizontal variable en Legacy (5x5 / 7x7 / 9x9); cinco secciones verticales, como antes. No reduce la ventana de retención de chunks de red ni altera la implementación del protocolo. El espacio de IDs de display lists sigue reservado para el máximo.
- `--require-d3d9` convierte un fallo de inicialización en error explícito, en lugar de cambiar silenciosamente a OpenGL. `--window-size WxH` configura la ventana inicial. El tamaño real puede variar por escalado del escritorio o redimensionamiento; desde 0.5.0 los perfiles PS2 y PSP también limitan la resolución de todo el framebuffer aunque se amplíe la ventana. Por defecto la interfaz se escala junto al mundo. Desde 0.6.0, PS2 y PSP ofrecen GUI nativa y greedy meshing como dos opciones experimentales independientes, desactivadas inicialmente.

| Perfil | Ventana | Distancia de visión | Secciones del renderizador | Animaciones |
|---|---:|---:|---:|---|
| Equilibrado | 960x540 | 64 bloques | 405 | Sí |
| PC antigua | 640x360 | 48 bloques | 245 | Sí |
| PS2 | 640x360 | 32 bloques | 125 | No |
| PSP extremo | 480x272 | 32 bloques | 125 | No |

Todos usan AA desactivado, iluminación dinámica desactivada, texturas conectadas desactivadas y límite existente de 40 FPS. En PSP extremo la GUI podría ser demasiado pequeña; se puede ampliar la ventana o elegir PS2. El perfil Legacy original limita también partículas, sombras, generación y parte de la simulación local (incluye cambios en IA, ticks y generación de terreno). Los mundos nuevos no tienen garantizada una generación idéntica a la versión estándar. Utiliza una copia de tus mundos durante las pruebas. La opción de simulación de clima se mantiene activa; los perfiles reducen la visibilidad de lluvia mediante `ofRain`.

## Compilar en Windows

**Vía guiada:** después de instalar herramientas, ejecuta `BUILD-AND-PLAY.bat`. Pide confirmación para generar recursos si faltan.

1. Instala Git para Windows, Python 3 y MSYS2. En su terminal MINGW32 ejecuta `pacman -S --needed mingw-w64-i686-gcc mingw-w64-i686-cmake mingw-w64-i686-ninja`. El wrapper reconoce `C:\msys64\mingw32\bin`.
2. Ejecuta `BUILD-LOW-SPEC.bat` desde la raíz. Intenta recuperar los seis submódulos faltantes del repositorio original en la revisión exacta `5692302d45474beafa0c0ed5428a8ef570c96508`. Requiere Internet. Alternativamente, pasa como argumento la ruta de un checkout limpio de esa revisión con submódulos inicializados. No sobrescribe instalaciones parciales.
3. El script genera `proto.pak`, compila los dos EXE x86 y verifica el paquete. Si faltan recursos, genera `dist/OptiCraft-LowSpec-windows-x86-no-assets.zip` y devuelve código 2: no es jugable todavía.
4. Genera tus recursos con la herramienta original: `py -3 build_assets_gui.py --cli --out .\salida` (consulta README.md para Python/FFmpeg y recursos legítimos requeridos). Ejecuta de nuevo el BAT o copia `assets.pak` y, si existe, `newfeatures.pak` junto a los EXE. No se redistribuyen recursos propietarios.
5. Ejecuta `OptiCraftLauncher.exe` en `bin/gcc32-legacy-release/`. No uses el launcher con el juego ya abierto. También puedes ejecutar `OptiCraft.exe --d3d9 --require-d3d9 --window-size 640x360` directamente (sin aplicar automáticamente un perfil).

El workflow manual `.github/workflows/low-spec-windows.yml` permite construir un paquete sin recursos propietarios en GitHub Actions. Está preparado, pero no se ha ejecutado en esta revisión.

El launcher se puede compilar solo con `cmake -S tools/low-spec-launcher -B build/launcher -G Ninja -DCMAKE_BUILD_TYPE=Release` y `cmake --build build/launcher`. En Windows requiere el compilador; en Linux solo se generan las pruebas portables. La CI x86 existente se ha actualizado para empaquetar los dos EXE de Legacy, pero no se ha ejecutado.

## Online

Se conserva la implementación original de multijugador, el adaptador de protocolos, los servidores guardados y el login Microsoft. En el juego, abre Player Settings para autenticar una cuenta propia y Multiplayer para elegir el servidor. La compatibilidad con servidores modernos depende de las limitaciones del adaptador original; no es un cliente universal. No se modificó ni se probó el acceso real a Microsoft o un servidor remoto.

## Verificación realizada

- Pruebas portables de los cuatro perfiles, preservación de opciones ajenas y aplicación idempotente.
- Pruebas de cuadrícula Legacy y conservación de radios de caché (5) y descarga (6).
- Pruebas originales LauncherAccountsTests y ProtocolTranslator189Tests, ejecutadas por separado en Linux: ALL PASS.
- La configuración del juego completo se intentó y falló por submódulos ausentes y bibliotecas/headers de OpenGL no instalados en el entorno Linux. Tampoco hay compilador MinGW32. Por tanto no existe EXE de juego ni launcher validado, no se verificó D3D9 en hardware y no hay cifras medidas de FPS, RAM o estabilidad online.

## Certificación pendiente

Compilar en Windows, comprobar D3D9 real, interfaz y mundo en todos los perfiles, verificar greedy y GUI nativa por separado, conexiones LAN y autenticación online, regresiones de mundos, límites de chunks y rendimiento medido en Atom/GMA. Los objetivos de 30 FPS y 512 MB no son resultados certificados. Véase LOW_SPEC_0.6.0.md.
