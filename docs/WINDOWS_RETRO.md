# Objetivo: OptiCraft Lite en Windows antiguos

Estado: investigación/primer perfil experimental, **ningún Windows antiguo certificado en esta revisión**.
No confundir el perfil PC Legacy (GPU lenta y SSE2) con retrocompatibilidad del sistema operativo.

| Sistema objetivo | Estrategia | Estado |
| --- | --- | --- |
| XP SP3 x86 | MinGW con CRT compatible, Win32 NT 5.1, D3D9; empezar sin audio/mando | Preset, backends ligeros y auditor |
| 98 SE x86 | Capa Win32 ANSI, i686/x87, D3D9 opcional o CPU, ventana/entrada Win32 clásica | Preset y diagnóstico GDI independiente; loader pendiente |
| 2000 SP4 x86 / ME | Secundarios, solo después de XP y 98 SE | Pendiente |

Windows 95 y 3.1 quedan fuera del objetivo actual. El perfil retro no
sustituye el build principal ni promete el mismo rendimiento en PCs antiguas.

## Prueba XP v0.13.6

En un **host moderno** con herramientas y dependencias preparadas:

```powershell
cd C:\opticraft-lite
.\BUILD-RETRO-XP-PROBE.bat
```

La alternativa manual es:

```powershell
cmake --preset gcc32-retro-xp-probe
cmake --build --preset gcc32-retro-xp-probe --parallel 2
```

El perfil no instala compiladores, no modifica el build actual y usa su propio
`build/gcc32-retro-xp-probe` y `bin/gcc32-retro-xp-probe`.
Compila el backend de audio existente NO_SOUND con registro de assets eliminado,
excluye el worker de música, y reemplaza la parte SDL3 del input por
snapshots desconectados (la ventana/teclado/ratón de GLFW sigue igual).
Desactiva la construcción y enlace de SDL3/OpenAL Soft y Mbed TLS.
Las integraciones Microsoft y Discord no se pueden activar en este perfil,
incluido mediante un ID de aplicación de entorno. La red de juego nativa
permanece, pero el multijugador no está certificado. No se introducen
alternativas HTTP inseguras para sustituir HTTPS.
El subsistema PE solicitado es 5.1 y se declaran WINVER/_WIN32_WINNT=0x0501
en juego y launcher. La telemetría PSAPI es opcional y se consulta dinámicamente; la detección
de RAM usa GlobalMemoryStatus si falta la API extendida. Direct3DCreate9
se resuelve desde la DLL del sistema al solicitar D3D9. **Ninguna de estas opciones fuerza
a un runtime moderno, GLFW o libstdc++ a funcionar en XP.**
Es posible que la compilación con la toolchain actual falle; no se ha ejecutado
en Win32 ni probado en una VM. La ruta normal conserva sus bibliotecas y ajustes.

## Prueba Windows 98 SE v0.13.6

En un host moderno, con la toolchain y las dependencias ya preparadas:

```powershell
cd C:\opticraft-lite
.\BUILD-RETRO-WIN98-PROBE.bat
```

El preset `gcc32-retro-win98-probe` utiliza sus propios directorios
build y bin. Solicita PE 4.0, desactiva audio, mandos y launcher moderno,
y utiliza APIs ANSI en archivos, ubicación de recursos y metadatos de
almacenamiento. Usa una instalación portable: nombres ASCII y rutas por
debajo de MAX_PATH. MoveFileA no sustituye destinos existentes; el backend
no declara soporte de renombrado atómico. No se borran archivos de destino
para simularlo.

La ausencia de PSAPI no bloquea la telemetría (la medida se marca
no disponible). La ausencia de d3d9.dll permite detectar que D3D9 no está
disponible, pero **no garantiza una ventana funcional**. GLFW moderno,
la biblioteca estándar/CRT, el resto de las APIs y dependencias de red
aún requieren auditoría o reemplazo. El perfil solicita i686/x87 sin SSE/SSE2,
por ejemplo Pentium II/III. Esto afecta al código compilado con esos flags,
no demuestra que las bibliotecas precompiladas o el CRT no contengan SSE2.
Se mantiene el perfil XP/Legacy SSE2. En un host moderno, se puede seleccionar
otro compilador MinGW x86 mediante la variable OPTICRAFT_RETRO_GCC_BIN
(directorio de gcc.exe y g++.exe). Al cambiar de compilador utilizar un
directorio de build nuevo o quitar únicamente la caché del perfil correspondiente;
no borrar la instalación ni los mundos. Se deben verificar las importaciones
del EXE real y realizar pruebas en una VM aislada. No instalar DLL modernas
en Windows 98.

