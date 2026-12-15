# Objetivo: OptiCraft Lite en Windows antiguos

Estado: investigación/primer perfil experimental, **ningún Windows antiguo certificado en esta revisión**.
No confundir el perfil PC Legacy (GPU lenta y SSE2) con retrocompatibilidad del sistema operativo.

| Sistema objetivo | Estrategia | Estado |
| --- | --- | --- |
| XP SP3 x86 | MinGW con CRT compatible, Win32 NT 5.1, D3D9; empezar sin audio/mando | Preset, backends ligeros y auditor |
| 2000 SP4 x86 | Después de XP, retirar imports añadidos en XP y comprobar CRT/driver | Pendiente |
| 98 SE/ME | Capa Win32 ANSI, rutas y reloj antiguos, ventana/entrada sin GLFW moderno; D3D9 si el driver realmente lo permite o rasterización CPU | Pendiente, requiere cambios aparte |
| 95 | Como 98, con renderer más antiguo (DirectDraw o CPU) y runtime compatible | Pendiente |
| 3.1/3.11 | Aplicación Win16 o entorno Win32s restringido, sin hilos Win32 modernos ni D3D9; renderer CPU/bitmap, memoria segmentada o extensor | Port independiente, no un cambio de preset |

No se pretende que una versión de 1992 ejecute el mismo EXE Win32 ni conseguir el rendimiento de un PC moderno. No se usan capas de compatibilidad engañosas ni se alteran recursos originales.

## Prueba XP v0.13.4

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
Desactiva la construcción y enlace de SDL3/OpenAL Soft.
El subsistema PE solicitado es 5.1 y se declaran WINVER/_WIN32_WINNT=0x0501
en juego y launcher. PSAPI_VERSION=1 evita seleccionar deliberadamente la
variante K32 de las funciones PSAPI. **Ninguna de estas opciones fuerza
a un runtime moderno, GLFW, Mbed TLS o libstdc++ a funcionar en XP.**
Es posible que la compilación con la toolchain actual falle; no se ha ejecutado
en Win32 ni probado en una VM. La ruta normal conserva sus bibliotecas y ajustes.

## Diagnóstico y certificación

El auditor local de imports es de solo lectura y distingue inventario, imports
directos y delay imports. Lee símbolos por nombre y ordinal de imágenes x86
PE32. Una carpeta de DLL x86 obtenida legalmente de la VM real de destino
permite comprobar los exports directos sin subir archivos del sistema:

```powershell
py -3 scripts/audit_retro_pe.py bin/gcc32-retro-xp-probe/OptiCraft.exe bin/gcc32-retro-xp-probe/OptiCraftLauncher.exe
py -3 scripts/audit_retro_pe.py bin/gcc32-retro-xp-probe/OptiCraft.exe bin/gcc32-retro-xp-probe/OptiCraftLauncher.exe --reference-dlls "D:\XP-reference\system32"
```

No copies DLL modernas sobre System32 de Windows antiguo. Si falta una DLL
o un símbolo directo en la referencia, la herramienta devuelve error: hay
que sustituir la API o la dependencia que lo introduce. Los delay imports
ausentes se informan aparte porque pueden fallar en ejecución, no necesariamente
durante carga. El auditor no sigue reenvíos de exports, no resuelve API dinámicas,
no prueba funciones, no analiza dependencias recursivamente ni verifica que
la muestra sea realmente de XP. No es una certificación de ejecución ni un
auditor Win16. Un Windows 98 o 2000 de referencia puede servir para la etapa
de análisis PE32 de esos sistemas.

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
