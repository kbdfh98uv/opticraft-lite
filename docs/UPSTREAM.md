# Referencia de compilación y dependencias

OptiCraft Lite es un proyecto C++17 para PCs de bajos recursos con Windows y Linux. El repositorio mantiene la lógica de juego compartida y backends de escritorio; no incluye toolchains ni objetivos de otras plataformas.

## Backend de escritorio

El cliente usa GLFW para ventana, contexto OpenGL, teclado y ratón; SDL3 para entrada de gamepad; OpenAL Soft para audio; OpenGL para renderizado; y Mbed TLS para el transporte de autenticación. zlib/minizip procesa los paquetes ZIP. `external/glad` está incluido directamente en el repositorio.

El cargador de audio de PC reconoce recursos `.adp`, `.pcm` y `.wav`. El decodificador ADPCM compartido se conserva porque `SoundManager_PC.cpp` lo usa para los efectos de sonido empaquetados.

## Dependencias

Los seis submódulos fijados en `.gitmodules` son:

- zlib
- stb
- Mbed TLS, que incluye el submódulo anidado `framework`
- GLFW
- OpenAL Soft
- SDL3

Clona con los submódulos:

```sh
git clone --recurse-submodules https://github.com/kbdfh98uv/opticraft-lite.git
cd opticraft-lite
```

El flujo low-spec de Windows puede restaurar estas dependencias sin inicializar submódulos durante el checkout. Ejecuta `python scripts/prepare_low_spec_deps.py` desde la raíz; el script utiliza las revisiones fijadas en el repositorio. No reemplaces carpetas de dependencias completas ni reutilices directorios incompletos.

## Linux

En Debian/Ubuntu, instala CMake, Ninja, GCC/G++, OpenGL y las dependencias de GLFW/ALSA:

```sh
sudo apt-get update
sudo apt-get install -y git cmake ninja-build gcc g++ libgl-dev libx11-dev libxext-dev libxrandr-dev libxcursor-dev libxi-dev libxinerama-dev libxss-dev libxtst-dev libasound2-dev
```

Genera el paquete de protocolo local y configura el build:

```sh
python3 scripts/build_low_spec_proto.py
cmake --preset linux-release
cmake --build --preset linux-release --parallel 2
```

El ejecutable queda en `bin/Release/OptiCraft`.

Para el perfil x86 Legacy se requiere una toolchain multilib y bibliotecas de sistema de 32 bits. Configura con `cmake --preset linux32-legacy-release` y compila con `cmake --build --preset linux32-legacy-release --parallel 2`. Las dependencias multilib concretas dependen de la distribución.

## Windows

El perfil Windows x86 Legacy usa MinGW32, CMake y Ninja desde MSYS2. Consulta [README_LOW_SPEC.md](../README_LOW_SPEC.md) para los scripts de instalación, compilación portable, pruebas, empaquetado y diagnósticos.

Para un build Windows con recursos disponibles localmente:

```powershell
.\BUILD-AND-PLAY.bat
```

Los perfiles de 32 bits y los probes experimentales de Windows antiguos están descritos en esa guía y en [WINDOWS_RETRO.md](WINDOWS_RETRO.md).

## Recursos del juego

Los recursos no se distribuyen con el código. El generador `build_assets_gui.py` prepara `assets.pak`, `newfeatures.pak` y `proto.pak` con los datos que descarga y verifica según sus manifiestos. Las conversiones de audio generan formatos que usa el cargador de PC. Los archivos resultantes deben mantenerse locales y no añadirse al repositorio.

```sh
python3 build_assets_gui.py --cli --out salida --only assets.pak,newfeatures.pak,proto.pak
```

Para generar solo las tablas de protocolo:

```sh
python3 scripts/build_low_spec_proto.py
```

No se certifica una compilación por el mero hecho de que CMake configure o compile. Consulta [VALIDATION.md](VALIDATION.md) para las pruebas automatizadas y las verificaciones en hardware.
