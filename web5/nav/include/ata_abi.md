# ATA PIO de lectura — SYSTEM AI 0.23

Controlador nativo x86-64 del maestro IDE primario en modo compatible: puertos 1F0..1F7 y control/estado alternativo 3F6. Verifica el inventario PCI existente (clase/subclase 01:01, canal primario compatible, espacio I/O habilitado) antes de acceder. No activa dispositivos, DMA o bus mastering. No admite AHCI, NVMe, ATAPI, canales nativos PCI, esclavos o canal secundario.

## API interna del núcleo

`ata_init()` inicializa estado protegido sin tocar disco. `ata_identify()` devuelve RAX=1/0 y obtiene IDENTIFY DEVICE (ECh), modelo/serial sanitizados y capacidad. `ata_read_sector(RDI=LBA)` devuelve 1/0; solo después del éxito publica exactamente 512 bytes en el buffer interno 0x62400. El llamante copia esos bytes antes de la siguiente operación. No acepta destinos arbitrarios, recuentos de sectores ni punteros de usuario. Conserva RBX/RBP/R12..R15. Funciones internas, sin syscall o comando de lectura arbitraria añadido.

Requiere identificación correcta previa, LBA menor que la capacidad y menor que 2^28. Emite READ SECTORS (20h) con count=1; recibe 256 palabras por INSW. LBA uint64 fuera de rango, incluido UINT64_MAX, se rechaza antes de cualquier comando. Sectores lógicos diferentes de 512 bytes se rechazan.

Puede informar la capacidad LBA48 si IDENTIFY la declara válida, pero las lecturas se limitan a los primeros 2^28 sectores (128 GiB). No implementa comandos LBA48. La capacidad de disco no equivale a RAM disponible.

## Solo lectura y esperas

Únicos comandos ATA emitidos: ECh y 20h. No hay OUTSW al puerto de datos, WRITE, FLUSH, TRIM, SET FEATURES, reset o comandos suministrados por el llamante. Escribir registros de selección/LBA/count/comando y nIEN configura la lectura; no escribe sectores. ATA IRQ queda deshabilitada por nIEN; la consola conserva IRQ1 de teclado.

Cada espera tiene un máximo fijo de 100000 consultas del estado alternativo. Espera BSY=0 antes de evaluar DRQ/ERR/DF; durante recepción exige DRQ y después exige BSY=DRQ=0. Estados 00h/FFh se consideran ausencia. Se hacen cuatro lecturas de estado alternativo tras selección/comando/transferencia. El límite es de iteraciones, no milisegundos calibrados; el tiempo real depende de QEMU/CPU. No hay bucles de espera ilimitados ni reintentos automáticos.

La lectura se recibe en scratch y se publica solo tras completarse sin error. Un fallo de hardware borra buffer/scratch e invalida ready; requiere reidentificar. Un LBA inválido no realiza I/O ni modifica el buffer. Una sola CPU y llamantes de núcleo serializados; sin reentrancia ni acceso directo de usuario.

Estado en 0x62000..0x63000, región supervisor del primer MiB ya reservado; no hay asignaciones PMM. Firma SYSAIATA; ready+8, error+12, sectores uint64+16, bytes uint64+24, comandos+32, lecturas+36, timeouts+40, último estado ATA+44 y registro error+45, límite+48, consultas de última espera+52, último LBA+56, modelo+64 y serial+112. IDENTIFY crudo en +0x200, buffer publicado +0x400 y scratch +0x600.

Errores: 1 controlador incompatible/ausente; 2 unidad ausente; 3 timeout; 4 ERR/DF de dispositivo; 5 identificación/sector no compatible; 6 LBA fuera de rango; 7 unidad no identificada. `disk` muestra diagnóstico si no puede identificar y conserva la consola.

## QEMU y protección de la imagen

La versión instalada de QEMU rechaza un IDE disk con readonly=on antes de arrancar. Se usa snapshot=on: base raw abierta ro=true, overlay temporal escribible dentro del proyecto. La capa es una protección del anfitrión; el dispositivo IDE emulado no ofrece un bloqueo de escritura al invitado. El controlador invitado es exclusivamente de lectura. Las pruebas comprueban base ro=true, cero operaciones/bytes escritos, ausencia de escrituras de sector/puerto de datos ATA primario en traza y hash de la base sin cambios. No se presentan el overlay o el disco emulado como hardware con protección de escritura.

Referencia del protocolo: [borrador T13 ATA/ATAPI-5, publicado por Seagate](https://www.seagate.com/support/disc/manuals/ata/d1153r17.pdf). El cargador previo sigue usando BIOS para arrancar desde disquete; el controlador ATA funciona en long mode mediante IN/OUT, sin llamadas BIOS ni servicios Windows/Linux.
