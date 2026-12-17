# Arquitectura y optimizaciones vigentes

## Componentes

- `src/pc/render/d3d9/`: contexto, mallas, texturas, estados y display lists D3D9.
- `src/pc/render/`: terreno compacto, materiales, visibilidad Legacy.
- `src/platform/world/`: política de distancia y otros límites compartidos.
- `src/net/minecraft/src/`: lógica de juego, chunks, guardado, red y protocolos.
- `tools/low-spec-launcher/`: launcher Win32, perfiles, CTest, mocks D3D9 y referencias diferenciales. Las referencias de v0.7 son necesarias para los tests; no eliminarlas por ser antiguas.
- `scripts/`: dependencias, empaquetado, protocolos, telemetría y pruebas Python.
- `src/ps2/`, `src/wii/`, `src/3ds/` y toolchains: código heredado útil como referencia de optimización y para sistemas compartidos. No se ha retirado.

## Render y memoria

| Perfil | VB dinámico inicial | Caché de geometría (payload) | Lote máx. | Entradas |
|---|---:|---:|---:|---:|
| Equilibrado | 512 KiB | 12 MiB | 3 MiB | 12 |
| PC antigua | 256 KiB | 6 MiB | 2 MiB | 8 |
| PS2 | 128 KiB | 3 MiB | 1 MiB | 6 |
| PSP extremo | 128 KiB | 1 MiB | 512 KiB | 4 |

- El VB puede crecer para un dibujo individual. Ring alineado por stride con NOOVERWRITE y DISCARD al iniciar, envolver o si el driver rechaza NOOVERWRITE. Offset de vértice correcto, límites MaxPrimitiveCount/MaxVertexIndex, liberación y reset seguro. La caché agrupada invalida display lists reconstruidas y desaloja antes de reservar. Los presupuestos no incluyen copias de driver ni RSS.
- Conversión directa de mallas retenidas y dinámicas al VB bloqueado, sin vector intermedio; se omiten normales innecesarias. Una malla de 10.000 vértices de 32 bytes evita un payload intermedio de 320.000 bytes.
- Nibble planes Legacy de 2.048 bytes (metadatos, luz de bloque, cielo y Add opcional) representan valores uniformes 0/15 sin asignación privada. Escritura distinta materializa datos. Compacción en importaciones masivas y limpieza de cielo, no tras cada escritura. Serialización const con buffers compartidos, formato guardado/red intacto. Tres planos uniformes ahorran 6.144 bytes por sección; 1.000 secciones, 5,859 MiB de payload, no RAM total.
- Atlas de terreno/ítems de baja precisión en PS2/PSP: A4R4G4B4, fallback A8R8G8B8. Cuantización redondeada, alfa extremo preservado, error máximo 8 por canal. 256×256 sin mipmaps: 128 frente a 256 KiB. Fuentes y texturas de alta precisión permanecen en 32 bits. Validación de bounds, pitch y actualización, invalidación de estados. Caché de píxeles Legacy conserva el atlas de ítems hasta su consumo.
- Terreno compacto: 4 vértices de 24 bytes por cara en lugar de 6 (96 frente a 144); índice compartido mantiene triangulación, UV, luz, color y winding. Cuadrícula horizontal 5×5/7×7/9×9, cinco secciones verticales. Radios de caché/descarga 5/6 conservados; no cambia retención de red.
- Oclusión v0.8: semillas de aire solo en caras fronterizas; una componente conectada a las seis caras permite detener la búsqueda. Se escribe cada entrada de cola antes de leer. Matriz de visibilidad equivalente a v0.7 en los tests diferenciales.

## Opciones experimentales

Ambas están desactivadas inicialmente en el launcher; comparar por separado y juntas. No confundir solicitud de una opción en telemetría con activación efectiva.

- **Greedy meshing** (`OPTICRAFT_D3D9_GREEDY=1`): une caras coplanares opacas compactas con iguales textura, orientación UV, color y luz. Hasta cuatro materiales por sección, mínimo 16 caras de ahorro por material, tiles repetibles individuales de 16×16 (hasta 256; 256 KiB de píxeles ARGB8888 más overhead). Puede reducir 256 caras uniformes a una, pero cambios de textura y pérdida de detalle de atlas HD pueden perjudicar el resultado. Mantiene caras no elegibles y fallback si falla captura/preparación; actualización de tile rechazada puede mostrar datos anteriores hasta reintento. v0.8 descarta materiales sin ahorro suficiente antes de ordenar y restringe el barrido a su caja de caras.
- **GUI nativa** (`OPTICRAFT_D3D9_NATIVE_GUI=1`): target 3D reducido y escalado al backbuffer nativo antes de HUD; no para anaglifo/pantalla dividida. Reutiliza superficies y las libera al reset. Si falla target/blit, desactiva la ruta durante esa sesión y puede volver a resolución nativa. Usa VRAM adicional. Sin esta opción, PS2/PSP limitan todo el framebuffer a 640×360 / 480×272 preservando proporción (por ejemplo 480×270 en 1080p); mapea cursor al tamaño efectivo, evita Reset redundante y 1×1 al minimizar.

## Selección del renderer PC

La selección respeta esta prioridad: argumentos de línea de comandos, preferencia
`renderBackend` de `.minecraft/options.txt`, y finalmente el backend predeterminado
del build. En Windows x86 Legacy, el predeterminado es Direct3D 9; en builds PC
sin soporte D3D9 es OpenGL. El launcher Win32 de Lite pasa
`--d3d9 --require-d3d9`, por lo que no acepta un fallback silencioso.
Al iniciar el EXE directamente sin `--require-d3d9`, un fallo de inicialización
D3D9 puede continuar con OpenGL. `--gl` y `--software` fuerzan los otros
backends. El rasterizador por CPU solo se activa por selección explícita.

