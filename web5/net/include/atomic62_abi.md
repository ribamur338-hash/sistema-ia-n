# SYSTEM AI 0.62 — sustitución recuperable de descargas

## Destino y capacidades

Se aplica a `http save`, siguiendo las versiones0.57–0.61. Este destino no es FAT16: es un volumen propio que publica un archivo a la vez. El temporal es el candidato privado en el banco no publicado; no es una entrada .TMP en un directorio FAT. El FAT16 nativo mantiene sus operaciones limitadas save/over sin rename atómico, sin journaling ni promesas nuevas. El FAT de importación de módulos sigue en lectura.

## Temporal y publicación

Nuevo volumen v2, serie ATA SYSAI062DOWNLOAD. Sector0: magic16 SYSAIDL62STORE02, versión2, total, banco=(total-3)/2 y CRC32 al final. Sectores1 y2: registros independientes para bancos0 y1. Datos desde3 y3+banco_sectores; puede sobrar un sector final. Nunca se escribe el sector0.

Cada registro conserva el layout v1 de512 bytes con magic SYSAIDL62FILE002 y versión2: banco, generación, longitud, CRC32 de datos, nombre8.3, URL y CRC32 del registro. El banco debe corresponder a su slot. El lector elige la generación válida mayor; rechaza generaciones empatadas, ambas inválidas no vacías y límites incorrectos. Un registro nuevo truncado con CRC inválido deja seleccionable el anterior. CRC32 detecta daños accidentales; no autentica metadatos ni garantiza detección de toda corrupción imaginable.

1. Validar identidad/formato y leer ambos registros. Rechazar generación agotada antes de modificar el volumen.
2. Elegir el banco opuesto al archivo actual. Invalidar solo su registro antiguo, con FLUSH/readback, antes de reutilizar datos. El registro y los bytes del original actual no se escriben.
3. Escribir el temporal incrementalmente con bloques512, FLUSH y comparación de lectura por sector. Error o cancelación descartan lógicamente el temporal: no se publica un registro. No se borran datos del original ni se oculta su nombre.
4. Solo tras HTTP completo, TLS autenticado/cierre válido y verificación de datos, publicar el registro del candidato con la generación siguiente. Leerlo y compararlo antes de anunciar COMPLETE.
5. Mantener el banco y registro anterior intactos. La siguiente descarga reutilizará únicamente el banco que no esté publicado entonces; no hay historial ilimitado.

## Resultado incierto

Si la escritura final del registro devuelve fallo, puede haber escrito parte o todo el sector antes de fallar FLUSH/readback. Se devuelve -1 desde download57_commit; el cliente publica estado9 H47_UNCERTAIN y error20 H47_COMMIT_UNKNOWN, sin COMPLETE. La consola dice "publicacion incierta; original recuperable". No equivale a éxito ni afirma que el nombre siga apuntando al original. El registro y datos del original sí se conservan en su otro banco.

A62->uncertain bloquea nuevas descargas en esa sesión (download.error4) para evitar reutilizar la copia necesaria para recuperar. Permanece al retirar y recargar el módulo, incluso con http unload; se inicializa al arrancar. Antes de reiniciar o volver a escribir tras incertidumbre, cerrar QEMU, inspeccionar ambos registros y extraer la generación deseada. Un reinicio elige la mayor generación con registro válido; si el commit realmente llegó al medio, puede elegir el nuevo. No se añade un rollback que también pueda fallar ni reintentos automáticos.

La cancelación se acepta mientras la transferencia está activa. La publicación es síncrona y serializada por el gate existente: una cancelación posterior al commit no deshace una sustitución ya terminada. Los lectores nativos no se intercalan con ese commit; la inspección del anfitrión requiere QEMU cerrado. Solo una CPU y un escritor.

## Garantías y límites

Garantía comprobada bajo el modelo ensayado: todas las escrituras del candidato y de su registro son disjuntas del registro y contenido del original de esa operación. Errores antes de publicar y cancelaciones conservan además el original seleccionado. Una publicación de resultado incierto conserva el original recuperable, aunque el nuevo pueda haber quedado seleccionado. Los fallos inyectados incluyen escritura rechazada, parcial, metadatos parciales y escritura terminada con confirmación fallida.

No se declara rename atómico FAT, sustitución atómica de cualquier archivo, resultado inequívoco tras todo error ni resistencia universal a cortes eléctricos. Las pruebas no demuestran atomicidad física de sectores, comportamiento de cachés que incumplan FLUSH, ausencia de escrituras dirigidas al LBA equivocado ni recuperación frente a corrupción arbitraria simultánea de ambos bancos. La selección por CRC no ofrece tales garantías. Para una garantía más fuerte haría falta un contrato verificable del medio/FS y pruebas adicionales.

## Memoria y API

Atomic62 de24 bytes en offset4024 de la página HTTP: slot u32+0, prior_bank+4, uncertain+8, reservado+12, prior_generation u64+16. Está separado del estado HTTP de3976 bytes y del diagnóstico0.61 de20 bytes desde4000. Asersiones estáticas limitan el extremo4048 a4096. No se asignan páginas adicionales. El control del módulo y las referencias0.60 conservan su contrato. Nuevos errores de descarga:4 sesión bloqueada por incertidumbre y5 generación agotada.

## Medios y recuperación

Se suministra disks/download62.img creado como archivo nuevo desde el contenido de download57.img; el v1 original no se modifica. run_qemu.py usa la nueva serie y volumen. El escritor rechaza discos v1: no existe migración silenciosa ni formato in-place. Tamaño16MiB, capacidad por archivo8387584 bytes. El módulo cambia y debe distribuirse junto al núcleo y al medio tls-import58.img reconstruidos.

Con QEMU cerrado:

    python download62.py inspect disks/download62.img
    python download62.py inspect disks/download62.img --previous
    python download62.py extract disks/download62.img --previous --output ORIGINAL-RECUPERADO.BIN

`--previous` selecciona explícitamente el segundo registro válido; si el registro nuevo está roto y solo queda válido el original, inspeccionar/extraer sin --previous ya selecciona el original. Revisar generación y hash. La extracción nunca sobrescribe un destino existente y usa un temporal nuevo en su mismo directorio. No ofrece sustitución genérica de archivos del anfitrión.

Migración opcional a un archivo nuevo, nunca con QEMU abierto:

    python download62.py create disks/nuevo62.img --from-v1 disks/download57.img

La inspección/extracción valida el CRC del contenido completo y calcula SHA256; el montaje nativo selecciona registros y no hace un escaneo completo de datos de cada banco. Los sectores candidatos se verifican antes de publicar, pero el montaje nativo no garantiza descubrir bitrot posterior en el cuerpo; la herramienta sí lo rechaza y permite recuperar el previo explícitamente.

## Pruebas imprescindibles

QEMU: reemplazo de un original, conservación de su copia, cancelación de una segunda descarga, consulta tras recarga, memoria/referencias y rechazo de v1 sin escrituras. Modelo C: extrae el código de transacción de producción y sustituye únicamente identificar/leer/escribir por un disco en memoria; inyecta errores de datos, truncados, errores de publicación antes/después de escribir, cancelación, bloqueo por incertidumbre y generación agotada. Los lectores Python verifican las imágenes resultantes y extraen el original de la publicación incierta. Las pruebas de modelo no se presentan como pruebas de fallo eléctrico de hardware.
