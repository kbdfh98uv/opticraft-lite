# Arquitectura y optimizaciones vigentes

## Componentes

- `src/pc/render/d3d9/`: contexto, mallas, texturas, estados y display lists D3D9.
- `src/pc/render/`: terreno compacto, materiales, visibilidad Legacy.
- `src/platform/world/`: política de distancia y otros límites compartidos.
- `src/net/minecraft/src/`: lógica de juego, chunks, guardado, red y protocolos.
- `tools/low-spec-launcher/`: launcher Win32, perfiles, CTest, mocks D3D9 y referencias diferenciales. La interfaz dibuja pestañas, botones e interruptores con GDI/GDI+; el fondo de bosque se incorpora como recurso RCDATA del EXE desde `assets/launcher-background.jpg`. `LauncherResources.rc.in` y el target CMake enlazan GDI+, AlphaBlend y OLE para leer ese recurso en memoria. Las referencias de v0.7 son necesarias para los tests; no eliminarlas por ser antiguas.
- `scripts/`: dependencias, empaquetado, protocolos, telemetría y pruebas Python.
- `src/ps2/`, `src/wii/`, `src/3ds/` y toolchains: código heredado útil como referencia de optimización y para sistemas compartidos. No se ha retirado.

## Perfiles gráficos y memoria

Los cuatro renglones de la tabla son perfiles manuales. **Automático** no añade un quinto presupuesto: guarda un modo de selección y resuelve uno de los índices 0–3 con `recommendProfile(ramMiB, logicalCpus)` de `HardwareAdvice.h`. La recomendación se calcula al iniciar el launcher; usa RAM física y procesadores lógicos, no mide GPU. El valor 4 se reserva para Automático en `low-spec-profile.txt`; los valores anteriores 0–3 conservan su significado para no romper preferencias existentes.

## Render y memoria

| Perfil manual | VB dinámico inicial | Caché de geometría (payload) | Lote máx. | Entradas |
|---|---:|---:|---:|---:|
| Equilibrado | 512 KiB | 12 MiB | 3 MiB | 12 |
| Ligero | 256 KiB | 6 MiB | 2 MiB | 8 |
| Muy ligero | 128 KiB | 3 MiB | 1 MiB | 6 |
| Ultra ligero | 128 KiB | 1 MiB | 512 KiB | 4 |

- El VB puede crecer para un dibujo individual. Ring alineado por stride con NOOVERWRITE y DISCARD al iniciar, envolver o si el driver rechaza NOOVERWRITE. Offset de vértice correcto, límites MaxPrimitiveCount/MaxVertexIndex, liberación y reset seguro. La caché agrupada invalida display lists reconstruidas y desaloja antes de reservar. Los presupuestos no incluyen copias de driver ni RSS.
- Conversión directa de mallas retenidas y dinámicas al VB bloqueado, sin vector intermedio; se omiten normales innecesarias. Una malla de 10.000 vértices de 32 bytes evita un payload intermedio de 320.000 bytes.
- Nibble planes Legacy de 2.048 bytes (metadatos, luz de bloque, cielo y Add opcional) representan valores uniformes 0/15 sin asignación privada. Escritura distinta materializa datos. Compacción en importaciones masivas y limpieza de cielo, no tras cada escritura. Serialización const con buffers compartidos, formato guardado/red intacto. Tres planos uniformes ahorran 6.144 bytes por sección; 1.000 secciones, 5,859 MiB de payload, no RAM total.
- Atlas de terreno/ítems de baja precisión en PS2/PSP: A4R4G4B4, fallback A8R8G8B8. Cuantización redondeada, alfa extremo preservado, error máximo 8 por canal. 256×256 sin mipmaps: 128 frente a 256 KiB. Fuentes y texturas de alta precisión permanecen en 32 bits. Validación de bounds, pitch y actualización, invalidación de estados. Caché de píxeles Legacy conserva el atlas de ítems hasta su consumo.
- Terreno compacto: 4 vértices de 24 bytes por cara en lugar de 6 (96 frente a 144); índice compartido mantiene triangulación, UV, luz, color y winding. Cuadrícula horizontal 5×5/7×7/9×9, cinco secciones verticales. Radios de caché/descarga 5/6 conservados; no cambia retención de red.
- Oclusión v0.8: semillas de aire solo en caras fronterizas; una componente conectada a las seis caras permite detener la búsqueda. Se escribe cada entrada de cola antes de leer. Matriz de visibilidad equivalente a v0.7 en los tests diferenciales.

## Opciones experimentales

Ambas están desactivadas inicialmente en el launcher; comparar por separado y juntas. No confundir solicitud de una opción en telemetría con activación efectiva.

- **Greedy meshing** (`OPTICRAFT_D3D9_GREEDY=1`): une caras coplanares opacas compactas con iguales textura, orientación UV, color y luz. Hasta cuatro materiales por sección, mínimo 16 caras de ahorro por material, tiles repetibles individuales de 16×16 (hasta 256; 256 KiB de píxeles ARGB8888 más overhead). Puede reducir 256 caras uniformes a una, pero cambios de textura y pérdida de detalle de atlas HD pueden perjudicar el resultado. Mantiene caras no elegibles y fallback si falla captura/preparación; actualización de tile rechazada puede mostrar datos anteriores hasta reintento. v0.8 descarta materiales sin ahorro suficiente antes de ordenar y restringe el barrido a su caja de caras.
- **GUI nativa** (`OPTICRAFT_D3D9_NATIVE_GUI=1`): target 3D reducido y escalado al backbuffer nativo antes de HUD; no para anaglifo/pantalla dividida. Reutiliza superficies y las libera al reset. Si falla target/blit, desactiva la ruta durante esa sesión y puede volver a resolución nativa. Usa VRAM adicional. Sin esta opción, los builds para PS2/PSP limitan todo el framebuffer a 640×360 / 480×272 preservando proporción (por ejemplo 480×270 en 1080p); mapea cursor al tamaño efectivo, evita Reset redundante y 1×1 al minimizar.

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

Launcher Win32 con tres páginas: Inicio, Configuración y Acerca de. Inicio administra nombres de perfiles locales del launcher (por defecto Franco) en `launcher-users.txt` y `launcher-user-index.txt`; esos nombres no son identidades de cuenta del juego y no escriben `accounts.nbt`, tokens ni mundos. Configuración contiene el modo Automático y los cuatro presupuestos manuales. Automático guarda el valor 4 y resuelve un índice 0..3 con `recommendProfile(ramMiB, logicalCpus)`; los cuatro índices manuales anteriores no cambian. El launcher oculta su ventana durante el juego. `OPTICRAFT_D3D9_PROFILE=0..3` fija presupuestos; `--require-d3d9` impide fallback silencioso a OpenGL. `--window-size WxH` fija tamaño inicial, no necesariamente framebuffer exacto. Los cuatro perfiles desactivan AA, luces dinámicas y texturas conectadas; limitan efectos, partículas y animaciones según perfil.

Conserva el adaptador de protocolos, autenticación Microsoft e importación de cuentas propios de Heritage. `scripts/build_low_spec_proto.py` empaqueta 27 tablas existentes offline. Player Settings permite iniciar sesión con cuenta propia; Multiplayer selecciona servidor. La compatibilidad real depende del upstream y del servidor. No modificar credenciales ni protocolos para ganar FPS. Legacy heredado altera parte de IA, ticks y generación de terreno; la paridad con la edición estándar no está garantizada.