El build conserva GLFW y el backend OpenGL alternativo aunque D3D9 sea el
predeterminado del perfil Legacy: no es una distribución D3D9-only.

## Launcher y red

Launcher nativo, sin descarga de juego ni contraseñas; oculta su ventana mientras corre el juego. `OPTICRAFT_D3D9_PROFILE=0..3` fija presupuestos; `--require-d3d9` impide fallback silencioso a OpenGL. `--window-size WxH` fija tamaño inicial, no necesariamente framebuffer exacto. Los cuatro perfiles desactivan AA, luces dinámicas y texturas conectadas; limitan efectos, partículas y animaciones según perfil.

Conserva el adaptador de protocolos, autenticación Microsoft e importación de cuentas propios de Heritage. `scripts/build_low_spec_proto.py` empaqueta 27 tablas existentes offline. Player Settings permite iniciar sesión con cuenta propia; Multiplayer selecciona servidor. La compatibilidad real depende del upstream y del servidor. No modificar credenciales ni protocolos para ganar FPS. Legacy heredado altera parte de IA, ticks y generación de terreno; la paridad con la edición estándar no está garantizada.

## Cambios v0.9

La búsqueda de visibilidad conserva orden y límites de los seis vecinos, sin los arrays temporales por celda. Las rutas de dibujo y desactivación de textura comparten la caché de vinculación; una llamada fallida queda inválida para reintento, incluso con el mismo ID. La limpieza de texturas ya no registra una desvinculación fallida como válida. El launcher guarda preferencias locales al jugar, con lectura compatible del número de perfil antiguo; Rendimiento usa fpsLimit=0 en lugar de 2. No cambia los cuatro presupuestos ni los protocolos.

## Cambios v0.10

La compactación de caras supervivientes agrupa los memmove por rachas contiguas; por ejemplo, 128 caras consecutivas posteriores a una cara eliminada requieren una llamada en lugar de 128. No cambia bytes, orden ni geometría. Es una reducción de llamadas, no una medida de FPS. Se descartó la variante de agrupación de materiales con un único Group porque los microbenchmarks mostraron regresión frente a v0.9. El launcher consulta RAM total visible para Windows y procesadores lógicos; su política sugiere PSP para <=1 GiB o un procesador, PS2 para <=2 GiB, PC antigua para <=4 GiB o <=2 procesadores, Equilibrado en el resto; si faltan datos sugiere PC antigua. No mide GPU ni habilita experimentos automáticamente.

## Cambios v0.11

La distancia del perfil es configurable (32/48/64 bloques) sin cambiar resolución, presupuesto D3D9 ni radios de retención de chunks. La cuadrícula gráfica pasa entre 125, 245 y 405 secciones según el ajuste; el valor por defecto sigue siendo el del perfil. En D3D9 los tiles repetibles de 16 píxeles de ancho y formato BGRA32 se copian por filas respetando pitch; en el resto de tamaños se calculan los 16 offsets horizontales una vez antes del bucle. ARGB4444 conserva la expansión de nibbles y todos los formatos conservan las coordenadas de nearest-neighbour originales. El número de copias de 4 bytes baja de 256 a 16 copias de 64 bytes en la ruta rápida (comparación de código, no tiempo medido).

## Cambios v0.12

El launcher aplica ventana inicial y distancia independientemente mediante preferencias compatibles hacia atrás. El framebuffer PS2/PSP mantiene su política anterior. El backend de tiles repetibles mantiene un índice de 256 enteros (1 KiB en x86) para el último atlas solicitado: en el mismo atlas evita recorrer hasta 256 registros y consulta el mapa por ID; al cambiar de atlas reconstruye el índice. Borrado de hijos/padres y limpieza global invalidan entradas; las actualizaciones dirty se conservan. Un cambio frecuente entre atlas puede no mejorar el rendimiento. No se han medido tiempos ni FPS de esta revisión.

## Cambios v0.13

El flood fill conserva una copia de los 4.096 bytes de opacidad como tabla de visita. Cualquier byte no nulo representa una celda bloqueada o ya visitada; las celdas de aire se marcan al encolarse. Se evita leer dos tablas por candidato, conservando orden de exploración y shortcut previo. La memoria temporal no aumenta. El launcher usa los colores de sistema, incorpora acceso a la carpeta y reserva su timer antes de iniciar el proceso. Si el guardado de preferencias falla, no inicia el juego ni aplica opciones; los códigos de error se muestran en pantalla. No se certifica todavía la UI Win32 en hardware.

## Corrección de muestreo v0.13.1

Direct3D 9 conserva los filtros por etapa, no por textura. Cada registro conserva ahora MIN/MAG/MIP, clamp y anisotropía; el backend aplica la política cuando cambia la vinculación, incluso en tiles repetibles, y mantiene la caché existente de estados. Se elimina la restauración especial basada en el estado de la textura previa. Esta corrección no cambia assets ni resolución.

## Corrección v0.13.2

La proyección ortográfica D3D9 desplaza el clip X en -1/viewportWidth e Y en +1/viewportHeight (medio píxel hacia arriba e izquierda en pantalla). La transformación perspectiva y la conversión de profundidad se conservan. Los cambios de tamaño invalidan la matriz. Si una textura está enlazada en ambas etapas, sus parámetros se sincronizan y los fallos invalidan el estado para reintento. No se cambia el presupuesto de memoria ni la resolución.
