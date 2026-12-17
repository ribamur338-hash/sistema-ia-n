# SYSTEM AI 0.64 — identificación y recuperación diferida

## Arranque

Se conserva el hook de consola de0.63, incluida la salida sin teclado, pero la operación del módulo invocada por el hook cambia de3 (recuperar íntegramente) a4 (identificar). download64_identify comprueba identidad ATA, geometría y cabecera/checksum del volumen v2 mediante identify57. Solo lee el sector0 del volumen; no lee sus registros ni su contenido.

Después de identificar, Recovery63.state=7 significa identificado y pendiente. selected=0xffffffff, valid_mask=0, generaciones0, checked_sectors=0 y published=0. A62->uncertain permanece1 como bloqueo preventivo. No se declara que el volumen esté vacío ni que sus archivos sean íntegros. Una cabecera inválida queda en estado5 y bloqueada; un fallo de carga del módulo mantiene el bloqueo de0.63.

El módulo se carga/verifica temporalmente, identifica y se retira con referencias a cero. Esta versión ocupa cinco páginas temporales (20KiB), liberadas al terminar; no conserva el módulo residente ni nuevas páginas de estado. Los 512 bytes medidos se refieren exclusivamente al volumen de descargas, no al disquete de arranque, módulo, raíces u otros dispositivos.

## Primer acceso y puertas de admisión

`http file` o `http recover` ejecutan la validación íntegra de0.63 antes de exponer una publicación. El primer `http save` también la ejecuta: el guard distingue la cuarentena pendiente (estado7) de una cuarentena causada por ambigüedad, I/O o commit incierto. Pendiente permite entrar únicamente en la validación, no en el escritor de sectores.

Durante esa validación el bloqueo sigue activo. El estado Atomic62 no se limpia antes del scanner: solo tras devolver éxito inequívoco se prepara la transacción y se permite invalidar el slot candidato. Un error impide toda escritura del temporal. Las cuarentenas ya diagnosticadas conservan el rechazo previo de0.63 y requieren una recuperación íntegra satisfactoria para levantarse. No se usa una cabecera correcta como permiso para leer archivos o escribir datos.

El código de validación de registros y recuperación completa es idéntico a0.63: dos slots, nombres/URL/reservas/límites, CRC de registro y CRC de todo el archivo válido, incluido el sector parcial. Solo después se compara la generación. Se mantiene selección del previo íntegro si el nuevo está dañado; empates, lecturas incompletas y ausencia de una versión válida conservan los bancos y el bloqueo.

Un acceso fallido informa de los campos y ambigüedad ya diagnosticados sin repetir el scan dentro del mismo comando. `http recover` sigue siendo una exploración explícita de solo lectura. No se añade una caché de confianza indefinida: se conserva la revalidación al montar para consultas y nuevas sustituciones posteriores. Por tanto el coste de leer contenido se desplaza fuera del arranque y puede aparecer también en esos accesos posteriores.

## Qué se entiende por acceso

El requisito afecta al volumen nativo v2. Una consulta informativa al estado del módulo (`http module`) no lee archivos del volumen ni activa la validación. Un GET HTTP/HTTPS en RAM tampoco es acceso al archivo publicado en ese volumen. Durante transferencias se conservan las reglas de0.63 que impiden montar sobre sus buffers activos. Las herramientas offline del anfitrión mantienen su propia validación; no editan un volumen abierto por QEMU.

## Formato, recuperación y límites

No cambia el formato v2, identidad de disco, offsets ni tamaño48 de Recovery63. Se añade únicamente estado7 al contrato0.63. El selector RAM y ambos bancos siguen sin modificarse durante identificación y recuperación. FAT16 save/over, TLS, parser HTTP, espera ATA0.61 y datos de entrega permanecen intactos. Actualizar juntos núcleo, HTTPS58.MOD y el medio FAT reconstruido por la huella nueva.

CRC32 conserva sus límites: corrupción accidental detectable, sin autenticación de disco ni promesa universal de atomicidad física. Un temporal sin registro válido no puede anunciarse como archivo recuperado. El primer acceso puede tardar en proporción al contenido que deba validar; no se omiten sectores para acortar artificialmente ese tiempo. Se mantiene una CPU y un escritor según el contrato nativo.

## Evidencia dirigida

QEMU mide query-blockstats del dispositivo download: rd_bytes512 y wr_bytes0 al arrancar en todos los escenarios. Tras el primer http file se contrasta el incremento exacto de lecturas: cabecera + dos registros + todos los sectores de contenido de registros válidos. Un registro inválido no autoriza una longitud de archivo arbitraria. Cabecera inválida no permite leer slots/cuerpos. Se valida también que no se exponga un archivo en casos bloqueados y que el volumen conserve su SHA256 antes/después.

Casos: archivos sanos, registro nuevo truncado, contenido nuevo dañado, empate, ambos dañados, vacío, cabecera inválida, equipo sin teclado y volumen del commit incierto0.62. Sin teclado no hay primer acceso interactivo, y se verifica exclusivamente identificación diferida. Una prueba TLS dirigida inicia http save como primer acceso y comprueba sustitución/cancelación, original conservado y liberación del módulo.

El modelo C usa código de producción con I/O/identificación simulados y traza de LBA: cada probe solo lee LBA0, la primera consulta dispara un solo scan y ningún escritor puede invocarse antes de un resultado íntegro inequívoco. Veintiún escenarios conservan daños, I/O y ambigüedad de0.63 e incorporan primera escritura pendiente, degradada y bloqueada. El fallo de escritura devuelto por el mock es una inyección deliberada para comprobar el orden de admisión, no una incidencia real del dispositivo.
