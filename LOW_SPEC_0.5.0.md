# LowSpec 0.5.0 — desarrollo

## Cambios

- PS2 y PSP limitan el backbuffer Direct3D 9 a 640x360 y 480x272 respectivamente, manteniendo proporciones y sin ampliar resoluciones pequeñas. La presentación windowed DISCARD escala todo el framebuffer (incluida la interfaz) al tamaño de la ventana. No es render 3D separado de GUI. Equilibrado y PC antigua mantienen resolución nativa al redimensionar.
- Las dimensiones consultadas por Display y la posición absoluta del cursor usan el backbuffer real; el movimiento relativo conserva unidades de ventana. Se evita Reset cuando cambia la ventana pero no el tamaño efectivo y se evita bajar a 1x1 durante minimización. Las pruebas del contexto usan D3D9 y GLFW simulados, no un controlador real.
- Se recuperó el commit exacto del comentario del ZIP original: `5692302d45474beafa0c0ed5428a8ef570c96508`. `scripts/restore_low_spec_deps.py` exporta archivos versionados de los seis submódulos requeridos desde una copia local original en ese commit, comprueba gitlinks, revisiones y cambios locales y no sobreescribe dependencias no vacías. Requiere Python 3.9+ y Git. No obtiene una copia original ni descarga nada.
- `scripts/build_low_spec_proto.py` genera `resources/proto/proto.pak` a partir de las 27 tablas `.ocproto` existentes, sin red. El CMake principal ya copia este archivo junto al juego. El script BAT lo copia también al recompilar. No se modifica el código de autenticación o red.
- `scripts/package_low_spec.py` comprueba encabezados PE32 x86, estructura MCPK y recursos mínimos y produce un ZIP local con hashes, excluyendo mundos y cuentas. No verifica importaciones de DLL, integridad de toda la distribución ni jugabilidad; no redistribuir los recursos propietarios. Si falta assets.pak, BUILD-LOW-SPEC.bat termina con código 2 (compilado pero no listo para jugar).

## Construcción local

1. En una copia original que tengas disponible, verifica la revisión indicada e inicializa los submódulos de esa revisión. En el directorio LowSpec: `py -3 scripts/restore_low_spec_deps.py "C:\ruta\original"`. Alternativamente pasa esa ruta a `BUILD-LOW-SPEC.bat` la primera vez. Si ya tienes dependencias instaladas, no vuelvas a ejecutar la restauración sobre ellas.
2. Instala MSYS2 MinGW32 (i686 gcc/g++, ninja), CMake Windows, Python y FFmpeg. Ejecuta el generador original de recursos con una copia legítima de Minecraft; coloca los PAK locales resultantes en `salida/`. Puedes usar `py -3 build_assets_gui.py --cli --out salida --only assets.pak,newfeatures.pak` con sus entradas originales. El generador de recursos del upstream puede requerir archivos de diferencia no presentes en este ZIP.
3. Ejecuta `BUILD-LOW-SPEC.bat`. Solo si los ejecutables y recursos pasan las comprobaciones estructurales, se abre el launcher y se crea `dist/OptiCraft-LowSpec-local.zip` en tu equipo. Si faltan recursos, no se abre el launcher automáticamente.

## Validación

- 9/9 CTest en Release y 9/9 con ASan+UBSan en Linux.
- Pruebas de límites de resolución: 2 x 315 x 128 = 80.640 tamaños (más casos explícitos), límites y relación de aspecto.
- Contexto real compilado contra mock de D3D9: inicialización, resize, minimización, restauración y simulación de pérdida de dispositivo.
- Las 27 tablas se cargan mediante el lector original en modo standalone y ruta explícita al PAK (sin archivos sueltos en el directorio de pruebas).
- Restauración offline probada con submódulo Git sintético, revisión errónea, archivo modificado, exportación y rechazo de overwrite. Comprobaciones de empaquetado rechazan archivos PE y MCPK truncados.
- La compilación real de Windows sigue bloqueada: faltan fuentes de submódulos, compilador i686 MinGW y assets.pak. El entorno no tiene acceso de red para recuperarlos. No se generaron ni probaron ejecutables Windows. No se certificó D3D9 real, la interfaz, FPS, RAM, LAN o Microsoft online. Greedy meshing y resolución 3D separada de GUI pendientes. No se han efectuado cambios en repositorios remotos.
