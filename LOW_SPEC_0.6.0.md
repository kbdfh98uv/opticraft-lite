# LowSpec 0.6.0 — desarrollo y validación

Continuación de 0.5.0. No es una versión binaria certificada.

## Geometría indexada

La ruta compacta Legacy almacena cuatro vértices de 24 bytes por cara en lugar de seis (96 frente a 144 bytes). Los índices de D3D9 conservan la triangulación. Las pruebas verifican posición, UV, color, luz y winding esperado en las seis orientaciones y los 256 tiles. El ahorro de un tercio corresponde al almacenamiento de vértices de esas caras, no a la RAM global.

## Opciones experimentales (PS2/PSP, desactivadas por defecto)

- **Interfaz nítida** (`OPTICRAFT_D3D9_NATIVE_GUI=1`): renderiza el mundo en una superficie reducida y lo escala al backbuffer nativo antes de dibujar el HUD. En 1080p el perfil PSP puede renderizar el mundo en 480x270. Se excluyen anaglifo y pantalla dividida. Las superficies se reutilizan y se liberan al reset del dispositivo. Si no se admiten los targets o el blit, se desactiva la ruta experimental para esa sesión; puede volver al render nativo completo y perder un fotograma. La opción usa VRAM adicional respecto al modo de framebuffer reducido completo.
- **Fusión de caras** (`OPTICRAFT_D3D9_GREEDY=1`): une caras coplanares del terreno opaco compacto cuando coinciden textura, orientación UV, color e iluminación. Una superficie uniforme 16x16 se convierte en un quad. Mantiene caras no aceptadas y vuelve a la ruta normal si falla la preparación o captura. Usa texturas de repetición individuales de 16x16, actualizadas a partir del atlas; los atlas HD personalizados pierden detalle en esta ruta. Máximo cuatro materiales agrupados por sección, con ahorro mínimo de 16 caras por material. Hasta 256 tiles almacenados (256 KiB de píxeles ARGB8888, más overhead). Los cambios de textura pueden contrarrestar la reducción de polígonos. Un controlador que rechace actualizar un tile ya creado puede mostrar datos anteriores hasta que la actualización se reintente. Validar en hardware antes de recomendar la opción.

El launcher ofrece casillas independientes. Si hay problemas, dejar ambas desmarcadas. La geometría indexada no depende de ellas.

## Construcción

`BUILD-LOW-SPEC.bat` recupera dependencias faltantes con Git y la revisión exacta original, genera el paquete de protocolos y llama al compilador MinGW32. La revisión se confirmó en el repositorio público `https://github.com/erluza/OptiCraftHeritage` (5692302d45474beafa0c0ed5428a8ef570c96508). Las pruebas de restauración automática usan un repositorio temporal local y verifican revisión exacta, idempotencia y rechazo de instalaciones parciales. No se descargaron submódulos reales en esta sesión. No se modifica ningún repositorio remoto.

El workflow Windows x86 es manual y aún no se ejecutó. Los paquetes sin assets se etiquetan BUILD_ONLY_ASSETS_REQUIRED; los paquetes con assets pasan solo comprobaciones estructurales, no pruebas de ejecución. No se incluyen recursos propietarios. Consulte README_LOW_SPEC.md.

## Validación y pendientes físicos

- CTest Linux Release y ASan+UBSan: 10/10 cada uno.
- Pruebas mock del backend de mallas, texturas y contexto D3D9: aprobadas. Incluyen rechazo de formatos, repetición de tiles, cambio de resolución, blit y fallback.
- Geometría: 1536 combinaciones de orientación/tile; seis planos uniformes de 16x16; fronteras de material, luz y huecos.
- Sintaxis C++ de las rutas del juego EntityRenderer, WorldRendererPcLegacy y RenderBlocks: comprobada con los headers de prueba.
- Las 27 tablas proto incluidas cargan en el lector original. No se cambió el protocolo ni la autenticación en esta versión.
- No se pudo compilar el juego Windows completo: faltan seis submódulos, MinGW32, y acceso directo de red desde este entorno. Faltan los recursos de juego para ejecutar.

Pruebas de aceptación en Windows: arrancar con --require-d3d9 en cada perfil; cargar un mundo de prueba (copia, no original), cambiar chunks, romper y colocar bloques, comprobar iluminación y texturas animadas, ampliar y minimizar la ventana, probar ambas opciones experimentales por separado y juntas, guardar y recargar. Probar LAN, servidores de versiones compatibles y cuenta Microsoft propia. Medir FPS, frametimes y RAM durante al menos un recorrido reproducible en hardware objetivo; no certificar 30 FPS ni 512 MB sin resultados reales.
