# Arquitectura y optimizaciones vigentes

## Componentes

- `src/pc/render/d3d9/`: contexto, mallas, texturas, estados y display lists D3D9.
- `src/pc/render/`: terreno compacto, materiales, visibilidad Legacy y renderizado OpenGL.
- `src/pc/tuning/PcLegacyTuning.h`: presupuestos y límites del perfil PC Legacy.
- `src/platform/world/` y `src/platform/chunks/`: políticas compartidas de distancia, caché, oclusión y streaming.
- `src/platform/`: backends de escritorio para renderizado, entrada, audio, almacenamiento y recursos.
- `src/net/minecraft/src/`: lógica de juego, chunks, guardado, red y protocolos.
- `tests/low-spec/`: pruebas CTest del renderer y del perfil de bajo consumo, mocks D3D9/Windows y referencias diferenciales. Las implementaciones de referencia independientes son necesarias para los tests diferenciales; no eliminarlas.
- `scripts/`: dependencias, empaquetado, protocolos, telemetría y pruebas Python.

## Presupuestos gráficos D3D9

El motor lee `OPTICRAFT_D3D9_PROFILE` como un único dígito de `0` a `3`. Los niveles 0 y 1 conservan la resolución interna solicitada; el nivel 2 limita el área de renderizado a 640×360 y el nivel 3 a 480×272, sin cambiar el tamaño de la ventana. Si la variable no está definida o no contiene un valor válido, se usa el presupuesto predeterminado y la resolución nativa.

## Render y memoria

| Nivel D3D9 | VB dinámico inicial | Caché de geometría (payload) | Lote máx. | Entradas |
|---:|---:|---:|---:|---:|
| 0 | 512 KiB | 12 MiB | 3 MiB | 12 |
| 1 | 256 KiB | 6 MiB | 2 MiB | 8 |
| 2 | 128 KiB | 3 MiB | 1 MiB | 6 |
| 3 | 128 KiB | 1 MiB | 512 KiB | 4 |

- El VB puede crecer para un dibujo individual. Ring alineado por stride con NOOVERWRITE y DISCARD al iniciar, envolver o si el driver rechaza NOOVERWRITE. Offset de vértice correcto, límites MaxPrimitiveCount/MaxVertexIndex, liberación y reset seguro. La caché agrupada invalida display lists reconstruidas y desaloja antes de reservar. Los presupuestos no incluyen copias de driver ni RSS.
- Conversión directa de mallas retenidas y dinámicas al VB bloqueado, sin vector intermedio; se omiten normales innecesarias. Una malla de 10.000 vértices de 32 bytes evita un payload intermedio de 320.000 bytes.
- Nibble planes Legacy de 2.048 bytes (metadatos, luz de bloque, cielo y Add opcional) representan valores uniformes 0/15 sin asignación privada. Escritura distinta materializa datos. Compacción en importaciones masivas y limpieza de cielo, no tras cada escritura. Serialización const con buffers compartidos, formato guardado/red intacto. Tres planos uniformes ahorran 6.144 bytes por sección; 1.000 secciones, 5,859 MiB de payload, no RAM total.
- Terreno compacto: 4 vértices de 24 bytes por cara en lugar de 6 (96 frente a 144); índice compartido mantiene triangulación, UV, luz, color y winding. Cuadrícula horizontal 5×5/7×7/9×9, cinco secciones verticales. Radios de caché/descarga 5/6 conservados; no cambia retención de red.
- Oclusión por conectividad: semillas de aire solo en caras fronterizas; una componente conectada a las seis caras permite detener la búsqueda. Se escribe cada entrada de cola antes de leer. Matriz de visibilidad equivalente a la implementación independiente de referencia en los tests diferenciales.

## Perfil CPU PC Legacy

El perfil `PC_LEGACY_BUILD` se activa con los presets `gcc32-legacy-release` y `linux32-legacy-release`. El perfil PC normal no activa estas reducciones. Legacy prioriza carga de CPU y trabajo incremental; no impone un límite total de RAM ni un formato de mundo distinto.

- **Chunks y generación:** radio visible de 4 chunks, cinco secciones verticales, caché de 5 y descarga a partir de 6. La cola de generación tiene un máximo de 6 solicitudes; utiliza un único worker y limita las solicitudes/publicaciones a una por tick. El prefetch procesa un chunk cada cuatro frames.
- **Construcción y render:** la construcción de chunks trabaja en pasos de 1.024 bloques, con pasos de hasta 2.500 μs y un presupuesto de 5 ms por build de chunk. Se agrupan reconstrucciones de malla y se difieren durante la población del terreno. El scheduler limita las actualizaciones de iluminación a 96 por frame y 1.500 μs.
- **Entidades e IA:** limita la población viva a 32 mobs, espacia el spawn a cada cuatro ticks y reduce la frecuencia de IA por distancia. Las entidades lejanas actualizan IA cada cuatro ticks; las intermedias, cada dos. La búsqueda de caminos usa un presupuesto de tres solicitudes por tick y un máximo de 300 nodos.
- **Cálculo y colisiones:** habilita matemáticas float en vértices, IA, fluidos, explosiones y generación; usa lecturas rápidas de bloques, snapshots directos de secciones, worksets de render, colisiones de bloques rápidas y salidas tempranas.
- **Efectos secundarios:** omite partículas del mundo, lluvia/nieve, efectos de cámara y sombras de entidades en este perfil.

