@echo off
setlocal
cd /d "%~dp0"
echo Independent Win32 ANSI/GDI probe. This is NOT the OptiCraft game executable.
if defined OPTICRAFT_RETRO_GCC_BIN (
    if not exist "%OPTICRAFT_RETRO_GCC_BIN%\gcc.exe" exit /b 1
    set "PATH=%OPTICRAFT_RETRO_GCC_BIN%;%PATH%"
) else if exist "C:\msys64\mingw32\bin\gcc.exe" (
    set "PATH=C:\msys64\mingw32\bin;%PATH%"
)
set "COMPILER_TARGET="
for /f "delims=" %%M in ('gcc -dumpmachine 2^>nul') do set "COMPILER_TARGET=%%M"
echo %COMPILER_TARGET% | findstr /R /I "^i[356]86-.*mingw" >nul
if errorlevel 1 (
    echo ERROR: native 32-bit MinGW gcc required.
    exit /b 1
)
set "OUT=bin\retro-native-smoke"
if not exist "%OUT%" mkdir "%OUT%"
if not exist "%OUT%" exit /b 1
gcc -m32 -march=i686 -mtune=pentium3 -mno-sse -mno-sse2 -mfpmath=387 -std=c99 -Wall -Wextra -Werror -Os -DWINVER=0x0410 -D_WIN32_WINDOWS=0x0410 -D_WIN32_WINNT=0x0400 -mwindows -static -Wl,--major-subsystem-version,4,--minor-subsystem-version,0 tools\retro-native-smoke\RetroNativeSmoke.c -o "%OUT%\RetroNativeSmoke.exe" -lgdi32 -luser32
if errorlevel 1 exit /b 1
if defined OPTICRAFT_RETRO_REFERENCE_DLLS (
    py -3 scripts\audit_retro_pe.py "%OUT%\RetroNativeSmoke.exe" --reference-dlls "%OPTICRAFT_RETRO_REFERENCE_DLLS%" --recursive
) else (
    py -3 scripts\audit_retro_pe.py "%OUT%\RetroNativeSmoke.exe"
)
if errorlevel 1 exit /b 1
echo Build and inventory complete. Guest execution is still required.
exit /b 0
