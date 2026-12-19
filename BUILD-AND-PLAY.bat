@echo off
setlocal
cd /d "%~dp0"
where py >nul 2>nul || (echo Instala Python 3. & goto fail)
where git >nul 2>nul || (echo Instala Git para Windows. & goto fail)
if not exist "C:\msys64\mingw32\bin\gcc.exe" (
    where gcc >nul 2>nul || (echo Instala MSYS2 y el compilador MinGW32. Consulta README_LOW_SPEC.md. & goto fail)
)
if not exist "bin\gcc32-pentium3-release\assets.pak" if not exist "salida\assets.pak" (
    echo No hay recursos locales. Se usara el generador original de assets.
    echo Requiere internet, ffmpeg y una copia legitima de Minecraft.
    choice /C SN /N /M "Continuar con la descarga y conversion local? [S/N] "
    if errorlevel 2 goto fail
    py -3 build_assets_gui.py --cli --out salida --only assets.pak,newfeatures.pak
    if errorlevel 1 goto fail
)
call BUILD-LOW-SPEC.bat
if errorlevel 1 goto fail
exit /b 0
:fail
echo No se obtuvo una instalacion ejecutable. Revisa el error anterior.
pause
exit /b 1
