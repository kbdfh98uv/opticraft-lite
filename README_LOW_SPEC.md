# Compilar y ejecutar OptiCraft Lite

Guía de compilación y ejecución. Todos los comandos se ejecutan desde la raíz del repositorio salvo indicación contraria.

## Compilación portable en Windows (sin Git instalado)

1. Descarga el [ZIP de `main`](https://github.com/kbdfh98uv/opticraft-lite/archive/refs/heads/main.zip) desde GitHub.
2. Extrae el ZIP completo en una carpeta.
3. Abre CMD desde la carpeta extraída y ejecuta:

```bat
BUILD-PORTABLE-WINDOWS.bat
```

Para colocar el workspace temporal en otra unidad (por ejemplo, un pendrive o disco externo), pasa la ruta como argumento:

```bat
BUILD-PORTABLE-WINDOWS.bat E:\OCBuild
```

Si no pasas una ruta, el script usa `OPTICRAFT_BUILD_TEMP` cuando está definida; de lo contrario, usa `%TEMP%\OptiCraftPortableBuild`.

Requiere Windows 10/11 de 64 bits, conexión a Internet y al menos 5 GB libres temporalmente en la unidad del workspace. No requiere Git instalado en Windows, una carpeta `.git` ni una clonación. Usa Windows PowerShell, incluido en Windows 10/11.

El script descarga el archivo autoextraíble oficial de MSYS2 y verifica su SHA-256 con el digest publicado por GitHub antes de ejecutarlo. Dentro del workspace temporal instala MSYS2, Git (solo para restaurar las dependencias fijadas), Python, MinGW32, CMake y Ninja. Copia el código extraído a un área temporal, restaura las revisiones de dependencias fijadas y configura `gcc32-pentium3-release`.

Compila con un solo trabajo simultáneo, ejecuta CTest y lanza `OptiCraft.exe --help` como comprobación por línea de comandos. Esto no prueba el arranque gráfico, una partida ni la compatibilidad con todos los controladores.

Al finalizar elimina MSYS2, las dependencias y los archivos intermedios. Conserva en el repositorio `dist/OptiCraft-LowSpec-pentium3-windows-x86-no-assets.zip`. No instala nada en Program Files, no escribe en el registro ni modifica el PATH permanente. Si falla, conserva un log en el workspace para diagnosticar el error; si termina correctamente, elimina ese log.

El ZIP contiene `OptiCraft.exe`, `proto.pak` y el manifiesto de build, además de los archivos de documentación que añade el empaquetador. No incluye `assets.pak`, `newfeatures.pak` ni los recursos propietarios del juego. Es un paquete de compilación, no una instalación lista para jugar: para completar la instalación hacen falta recursos de una copia legítima del juego. La ejecución gráfica en una PC Windows real todavía está pendiente de validación.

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
git clone --recurse-submodules https://github.com/kbdfh98uv/opticraft-lite.git
cd opticraft-lite
.\BUILD-AND-PLAY.bat
```

El BAT comprueba las herramientas y pregunta antes de generar los recursos. No instala MSYS2 ni paquetes por su cuenta. `BUILD-LOW-SPEC.bat` es la alternativa si ya tienes recursos o solo quieres compilar.

El clon normal debe usar `--recurse-submodules` para inicializar las seis dependencias fijadas en `.gitmodules`: zlib, stb, Mbed TLS (incluye su submódulo `framework`), GLFW, OpenAL Soft y SDL3. El flujo low-spec de Windows no descarga submódulos durante el checkout: `scripts/prepare_low_spec_deps.py` recupera esas seis dependencias desde la revisión upstream `5692302d45474beafa0c0ed5428a8ef570c96508`. Esto también se aplica al ZIP portable, que no trae el contenido de los submódulos. Las dependencias completas se dejan intactas; las instalaciones parciales se rechazan. `external/glad` permanece vendorizado en el repositorio. El proyecto se centra en Windows y Linux de PC. Para usar una copia upstream limpia y exacta con dependencias:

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

Para una instalación ya configurada, cerrar el juego, respaldar ejecutables y mundos, conservar `external/`, `build/`, `bin/` y recursos. Desde un checkout Git, revisar `git status` y actualizar con `git pull --ff-only` si no hay cambios locales incompatibles. El script incremental reutiliza la selección de CMake, GCC x86 y Ninja del primer build (dos trabajos por defecto) y puede recompilar el checkout actualizado. El nombre anterior permanece como alias:

```powershell
.\RECOMPILAR.bat
```

Equivalente manual (también sirve tras preparar las dependencias):

```powershell
$env:Path = "C:\msys64\mingw32\bin;$env:Path"
py -3 scripts/build_low_spec_proto.py
cmake --preset gcc32-pentium3-release "-DCMAKE_POLICY_VERSION_MINIMUM=3.5" "-DALSOFT_ENABLE_MODULES=OFF" "-DCMAKE_CXX_SCAN_FOR_MODULES=OFF" "-DCMAKE_CXX_MODULE_STD=OFF"
if ($LASTEXITCODE -eq 0) {
    cmake --build --preset gcc32-pentium3-release --parallel 1
}
```

El preset ya contiene esas opciones y activa PC_LEGACY_BUILD. Los argumentos entre comillas evitan el problema observado con PowerShell y el valor 3.5. Desactivar los módulos de OpenAL evita el error de GCC 16.2.0 en std.cc/std.compat.cc con -Werror=undef. Si persiste una caché incompatible, repetir la configuración con `cmake --fresh` antes de `--preset`; no borrar dependencias ni mundos. Una advertencia de variable CMAKE_CXX_MODULE_STD sin utilizar no es fatal.

El flujo manual no empaqueta ni garantiza que se hayan copiado los recursos. `BUILD-LOW-SPEC.bat` copia los PAK y verifica el paquete. Si ya existe assets.pak o newfeatures.pak en bin, lo conserva en vez de sobrescribirlo con una copia antigua de salida/. Para sustituir un pack, copia el nuevo archivo explícitamente después de respaldar el anterior. Si faltan assets, produce `dist/OptiCraft-LowSpec-pentium3-windows-x86-no-assets.zip` y sale con código 2. No es una distribución jugable. Con recursos locales, prepara el paquete y ejecuta OptiCraft.exe. La verificación es estructural, no una prueba de ejecución.

## 4. Arranque y diagnóstico

Objetivo Windows de bajo consumo: ejecutables Win32 x86/Pentium III con SSE1 (sin SSE2) y Direct3D 9. En `gcc32-pentium3-release`, D3D9 es el backend predeterminado cuando no hay una preferencia `renderBackend` guardada; puedes exigir D3D9 al iniciar con `--d3d9 --require-d3d9`. Si D3D9 no inicia con ese requisito, el juego termina con un error visible. Al ejecutar el EXE directamente sin ese requisito, puede caer a OpenGL; `--gl` y `--software` permiten elegir esos backends explícitamente. El build conserva OpenGL como alternativa y no es D3D9-only. No se ha certificado la ejecución de esta revisión en Windows ni en todos los controladores. MSYS2 y las dependencias actuales también limitan la compatibilidad con sistemas antiguos; los perfiles XP/98 se describen en la sección 7. Si un controlador rechaza el dispositivo D3D9 con antialiasing, se reintenta sin AA y con profundidad D16 cuando está soportada. El procesamiento de vértices por software no equivale al rasterizador completo por CPU.


En `bin/gcc32-pentium3-release/` deben existir `OptiCraft.exe`, `assets.pak` y `proto.pak` (y `newfeatures.pak` si está disponible). Ejecuta `OptiCraft.exe` directamente. Los recursos y mundos existentes se conservan.

Para probar D3D9 sin cargar un mundo, desde raíz:

```powershell
.\VERIFY-D3D9.bat
```

El diagnóstico realiza ocho Clear/Present en cada perfil; no certifica jugabilidad. También se puede iniciar directamente OptiCraft.exe desde su directorio con `--d3d9 --require-d3d9 --window-size 640x360`; eso no aplica todas las opciones de un perfil.

## 5. GitHub Actions

[LowSpec Windows x86](https://github.com/kbdfh98uv/opticraft-lite/actions/workflows/low-spec-windows.yml) se ejecuta automáticamente en push a main y en pull requests hacia main cuando cambian fuentes o archivos de compilación relevantes; también admite Run workflow. Cancela ejecuciones antiguas del mismo ref para evitar trabajo duplicado; puede consumir minutos de Actions del repositorio. Restaura dependencias, compila, ejecuta CTest y comprueba la carga del juego con --help; produce un artefacto sin assets. No equivale a una prueba gráfica o de red. [LowSpec portable validation](https://github.com/kbdfh98uv/opticraft-lite/actions/workflows/low-spec-tests.yml) se ejecuta en push/PR o manualmente. Consultar los resultados de cada ejecución, no asumir que pasó.

## 6. Linux x86 Legacy

El preset `linux32-legacy-release` configura el perfil PC Legacy para sistemas Linux x86 de 32 bits. En una distribución Debian/Ubuntu amd64 se necesita un compilador multilib y las bibliotecas de desarrollo de 32 bits para OpenGL, X11 y ALSA. La instalación concreta de esos paquetes depende de la distribución.

```sh
python3 scripts/build_low_spec_proto.py
cmake --preset linux32-legacy-release
cmake --build --preset linux32-legacy-release --parallel 2
```

El ejecutable se genera en `bin/gcc32-legacy-release/OptiCraft`. Este preset está documentado, pero la compilación y ejecución en distintas distribuciones Linux deben validarse en cada entorno.

## 7. Windows retro (experimental)

Consulta [plan y prueba de Windows antiguos](docs/WINDOWS_RETRO.md). El preset
`gcc32-retro-xp-probe` y `gcc32-retro-win98-probe` son **separados,
sin sonido, mandos, login Microsoft ni Discord, no certificados**. El de
Win98 añade la capa ANSI y solicita i686/x87 sin SSE/SSE2. No sustituyen la compilación principal. El nuevo
`BUILD-RETRO-NATIVE-SMOKE.bat` construye un diagnóstico Win32/GDI separado
del juego, sin GLFW. No requiere packs ni CMake.

## 8. Datos personales

El juego conserva opciones ajenas al perfil, crea options.low-spec.bak una vez y no borra mundos, servers.dat ni accounts.nbt. Para restaurar opciones, cerrar el juego y copiar el respaldo sobre options.txt. Nunca subir accounts.json/accounts.nbt, tokens ni mundos personales. Los recursos descargados, archivos de compilación y paquetes locales no deben versionarse.

## Perfil Windows Pentium III / 128 MiB

La compilación principal de bajo consumo usa gcc32-pentium3-release. Su objetivo de CPU es Pentium III: SSE1 habilitado, SSE2 y AVX deshabilitados. Desactiva SDL3/gamepad y conserva audio OpenAL configurado para SSE1, sin extensiones SSE2/SSE3/SSE4 ni SSE2 codegen. Selecciona D3D9 presupuesto 3 por defecto (máximo 480×272; 480×270 en 16:9, depth D16 y sin MSAA), limita la ventana visible a dos chunks, la caché de chunks a radio 3 y reduce las colas de generación y el trabajo de IA.

Importante: 128 MiB es la memoria física total del equipo, no un límite que el ejecutable pueda garantizar. Los presupuestos D3D9 limitan cachés iniciales, pero algún buffer dinámico puede crecer para atender una malla individual. La compatibilidad con Windows 98/2000/XP depende además de las APIs y DLL de las dependencias. Los perfiles retro XP/98 siguen siendo probes experimentales separados y no están certificados. No afirmes que el juego funciona en 128 MiB hasta completar la matriz de validación en docs/LOW_SPEC_HARDWARE_MATRIX.md.

El perfil gcc32-legacy-release se conserva como variante SSE2 para PCs antiguos pero posteriores al Pentium III. No lo uses para probar un Pentium III: su baseline incluye SSE2.
