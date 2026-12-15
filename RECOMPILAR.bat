@echo off
setlocal
cd /d "%~dp0"
if not exist "CMakePresets.json" exit /b 1
if not exist "build\gcc32-legacy-release\CMakeCache.txt" (
    echo Falta la compilacion previa. Ejecuta BUILD-LOW-SPEC.bat primero.
    exit /b 1
)
REM Reuse exactly the native toolchain chosen for the first build.
set "LOW_SPEC_NONINTERACTIVE=1"
call "tools\build gcc - release32 - ultralowend.bat"
if errorlevel 1 exit /b 1
if not exist "bin\gcc32-legacy-release\OptiCraft.exe" exit /b 1
if not exist "bin\gcc32-legacy-release\OptiCraftLauncher.exe" exit /b 1
echo Compilacion completada. Los recursos y mundos existentes no se han modificado por este script.
exit /b 0
