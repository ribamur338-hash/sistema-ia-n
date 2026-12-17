> Extensión0.71: compositor común para dos ventanas; sustituye el backing independiente de0.70 y su estado interno. Interfaces Frame68/Cursor69 y cola pública PS/2 preservadas. Consulte compositor71_abi.md; lo siguiente es documentación histórica.

> Extensión0.70: 0.70 añade una ventana y observador PS/2 privado; el código del cursor y su ABI se conservan. El driver PS/2 ahora copia paquetes a esa cola gráfica sin consumir la cola pública. Las afirmaciones de binario PS/2 idéntico del documento histórico siguiente corresponden a0.69. Consulte window70_abi.md.

# Cursor gráfico 0.69

Flecha de 16×24, transparente salvo borde negro y relleno blanco. Hotspot superior izquierdo, inicialmente centrado en la resolución VBE. `cursor` muestra visibilidad, posición y diagnóstico; `cursor on` / `cursor off` no cambian los eventos de ratón. No se implementan ventanas, escritorio, aceleración ni acciones de botones.

## Movimiento y eventos

La ruta IRQ12 y el binario PS/2 se conservan byte por byte. El servicio de cursor lee solo magic/versión/ready, acumulados X/Y y número de paquetes de Mouse66 en 0x61400 (X+72, Y+80, packets+64). No lee ni avanza head/tail, no retira eventos ni escribe estado PS/2. Botones y rueda permanecen consultables con `mouse`, con el límite de cola previo sin cambios.

Servicio en console_loop antes de volver a HLT y antes de las operaciones de salida gráfica. Todos los accesos se serializan con IF=0 por N45_GATE, UP. No se dibuja dentro de IRQ. Lee diferencias de acumulados desde el último servicio; puede agrupar varios paquetes durante operaciones largas. Unidades relativas 1:1, X derecha y Y PS/2 invertida para coordenadas de pantalla hacia abajo. Aritmética unsigned y saturación antes de convertir a uint32 evitan desbordamientos de posición. Límites del hotspot: [0,width-1] y [0,height-1]. La parte de la flecha fuera del borde se recorta, sin acceder fuera del modo.

Oculto sigue actualizando posición; al activar se muestra en la posición actual. Sin VBE el cursor queda unavailable y no accede a VRAM; texto y PS/2 siguen disponibles.

## Composición y conservación del fondo

Al dibujar, guarda el valor empaquetado de cada píxel opaco leído de VRAM (2/3/4 bytes según profundidad). Al quitarlo restaura esos mismos bytes, incluidos bits reservados; no reconvierte RGB. Los píxeles transparentes no se alteran.

El escritor común raw intercepta escrituras de fondo bajo píxeles opacos: actualiza la copia guardada y conserva el píxel visible de la flecha. Fuera del cursor y en su parte transparente escribe normalmente. Consola, glifos, scroll, clear, píxeles públicos, rectángulos y `video test` ya usan este escritor. El movimiento restaura el área anterior antes de capturar/dibujar la siguiente. Las escrituras físicas del overlay usan un helper separado para no recursar en la composición. Los contadores de dibujo de fondo mantienen su semántica; hay contadores propios del cursor.

Garantía limitada a escritores coordinados por este API. Accesos directos de otros componentes a la VRAM o una futura GPU asíncrona deben integrarse con este contrato. No se añade un framebuffer completo duplicado ni blending alfa.

## Estado y memoria

include/cursor69.h define Cursor69Info v1, 120 bytes en reserva 0x9700..0x97ff. Magic SYSAIC69. Campos: version, enabled/visible, x/y, tamaño de sprite, disponibilidad de ratón, últimos acumulados, paquetes, movimientos, dibujos/restauraciones, escrituras de fondo, dirección de guardado, resolución y error. La reserva de píxeles es 0x9800..0x9dff: 16×24 uint32 (1536 bytes). En conjunto 1792 bytes reservados, sin solapar ModeInfoBlock 0x9600..0x96ff ni PT de núcleo 0xa000.

Todo está en la reserva convencional previa, supervisor RW/NX; no hay nuevas páginas PMM. Init elimina estado y cache anteriores antes de cualquier dibujo de arranque; no confía en RAM inicialmente cero. Una inicialización repetida ya activa es idempotente. Bins PIE sin relocaciones ni globales escribibles; conserva los registros esperados por la consola. Pila auditada en native/frame68_release-stack.json.

Frame68Info v1 y sus punteros pixel_api/rect_api mantienen formato. Esos API ahora dibujan el fondo lógico cuando la flecha cubre la posición; el píxel físico visible puede pertenecer al overlay hasta que se retire. Las máscaras/pitch y protecciones VBE de 0.68 no cambian.

## Pruebas dirigidas

`test_cursor69.py`: QEMU std32, Cirrus24 y variante sin handoff VBE. Compara todo el framebuffer físico antes/después de recorridos completos y esquinas, verifica límites y flecha visible, encendido/apagado, cola PS/2 no consumida, botones/rueda, `video test`, clear bajo cursor y restauración de glifos después de scroll frente al shadow/fuente actuales. Discos e imagen conservan hashes. El caso std precarga estado inválido en 0x9700 usando el [loader de QEMU](https://www.qemu.org/docs/master/system/generic-loader.html), sin modificar el PC, para comprobar reinicialización segura. La variante sin VBE prueba solo el backend alternativo, no un fallo físico BIOS.

Resultados: docs/cursor69-results.json y captura docs/cursor-0.69.png. No se repiten suites históricas ni se valida hardware físico; 24/32 bits comprobados, formatos restantes conservan el alcance anterior.
