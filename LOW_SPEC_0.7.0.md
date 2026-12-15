# LowSpec 0.7.0 — preparación de compilación y certificación

Esta revisión continúa 0.6.0 sin cambiar los perfiles gráficos ni el protocolo de red. No se generaron ejecutables Windows en este entorno.

- `BUILD-AND-PLAY.bat`: entrada guiada de un clic después de instalar Git, Python, MinGW32/CMake/Ninja y FFmpeg. Si faltan los recursos, pregunta antes de utilizar el generador original; requiere Internet y copia legítima. No distribuye recursos propietarios. `BUILD-LOW-SPEC.bat` sigue siendo la vía de compilación con recursos ya disponibles o sin ellos.
- `OptiCraft.exe --d3d9-smoke`: fuerza D3D9 y utiliza la ruta de contexto real para ocho operaciones Clear/Present sin cargar el juego. Código de salida 0 solo si todas las operaciones terminan correctamente. `VERIFY-D3D9.bat` repite el diagnóstico en cuatro perfiles; no valida geometría, mundo ni online. Se recomienda ejecutar con el juego cerrado. La ruta nueva de Windows no pudo compilarse ni ejecutarse en esta sesión.
- Casilla de captura en el launcher: opt-in, desactivada inicialmente; `low-spec-perf.csv` al lado del EXE se reemplaza cada vez que se activa. Registra intervalos entre intentos de presentación D3D9, resultado conservador de cada llamada, dimensiones del backbuffer y memoria del proceso muestreada una vez por segundo. El primer intento establece el origen temporal y no cuenta. Máximo 30 minutos. No registra nombres, cuentas, tokens, servidores ni datos del mundo. La escritura tiene coste; no equivale a GPU time. Los flags de GUI y greedy indican solicitud, no que el driver haya aceptado la ruta. El modo GUI nativa informa tamaño del backbuffer, no del target 3D interno.
- `python scripts/report_low_spec_perf.py ruta/al/low-spec-perf.csv --start 60 --end 180`: resume solo intervalos completos, incluye fallos en el denominador, percentiles de frametime y picos muestreados de working set y memoria privada del proceso. No mide memoria total del sistema ni VRAM; no distingue por sí solo gameplay y menús.
- Empaquetado: comprueba PE32 x86, secciones, RVA del entrypoint, directorio de importación estándar y rechaza DLL de terceros comunes no incluidas. Manifiesto con nombres de DLL importadas y SHA-256. No cubre imports dinámicos, delay-load, dependencias transitivas ni compatibilidad con Windows XP/7. CI Windows ejecuta `--help` del juego y `--self-test` del launcher para comprobar carga del EXE sin recursos ni GPU; no se ejecutó aquí. El workflow portable genera proto.pak antes de compilar incluso si Git lo ignora.

## Validación ejecutada

- CTest Release: 11/11; ASan+UBSan: 11/11 (Linux, código portable y mocks anteriores).
- Pruebas Python: captura, rango temporal, rechazo de CSV corrupto, parser de imports PE con fixtures sintéticos, restauración local de submódulos y preparación automática local: PASS.
- Generación de 27 tablas proto.pak: PASS; lectura de tablas mediante CTest: PASS.
- Reejecutadas pruebas de cuentas y traductor de protocolos originales ya compiladas en sesiones anteriores: PASS (sin cambios en esos archivos).
- Preflight: seis submódulos ausentes; g++ es Linux x86_64, no MinGW32; juego y launcher EXE ausentes; assets ausentes. Git remoto directo falló por DNS. Sin repo OptiCraft del usuario localizado en la búsqueda de GitHub; no se subió código a terceros ni se ejecutó Actions.

## Matriz de aceptación física (pendiente)

1. Compilar x86, comprobar carga de EXE y ejecutar VERIFY-D3D9.bat en la máquina objetivo.
2. Con recursos propios, probar los cuatro perfiles: mundo nuevo, copia de mundo existente, 5 minutos de movimiento, guardar y recargar, cambiar resolución, minimizar/restaurar. Repetir greedy/GUI cada uno y juntos en PS2 y PSP.
3. Probar LAN entre dos clientes, un servidor Java compatible y login Microsoft con cuenta propia; probar desconexión/reconexión, bloques, chat y chunks. No registrar credenciales.
4. Captura por perfil: mismo mundo/semilla, recorrido y duración; calentamiento 60 s, ventana de medición 120 s. Guardar CSV y reporte por separado. Para una meta de 30 FPS estables examinar FPS de presentaciones, p95/p99, pausas y errores; verificar visualmente. Registrar modelo CPU/GPU, RAM física, versión Windows y driver. 512 MB es objetivo de RAM del equipo, no solo working set del proceso. No certificar con capturas de menú ni pruebas mock.
5. Solo tras las pruebas reales, promover las opciones experimentales si mejoran rendimiento sin artefactos. No se garantiza compatibilidad con Windows XP/7: versiones actuales de las dependencias pueden imponer requisitos superiores.
