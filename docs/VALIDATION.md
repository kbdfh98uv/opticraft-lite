# Validación y hoja de ruta

## Línea base de CI v0.13.6

En el commit base `056bcd5`, la última ejecución consultada de
[LowSpec Windows x86, run 8](https://github.com/kbdfh98uv/opticraft-lite/actions/runs/49636913030)
y [LowSpec portable validation, run 12](https://github.com/kbdfh98uv/opticraft-lite/actions/runs/49953889852)
terminaron en fallo. Los logs de esos jobs ya no pudieron recuperarse durante
esta revisión, así que no se atribuye una causa no verificada. La CI portable
ya se ejecutaba en pull requests; esta corrección añade también la ejecución
del build Windows x86 en los pull requests hacia `main`. Ambas deben volver
a ejecutarse antes de considerar validada la revisión.


## Evidencia disponible

Resultados históricos de desarrollo, no resultados de una ejecución nueva de CI:

| Versión | CTest Release Linux | ASan/UBSan |
|---|---:|---:|
| 0.1.0 | 2/2 | No registrado |
| 0.2.0 | 4/4 | No registrado |
| 0.3.0 | 6/6 | Nuevas rutas aprobadas |
| 0.4.0 | 7/7 | 7/7 |
| 0.5.0 | 9/9 | 9/9 |
| 0.6.0 | 10/10 | 10/10 |
| 0.7.0 | 11/11 | 11/11 |
| 0.8.0 | 12/12 | Primeras 9 aprobadas; ejecución incompleta |
| 0.9.0 | 12/12 | No ejecutado en esta revisión |

Además: 40.000 reservas de ring; 200.000 escrituras nibble aleatorias; 128 layouts de malla y 256 comparaciones dinámicas; cuantización y fallback de texturas; 80.640 tamaños de resolución; 1.536 combinaciones compactas de orientación/tile; carga de 27 tablas de protocolo; fixtures de restauración, empaquetado PE32, captura y reporte. Pruebas de cuentas y traductor 1.8.9 anteriores aprobadas en modo aislado. Los mocks no simulan rendimiento ni certifican drivers reales.

v0.8: 4.800 comparaciones greedy y 1.348 casos de visibilidad, resultados idénticos a la referencia v0.7. Microbenchmarks locales Release históricos: greedy 194,487 → 173,814 ms para 4.800 planes; visibilidad 727,015 → 343,806 ms para 10.784 cálculos. Son tiempos acumulados sintéticos, no FPS o latencia de chunk en Windows.

### Captura Windows v0.7.0

El usuario indicó que entró en un mundo survival nuevo. En el intervalo 12–25 s: 513 presentaciones correctas, 39,495 FPS, p99 27,477 ms, working set máximo muestreado 91,758 MiB. El perfil fija 40 FPS. No hay marcadores que separen menús, carga y juego ni identificación confirmada de CPU/GPU en esa captura. El CSV evidencia ejecución y presentación, no certifica todos los perfiles, hardware objetivo, guardado u online. No hay nueva medición de v0.8.

### v0.9 — pruebas locales

12/12 CTest Release en Linux. 64 combinaciones de preferencias, lectura del formato antiguo y recuperación de datos malformados; 1.000 repeticiones de vinculación sin llamadas adicionales al dispositivo simulado y reintentos después de fallo. 1.348 matrices de visibilidad equivalentes. Tres mediciones alternadas de visibilidad (10.784 cálculos por ejecución): v0.8 287,690 / 293,456 / 283,994 ms; v0.9 286,611 / 277,659 / 283,276 ms. Diferencia pequeña y no concluyente. No se compiló el launcher Win32 ni el juego Windows en esta sesión; no hay nuevos datos de FPS, memoria o conexión real.

### v0.10 — validación dirigida

La CI portable de v0.9 (run 49578509817) terminó correctamente. En v0.10 se ejecutaron localmente los dos targets modificados/añadidos (2/2 Release): CompactTerrain y HardwareAdvice. Se mantuvieron 4.800 comparaciones de greedy y se añadieron 1.200 de compactación con máscaras vacías, completas, alternadas, contiguas y aleatorias; resultados idénticos a la referencia. La política de hardware tiene casos de frontera y 1.008 combinaciones monotónicas. La reducción de llamadas de copia es analítica; no se midieron FPS. Se descartó un cambio de agrupación de materiales que resultó más lento en tres mediciones locales. No se recompiló Win32 localmente ni se ejecutó el conjunto completo de v0.10 en este entorno. La CI heredada PSP de v0.9 falló al construir el port; no forma parte de la certificación de PC y se conserva sin cambios.

### v0.11 — validación dirigida

La CI portable v0.10 (run 49580954178) terminó correctamente; el build heredado PSP volvió a fallar y el build general todavía figuraba pendiente al consultarlo. Se añadieron dos pruebas CTest Release y se ejecutaron localmente: 256 configuraciones de preferencias y 324 comparaciones de copia de tiles contra referencia, incluyendo formatos 16/32 bits, tamaños hasta 1024 por eje, padding y entradas inválidas. No se ha recompilado el launcher Win32 ni se ha ejecutado el juego de esta revisión; no se afirman mejoras de FPS. El helper de copia se verifica independientemente y el backend real PcD3D9Textures.cpp pasó el test de integración con dispositivo D3D9 simulado, incluyendo la actualización de tiles y fallback de formato. Los tres targets dirigidos (preferencias, copia y backend mock) pasaron 3/3 tanto en Release como con ASan/UBSan. No se ha ejecutado el conjunto completo de v0.11 en esta sesión.

### v0.12 — validación dirigida

La CI portable v0.11 (run 49583519187) terminó correctamente. Se ejecutaron localmente 2/2 targets Release y 2/2 ASan/UBSan: preferencias (1.792 combinaciones de perfil, flags, distancia y ventana, además de archivos antiguos e inválidos) y backend D3D9 mock (alternancia de atlas, límite de 256 hijos, borrado/recreación, limpieza, desvinculación fallida y reintento). No se ha ejecutado el conjunto completo v0.12 aquí ni compilado Win32. El cambio de búsqueda es algorítmico, no un benchmark de FPS. El fallo de CI PSP v0.11 se debía a bash ./build_psp.sh inexistente en raíz; se corrigió la invocación y la raíz de fuentes, falta probar el toolchain real. La CI Windows automática se limita a rutas relevantes; sin garantía de ejecutables hasta que termine correctamente.

### v0.13 — validación dirigida y CI

La CI portable v0.12 (run 49588591172) terminó correctamente. Windows x86 había restaurado dependencias y comenzado la compilación en run 49588591297; no había certificado EXE al consultar. PSP run 49588591224 llegó a CMake tras la corrección de ruta, pero falló por ausencia de external/zlib/contrib/minizip/ioapi.c y por intentos de usar apt-get en una imagen sin dicho gestor. Se añadió preparación de dependencias y soporte de apk/apt-get; queda verificar el port.

Visibilidad v0.13: 2.696 casos diferenciales exactos contra v0.7, en Release y ASan/UBSan. Baseline v0.12 reconstruida localmente con SHA de blob idéntico a GitHub (649940cd6b24eba4de8fba941a3cb8f550f77ad7). GCC local -O3, 21.568 cálculos por medición, alternadas: baseline 566,572 / 570,248 / 576,252 ms; v0.13 291,082 / 314,129 / 305,062 ms. Mediana: 46,5% menos tiempo en esta función sintética; no FPS. No se ha ejecutado el juego ni compilado el launcher Win32 de esta revisión en este entorno. El resto de la CI está pendiente.

## Reproducir pruebas

Desde raíz, con Python y CMake:

```sh
python3 scripts/build_low_spec_proto.py
cmake -S tools/low-spec-launcher -B build/low-spec-tests -DCMAKE_BUILD_TYPE=Release
cmake --build build/low-spec-tests --parallel 2
ctest --test-dir build/low-spec-tests --output-on-failure
python3 scripts/test_low_spec_perf.py
python3 scripts/test_low_spec_package.py
python3 scripts/test_restore_low_spec_deps.py
python3 scripts/test_prepare_low_spec_deps.py
```

En Windows usar py -3 si python3 no existe. Los mocks D3D9 solo se construyen fuera de Windows; el número de pruebas puede variar. La CI portable contiene la configuración de sanitizadores. El empaquetador verifica PE32 x86, entrypoint, imports estáticos principales, recursos y hashes; no cubre delay-load, imports dinámicos, dependencias transitivas o compatibilidad XP/7.

## Medición física

1. Construir v0.13 en Windows y ejecutar VERIFY-D3D9.bat; comprobar los cuatro perfiles.
2. Mundo nuevo y copia de mundo existente: caminar cinco minutos, cargar chunks, romper y colocar bloques, revisar iluminación y animaciones, guardar/recargar, redimensionar y minimizar/restaurar. Repetir opciones experimentales por separado y juntas.
3. LAN entre dos clientes, servidor Java compatible, cuenta Microsoft propia, reconexión, chat, bloques y chunks. Nunca registrar tokens.
4. Mismo equipo, semilla, recorrido y duración para cada perfil. Calentamiento 60 s, medición 120 s. Activar la captura desde el launcher: low-spec-perf.csv junto al EXE, sobrescrito por captura, máximo 30 minutos. Mide intervalos de intentos de presentación, errores, backbuffer y memoria del proceso muestreada cada segundo; no GPU time, VRAM ni RAM total. Guardar cada CSV por separado.
5. Generar reporte:

```sh
python scripts/report_low_spec_perf.py ruta/al/low-spec-perf.csv --start 60 --end 180
```

Registrar CPU, GPU, driver, RAM física, Windows, perfil, resolución y flags. Para la meta 30 FPS examinar FPS de presentaciones, p95/p99, pausas y errores. La meta de 512 MB se refiere al equipo completo. No promover greedy o GUI nativa sin medir ventajas y revisar artefactos.

## Próximas prioridades

| Área | Estado / acción |
|---|---|
| Build v0.13 Windows y CI | Ejecutar y comprobar artefactos |
| CPU y terreno | Medir generación, iluminación y reconstrucción; atacar tirones según perfiles |
| Memoria | Medir chunks, cachés, texturas y uso total del sistema |
| GPU | Medir lotes, estados redundantes y coste real de greedy |
| Audio y entidades | Perfilar antes de cambiar comportamiento |
| Compatibilidad | Atom N270/GMA 950, Windows y drivers antiguos, no asumir XP/7 |
| Jugabilidad y red | Pruebas físicas de guardado, LAN y autenticación real |

No hay certificación de 30 FPS sostenidos, 512 MB ni online real en el equipo objetivo.

### 0.13.1 — regresión de fuentes

Capturas del usuario confirman que reparar assets.pak recuperó skins y botones; persisten trazos en fuentes. Se identificó que el backend D3D9 no restauraba la política de muestreo al cambiar de textura. El cambio guarda filtros por textura, incluidos los tiles repetibles, y añade 100 alternancias en el mock y una comprobación de independencia entre etapas. Prueba aún pendiente de CI y de verificación visual Windows; no se afirma que resuelva todos los artefactos.

### 0.13.2 — comprobaciones locales

CI v0.13.0 Windows y portable aprobadas (runs 49591679980 y 49591680384). Las de v0.13.1 terminaron en cuatro segundos, sin pasos disponibles y con error 404 al consultar logs; no hay diagnóstico del servicio ni compilación Windows certificada de esa revisión. Se reconstruyeron localmente los blobs del backend de texturas v0.13.1 y sus pruebas con SHA idénticos a GitHub; su mock pasó Release y ASan/UBSan. v0.13.2 añade sincronización de etapas, inyección de fallos y reintentos, y una prueba de proyección de 49 tamaños (perspectiva bit a bit igual y desplazamiento de -0,5 píxel por eje en ortográfica). Texturas y proyección pasan ambos modos; contexto D3D9 mock pasa Release. Las rutas de integración Win32 y el resultado visual aún no están certificados. No se modifican los paquetes de recursos.


### Compilación portable local v0.13.7

Se incorporó un helper PowerShell/BAT que puede ejecutarse desde el ZIP de la rama extraído, sin Git instalado en Windows ni carpeta `.git`. Copia el código al staging temporal, descarga el autoextraíble oficial de MSYS2, verifica SHA-256 mediante el digest de GitHub o su archivo oficial `.sha256`, prepara el toolchain, restaura las dependencias fijadas, compila con MinGW32 usando un solo trabajo y ejecuta CTest y verificaciones de inicio antes de empaquetar. Git se instala solo dentro de MSYS2 temporal para restaurar dependencias. La implementación se revisó estáticamente, pero **no se ejecutó en Windows**; no se afirma que el build haya pasado ni que exista un nuevo EXE validado. El paquete previsto es deliberadamente sin assets.