Una vez superada la carga, probar primero `OptiCraft.exe --help` y después
`--software --window-size 320x240` con los recursos legítimos necesarios.
El renderer CPU todavía depende de la capa de ventana actual.

## Diagnóstico Win32 nativo independiente (sin GLFW)

En el host moderno:

```powershell
.\BUILD-RETRO-NATIVE-SMOKE.bat
```

Genera `bin/retro-native-smoke/RetroNativeSmoke.exe` si la toolchain logra
enlazarlo. No requiere CMake, recursos del juego, DirectX ni OpenGL y no
escribe datos. El diagnóstico usa Win32 ANSI y StretchDIBits; muestra
un patrón de colores y el título cuenta eventos de teclado, botones/rueda
y redimensionado. Cerrar con Escape o con la X. El argumento `--auto`
cierra después de tres segundos. Código 0: se dibujó el patrón sin fallo
detectado; 1/2: registro de clase/creación; 3: no se dibujó correctamente;
4/5: temporizador/bucle de mensajes. Todavía debe ejecutarse en una VM XP/98
aislada: es un experimento sobre la ventana y el compilador, **no el juego**.
La ruta del juego sigue usando GLFW.

## Diagnóstico y certificación

El auditor local de imports es de solo lectura y distingue inventario, imports
directos y delay imports. Lee símbolos por nombre y ordinal de imágenes x86
PE32. Una carpeta de DLL x86 obtenida legalmente de la VM real de destino
permite comprobar los exports directos sin subir archivos del sistema:

```powershell
py -3 scripts/audit_retro_pe.py bin/gcc32-retro-xp-probe/OptiCraft.exe bin/gcc32-retro-xp-probe/OptiCraftLauncher.exe
py -3 scripts/audit_retro_pe.py bin/gcc32-retro-xp-probe/OptiCraft.exe bin/gcc32-retro-xp-probe/OptiCraftLauncher.exe --reference-dlls "D:\XP-reference\system32" --recursive
```

No copies DLL modernas sobre System32 de Windows antiguo. Si falta una DLL
o un símbolo directo en la referencia, la herramienta devuelve error: hay
que sustituir la API o la dependencia que lo introduce. Los delay imports
ausentes se informan aparte porque pueden fallar en ejecución, no necesariamente
durante carga. Con `--recursive` el informe sigue
imports transitivos y exports reenviados, incluidos ordinales. Las
dependencias alcanzadas solo a través de delay imports se clasifican como
condicionales. Las DLL adicionales pueden especificarse con
`--package-dlls`; en caso de nombre duplicado entre directorios, la referencia
tiene prioridad (regla del auditor, no simulación exacta del loader Windows).
El auditor no resuelve API dinámicas, no ejecuta funciones y no verifica que
la muestra sea realmente de XP. No se puede certificar la ISA o renderizado
a partir de sus resultados. Las tres tareas de build pueden tomar
`OPTICRAFT_RETRO_REFERENCE_DLLS` (directorio de referencia local) para
activar automáticamente la auditoría recursiva. No es una certificación de ejecución ni un
auditor Win16. Un Windows 98 o 2000 de referencia puede servir para la etapa
de análisis PE32 de esos sistemas; en Windows 98 las DLL suelen estar
en el directorio SYSTEM, no SYSTEM32. Para la prueba Win98 se audita
solo OptiCraft.exe.

Pasos de aceptación (pendientes):
1. Compilar y auditar ambos EXE.
2. En VM XP SP3 x86 aislada (sin exponer el sistema obsoleto a Internet), iniciar
   `--help`, launcher `--self-test`, y prueba `--d3d9-smoke` con driver D3D9.
3. Arrancar con assets locales legítimos y proto.pak; crear, guardar y recargar
   un mundo de prueba, medir RAM y FPS, verificar entrada y minimizar/restaurar.
4. Rehabilitar sonido mediante una salida de época y después mando, si procede.
5. Repetir por sistema y registrar hardware/VM, versión de DLL, capturas y errores.
   La prueba de loader no basta para declarar el juego compatible.

Pruebas actuales: backend de input real sin SDL, backend de sonido real sin
OpenAL y sin registro de assets, test PE sintético con nombres/ordinales,
delay imports, referencias incompletas y rechazo de archivos corruptos.

Además, LowSpecRetroWin98Tests ejercita la fachada File ANSI real contra
Win32 simulado: directorios, tamaños de 64 bits, fallos de apertura/lectura,
renombrado sin sobrescritura, listado incompleto y memoria opcional. No
es una prueba de guest ni un benchmark de FPS.

En 0.13.6 las pruebas de servicios retro sin TLS/IPC y seis escenarios del
diagnóstico Win32/GDI simulado verifican comportamiento de control; las seis
pruebas del auditor incluyen dependencias transitivas, forwards y ciclos.
