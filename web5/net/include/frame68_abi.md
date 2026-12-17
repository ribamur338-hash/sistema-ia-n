> Extensión0.75: cliente CPL3 por IPC copiado, adaptador de dibujo validado y fondo alto para reservar marcos bajos. Consulte user75_abi.md. Las ventanas nativas de referencia se conservan; lo siguiente documenta la versión anterior.

> Extensión0.74: compositor y cliente separados por mensajes; estado interno versión4 y estado privado de demo. Consulte messages74_abi.md. Lo siguiente documenta versiones previas.

> Extensión0.73: campo editable con foco y encaminamiento de teclado; estado interno versión3. Consulte text73_abi.md; lo siguiente describe versiones anteriores.

> Extensión0.72: controles de botón/etiqueta y estado interno versión2, conservando el compositor común y las interfaces Frame68/Cursor69. Consulte controls72_abi.md; lo siguiente describe la versión anterior.

> Extensión0.71: compositor común para dos ventanas; sustituye el backing independiente de0.70 y su estado interno. Interfaces Frame68/Cursor69 y cola pública PS/2 preservadas. Consulte compositor71_abi.md; lo siguiente es documentación histórica.

> Extensión0.70: 0.70 añade una ventana bajo el cursor: los API dibujan el fondo lógico bajo ambos overlays, sin cambiar Frame68Info v1. Consulte window70_abi.md.

> Extensión 0.69: cursor PS/2 con guardado de fondo; los API de dibujo y la consola actualizan el fondo lógico bajo el overlay. Estado en 0x9700, cache en 0x9800; página de metadatos RW/NX. Consulte cursor69_abi.md. Se conserva VBE y Frame68Info v1; el texto siguiente describe la versión 0.68 original.

# Framebuffer VBE 0.68

`video` consulta estado y parámetros. `video test` pinta el fondo, tres rectángulos RGB y un píxel de borde; comprueba que el API rechaza coordenadas en x=width o y=height. El dibujo ocupa la zona superior; debajo sigue la consola de 80×25 caracteres, sin ventanas ni escritorio. El ratón conserva eventos relativos PS/2 consultables con `mouse`; no se dibuja puntero.

## Arranque BIOS

vbe68.S es una rutina nativa real16, sin relocaciones a su ubicación. Stage2 la llama tras validar E820 y antes de cargar el núcleo. El intervalo convencional validado se amplía hasta 0xc000 para incluir la fuente. Controlador VBE 4F00 en 0x9000 (512 bytes), consulta 4F01 en 0x9200, handoff en 0x9300, estado nativo reservado en 0x9400..0x95ff, modo elegido en 0x9600 (256 bytes), fuente 8×16 en 0xb000..0xbfff. No solapan PT de núcleo 0xa000 ni servicios desde 0xc000. Todo pertenece al primer MiB protegido.

La BIOS debe devolver VESA y versión ≥2. Recorre como máximo 512 modos y limita la lista al primer MiB. Acepta atributos supported/graphics/LFB, un plano y memoria direct-color6. Elige mayor área dentro de 640..1024 × 480..768 y, para igual área, mayor profundidad entre 16/24/32. Valida pitch, capacidad VRAM, máscara RGB no solapada y rango físico sin RAM E820 usable. VBE3 usa LinBytesPerScanLine y LinRGBMask; VBE2 usa los campos estándar. No se asume BGR32 ni pitch=width*4.

Copia la fuente BIOS INT10/1130 BH6 y exige 16 bytes por carácter. Activa 4F02 con bit14 LFB. Si falla detección/selección/fuente/configuración, vuelve a modo3 y deja ready=0. La rutina conserva los registros/segmentos del cargador. No se invoca BIOS después de long mode ni se alteran límites/checksum del núcleo.

Handoff: magic VBE68FB\0 en 0x9300, ready uint32 en +8, último modo consultado en +12, cursor/lista/selección en +16..+35, error de etapa en +36 y candidatos consultados en +40. Modo elegido uint16 en +28. Los campos transitorios se mantienen para diagnóstico; no son un API de aplicaciones.

## Mapeo y propiedad

El controlador vuelve a validar el modo y el rango físico antes de escribir. Limita framebuffer a 8 MiB, phys≥16 MiB y fin≤4 GiB. No acepta solapamiento de las páginas físicas con RAM E820 usable. Usa VA 0x50000000 más offset de página; PDE128 en el PD supervisor del VMM existente. Publica solo tablas completas, hasta cinco PT y únicamente los PTE necesarios. PTE supervisor RW, PWT/PCD y NX: 0x800000000000001b más PA. No crea alias WB. Se solicita acceso no cacheable; no se reprograman PAT/MTRR.

Tablas y buffer de caracteres usan PMM bajo 2 MiB y se fijan en estado3 como infraestructura supervisor no liberable. Sus alias de identidad son RW/NX. La fuente queda RO/NX. El estado fijo de 512 bytes en 0x9400 y la fuente están en la reserva convencional previa. La VRAM no se contabiliza como RAM administrada. El rollback antes de publicación libera solo los frames realmente adquiridos; no se cambian tablas existentes ocupadas.

No hay desactivación ni cambios de modo en ejecución. Falta de handoff conserva el backend VGA; errores nativos posteriores al cambio BIOS dejan diagnóstico E9 y evitan escrituras inseguras. No se implementa retorno a BIOS desde long mode. Perfil verificado PC/QEMU, 32 MiB y una CPU.

## API supervisor

include/frame68.h define Frame68Info v1 en 0x9400, tamaño192 (reserva512), con magic SYSAIFB8, estado/error, modo, resolución, pitch, bpp, direcciones física/virtual, bytes, máscaras RGB, contadores y punteros de dibujo. `pixel_api(x,y,0x00RRGGBB)` retorna 1 al escribir, 0 fuera del modo. `rect_api(x,y,w,h,rgb)` recorta parcialmente al borde y retorna 0 para intersección vacía. Los cálculos evitan sumar tamaños sin recortar. Cada componente se escala al tamaño de máscara y se escriben exactamente bpp/8 bytes por píxel, respetando el pitch y sin tocar el padding horizontal.

Ambas entradas preservan IF y usan N45_GATE; UP y llamadas supervisor, sin acceso directo desde CPL3. Los bins son PIE sin relocaciones/globales escribibles. Presupuesto conservador de pila en native/frame68_release-stack.json. El texto se guarda en un frame propio y usa glifos 8×16; scroll/borrado afectan solo los 400 píxeles inferiores. Cursor de texto subrayado, sin cursor de ratón. Los adaptadores preservan todos los GPR de la consola heredada y mantienen salida E9/VGA. Los mensajes tempranos/excepciones siguen disponibles por E9.

## Evidencia

`test_frame68.py`: VGA estándar32, Cirrus24 y variante sin handoff VBE (primer byte de rutina BIOS sustituido por RET exclusivamente en imagen de prueba). Esta última prueba el backend de texto, no un fallo físico de BIOS. Verifica imágenes QMP reales por píxel, API/límites, fuente, permisos/propiedad de páginas, scroll, clear, edición, ratón y discos inmutables. No ejecuta suites históricas. Soporte16 pendiente de prueba; no se añaden UEFI GOP, EDID, aceleración GPU ni escritorio.

Referencia primaria: [VESA VBE Core Functions 3.0](https://courses.cs.washington.edu/courses/cse451/24wi/documentation/vbe3.pdf), en particular ModeInfoBlock, campos Lin y PhysBasePtr. La BIOS configura el dispositivo; el código C nativo escribe el framebuffer a partir de sus parámetros.
