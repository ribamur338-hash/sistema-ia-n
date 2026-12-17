# SYSTEM AI 0.63 — recuperación nativa v2 de solo lectura

## Arranque y ejecución

Tras publicar TLS y preparar el PIT nativo, console_start llama al gate download63_boot antes del primer prompt. Existe la misma llamada en la salida sin controlador de teclado. El residente carga y verifica HTTPS58.MOD, invoca su operación3 de recuperación y lo retira tras el retorno y referencias a cero. Solo son necesarios el código nativo, el volumen v2 y el medio del módulo; no se activa la red ni se necesita un servidor del anfitrión. Si falta/falla el módulo, se informa y permanecen bloqueadas las escrituras.

Se recorren los dos slots y los archivos que describen, sin escribir sector alguno. La misma validación completa se ejecuta al montar antes de iniciar una sustitución y al consultar http file. `http recover` solicita una nueva exploración de solo lectura, incluso para resolver la cuarentena de una publicación incierta en la misma sesión. No se permite durante una transferencia ni sobre un resultado GET en RAM que sus buffers puedan sobrescribir; para este último caso, retirar primero con http unload. La recuperación no convierte una solicitud HTTP previa en COMPLETE: resuelve la selección del volumen y mantiene separado el historial HTTP.

## Validación

Primero se comprueban identidad ATA, geometría y cabecera v2. Cada slot debe corresponder a su banco, tener magic/versión correctos, generación admisible, límites de longitud, reservas a cero, nombre8.3 terminado y con relleno cero, URL HTTPS ASCII terminada y CRC32 del registro válido. Si su registro es válido, se lee todo el contenido lógico hasta la longitud declarada y se contrasta su CRC32, incluido el último sector parcial. Un archivo vacío debe tener CRC0. Se usa un único buffer existente de512 bytes; no se asigna RAM proporcional al archivo.

Un registro vacío no publica un archivo. Los bytes de un temporal huérfano, sin registro válido que defina longitud/CRC, se conservan pero no se presentan como archivo íntegro. Un registro inválido no autoriza a interpretar una longitud arbitraria ni a escanear fuera del banco.

## Selección y cuarentena

- Dos archivos íntegros con generaciones diferentes: seleccionar en RAM la generación mayor; conservar ambos bancos y registros.
- Un archivo íntegro y otro con registro o contenido dañado: seleccionar el íntegro y comunicar recuperación degradada.
- Dos archivos íntegros de igual generación: ambigüedad, incluso si sus bytes coinciden; no elegir ni escribir.
- Error de lectura de cualquier slot o contenido: no afirmar cuál era la última versión. Bloquear las escrituras aunque el otro banco sea legible.
- Ningún archivo válido con registros no vacíos: no hay recuperación automática; bloquear y conservar todo.
- Ambos registros vacíos y cabecera válida: volumen vacío, sin borrar posibles temporales huérfanos.

Solo una selección inequívoca tras completar las lecturas (o volumen vacío reconocido) limpia A62->uncertain. La selección reside en RAM. No se reescriben selectores, no se borran temporales, no se copian bancos ni se inventa una generación nueva. Ante ambigüedad y errores, download57_open se rechaza antes de invalidar el candidato. Una descarga nueva explícita después de una recuperación inequívoca puede reutilizar el banco inactivo según0.62; ese paso ya no es recuperación de arranque.

Esto resuelve el caso0.62 de commit incierto: si el nuevo registro y todo su contenido llegaron íntegros, se selecciona esa generación; si el registro nuevo está truncado o su contenido dañado y el previo es íntegro, se selecciona el previo. Un readback que antes falló no implica automáticamente que se perdiera el commit. No se reconstruye retroactivamente la respuesta que recibió el llamador.

## Estado y diagnóstico

Recovery63 ocupa los últimos48 bytes de la página HTTP existente, desde offset4048 (0x8dfd0), separado de los20 bytes de diagnóstico0.61 y Atomic62 de24 bytes. Una aserción estática fija el extremo en4096. Campos: state u32+0; selected u32+4 (4294967295=ninguno); valid_mask u32+8; issue_mask u32+12; generation[2] u64+16/+24; kind[2] u32+32/+36; checked_sectors u32+40; reason u32+44. Las máscaras usan bit0/banco0 y bit1/banco1. checked_sectors cuenta sectores de contenido leídos correctamente, sin cabecera/slots.

Estados:0 sin explorar;1 vacío;2 seleccionado;3 seleccionado con degradación;4 ambiguo;5 identidad/I/O;6 sin archivo válido. Kind por banco:0 slot vacío;1 registro inválido;2 contenido no coincide;3 archivo verificado;4 error de lectura. Reason:1 identidad/cabecera;2 lectura de registro;3 lectura de contenido. La consola imprime estado, selección, máscaras, clases, generaciones, sectores y si las escrituras quedan bloqueadas; el empate añade "ambiguous". Un fallo de carga anterior al scanner deja estado0 y una advertencia específica.

## Límites y preservación

El formato de disco v2 no cambia. Se preservan ambos bancos byte a byte durante toda recuperación, y no se migra/formatea ningún volumen. El módulo sigue necesitando cuatro páginas temporales (16KiB) y las devuelve al terminar. La pareja núcleo/módulo y el medio FAT del módulo se reconstruyen por la nueva huella. TLS, el parser HTTP, la espera ATA0.61, FAT16 save/over y los volúmenes de entrega permanecen intactos.

La integridad se mide con los CRC32 disponibles en v2: detecta daños accidentales, pero no autentica un disco manipulado ni garantiza ausencia de colisiones o tolerancia a cualquier fallo físico. La generación no acredita por sí sola el contenido: solo se compara después de validar ese contenido. Si ambas versiones están dañadas o no se pueden leer, no se recuperan datos inventados. No hay reparación destructiva ni fsck. La lectura completa puede alargar el arranque en proporción al tamaño publicado; se mantienen los límites geométricos y esperas ATA acotadas, sin un plazo global corto que permita omitir partes del archivo.

## Pruebas dirigidas

Nueve escenarios QEMU de arranque: dos versiones íntegras, registro nuevo truncado, contenido nuevo dañado, empate, ambos contenidos dañados, volumen vacío, cabecera inválida, falta de teclado y la imagen real del ensayo0.62 donde el commit se completó pero su confirmación falló. Hash íntegro del volumen igual antes/después en todos; selección, CRC de ambos bancos aplicables, cuarentena y retirada del módulo comprobados. No se inicia red para estas pruebas.

Modelo C: usa el código del scanner y del guard de escritura de producción, sustituyendo únicamente identificación e I/O por un disco en memoria. Cubre17 escenarios, incluidos error al leer un slot/cuerpo, campos semánticamente inválidos con CRC de registro válido, archivo vacío y daño en el último byte del sector parcial. Afirma cero llamadas a escritura y ambos bancos intactos. Una única prueba TLS dirigida comprueba sustitución/cancelación y recarga después del arranque. No se ejecutaron suites históricas.
