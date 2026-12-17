# ROOTS54 — conjuntos verificables y autorización explícita

## Procedimiento nativo

1. Obtener el paquete y revisar su manifiesto de procedencia y huellas por un canal de confianza del operador.
2. `roots inspect PUBLIC.RPK`: leer el archivo desde el FAT16 nativo y verificar formato, hashes, cada raíz y espacio disponible. Mostrar SHA256 completo del paquete, SHA256 de la fuente, número de certificados, altas efectivas, etiquetas y huellas. Esta operación no escribe en el almacén ni concede confianza.
3. `roots authorize SHA256_COMPLETO`: el operador introduce los 64 dígitos hexadecimales del manifiesto revisado. Se exige inspección previa del mismo contenido y del mismo estado del almacén. Todavía no se incorporan raíces.
4. `roots import PUBLIC.RPK`: consumir la autorización, volver a cargar/verificar el archivo y publicar todas las raíces nuevas en una única generación confirmada. Se conservan las autoridades existentes y se omiten únicamente certificados idénticos que ya estaban confiados. Un paquete con duplicados internos se rechaza.

`roots cancel` revoca la inspección/permiso pendiente. La autorización es volátil, de un uso, y la importación debe comenzar antes de cinco minutos desde la inspección (30000 ticks PIT). Se vincula al SHA256 íntegro del paquete, generación, capacidad y hash del banco confirmado. Una mutación fuera del flujo revoca el permiso, también si el intento no cambia el disco. Un intento de importación admitido consume el permiso incluso si luego falla; una sesión TLS ocupada rechaza el comando antes de iniciarlo. Un reinicio completo elimina permisos pendientes. Los indicadores son informativos: la importación vuelve a comprobar plazo, vínculo y contenido.

La procedencia se autentica al revisar el manifiesto y su referencia publicada; SYSTEM AI comprueba que los bytes incorporados coinciden con la huella aprobada. Los hashes fijan el contenido autorizado. No se introduce una clave de editor ni una autorización automática basada en el nombre del archivo o de la CA.

## Formato .RPK v1

Un archivo de hasta 65536 bytes, como permite FAT16; una raíz DER por entrada, de 1..2048 bytes. Enteros little-endian.

Cabecera de 128 bytes: magic SYSAIR54 (8 bytes); versión u32+8=1; número de entradas u32+12; tamaño total exacto u32+16; formato u32+20=1; SHA256 de la fuente en +24; SHA256 del contenido posterior a la cabecera en +56; ocho ceros en +88; SHA256 de los primeros 96 bytes en +96.

Cada entrada: 80 bytes de metadatos y DER sin relleno. Longitud u32+0; reservado u32+4=0; huella DER en +8; etiqueta ASCII imprimible de 1..31 caracteres, terminada y rellenada a cero en +40..71; ceros +72..79. Número, tamaños, reservas, terminación de etiquetas, huellas y ausencia de datos sobrantes se validan antes de autorizar. Se rechaza un conjunto vacío, duplicados, etiquetas de control, datos alterados o una raíz no admisible.

La admisión criptográfica de raíces conserva byte a byte la función de 0.53: DER exacto, CA=true, keyCertSign, vigencia UTC, raíz autoemitida y autofirma válida, con el perfil ECDSA P-256/RSA 2048/3072/4096 y firmas admitidas. Una raíz o paquete inválido invalida el intento completo.

## Memoria, persistencia y TLS

Se usan el lector FAT y la pila/arena TLS nativos. El paquete permanece en el buffer FAT supervisor 0x70000..0x7ffff. El plan de altas se reserva en el heap acotado según el número de entradas y se libera al terminar; los permisos persistentes en memoria contienen solo hashes y estado, no punteros al archivo de una inspección anterior. La consola admite 127 caracteres en sus 128 bytes reservados, sin invadir la cola IRQ, para introducir la huella completa. La cola sigue teniendo 63 posiciones útiles.

