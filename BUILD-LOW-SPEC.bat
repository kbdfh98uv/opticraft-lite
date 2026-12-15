@echo off
setlocal
cd /d "%~dp0"
if not "%~1"=="" (
    py -3 scripts\prepare_low_spec_deps.py --checkout "%~1"
) else (
    py -3 scripts\prepare_low_spec_deps.py
)
if errorlevel 1 exit /b 1
py -3 scripts\build_low_spec_proto.py
if errorlevel 1 exit /b 1
set "LOW_SPEC_NONINTERACTIVE=1"
call "tools\build gcc - release32 - ultralowend.bat"
if errorlevel 1 exit /b 1
set "OUT=bin\gcc32-legacy-release"
if not exist "%OUT%\OptiCraft.exe" exit /b 1
if not exist "%OUT%\OptiCraftLauncher.exe" exit /b 1
copy /Y "resources\proto\proto.pak" "%OUT%\" >nul
if errorlevel 1 exit /b 1
if not exist "%OUT%\assets.pak" if exist "salida\assets.pak" (
    copy /Y "salida\assets.pak" "%OUT%\" >nul
    if errorlevel 1 exit /b 1
)
if not exist "%OUT%\newfeatures.pak" if exist "salida\newfeatures.pak" (
    copy /Y "salida\newfeatures.pak" "%OUT%\" >nul
    if errorlevel 1 exit /b 1
)
if not exist "%OUT%\assets.pak" (
    py -3 scripts\package_low_spec.py --executables-only --output dist\OptiCraft-LowSpec-windows-x86-no-assets.zip
    if errorlevel 1 exit /b 1
    echo COMPILADO, PERO NO LISTO PARA JUGAR: falta assets.pak.
    exit /b 2
)
py -3 scripts\package_low_spec.py
if errorlevel 1 exit /b 1
start "" "%~dp0%OUT%\OptiCraftLauncher.exe"
