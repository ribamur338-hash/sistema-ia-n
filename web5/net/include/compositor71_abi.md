> Extensión0.75: cliente CPL3 por IPC copiado, adaptador de dibujo validado y fondo alto para reservar marcos bajos. Consulte user75_abi.md. Las ventanas nativas de referencia se conservan; lo siguiente documenta la versión anterior.

> Extensión0.74: compositor y cliente separados por mensajes; estado interno versión4 y estado privado de demo. Consulte messages74_abi.md. Lo siguiente documenta versiones previas.

> Extensión0.73: campo editable con foco y encaminamiento de teclado; estado interno versión3. Consulte text73_abi.md; lo siguiente describe versiones anteriores.

> Extensión0.72: controles de botón/etiqueta y estado interno versión2, conservando el compositor común y las interfaces Frame68/Cursor69. Consulte controls72_abi.md; lo siguiente describe la versión anterior.

# Compositor nativo 0.71

## Modelo y uso

Dos slots de ventana200Ã—120, sin superficies de fondo propias. `window open` ocupa el primer slot libre y lo selecciona; primera posiciÃ³n centrada horizontalmente/y40 y segunda desplazada70/60. No se reserva mÃ¡s memoria al abrir la segunda. Tercer intento informa error4. `window` muestra ambas posiciones/open, top (ID1/2;0 si no hay ventanas), dragging y pages. `window close` cierra la seleccionada. Cerrar la Ãºltima libera el compositor; cierre sobre idle no hace nada.

Hit test de arriba hacia abajo. Clic izquierdo en cualquier parte visible selecciona y cambia orden; una zona oculta no recibe clics. Clic de fondo mantiene selecciÃ³n. Franja de tÃ­tulo24px inicia captura con offset; botÃ³n X de24px a la derecha cierra. Contenido selecciona pero no arrastra. Durante captura el movimiento pertenece a esa ventana, incluso si cruza otra; soltar termina. LÃ­mites [0,width-200] y [0,height-120]. TÃ­tulo azul activo/gris inactivo, contenidos distinguibles por color e ID.

## ComposiciÃ³n comÃºn

Fondo lÃ³gico de pantalla completa: un uint32 empaquetado por pÃ­xel real, sin padding de pitch. Inicializado una sola vez al abrir la primera, leyendo mediante load68 existente y excluyendo el cursor con SAVE69. NingÃºn slot captura fondos ni guarda imÃ¡genes de otras ventanas. Abrir la segunda, seleccionar o arrastrar jamÃ¡s captura framebuffer.

Raw actualiza el fondo comÃºn y resuelve el pÃ­xel fÃ­sico: ventana superior que cubra la coordenada, luego otra ventana, o fondo. Window_color genera borde/tÃ­tulo/glifos/contenido con pack y fuente BIOS existentes. Output usa background69/store68 existentes, por lo que el cursor permanece arriba y conserva su fondo compuesto correcto. No introduce otro escritor ni aritmÃ©tica de direcciones VRAM.

Al mover se actualizan coordenadas y se recomponen rectÃ¡ngulos anterior/nuevo. Al seleccionar se recomponen los dos rectÃ¡ngulos; al cerrar se recompone el cerrado y la superviviente, antes de liberar el fondo si ya no quedan ventanas. No se restaura una captura antigua. Consola, clear, scroll, pixel/rect y video test siguen usando raw: sus escrituras quedan en el fondo comÃºn incluso cuando estÃ¡n tapadas por las dos ventanas. La garantÃ­a solo cubre estos escritores coordinados.

## Memoria y protecciones

Compositor71 v1 (328bytes) en reserva0x9e00..0x9fff, magic SYSAIC71; init limpia512bytes antes de dibujar. Reemplaza estado interno Window70; los ficheros histÃ³ricos Window70 permanecen sin enlazar. Frame68Info y Cursor69Info no cambian. Layout en compositor71.h; consola mantiene sus wrappers previos por compatibilidad interna.

Fondo virtual0x51000000, entradas136/137 del PD existente que ya usa VBE. TamaÃ±o alineado de width*height*4 (hasta3MiB/768pÃ¡ginas); hasta2PT adicionales. En1024Ã—768 ocupa770pÃ¡ginas en total, igual para una o dos ventanas. PT accedidas por identidad bajo2MiB; datos pueden proceder de cualquier pÃ¡gina PMM gestionada, accedidos mediante el alias supervisor RW/NX. TambiÃ©n se marca NX la identidad cuando existe bajo2MiB. PÃ¡ginas/tablas se fijan en estado PMM3 para impedir liberaciones ajenas; al desmontar pasan transitoriamente a2 y se liberan por el API PMM. Se retiran PDE y se invalidan TLB antes de liberar tablas. Sin direcciones fÃ­sicas contiguas obligatorias.

Antes de reservar se comprueba que las entradas virtuales estÃ©n libres (error5 si colisiÃ³n). Tablas preparadas antes de publicar el mapeo; fallos revierten pÃ¡ginas/tablas sin dibujar (error2). Sin VBE, error1 y ninguna reserva. Cerrar la Ãºltima recompone antes de desmontar. IF=0/UP serializa todo; no hay dibujo ni asignaciÃ³n en IRQ. AuditorÃ­a de pila native/frame68_release-stack.json; sin relocaciones ni globales escribibles.

## PS/2 y alcance

ABI y cola pÃºblica Mouse66 intactos. El observador de0.70 copia paquetes a la cola privada del compositor, sin consumir eventos de mouse. Cursor69 conserva fuente/ABI y su semÃ¡ntica de acumulados. Servicio reproduce transiciones y sincroniza el Ãºltimo punto con cursor visible. Cola privada de12paquetes: si desborda cancela captura, descarta secuencia incompleta, resincroniza y muestra error3; requiere nuevo gesto. Rueda y otros botones siguen como eventos sin acciÃ³n grÃ¡fica.

## Pruebas

Test_compositor71.py: QEMU estÃ¡ndar32, Cirrus24 y fallback sin handoff VBE (imagen de prueba separada). Comprueba dos ventanas sobre una asignaciÃ³n comÃºn, rechazo de tercera, selecciÃ³n y cambios de orden con PS/2 real, bloqueo de clics a ventana oculta, arrastre de la seleccionada, supervivencia y contenido despuÃ©s de cerrar frontal, reapertura, cuatro lÃ­mites, video test debajo de ambas, conservaciÃ³n byte por byte del Ã¡rea superior tras cerrar y verificaciÃ³n independiente de texto mediante shadow/fuente/caret tras clear/scroll. Comprueba memoria libre recuperada, eventos/cola pÃºblica y cursor encima. Hashes de imagen/discos inalterados durante ejecuciÃ³n.

No se repiten suites histÃ³ricas. Sin hardware fÃ­sico ni pruebas de profundidad16, agotamiento PMM o colisiÃ³n deliberada de mapeos; estas rutas se revisan en cÃ³digo. No se implementa escritorio, mÃ¡s de dos ventanas ni superficies de aplicaciones. Resultados finales en docs/compositor71-results.json; captura docs/compositor-0.71.png.
