> Extensión0.75: cliente CPL3 por IPC copiado, adaptador de dibujo validado y fondo alto para reservar marcos bajos. Consulte user75_abi.md. Las ventanas nativas de referencia se conservan; lo siguiente documenta la versión anterior.

# Mensajes internos de ventanas 0.74

## Responsabilidades

Compositor71_internal/draw gestionan ventanas, marcos/título/X, orden, recorte, foco de teclado, captura de ratón y fondo común. No conocen rectángulos de botones/campos ni acceden al estado del cliente. Frame68 integra el compositor, adaptador dispatch74_internal y cliente demo74_internal; no hay procesos ni binarios gráficos independientes.

Messages74.h contiene solo protocolo/tipo de procedimiento Client74. Demo74.h describe exclusivamente estado privado de la demo. Dos instancias del mismo procedimiento reciben window0/1 y manejan sus propios Control74/Text74. El cliente solo usa mensajes, su estado y la fuente BIOS de solo lectura; no accede a W71, S, VRAM, fondo o funciones de repintado. Demo74_status es diagnóstico de aplicación invocado fuera de la entrega de mensajes.

## Contrato síncrono

Message74: type/window uint32, x/y int32, buttons/key/phase/focused/captured uint32. Reply74: handled/actions/rgb uint32. Window es slot0/1; RGB es0x00RRGGBB, empaquetado por el host según VBE. Actions: FOCUS1, BLUR2, CAPTURE4, RELEASE8, INVALIDATE16. Solicitudes se aplican solo después de retornar del procedimiento; no se llama al compositor desde el cliente.

CREATE1: inicializa estado de una instancia antes de publicar ventana abierta. Si no handled, no publica y revierte backing si no hay otra abierta. Registro estático de la demo; sin punteros de callback escribibles. DRAW2: consulta pura de color para un píxel local del área cliente196×94; el host conserva borde/título y solo entrega [0,196)×[0,94). Este diseño adapta el compositor por píxel previo, no implementa superficies/colas asíncronas. Flags focused indican foco actual; el cliente no conserva foco del host.

MOUSE3: fases DOWN1, MOVE2, UP3, CANCEL4; posición relativa a (window.x+2,window.y+24), con signo. Selección/hit test de ventanas precede a la entrega. Captura permite posiciones negativas o fuera del cliente para desarmar/cancelar/completar el botón. DOWN en campo solicita foco; DOWN en botón solicita blur/captura; label/contenido no activa. UP capturado libera y puede producir clic; UP ajeno no lo produce. MOVE sin captura solo se dirige al cliente activo bajo el puntero; el host no activa ventanas por hover. Rueda conserva la cola pública PS/2 anterior, sin nueva acción del cliente.

KEY4: key ASCII previamente traducido, retroceso8, Intro13, Escape27 y navegación256..260 como0.73. Solo se entrega al propietario del foco abierto/activo. Reply.handled encamina consumo frente a consola. Intro/Escape solicitan BLUR sin ejecutar línea de consola. CLOSE5: entrega antes de desvincular y retirar la ventana; no admite veto en esta demo. Captura/foco se cancelan primero. Reapertura requiere CREATE nuevo y reinicia únicamente esa instancia.

Send74 valida tipo/slot, ciclo de binding y coordenadas DRAW, rechaza reentrada y mensajes salvo CREATE a un slot no vinculado. Cada entrega se cuenta por tipo. CLOSE desvincula; doble cierre del host no reenvía. El cliente es código confiable del mismo núcleo: el protocolo es separación lógica, no aislamiento de memoria ni límite de seguridad frente a callbacks maliciosos. No hay IPC, scheduler de aplicaciones ni cola de mensajes gráficos. IF=0/UP y gate existentes serializan entrega; IRQ PS/2 solo alimenta su observador previo.

## Memoria y compatibilidad

Estado interno compositor versión4: prefijo328bytes del núcleo y cola previa conservado; capture74+328, focus74+332, binding74[2]+336, messages74[5]+344, dispatching74+364. Tamaño368bytes. Contextos privados de cliente empiezan en0x9f80 (reserva+384),64bytes cada uno: Control74 de32 y Text74 de32 (length,pos,value21+padding). Dos contextos llegan justo a0xa000. Todo dentro de512bytes convencionales ya reservados RW/NX; sin páginas nuevas ni backing por cliente.

Campo de20 caracteres y botón tienen el mismo aspecto/uso. Las posiciones de diagnóstico del control son ahora locales al área cliente, no al marco. Frame68Info/Cursor69Info y cola pública Mouse66 intactos; Mouse66 mantiene fuente y actualiza solo constante de versión desde el header. Fuente del cursor, mapeo/desmontaje/fondo común y reservas de TLS/HTTP/discos preservados. Pila nativa y fuentes auditadas en native/frame68_release-stack.json y docs/messages74-source-audit.json.

## Pruebas y alcance

Test_messages74.py: QEMU std32, Cirrus24 y fallback sin handoff VBE. Comprueba CREATE/DRAW para ambas instancias, MOUSE/KEY reales, CLOSE y desvinculación, retorno sin despacho reentrante pendiente. Mantiene las comprobaciones dirigidas de edición, inserción, aislamiento, controles, foco/ocultamiento, arrastre, consola pendiente, cierre/reapertura, video test, fondo/restauración, clear/scroll, memoria y hashes. Docs/messages74-separation.json comprueba separación de fuentes, ciclo de backing idéntico y muestras con CREATE=CLOSE y bindings vacíos. La última reorganización de includes produjo una imagen idéntica byte por byte a la probada; no se repitieron suites.

No se ejecutan suites históricas. No se inyectan callbacks maliciosos, tipos inválidos o agotamiento PMM; sus guardas se revisan en código. Sin hardware físico, profundidad16 ni pruebas de procesos independientes (no implementados). Evidencias: docs/messages74-results.json; captura docs/messages-0.74.png.
