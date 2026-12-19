@echo off
REM This script deliberately calls a NATIVE WINDOWS cmake by full path instead of
REM whatever `cmake` resolves to. devkitPro's installer puts its MSYS2 bin
REM directory on the system PATH ahead of everything else, so a bare `cmake` is
REM the MSYS2 build even from cmd.exe. That one emits POSIX paths (/d/...)
REM into build.ninja -- and the build dies inside CMake's compiler check with a
REM misleading "the C compiler is broken" when the compiler is perfectly fine.
REM See build wii.bat for the same fix applied to the Wii preset.
setlocal enabledelayedexpansion
cd /d "%~dp0\.."
set "BUILD_PRESET=gcc32-pentium3-release"
if /I "%~1"=="retro-xp-probe" set "BUILD_PRESET=gcc32-retro-xp-probe"
if /I "%~1"=="retro-win98-probe" set "BUILD_PRESET=gcc32-retro-win98-probe"

set "CMAKE_EXE="
for %%C in (
    "C:\msys64\mingw32\bin\cmake.exe"
    "%ProgramFiles%\CMake\bin\cmake.exe"
    "%ProgramFiles(x86)%\CMake\bin\cmake.exe"
    "%ProgramFiles%\Microsoft Visual Studio\2022\Community\Common7\IDE\CommonExtensions\Microsoft\CMake\CMake\bin\cmake.exe"
    "%ProgramFiles%\Microsoft Visual Studio\2022\Professional\Common7\IDE\CommonExtensions\Microsoft\CMake\CMake\bin\cmake.exe"
) do (
    if not defined CMAKE_EXE if exist %%C set "CMAKE_EXE=%%~C"
)
if not defined CMAKE_EXE (
    echo WARNING: no native Windows cmake found; falling back to whatever is on PATH.
    echo          If that is devkitPro's MSYS2 cmake the build will fail in the
    echo          compiler check - see the note at the top of this file.
    set "CMAKE_EXE=cmake"
)
echo Using cmake: !CMAKE_EXE!
"!CMAKE_EXE!" --version >nul 2>nul
if errorlevel 1 goto :fail

if /I "%~1"=="clean" (
    if exist "build\gcc32-pentium3-release" rmdir /s /q "build\gcc32-pentium3-release"
)

REM --- toolchain: 32-bit gcc + ninja ---------------------------------------
REM The gcc32-* presets pass -m32, so they need a 32-bit-capable gcc (MSYS2
REM mingw32) -- a 64-bit gcc on PATH cannot do it. Prefer C:\msys64\mingw32,
REM then verify whatever gcc resolves accepts -m32 before CMake wastes a
REM configure on it. Ninja is passed explicitly via -DCMAKE_MAKE_PROGRAM:
REM the presets no longer pin it. Any ninja binary drives a 32-bit build.
if /I "!BUILD_PRESET!"=="gcc32-pentium3-release" set "OPTICRAFT_RETRO_GCC_BIN="
if defined OPTICRAFT_RETRO_GCC_BIN (
    if not exist "!OPTICRAFT_RETRO_GCC_BIN!\gcc.exe" (
        echo ERROR: OPTICRAFT_RETRO_GCC_BIN does not contain gcc.exe.
        goto :fail
    )
    if not exist "!OPTICRAFT_RETRO_GCC_BIN!\g++.exe" goto :fail
    set "PATH=!OPTICRAFT_RETRO_GCC_BIN!;!PATH!"
    echo Using explicit retro compiler directory.
) else if exist "C:\msys64\mingw32\bin\gcc.exe" (
    set "PATH=C:\msys64\mingw32\bin;!PATH!"
    echo Using gcc from: C:\msys64\mingw32\bin
)
gcc -m32 -E - <nul >nul 2>nul
if errorlevel 1 (
    echo ERROR: no 32-bit-capable gcc ^(needs -m32; tried PATH and C:\msys64\mingw32\bin^).
    echo        Install it with: pacman -S mingw-w64-i686-gcc
    goto :fail
)
where gcc
for /f "delims=" %%M in ('g++ -dumpmachine 2^>nul') do set "COMPILER_TARGET=%%M"
echo !COMPILER_TARGET! | findstr /R /I "^i[356]86-.*mingw" >nul
if errorlevel 1 (
    echo ERROR: se necesita un compilador nativo MinGW x86, no GCC de 64 bits o MSYS.
    goto :fail
)
REM --- ninja ---------------------------------------------------------------
set "NINJA_EXE="
for %%N in (
    "C:\msys64\mingw32\bin\ninja.exe"
    "C:\msys64\ucrt64\bin\ninja.exe"
    "C:\msys64\mingw64\bin\ninja.exe"
    "%ProgramFiles%\Microsoft Visual Studio\2022\Community\Common7\IDE\CommonExtensions\Microsoft\CMake\Ninja\ninja.exe"
    "%ProgramFiles%\Microsoft Visual Studio\2022\Professional\Common7\IDE\CommonExtensions\Microsoft\CMake\Ninja\ninja.exe"
) do (
    if not defined NINJA_EXE if exist %%N set "NINJA_EXE=%%~N"
)
if not defined NINJA_EXE for /f "delims=" %%N in ('where ninja 2^>nul') do if not defined NINJA_EXE set "NINJA_EXE=%%N"
if not defined NINJA_EXE (
    echo ERROR: no ninja on PATH and none found under C:\msys64 or Visual Studio.
    echo        Install it with: pacman -S mingw-w64-ucrt-x86_64-ninja
    goto :fail
)
echo Using ninja: !NINJA_EXE!

REM Keep the ISA flags defined by the selected preset: Win98 uses x87
REM while normal/XP use SSE2. CMake now supplies game include paths.
"!CMAKE_EXE!" --preset !BUILD_PRESET! -DCMAKE_MAKE_PROGRAM="!NINJA_EXE!"
if errorlevel 1 goto :fail

if not defined LOW_SPEC_BUILD_JOBS set "LOW_SPEC_BUILD_JOBS=1"
"!CMAKE_EXE!" --build --preset !BUILD_PRESET! --parallel !LOW_SPEC_BUILD_JOBS!
if errorlevel 1 goto :fail

if not defined LOW_SPEC_NONINTERACTIVE pause
exit /b 0

:fail
echo.
echo BUILD FAILED
if not defined LOW_SPEC_NONINTERACTIVE pause
exit /b 1
