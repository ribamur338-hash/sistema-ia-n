# ROOTS52 — almacén nativo de confianza TLS

## Uso

`roots` muestra estado, generación, plazas y huellas SHA256. `roots load` recarga y lista el almacén. `roots add ARCHIVO.DER` importa un certificado del FAT16 del maestro ATA primario. `roots del N` retira una plaza ocupada, de 1 a 8. Las plazas restantes no cambian de número. Son operaciones de la consola supervisora, sin syscall de escritura para programas de usuario. No se permiten cambios mientras TLS mantiene una sesión o su arena reservada.

Importación: DER binario exacto, hasta 2048 bytes, una raíz por archivo 8.3. Se exige CA=true, permiso keyCertSign, sujeto/emisor coincidentes, vigencia UTC válida y autofirma criptográfica válida. wolfSSL realiza ASN.1 y criptografía. Se rechazan duplicados por SHA256, cadenas concatenadas, datos sobrantes y raíces no compatibles con el perfil criptográfico. Ocho plazas; no se cambia la capacidad al alcanzar el límite.

`prepare_root_import52.py --output disks/mis-raices.img RUTA/ROOT.DER` genera únicamente un archivo FAT16 nuevo, sin consultar autoridades de Windows/Linux. Se conecta como maestro IDE primario, con snapshot, y se arranca `python run_qemu.py --import-disk disks/mis-raices.img`. En el invitado se usa `roots add ROOT.DER`. El preparador comprueba nombres/tamaños; la decisión de admitir la raíz se ejecuta en código nativo dentro del invitado. La imagen del núcleo no se modifica ni se recompila para estas altas o bajas.

## Almacenamiento y publicación

Disco dedicado `disks/tls-roots.img`, 128 KiB (256 sectores de 512 bytes), esclavo del canal IDE secundario, serie exacta `SYSAI052ROOTS`. Controlador nativo PIO en 0x170/0x376, sin BIOS durante las operaciones, DMA, sockets del anfitrión o servicios Windows/Linux. Se comprueban PCI compatible, capacidad, geometría y serie antes del acceso. No se escribe en los discos de archivos/programas.

Sector 0: magic de 16 bytes SYSAI052ROOTSTOR, versión u32+16, capacidad u32+20, banco activo u32+24, reservado u32+28, generación u64+32, SHA256 del banco en +40, ceros hasta +480 y SHA256 de los primeros 480 bytes en +480. Enteros little-endian. Bancos A/B: LBA 1..33 y 34..66. Cada banco mide 16896 bytes: magic SYSAIRT2, generación u64+8, cuenta u32+16; entradas desde +32, ocho registros de 40 bytes (longitud u32, reservado u32, huella de 32 bytes); DER en +512, plazas fijas de 2048 bytes. Espacios libres y relleno a cero. LBA 67..255 nunca se escribe.

Las mutaciones se preparan en RAM y escriben en el banco inactivo. Cada sector requiere finalización, FLUSH CACHE y lectura/comparación; el selector se publica al final y se vuelve a cargar/verificar. No se informa éxito antes de esa verificación. Un error invalida la confianza en caché. Cada espera ATA está acotada a 100000 consultas. Un selector roto o un banco activo corrupto provoca fallo cerrado; nunca se elige un banco anterior por estar sano o tener otra generación. El hash detecta corrupción; no autentica administradores con acceso de escritura al disco.

Ante un corte previo a la publicación sigue seleccionada la versión confirmada anterior. Un selector parcialmente escrito puede dejar el almacén inutilizable hasta su reparación explícita; se rechaza TLS, sin restauración automática. El respaldo del disco de confianza debe corresponder a la política de raíces deseada.

## Integración y memoria

Info Root52Info v1, 64 bytes en 0x88c00: magic, versión, tamaño, ready, error, count, active, generation, mutations, reads y reservado. Puente supervisor de lectura FAT en 0x88c80; marcador de reserva temprana en 0x88cf0. RAM fija 0x160000..0x16afff: once páginas (44 KiB), reservadas antes de VMM/servicios, estado PMM 8 no liberable, supervisor RW/NX. Banco actual en 0x160000, candidato en 0x165000, buffers PIO/selector en 0x16a000/0x16a200. No solapa la arena TLS 0x180000..0x200000.

El módulo TLS se enlaza en 0x131000; sus descriptores públicos anteriores conservan las direcciones. Se utilizan la arena, el heap acotado y la pila TLS de 64 KiB anteriores para comprobar raíces. No se mantiene heap TLS después del comando.

Cada negociación carga exclusivamente el banco seleccionado y comprueba las raíces antes de incorporarlas a un contexto nuevo. Un almacén ausente, ilegible, inválido o vacío no autoriza ninguna conexión. No hay fallback a las antiguas CA incrustadas. Se conservan VERIFY_PEER, vigencia, nombre DNS/IP SAN, SNI, TLS 1.2 ECDHE-RSA/ECDHE-ECDSA con AES128-GCM-SHA256, límites y cancelación. Una raíz retirada deja de autorizar las siguientes conexiones. No hay degradación a HTTP.

El disco inicial contiene únicamente las dos CA públicas de laboratorio de 0.51, ahora externas al ejecutable. No se instala un almacén general de Internet, OCSP/CRL ni nuevos algoritmos. Perfil admitido: ECDSA P-256 y RSA 2048/3072/4096 con los algoritmos de firma de 0.51; DER hasta 2048 bytes. Las raíces de prueba nuevas no entran en el disco de entrega.

Errores: 1 memoria; 2 reservado (sesión ocupada se informa ROOTS busy sin mutación); 3 dispositivo/I/O; 4 integridad; 5 formato; 6 raíz no admisible; 7 duplicado; 8 lleno; 9 plaza; 10 importación; 11 vacío. Un contexto TLS traduce estos fallos al error TLS 17 existente.

## Evidencia

`python test_roots52.py` ejecuta solo el incremento ROOTS52. Nueve casos, 143 comprobaciones: altas/bajas reales con HTTPS, raíz nueva sin recompilar, validación de entrada, límites, exclusión durante TLS, persistencia con apagado/nuevo arranque de QEMU, almacén vacío/ausente/corrupto, identidad incorrecta, banco no publicado y errores de escritura de datos/selector. La publicación fallida mantiene la generación confirmada y no autoriza la raíz fallida. Se verifican también PMM/PTE durante las conexiones, pila/metadatos, medio de importación y hash del núcleo. No se repiten suites históricas. La persistencia aprobada corresponde a arranques completos de QEMU; no se afirma soporte de reinicio en caliente.

Los errores se inyectan en el evento pwritev del backend blkdebug instalado. Referencia oficial: https://www.qemu.org/docs/master/devel/testing/blkdebug.html
