@echo off
setlocal
cd /d "%~dp0"
echo EXPERIMENTAL: Windows 98 SE x86, sin launcher/audio/mando/login Microsoft, NO certificado.
echo Reutiliza las dependencias preparadas por BUILD-LOW-SPEC.bat.
if not exist "external\glfw\CMakeLists.txt" exit /b 1
set "LOW_SPEC_NONINTERACTIVE=1"
call "tools\build gcc - release32 - ultralowend.bat" retro-win98-probe
if errorlevel 1 exit /b 1
set "OUT=bin\gcc32-retro-win98-probe"
if not exist "%OUT%\OptiCraft.exe" exit /b 1
if defined OPTICRAFT_RETRO_REFERENCE_DLLS (
    py -3 scripts\audit_retro_pe.py "%OUT%\OptiCraft.exe" --reference-dlls "%OPTICRAFT_RETRO_REFERENCE_DLLS%" --recursive
) else (
    py -3 scripts\audit_retro_pe.py "%OUT%\OptiCraft.exe"
)
if errorlevel 1 exit /b 1
echo Inventario listo. No equivale a un arranque en Windows 98.
echo No se han copiado packs, mundos ni cuentas del build normal.
exit /b 0
