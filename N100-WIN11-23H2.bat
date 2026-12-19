@echo off
setlocal
cd /d "%~dp0"
set "OPTICRAFT_D3D9_PROFILE=3"
set "OPTICRAFT_D3D9_GREEDY=0"
set "OPTICRAFT_D3D9_NATIVE_GUI=0"
set "GAME=bin\gcc32-legacy-release\OptiCraft.exe"
if not exist "%GAME%" (
 echo Missing %GAME%. Build with BUILD-LOW-SPEC.bat first.
 exit /b 2
)
if not exist "bin\gcc32-legacy-release\assets.pak" (
 echo Missing legally generated assets.pak.
 exit /b 3
)
pushd "bin\gcc32-legacy-release"
OptiCraft.exe --d3d9 --require-d3d9 --window-size 960x540 %*
set "RESULT=%ERRORLEVEL%"
popd
exit /b %RESULT%