La generación Legacy también modifica el trabajo de terreno: utiliza ruido float, altura precalculada, un pase de superficie rápido, generación incremental y una cantidad de octavas distinta. Esas decisiones pueden cambiar detalles de la simulación y del terreno; no se deben describir como una optimización visualmente idéntica al perfil estándar. Los valores se mantienen centralizados en `src/pc/tuning/PcLegacyTuning.h`.

## Opciones experimentales

Ambas están desactivadas por defecto; comparar por separado y juntas. No confundir solicitud de una opción en telemetría con activación efectiva.

- **Greedy meshing** (`OPTICRAFT_D3D9_GREEDY=1`): une caras coplanares opacas compactas con iguales textura, orientación UV, color y luz. Hasta cuatro materiales por sección, mínimo 16 caras de ahorro por material, tiles repetibles individuales de 16×16 (hasta 256; 256 KiB de píxeles ARGB8888 más overhead). Puede reducir 256 caras uniformes a una, pero cambios de textura y pérdida de detalle de atlas HD pueden perjudicar el resultado. Mantiene caras no elegibles y fallback si falla captura/preparación; actualización de tile rechazada puede mostrar datos anteriores hasta reintento. La implementación descarta materiales sin ahorro suficiente antes de ordenar y restringe el barrido a su caja de caras.
- **GUI nativa** (`OPTICRAFT_D3D9_NATIVE_GUI=1`): target 3D reducido y escalado al backbuffer nativo antes de HUD; no para anaglifo/pantalla dividida. Reutiliza superficies y las libera al reset. Si falla target/blit, desactiva la ruta durante esa sesión y puede volver a resolución nativa. Usa VRAM adicional.

## Selección del renderer PC

La selección respeta esta prioridad: argumentos de línea de comandos, preferencia
`renderBackend` de `.minecraft/options.txt`, y finalmente el backend predeterminado
del build. En Windows x86 Legacy, el predeterminado es Direct3D 9; en builds PC
sin soporte D3D9 es OpenGL. Puedes iniciar `OptiCraft.exe` con
`--d3d9 --require-d3d9` para impedir un fallback silencioso. Sin ese requisito,
un fallo de inicialización D3D9 puede continuar con OpenGL. `--gl` y
`--software` fuerzan los otros backends. El rasterizador por CPU solo se activa
por selección explícita.

El build conserva GLFW y el backend OpenGL alternativo aunque D3D9 sea el
predeterminado del perfil Legacy: no es una distribución D3D9-only.

## Red y cuentas

Conserva el adaptador de protocolos, autenticación Microsoft e importación de cuentas propios de Heritage. `scripts/build_low_spec_proto.py` empaqueta 27 tablas existentes offline. Player Settings permite iniciar sesión con cuenta propia; Multiplayer selecciona servidor. La compatibilidad real depende del upstream y del servidor. No modificar credenciales ni protocolos para ganar FPS. Legacy heredado altera parte de IA, ticks y generación de terreno; la paridad con la edición estándar no está garantizada.

## Variante Pentium III / memoria reducida

gcc32-pentium3-release es una variante Windows x86 independiente del perfil gcc32-legacy-release (SSE2). Su preset aplica -march=pentium3 -msse -mno-sse2 tanto a C/C++ del proyecto como a las dependencias configuradas por CMake. La prueba LowSpecPentium3TargetTests comprueba que el compilador define SSE1 y no define SSE2/AVX.

El perfil omite SDL3/gamepad y configura OpenAL Soft para SSE1, con extensiones SSE2/SSE3/SSE4 y SSE2 codegen desactivadas. En tiempo de ejecución usa radio visible 2, caché de chunks 3, descarga 4, cola asíncrona 2, prefetch desactivado, máximo 8 mobs y presupuestos más pequeños para mallas, iluminación y pathfinding. D3D9 arranca en perfil 3 (máximo 480×272; 480×270 en 16:9), prioriza profundidad D16 y desactiva MSAA. El buffer estático de reserva para el crash handler pasa de 10 MiB a 1 byte.

Esto reduce cargas concretas, no pone una cuota dura sobre el working set, VRAM ni el heap. El VB dinámico puede crecer si un draw individual lo exige; el mundo, los recursos y las dependencias siguen teniendo costes propios. La validación de 128 MiB debe medir el working set y la memoria disponible del sistema real, no deducirlos de los presupuestos D3D9.
