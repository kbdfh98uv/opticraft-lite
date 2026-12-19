@echo off
setlocal
cd /d "%~dp0"
if not exist OptiCraft.exe cd /d "%~dp0bin\gcc32-pentium3-release"
if not exist OptiCraft.exe (
    echo ERROR: falta OptiCraft.exe. Compila primero.
    exit /b 1
)
set "OPTICRAFT_D3D9_NATIVE_GUI=0"
set "OPTICRAFT_D3D9_GREEDY=0"
set "OPTICRAFT_LOW_SPEC_CAPTURE=0"
for %%P in (0 1 2 3) do (
    set "OPTICRAFT_D3D9_PROFILE=%%P"
    echo Probando perfil %%P...
    start "" /wait "%CD%\OptiCraft.exe" --d3d9-smoke --window-size 640x360
    if errorlevel 1 (
        echo FALLA en perfil %%P. No se certifica D3D9.
        exit /b 1
    )
)
echo PASS: contexto y presentacion D3D9 en los cuatro perfiles. No prueba jugabilidad.
exit /b 0
