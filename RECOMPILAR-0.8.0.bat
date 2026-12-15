@echo off
setlocal
cd /d "%~dp0"
set "PATH=C:\msys64\mingw32\bin;%PATH%"
if not exist "CMakePresets.json" exit /b 1
if not exist "build\gcc32-legacy-release\CMakeCache.txt" (
    echo Falta la compilacion previa. Este script requiere la v0.7.0 ya configurada.
    exit /b 1
)
cmake --preset gcc32-legacy-release "-DCMAKE_POLICY_VERSION_MINIMUM=3.5" "-DALSOFT_ENABLE_MODULES=OFF" "-DCMAKE_CXX_SCAN_FOR_MODULES=OFF" "-DCMAKE_CXX_MODULE_STD=OFF"
if errorlevel 1 exit /b 1
cmake --build --preset gcc32-legacy-release --parallel 2
if errorlevel 1 exit /b 1
if not exist "bin\gcc32-legacy-release\OptiCraft.exe" exit /b 1
if not exist "bin\gcc32-legacy-release\OptiCraftLauncher.exe" exit /b 1
echo Compilacion completada. Los recursos y mundos existentes no se han modificado por este script.
exit /b 0
