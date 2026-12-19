# Matriz de validación: Windows x86 de hardware antiguo

## Objetivo y límites

El objetivo principal de la variante Windows de bajo consumo es un PC x86 con Pentium III y 128 MiB de RAM física. La revisión todavía no está certificada en esa máquina. La tabla separa compatibilidad de CPU, compatibilidad de Windows, soporte del controlador gráfico y consumo de memoria: que el EXE sea PE32 y no contenga instrucciones SSE2 no demuestra los otros tres puntos.

El preset gcc32-pentium3-release es un perfil de instrucciones y carga reducida. Desactiva SDL3/gamepad y configura OpenAL Soft para SSE1, sin extensiones SSE2/SSE3/SSE4 ni SSE2 codegen. No fija el consumo total del proceso en 128 MiB. Los presupuestos gráficos limitan cachés iniciales, pero algunos buffers pueden crecer para atender una operación individual; el sistema operativo, el controlador, las texturas, los mundos y las bibliotecas también consumen memoria.

## Matriz de máquinas

| ID | CPU / ISA | RAM física | Sistema operativo | Compilación | Estado |
|---|---|---:|---|---|---|
| P3-128 | Pentium III, SSE1, sin SSE2 | 128 MiB | Registrar versión y service pack exactos | gcc32-pentium3-release | Pendiente |
| P3-256 | Pentium III, SSE1, sin SSE2 | 256 MiB | Registrar versión y service pack exactos | gcc32-pentium3-release | Pendiente |
| P4-512 | Pentium 4, SSE2 | 512 MiB | Registrar versión y service pack exactos | gcc32-legacy-release | Pendiente |
| PC-1G | x86 posterior, SSE2 | 1 GiB o más | Windows probado | gcc32-legacy-release | Pendiente |

Windows 98 SE y Windows XP tienen probes de compilación separados: gcc32-retro-win98-probe y gcc32-retro-xp-probe. Siguen siendo experimentales. El primero deshabilita SSE/SSE2 y usa x87; el segundo elimina servicios opcionales. No conviertas un PE correcto o un inventario de imports en una afirmación de compatibilidad con el sistema operativo.

## Requisitos gráficos que deben comprobarse

1. Registrar fabricante, modelo y versión del controlador. Confirmar que el dispositivo expone Direct3D 9 y los formatos requeridos por el backend.
2. Ejecutar VERIFY-D3D9.bat con perfiles 0–3. En el perfil P3, verificar que el valor por defecto sea 3, que use depth D16 cuando esté disponible y que no solicite MSAA.
3. Probar OpenGL explícitamente con --gl. En equipos cuyo controlador no ofrezca D3D9, medir si OpenGL 1.3 es utilizable. El rasterizador por software es una vía de compatibilidad, no una expectativa de rendimiento para un Pentium III.
4. Registrar resolución física, backbuffer, modo de pantalla, color y profundidad. No asumir que todas las GPU de la época implementan el mismo conjunto de formatos o extensiones.

## Secuencia funcional obligatoria

| Prueba | Acción | Resultado requerido |
|---|---|---|
| B01 | Arranque en frío, menú principal | Sin cierre inesperado ni error de recursos |
| B02 | Crear un mundo nuevo | Generación y primer render completan |
| B03 | Recorrer el mundo durante 10 minutos | Sin bloqueo ni crecimiento de memoria que no se estabilice |
| B04 | Romper/colocar bloques, iluminación y entidades | Simulación consistente dentro de las limitaciones documentadas del modo Legacy |
| B05 | Guardar, salir y volver a cargar | Mundo legible y cambios persistentes |
| B06 | Minimizar, restaurar y redimensionar | D3D9 recupera el dispositivo y continúa presentando |
| B07 | Dejar el menú y el mundo en reposo | Registrar memoria inicial y estabilizada |
| B08 | Cambiar entre perfiles 2 y 3 | Presupuestos y resolución interna corresponden al perfil |
| B09 | Sonido, entrada y mandos | Registrar cada subsistema por separado; no omitir un fallo por probar solo el arranque |

Repetir B01–B06 al menos tres veces y conservar logs/capturas. Mantener separados los resultados de D3D9, OpenGL y software.

## Datos que deben anotarse

- CPU exacta, frecuencia y si el sistema reporta SSE/SSE2.
- RAM instalada, memoria libre al arrancar y memoria libre mínima durante la prueba.
- Versión de Windows, service pack, idioma y arquitectura.
- GPU, memoria de vídeo, controlador y APIs anunciadas.
- Hash SHA-256 del EXE, preset CMake y revisión Git.
- Resolución, perfil D3D9, distancia de render, opciones de efectos y duración.
- Peak working set y private bytes del proceso; memoria disponible del sistema; uso del archivo de paginación.
- Intervalos de frame p50/p95/p99, fallos de Present y estabilidad tras cargar/descargar chunks.

Activar OPTICRAFT_LOW_SPEC_CAPTURE=1 para la telemetría del juego. Esa captura muestrea working set/private bytes y tiempos entre presentaciones; no mide toda la memoria del sistema, VRAM ni el tiempo real de ejecución de la GPU. Complementarla con herramientas del propio Windows.

## Puertas de aceptación

- **CPU:** el test P3 compila como x86, con __SSE__ definido y __SSE2__, __AVX__ y __AVX2__ ausentes. Auditar también las dependencias; el preset aplica los flags a CMAKE_C_FLAGS y CMAKE_CXX_FLAGS.
- **Memoria:** en P3-128 no debe haber paginación sostenida que vuelva injugable el sistema, agotamiento de memoria ni crecimiento no estabilizado después de 10 minutos. Registrar valores reales antes de fijar un umbral absoluto del proceso.
- **Gráficos:** D3D9 debe pasar creación, presentación, reset y recuperación con el controlador probado. Un smoke test no sustituye una partida.
- **Función:** completar B01–B06 y conservar un mundo válido después de reiniciar.
- **Sistema operativo:** declarar soporte solo para la combinación exacta de Windows + dependencias + controlador que se haya ejecutado físicamente.

Hasta completar estas puertas, describir Pentium III/128 MiB como objetivo de diseño, no como hardware compatible certificado.
