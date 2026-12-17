> Extensión0.74: compositor y cliente separados por mensajes; estado interno versión4 y estado privado de demo. Consulte messages74_abi.md. Lo siguiente documenta versiones previas.

# Campo editable 0.73

## Uso y foco

Un campo de una línea por ventana, rectángulo local [8,192)×[32,56), texto desde(12,36), capacidad20 caracteres ASCII imprimibles. Sustituye la etiqueta estática superior de0.72; el botón Incrementar y etiqueta Clics permanecen. Clic usa hit test de ventanas de arriba abajo antes del campo: selecciona/trae al frente y enfoca solo el campo visible. Posición de inserción floor((local_x-12)/8), limitada a [0,length]; borde izquierdo posiciona en0. Ventana inactiva visible puede seleccionarse y editarse con el mismo clic; un campo oculto no recibe entrada.

Borde naranja y caret vertical fijo indican foco. Cursor en x=12+pos*8, y35..51; no parpadea. Se dibuja dentro del color de ventana/composición común, bajo el cursor de ratón. Texto y posición son independientes por slot. Clic fuera del campo (otra zona de ventana o fondo), abrir otra ventana, cerrar o desbordamiento de cola privada retiran foco. No se transfiere automáticamente al campo de una superviviente. Escape/Intro retiran foco y consumen esa tecla, sin ejecutar la consola. Reapertura reinicia solo el texto de su slot.

## Teclado e inserción

La ruta IRQ/cola PS/2 y la traducción Shift/Caps/US de consola se reutilizan. Se entrega ASCII ya traducido mediante op12 del módulo gráfico, antes de modificar línea/eco de consola. Backspace e Intro se encaminan antes de sus acciones de consola. Escape se consulta en el decoder; E0 izquierda/derecha/Inicio/Fin/Suprimir se traducen a256..260. Releases de teclas y modificadores mantienen el manejo previo. No se dibuja desde IRQ.

Key73 consume solo cuando existe foco válido en una ventana abierta y activa; sin foco devuelve0 y se ejecuta el camino original de consola. Mientras está enfocado nunca escribe LINE ni incrementa su longitud ni eco. ASCII32..126 inserta en pos desplazando el sufijo, con NUL final; campo lleno ignora caracteres sin fugarlos a consola. Retroceso borra antes de pos; Suprimir borra en pos. Flechas limitan posición; Inicio/Fin saltan extremos. Límites y terminador se conservan en vacío/lleno.

Nuevo bridge text73_key preserva todos los GPR; el consumo retorna en ZF tras test EAX antes de POP, conservando el carácter original para el camino de consola. Frame68_impl retorna uint32 para op12; operaciones anteriores retornan0 y sus wrappers siguen ignorando el resultado. Gate N45 conserva IF/pila. El servicio de ratón se ejecuta antes del encaminamiento de tecla, igual que antes de salida gráfica: no se añade una cronología unificada entre colas de teclado y ratón.

## Estado y compatibilidad

Compositor versión interna3. Prefijo de400bytes de0.72 intacto; focus73 uint32 en+400 (0=no foco,1/2=slot). Text73[2] en+404: length/pos uint32, value[21] con NUL, padding hasta32bytes. Tamaño total472bytes dentro de512 en0x9e00..0x9fff, supervisor RW/NX. Init limpia reserva completa. Mouse66 usa la nueva constante de versión para su observador, manteniendo fuente y ABI/cola pública. Sin asignaciones nuevas, ni backing adicional, ni nuevo acceso directo a VRAM.

Fuentes de cursor y ABI Frame68/Cursor69 intactos. Se conservan composición común, vida de páginas, botones, eventos y arrastre. Campos de texto sobreviven repintados de consola/video test. El puente de teclado y los cambios de foco se serializan por el gate existente. Binarios sin relocaciones/globales escribibles y pila auditada.

## Evidencias y límites

Test_text73.py: QEMU std32, Cirrus24 y texto sin VBE. Comprueba entrada PS/2 real, inserción/retroceso, vacío/lleno/terminador, E0, Shift/puntuación, caret físico, aislamiento, foco/orden/ocultamiento, coordenadas después de arrastre, botón funcional que retira foco, consola con comando parcial intacto, Enter/Escape sin submit, cierre enfocado y reapertura por slot. Restauración exacta del fondo superior y texto frente a fuente/shadow/caret después de clear/scroll, video test, rueda, memoria y hashes de medios. Captura docs/text-0.73.png; resultados docs/text73-results.json.

Sin suites históricas. Campo ASCII de20 caracteres, sin selección/portapapeles, Unicode ni IME. Sin parpadeo, teclado distinto del US previo, profundidad16 o hardware físico probado. No se inyecta desbordamiento de colas; se revisan rutas de pérdida en fuente.
