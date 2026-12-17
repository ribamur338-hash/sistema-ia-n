> Extensión0.71: compositor común para dos ventanas; sustituye el backing independiente de0.70 y su estado interno. Interfaces Frame68/Cursor69 y cola pública PS/2 preservadas. Consulte compositor71_abi.md; lo siguiente es documentación histórica.

# Ventana nativa 0.70

## Uso y dibujo

`window open`, `window`, `window close`. Ventana única 200×120, posición inicial centrada horizontalmente, y=40. Barra superior de24px: botón izquierdo inicia arrastre conservando el desplazamiento del punto de agarre; franja derecha de24px cierra. El contenido no arrastra. Soltar cancela captura. La ventana completa permanece dentro de la resolución. Estado indica open/closed/unavailable, x/y, dragging, error y pages. Cierre y apertura repetidos son idempotentes.

Usa rect68_impl, glyph y el escritor raw de Frame68. La lectura lógica reutiliza load68 de0.69, o SAVE69 si tapa el cursor. No añade aritmética de direcciones de framebuffer ni nuevo acceso físico a VRAM. La restauración usa raw y actualiza el fondo del cursor si se superpone. Dibujo de ventana usa el mismo escritor con painting=1 para no confundirse con escrituras de fondo.

Orden de capas: fondo lógico/consola/video test, ventana, cursor69. Raw intercepta primero el fondo bajo ventana: actualiza backing RAM y conserva el overlay; fuera de ella pasa por la composición de cursor existente. Al retirar ventana, restaura antes de capturar una posición nueva, con lo que también resuelve movimientos que se solapan. Los colores guardados son valores nativos uint32 con2/3/4bytes significativos; no hay reconversión RGB al restaurar. Captura excluye los píxeles visibles del cursor. Textos nuevos, scroll, clear, rectángulos y video test actualizan el fondo guardado.

Sin VBE, open informa error1 y no reserva ni dibuja; consola VGA y PS/2 siguen operativos. Sin memoria, error2 revierte reservas parciales y no captura ni pinta. No se cambia Frame68Info v1 ni Cursor69Info v1.

## Memoria y eventos

Window70Info v1 en0x9e00..0x9fff, antes de la tabla de páginas0xa000, dentro de la página convencional reservada RW/NX. Tamaño496bytes, estructura en window70.h. Init limpia512bytes antes del dibujo inicial; no confía en RAM cero. Fondo en24páginas PMM de4KiB por ventana (96KiB para96000bytes de píxeles); índices calculados por página, no exige continuidad física. Las páginas son propiedad PMM del módulo y su mapeo identidad se mantiene NX. Cierre libera las24; reservas fallidas también revierten. No mantiene caché después del cierre. Pila nativa auditada, sin globales escribibles ni relocaciones.

Mouse66 conserva íntegros layout/cola pública, acumulados, botones y rueda. Copia cada paquete validado a una cola privada de12 entradas en Window70Info, incluso cuando la cola pública está llena. El único añadido en IRQ es la copia, sin dibujo ni asignaciones. Servicio en console_loop y entrada a salida gráfica, detrás de cursor69. IF=0 en UP mantiene consistencia. Reproduce posiciones/transiciones pendientes; al último paquete sincroniza con la posición visible del cursor para conservar su semántica de acumulados y límites. No avanza tail/count del ratón público: `mouse` conserva sus eventos y política previa de desbordamiento.

Si la cola privada pierde paquetes, descarta la secuencia incompleta, resincroniza posición/botones, cancela arrastre y mantiene error3 visible. Se requiere soltar y pulsar de nuevo para otro gesto. Evita ejecutar un cierre a partir de una transición incompleta. Este caso no garantiza reproducir movimientos intermedios durante bloqueos largos. Solo botón izquierdo tiene acciones gráficas; los demás y la rueda siguen como eventos.

## Validación dirigida

`test_window70.py std cirrus fallback`: arranque, frame/título/contenido/X, memoria24páginas y recuperación al cerrar, apertura idempotente, PS/2 real para arrastrar/soltar/cerrar, clic sobre contenido, cuatro límites, conservación exacta del área superior del framebuffer, restauración de todos los80×25 caracteres mediante oráculo independiente de shadow/fuente/caret, clear/scroll, video test bajo ventana, botones/rueda y cursor visible encima. Verifica hashes de imagen y discos. Fallback usa una imagen de prueba con handoff VBE desactivado; no simula una BIOS física defectuosa. No se repiten suites históricas. Resultados y captura en docs/window70-results.json y docs/window-0.70.png.

No se valida hardware real, formatos distintos de24/32bits, ni inyección de agotamiento PMM o desbordamiento privado; esas rutas se revisan en código. Composición limitada a escritores que usan las funciones nativas existentes, igual que cursor69. Sin escritorio, múltiples ventanas, transparencia ni cambio de resolución.
