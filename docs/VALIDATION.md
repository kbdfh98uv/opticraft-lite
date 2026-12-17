# Validación del proyecto

Este documento describe cómo comprobar la revisión actual. El proyecto conserva la versión de referencia heredada de OptiCraft Heritage; el fork no define una numeración propia.

## Pruebas portables

Desde la raíz del repositorio, con Python 3, CMake y un compilador C/C++:

```sh
python3 scripts/build_low_spec_proto.py
cmake -S tests/low-spec -B build/low-spec-tests -DCMAKE_BUILD_TYPE=Release
cmake --build build/low-spec-tests --parallel 2
ctest --test-dir build/low-spec-tests --output-on-failure
python3 scripts/test_low_spec_perf.py
python3 scripts/test_low_spec_package.py
python3 scripts/test_restore_low_spec_deps.py
python3 scripts/test_prepare_low_spec_deps.py
```

Los mocks D3D9 se construyen fuera de Windows. El número de pruebas puede variar según la plataforma. La suite portable comprueba políticas, límites, almacenamiento, empaquetado y comportamientos simulados; no mide el rendimiento de un controlador real.

Para ejecutar con sanitizadores en un host compatible:

```sh
cmake -S tests/low-spec -B build/low-spec-sanitizers -DCMAKE_BUILD_TYPE=Debug \
  -DCMAKE_C_FLAGS="-fsanitize=address,undefined -fno-omit-frame-pointer" \
  -DCMAKE_CXX_FLAGS="-fsanitize=address,undefined -fno-omit-frame-pointer" \
  -DCMAKE_EXE_LINKER_FLAGS="-fsanitize=address,undefined"
cmake --build build/low-spec-sanitizers --parallel 2
ctest --test-dir build/low-spec-sanitizers --output-on-failure
```

## Compilación Linux

Para Linux x64, con GCC, CMake, Ninja y las bibliotecas de desarrollo de OpenGL, X11 y ALSA:

```sh
python3 scripts/build_low_spec_proto.py
cmake --preset linux-release
cmake --build --preset linux-release --parallel 2
ctest --test-dir build/linux-release --output-on-failure
```

El preset `linux32-legacy-release` activa el perfil PC Legacy en 32 bits. Requiere GCC multilib y bibliotecas de sistema de 32 bits; no se considera validado en todas las distribuciones hasta probarlo allí.

## Compilación Windows x86

Desde una terminal MINGW32 con MinGW32, CMake y Ninja:

```sh
cmake --preset gcc32-legacy-release -DCMAKE_MAKE_PROGRAM=ninja
cmake --build --preset gcc32-legacy-release --parallel 2
ctest --test-dir build/gcc32-legacy-release --output-on-failure
python scripts/package_low_spec.py --executables-only
```

El empaquetador valida la estructura PE32 x86 del juego, las tablas de protocolo y, cuando corresponde, los recursos del paquete. Estas comprobaciones no demuestran compatibilidad con todas las DLL, controladores o versiones de Windows.

La CI portable de Linux y el build Windows x86 están definidos en `.github/workflows/low-spec-tests.yml` y `.github/workflows/low-spec-windows.yml`. Una ejecución correcta de CTest tampoco sustituye las pruebas físicas.

## Pruebas en hardware

Ejecuta `VERIFY-D3D9.bat` desde el directorio del juego o desde la raíz. Comprueba creación de contexto y presentación D3D9 con los cuatro presupuestos internos; no prueba jugabilidad.

Para una prueba de juego, usa una instalación con recursos legítimos y ejecuta `OptiCraft.exe`. Revisa creación y carga de mundo, movimiento, iluminación, animaciones, guardado/recarga, redimensionado y recuperación tras minimizar. Prueba el modo multijugador y la autenticación por separado; nunca registres ni compartas tokens.

Para capturar telemetría, define `OPTICRAFT_LOW_SPEC_CAPTURE=1` antes de iniciar el juego. El archivo `low-spec-perf.csv` se guarda junto al ejecutable. Los valores `OPTICRAFT_D3D9_PROFILE=0` a `3` seleccionan el presupuesto D3D9 que se desea medir. La captura registra intervalos de presentación y memoria del proceso muestreada; no mide tiempo de GPU, VRAM ni RAM total del sistema.

No se debe afirmar una meta de FPS, un límite de memoria total ni compatibilidad con sistemas antiguos sin mediciones repetibles en el hardware correspondiente. Registrar CPU, GPU, controlador, memoria, sistema operativo, resolución, presupuesto y opciones usadas. Mantener separadas las pruebas de opciones experimentales y comparar con el mismo recorrido y duración.
