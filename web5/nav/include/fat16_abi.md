# FAT16 de lectura — SYSTEM AI 0.24

Volumen en LBA0 del ATA primario maestro, sin MBR/GPT. Reutiliza ata_identify y ata_read_sector sin cambios. Código invitado nativo x86-64; sin BIOS o servicios Windows/Linux durante la lectura. No escribe archivos, directorios, FAT o sectores.

## API y comandos

fat_init inicializa estado. fat_mount identifica ATA, lee y valida BPB/cabeceras FAT y valida la raíz completa; devuelve RAX=1/0. fat_dir monta y lista archivos regulares. fat_load(RDI=nombre C de núcleo) monta, normaliza 8.3, comprueba la cadena y carga el archivo completo en 0x70000; devuelve 1/0 y longitud uint64 en estado+96. No admite punteros de usuario o destinos elegidos por disco. fat_show muestra exactamente la longitud cargada.

`dir` lista nombres y tamaños. `type NOMBRE.TXT` acepta base de 1..8 caracteres y extensión opcional de 1..3, letras, dígitos, guion y guion bajo, sin distinguir mayúsculas. No acepta rutas, espacios en nombres, comodines o subdirectorios. Se ignoran entradas borradas, LFN, etiquetas y directorios. Controles de archivo se muestran como punto; CR se omite, LF avanza línea, TAB produce un espacio. NUL no termina el archivo y no se interpretan escapes.

## Validación y límites

BPB: firma 55AA, salto EB/E9, sectores de 512 bytes, clúster potencia de dos de 1..64 sectores, reserva no nula, 1 o 2 FAT, raíz no vacía con hasta 512 entradas y múltiplo de 16, FAT de 1..256 sectores. BPB_HiddSec debe ser 0; solo uno de los totales 16/32 bits puede estar activo. El volumen debe caber en ATA y LBA28. Calcula regiones con enteros de 64 bits e inputs acotados, sin restar o dividir antes de validar; exige regiones ordenadas dentro del volumen, cuenta de clústeres FAT16 4085..65524 y capacidad FAT suficiente. No confía en la etiqueta textual FAT16.

Comprueba media/entradas reservadas iniciales y coincidencia de cabeceras entre copias FAT. Cada lectura relativa vuelve a verificar LBA < tamaño de volumen. Antes de listar/buscar valida entradas regulares: nombre imprimible sin separadores, palabra alta de clúster nula, tamaño dentro de datos y primer clúster válido; un archivo vacío requiere clúster cero.

Máximo por archivo: 65536 bytes. Antes de leer contenido valida toda su cadena, hasta 128 clústeres: bitmap de visitados para ciclos, rangos, valores libres/malos/reservados, comparación de las entradas usadas entre ambas FAT, cantidad exacta de clústeres y EOC FFF8..FFFF al final. Rechaza finales prematuros y cadenas más largas que el tamaño. Después lee a un buffer privado y solo muestra el archivo si la carga completa termina correctamente. En fallo borra el buffer y longitud. No hace fsck ni detecta enlaces cruzados entre archivos.

## Estado protegido

Sin asignaciones PMM nuevas: estado 0x68000..0x69000, bitmap 0x69000..0x6B000, raíz 0x6B000..0x6F000 y contenido 0x70000..0x80000. Son 92 KiB dentro del primer MiB previamente reservado y validado; no son memoria adicional libre o de usuario.

Firma SYSAIFAT; ready+8, error+12, total uint64+16, sectores/clúster+24, primer FAT+32, sectores/FAT+40, copias+48, inicio raíz+56, entradas raíz+64, sectores raíz+72, inicio datos+80, clústeres+88, longitud+96, primer clúster+104, longitud de cadena+112. Nombre normalizado +128, BPB +0x200, cadena uint16 +0x800.

Errores: 1 I/O/unidad ausente; 2 BPB/estructura incompatible; 3 archivo no encontrado; 4 nombre inválido; 5 cadena/FAT corrupta o discordante; 6 archivo mayor de 64 KiB. Una CPU y llamantes serializados; exige volumen estable, sin hotplug. Archivos mayores pueden aparecer en dir si caben en el volumen, pero type los rechaza. Sin FAT12/FAT32, MBR/GPT, recursión, LFN o escritura.

Referencia: [Microsoft FAT Specification](https://www.scs.stanford.edu/~zyedidia/docs/_other/fat.pdf).
