@echo off
setlocal
cd /d "%~dp0"
echo EXPERIMENTAL: XP x86, sin audio, mando ni login Microsoft. NO certificado en Windows XP.
echo Reutiliza las dependencias preparadas por BUILD-LOW-SPEC.bat.
if not exist "external\glfw\CMakeLists.txt" (
    echo Faltan dependencias. Primero prepara el build normal segun README_LOW_SPEC.md.
    exit /b 1
)
set "LOW_SPEC_NONINTERACTIVE=1"
call "tools\build gcc - release32 - ultralowend.bat" retro-xp-probe
if errorlevel 1 exit /b 1
set "OUT=bin\gcc32-retro-xp-probe"
if not exist "%OUT%\OptiCraft.exe" exit /b 1
if not exist "%OUT%\OptiCraftLauncher.exe" exit /b 1
if defined OPTICRAFT_RETRO_REFERENCE_DLLS (
    py -3 scripts\audit_retro_pe.py "%OUT%\OptiCraft.exe" "%OUT%\OptiCraftLauncher.exe" --reference-dlls "%OPTICRAFT_RETRO_REFERENCE_DLLS%" --recursive
) else (
    py -3 scripts\audit_retro_pe.py "%OUT%\OptiCraft.exe" "%OUT%\OptiCraftLauncher.exe"
)
if errorlevel 1 exit /b 1
echo Inventario de imports listo. Falta verificar DLL de XP y ejecutar en la VM.
echo No se han copiado packs, mundos ni cuentas del build normal.
exit /b 0