El plan ocupa solo plazas libres del banco ya verificado. La publicación transmite un banco candidato completo con todas las entradas y reutiliza SHA256 del banco original, comprobación del selector original, FLUSH CACHE y readback de cada sector, selector publicado al final y recarga íntegra. No hay una secuencia de commits por certificado: falla el conjunto o se publica en una generación. Fallos de escritura, integridad, capacidad o memoria no anuncian una importación parcial. Las autorizaciones no se escriben al disco.

Se conserva el formato v2 de disco de 0.53 y la capacidad configurable. Root52Info v3 mide 104 bytes en 0x88c00. Añade pending u32+80, authorized +84, package_count +88, package_added +92 y approval_until u64+96, antes del puente FAT en 0x88c80. Errores nuevos: 13 autorización inexistente/incorrecta/caducada; 14 formato/integridad de paquete. Una firma o raíz no admisible conserva el error 6.

TLS solo usa las raíces del banco confirmado y conserva certificado, vigencia, nombre DNS/IP y confianza obligatorios. No se altera el perfil de cifrado ni se degrada a HTTP. Preparar, conectar el medio, inspeccionar o autorizar el paquete no modifica la confianza. Una CA ajena al conjunto autorizado y a la política anterior sigue siendo rechazada.

## Conjunto público de entrega

Selección explícita: DigiCert Global Root G2, ISRG Root X1, Amazon Root CA 1 y Amazon Root CA 3. DER exactos extraídos del bundle curl/Mozilla fechado 2026-10-20, cuyo SHA256 publicado se contrastó antes de la preparación. Es un subconjunto compatible con el perfil actual, no la totalidad de autoridades o de políticas de navegador. curl documenta condiciones adicionales de Firefox que no forman parte de su exportación PEM: https://curl.se/docs/caextract.html

Se entregan PUBLIC.RPK, MANIFEST.json, certificados DER, bundle original, checksum publicado, metadatos de procedencia y aviso MPL 2.0 en trust/public54/. El medio disks/tls-import54.img contiene PUBLIC.RPK y PUBLIC.TXT para lectura nativa. El disco disks/tls-roots54.img conserva exactamente la política inicial 0.53; el conjunto público está preparado y sin activar. El arranque no ejecuta comandos de autorización/importación.

`prepare_root_set54.py MANIFEST.json --output RUTA/NUEVO.RPK` reconstruye un paquete desde un manifiesto revisado y huellas declaradas, con biblioteca estándar Python. Rechaza alteraciones, duplicados y sobrescrituras. `prepare_package_media54.py --output disks/nuevo.img ARCHIVOS...` crea un medio FAT16 nuevo con archivos de hasta 64 KiB. Estas herramientas preparan datos fuera del invitado; verificación, autorización, incorporación y TLS en ejecución son nativos y no llaman a Windows/Linux ni a sus almacenes.

## Pruebas nuevas

175 comprobaciones QEMU en nueve casos: paquete público real con cuatro raíces, autorización explícita completa, ausencia de escrituras antes de importar, persistencia y pérdida de permisos al reiniciar, conjunto local que habilita HTTPS solo tras aprobación/importación, nombres y CA ajenas rechazados, huella equivocada, cambio de contenido/almacén, cancelación, caducidad, duplicados, firma inválida, falta de plazas e inyección de errores de escritura de banco/selector. La caducidad se comprobó adelantando exclusivamente el contador PIT de un invitado pausado mediante GDB de QEMU en loopback; el lanzador de entrega no habilita GDB. Se verificaron memoria, pila, medios y hash de imagen.

Siete comprobaciones de herramientas cubren reproducción exacta del paquete revisado, alteraciones, duplicados, no sobrescritura, checksum de fuente y almacén de entrega sin activar. Las activaciones de prueba se ejecutaron solo sobre discos desechables; se conserva la confianza de los discos de entrega y versiones anteriores.
