# Compilar y ejecutar OptiCraft Lite

Guía vigente para v0.13.7. Todos los comandos se ejecutan desde la raíz del repositorio salvo indicación contraria.

## Compilación portable en Windows (sin Git instalado)

1. Descarga el [ZIP de la rama corregida](https://github.com/kbdfh98uv/opticraft-lite/archive/refs/heads/fix/critical-build-docs-backend.zip) desde GitHub. Inicia sesión en GitHub en el navegador si te lo solicita.
2. Extrae el ZIP completo en una carpeta.
3. Abre la carpeta extraída y ejecuta `BUILD-PORTABLE-WINDOWS.bat`. Para usar una unidad externa como espacio temporal, abre CMD desde esa carpeta y ejecuta:

```bat
BUILD-PORTABLE-WINDOWS.bat E:\OCBuild
```

No requiere Git instalado en Windows ni una clonación. PowerShell descarga y verifica el archivo oficial de MSYS2; Git (solo para restaurar dependencias fijadas), Python, MinGW32, CMake y Ninja se preparan dentro del área temporal. El proceso copia el código extraído a un staging temporal, compila con un trabajo simultáneo, ejecuta CTest y comprueba el inicio de los dos ejecutables. Al finalizar elimina herramientas, dependencias y archivos intermedios. Requiere Windows 10/11 de 64 bits, Internet y al menos 5 GB libres temporalmente en la unidad de trabajo. Si falla, conserva un log en esa carpeta.

El único resultado que deja en el repositorio es `dist/OptiCraft-LowSpec-windows-x86-no-assets.zip`. Es un paquete de compilación sin assets propietarios, no una instalación completa lista para jugar. La ejecución real en Windows todavía está pendiente de validación.

## 1. Herramientas

Reutiliza la instalación existente de Git para Windows, Python 3.9+, FFmpeg y MSYS2. En una terminal **MINGW32** de MSYS2, si faltan los paquetes:

```sh
pacman -S --needed mingw-w64-i686-gcc mingw-w64-i686-cmake mingw-w64-i686-ninja
```

En PowerShell:

```powershell
$env:Path = "C:\msys64\mingw32\bin;$env:Path"
g++ -dumpmachine
cmake --version
ninja --version
```

El compilador debe indicar `i686-w64-mingw32`. Ajusta la ruta si MSYS2 está instalado en otro lugar. No hace falta reinstalar herramientas que ya funcionan.

## 2. Primera instalación

```powershell
git clone https://github.com/kbdfh98uv/opticraft-lite.git
cd opticraft-lite
.\BUILD-AND-PLAY.bat
```

El repositorio privado necesita acceso autenticado. El BAT comprueba herramientas y pregunta antes de generar los recursos. No instala MSYS2 ni paquetes por su cuenta. `BUILD-LOW-SPEC.bat` es la alternativa si ya tienes recursos o solo quieres compilar.

Este fork no contiene gitlinks para las seis dependencias de build: `.gitmodules` conserva sus URLs, pero `git submodule update --init` no basta para recuperarlas. El restaurador `scripts/prepare_low_spec_deps.py` usa la revisión upstream `5692302d45474beafa0c0ed5428a8ef570c96508`, recupera zlib, SDL3, GLFW, OpenAL Soft, Mbed TLS (incluye framework) y stb, y comprueba las revisiones antes de exportarlas. `quirc` no forma parte del build PC de Lite y se eliminó su entrada obsoleta. Si las seis dependencias ya están completas, las deja intactas; rechaza instalaciones parciales. Los archivos vendorizados de GLAD se conservan. Para usar una copia upstream limpia y exacta con dependencias:

```powershell
.\BUILD-LOW-SPEC.bat "C:\ruta\checkout-original"
```

Los recursos legítimos se generan localmente con Python/FFmpeg e Internet (primera ejecución):

```powershell
py -3 build_assets_gui.py --cli --out salida --only assets.pak,newfeatures.pak
py -3 scripts/build_low_spec_proto.py
```

El generador original descarga y verifica recursos y overlays en su caché; consulta [la referencia upstream](docs/UPSTREAM.md) para las opciones. No publiques esos recursos.

## 3. Compilación manual y actualización

Para una instalación ya configurada, cerrar juego y launcher, respaldar ejecutables y mundos, conservar `external/`, `build/`, `bin/` y recursos. Desde un checkout Git, revisar `git status` y actualizar con `git pull --ff-only` si no hay cambios locales incompatibles. El script incremental reutiliza la selección de CMake, GCC x86 y Ninja del primer build (dos trabajos por defecto) y puede recompilar el checkout actualizado. El nombre anterior permanece como alias:

```powershell
.\RECOMPILAR.bat
```

Equivalente manual (también sirve tras preparar las dependencias):

```powershell
$env:Path = "C:\msys64\mingw32\bin;$env:Path"
py -3 scripts/build_low_spec_proto.py
cmake --preset gcc32-legacy-release "-DCMAKE_POLICY_VERSION_MINIMUM=3.5" "-DALSOFT_ENABLE_MODULES=OFF" "-DCMAKE_CXX_SCAN_FOR_MODULES=OFF" "-DCMAKE_CXX_MODULE_STD=OFF"
if ($LASTEXITCODE -eq 0) {
    cmake --build --preset gcc32-legacy-release --parallel 2
}
```

El preset ya contiene esas opciones y activa PC_LEGACY_BUILD. Los argumentos entre comillas evitan el problema observado con PowerShell y el valor 3.5. Desactivar los módulos de OpenAL evita el error de GCC 16.2.0 en std.cc/std.compat.cc con -Werror=undef. Si persiste una caché incompatible, repetir la configuración con `cmake --fresh` antes de `--preset`; no borrar dependencias ni mundos. Una advertencia de variable CMAKE_CXX_MODULE_STD sin utilizar no es fatal.

El flujo manual no empaqueta ni garantiza que se hayan copiado los recursos. `BUILD-LOW-SPEC.bat` copia los PAK y verifica el paquete. Si ya existe assets.pak o newfeatures.pak en bin, lo conserva en vez de sobrescribirlo con una copia antigua de salida/. Para sustituir un pack, copia el nuevo archivo explícitamente después de respaldar el anterior. Si faltan assets, produce `dist/OptiCraft-LowSpec-windows-x86-no-assets.zip` y sale con código 2. No es una distribución jugable. Con recursos locales, prepara el paquete y abre el launcher. La verificación es estructural, no una prueba de ejecución.

## 4. Arranque y diagnóstico

Objetivo Windows: ejecutables Win32 x86/SSE2 con Direct3D 9. En `gcc32-legacy-release`, D3D9 es el backend predeterminado cuando no hay una preferencia `renderBackend` guardada; el launcher además inicia con `--d3d9 --require-d3d9`. Si D3D9 no inicia con ese requisito, el juego termina con un error visible. Al ejecutar el EXE directamente sin ese requisito, puede caer a OpenGL; `--gl` y `--software` permiten elegir esos backends explícitamente. El build conserva OpenGL como alternativa y no es D3D9-only. No se ha certificado la ejecución de esta revisión en Windows ni en todos los controladores. MSYS2 y las dependencias actuales también limitan la compatibilidad con sistemas antiguos; los perfiles XP/98 se describen en la sección 6. Si un controlador rechaza el dispositivo D3D9 con antialiasing, se reintenta sin AA y con profundidad D16 cuando está soportada. El procesamiento de vértices por software no equivale al rasterizador completo por CPU.

En `bin/gcc32-legacy-release/` deben existir OptiCraft.exe, OptiCraftLauncher.exe, assets.pak y proto.pak (newfeatures.pak si está disponible). Inicia OptiCraftLauncher.exe. La interfaz contiene las pestañas **Inicio**, **Configuración** y **Acerca de**. En Inicio se selecciona un perfil local del launcher, se puede crear o quitar un nombre y se inicia el juego con JUGAR; Opciones abre Configuración. Estos nombres (por ejemplo, Franco) son locales al launcher y no son cuentas Microsoft ni perfiles del jugador. Se guardan en `launcher-users.txt` y `launcher-user-index.txt`, fuera de los archivos de cuenta y mundos.

En Configuración, Automático recomienda un perfil con RAM física y procesadores lógicos, y también se puede seleccionar Equilibrado, Ligero, Muy ligero o Ultra ligero manualmente. La selección automática se vuelve a calcular cada vez que se abre el launcher. Las preferencias manuales anteriores con índices 0–3 se conservan; Automático usa el valor interno 4. La detección no mide la GPU ni garantiza FPS. Distancia de visión permite usar el valor del perfil o elegir 32, 48 o 64 bloques independientemente de la resolución. Aumentarla puede reducir FPS y aumentar RAM; no modifica la ventana de retención de red. Ventana inicial: según perfil, 320×240, 480×272, 640×360, 800×450, 960×540 o 1280×720. Es el tamaño solicitado a la ventana, no un nuevo tope de framebuffer; los ports heredados conservan sus límites y 320×240 puede dificultar la lectura de la interfaz. Los ajustes avanzados son Interfaz nítida experimental, Fusión de caras (Greedy) experimental, captura de FPS/memoria CSV y Sin límite de FPS. Las dos funciones experimentales solo se habilitan para Muy ligero y Ultra ligero. El modo Rendimiento usa fpsLimit=0 del motor: elimina la espera específica del modo 40 FPS, pero no garantiza FPS ilimitados. La captura puede sobrescribir el CSV anterior: el launcher pide confirmación si ya existe.

JUGAR aplica la selección gráfica, guarda las preferencias, conserva opciones ajenas al perfil, crea `options.low-spec.bak` una sola vez y ejecuta el juego con Direct3D 9 obligatorio. La ventana del launcher se oculta durante la partida y se restaura al terminar, mostrando el código de salida. Acerca de contiene la información de la compilación y el acceso a la carpeta del juego. El fondo del launcher se incluye como recurso del ejecutable: no hace falta copiar un archivo de imagen separado.

Para probar D3D9 sin cargar un mundo, desde raíz:

```powershell
.\VERIFY-D3D9.bat
```

El diagnóstico realiza ocho Clear/Present en cada perfil; no certifica jugabilidad. También se puede iniciar directamente OptiCraft.exe desde su directorio con `--d3d9 --require-d3d9 --window-size 640x360`; eso no aplica todas las opciones de un perfil.

## 5. Compilación portable local en Windows

Para compilar la rama corregida en una PC Windows sin instalar Git, Python, CMake, Ninja o MinGW de forma permanente:

```bat
BUILD-PORTABLE-WINDOWS.bat
```

Para colocar **todo el trabajo temporal** en otra unidad (por ejemplo, un pendrive o disco externo con suficiente espacio):

```bat
BUILD-PORTABLE-WINDOWS.bat E:\OCBuild
```

Requiere Windows 10/11 de 64 bits, conexión a Internet y al menos 5 GB libres temporalmente en la unidad elegida. Ejecutar desde la carpeta raíz del ZIP completo de la rama `fix/critical-build-docs-backend`; no requiere una carpeta `.git` ni Git instalado en Windows. El script usa el PowerShell incluido en Windows, descarga el archivo autoextraíble oficial de MSYS2 y verifica su SHA-256 con el digest publicado por GitHub antes de ejecutarlo. MSYS2, Git, Python, MinGW32, CMake, Ninja, dependencias, fuentes de trabajo y compilación quedan confinados en una carpeta temporal.

Construye con un solo trabajo simultáneo, ejecuta CTest y las comprobaciones de inicio de ambos ejecutables. Al finalizar elimina el entorno temporal y conserva únicamente `dist/OptiCraft-LowSpec-windows-x86-no-assets.zip` en el repositorio. Si falla, conserva un log pequeño en la carpeta de trabajo para poder diagnosticarlo. No instala nada en Program Files, no escribe en el registro y no modifica el PATH permanente.

**El ZIP es un paquete de compilación, no una instalación lista para jugar:** incluye los ejecutables y `proto.pak`, pero no contiene `assets.pak` ni otros recursos propietarios. Hace falta disponer de los recursos de una copia legítima del juego para completar la instalación. El helper todavía debe ejecutarse en una PC Windows real antes de considerar certificada esta ruta.

## 6. GitHub Actions

[LowSpec Windows x86](https://github.com/kbdfh98uv/opticraft-lite/actions/workflows/low-spec-windows.yml) se ejecuta automáticamente en push a main y en pull requests hacia main cuando cambian fuentes o archivos de compilación relevantes; también admite Run workflow. Cancela ejecuciones antiguas del mismo ref para evitar trabajo duplicado; puede consumir minutos de Actions del repositorio privado. Restaura dependencias, compila, ejecuta CTest y comprueba carga de ambos EXE con --help y --self-test; produce un artefacto sin assets. No equivale a una prueba gráfica o de red. [LowSpec portable validation](https://github.com/kbdfh98uv/opticraft-lite/actions/workflows/low-spec-tests.yml) se ejecuta en push/PR o manualmente. Consultar los resultados de cada ejecución, no asumir que pasó.

## 7. Windows retro (experimental)

Consulta [plan y prueba de Windows antiguos](docs/WINDOWS_RETRO.md). El preset
`gcc32-retro-xp-probe` y `gcc32-retro-win98-probe` son **separados,
sin sonido, mandos, login Microsoft ni Discord, no certificados**. El de
Win98 añade la capa ANSI, solicita i686/x87 sin SSE/SSE2 y omite el launcher
moderno. No sustituyen la compilación principal. El nuevo
`BUILD-RETRO-NATIVE-SMOKE.bat` construye un diagnóstico Win32/GDI separado
del juego, sin GLFW. No requiere packs ni CMake.

## 8. Datos personales

El launcher conserva opciones ajenas al perfil, crea options.low-spec.bak una vez y no borra mundos, servers.dat ni accounts.nbt. Para restaurar opciones, cerrar el juego y copiar el respaldo sobre options.txt. Nunca subir accounts.json/accounts.nbt, tokens ni mundos personales. Los recursos descargados, archivos de compilación y paquetes locales no deben versionarse.
