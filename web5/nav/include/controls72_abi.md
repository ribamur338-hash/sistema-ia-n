> Extensión0.74: compositor y cliente separados por mensajes; estado interno versión4 y estado privado de demo. Consulte messages74_abi.md. Lo siguiente documenta versiones previas.

> Extensión0.73: campo editable con foco y encaminamiento de teclado; estado interno versión3. Consulte text73_abi.md; lo siguiente describe versiones anteriores.

# Controles nativos 0.72

## Demostración y eventos

Cada ventana incluye etiqueta estática Controles nativos en(8,32), botón Incrementar de144×28 en(12,60) y etiqueta dinámica Clics en(8,100). Rectángulos semiabiertos: botón12<=x<156,60<=y<88. Coordenadas locales respecto al origen de la ventana. Solo botón izquierdo activa; etiquetas no tienen acción. No es una API pública de creación dinámica de widgets.

Hit test del compositor decide primero la ventana visible bajo el puntero y la selecciona/trae al frente. El mismo press puede activar un botón de una ventana previamente inactiva si estaba visible. Solo la seleccionada recibe la captura; lo oculto no recibe eventos. Contenido fuera del botón conserva la selección previa sin iniciar arrastre; título y X mantienen su función.

Press dentro del botón establece capture72=id+1, armed72=1, incrementa presses y registra local/last=1. Con botón mantenido no repite activaciones ni arrastra la ventana. Salir desarma y devuelve aspecto normal; reentrar rearma. Release capturado siempre incrementa releases y registra last=2; si sigue dentro del botón de esa misma ventana activa registra además clicks++ y last=3. Fuera cancela, cancels++ y last=4. Una liberación sin captura no crea clic.

Cerrar ventana, abrir otra o perder paquetes cancela la captura; no fabrica liberaciones ni clics. Cierre conserva contadores para diagnóstico hasta reapertura de ese slot; reapertura reinicia solo sus controles. La cancelación por desbordamiento privado conserva error3 del compositor. Los contadores separados permiten observar release aunque last termine indicando click/cancel. Local_x/local_y son int32 y admiten coordenadas negativas al soltar fuera. El texto del contador se actualiza solo después de un clic válido.

## Estado, composición y compatibilidad

Se amplía Compositor71 a versión interna2; prefijo de328bytes intacto. En0x9e00+328 se añaden capture72/armed72 (uint32); en+336 dos Control72 de32bytes: presses, releases, clicks, cancels, local_x, local_y, last, reserved. Tamaño400bytes dentro de512 ya reservados RW/NX. Init limpia toda la reserva. Mouse66 comprueba versión interna2 al copiar a la cola privada. Su ABI/cola pública y los campos del observador anteriores no cambian. IRQ solo copia paquetes, sin dibujo.

No se añaden asignaciones ni fondos. Window_color71 dibuja botón/etiquetas como parte de la ventana usando pack, fuente BIOS y composición común. Se recompone la región de la ventana al cambiar estado/clic; el compositor conserva orden y el cursor queda encima. Fondo común y ciclo de vida de páginas/tablas de0.71 permanecen idénticos. Fuentes Cursor69 y ABI Frame68/Cursor69 intactos. No hay nuevos accesos directos a VRAM. Serialización IF=0/UP por gate existente; pila auditada y binarios sin relocaciones/globales escribibles.

## Validación dirigida y límites

Test_controls72.py ejecuta QEMU std32, Cirrus24 y variante sin handoff VBE. Verifica aspecto normal/pulsado, coordenadas del press, release/click, arrastre fuera/reentrada, etiquetas sin acción, ausencia de clic sin press, controles ocultos, selección de ventana inactiva visible, contador independiente por ventana, coordenadas después de arrastrar, una activación por gesto y render del dígito frente a la fuente BIOS. Comprueba cierre con captura/release posterior, reapertura, video test, restauración byte a byte del área superior, texto contrastado con shadow/fuente/caret tras clear/scroll, memoria recuperada y eventos/cola pública PS/2. Hashes de imagen/discos intactos. Evidencias docs/controls72-results.json; captura docs/controls-0.72.png.

No se repiten suites históricas. Sin pruebas físicas, profundidad16 ni inyección de desbordamiento de cola; las rutas de cancelación por pérdida se revisan en fuente. No hay foco/navegación por teclado ni más controles configurables. La composición mantiene el alcance de escritores coordinados del framebuffer existente.
