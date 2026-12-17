# FAT16 persistente de pruebas0.28

Volumen autorizado: archivo virtual de8MiB `disks/fat16-test.img`, ATA secundario maestro, serie `SYSAI028FATTEST`, marcador de16 bytes `SYSAI028-FATTEST` en el offset416 del sector0. Mantiene un BPB FAT16 normal:512 bytes/sector,1 sector/clúster,1 reservado,2 FAT de64 sectores,512 entradas raíz y16384 sectores totales. El sector0 nunca se escribe desde el invitado.

Se parametriza el generador ATA0.27 con esta identidad/capacidad y posición del marcador; conserva su motor PIO, validación LBA/longitud, timeout, flush y comparación de lectura posterior. Se añade `aw_read_sector(RDI=LBA)` para leer en0x64600. El perfil original0.27 y su código completo quedan conservados en reference/0.27.

El FAT16 existente utiliza dos callbacks de almacenamiento: por defecto ATA primario de solo lectura; temporalmente el volumen secundario, solo durante las API siguientes. Reutiliza íntegramente el parser BPB, validación raíz/nombres/cadenas, carga de archivos y representación de texto. Un flag supervisor en0x65F00 selecciona el backend. Se inicializa a cero y se restaura en todas las salidas. Las API desactivan interrupciones mientras utilizan el estado compartido y restauran los flags del llamante.

- `pfs_create(RDI=nombre ASCII terminado en NUL, RSI=longitud0..512)`: origen fijo supervisor0x67000. Devuelve RAX1/0. Nombre8.3 en raíz, sin rutas ni comodines. No reemplaza nombres existentes, incluidos directorios. Admite vacíos y un clúster por archivo no vacío. Solo escribe el formato de pruebas descrito arriba.
- `pfs_load(RDI=nombre)`: devuelve RAX1/0. Utiliza `fat_load` y publica el contenido en el buffer existente0x70000 y longitud uint64 en0x68060. Conserva los límites de lectura FAT16 anteriores; los archivos creados por esta API no exceden512 bytes.

Creación: monta y valida, comprueba nombre/duplicados/hueco de directorio, busca un clúster libre con FAT concordantes, escribe datos con relleno cero, marca EOC en ambas FAT y publica el directorio al final. Cada sector escrito pasa por la escritura verificada0.27. Un archivo vacío solo requiere publicar el directorio, con clúster0 y tamaño0. No modifica el volumen original, no formatea, no crea particiones y no ofrece borrar ni sobrescribir.

Estado supervisor: uint32 backend+0/error+4, uint64 hueco de directorio+8, uint32 clúster+16, uint64 longitud+24 en0x65F00. Errores:1 lectura/nombre/I/O,2 tamaño,3 existente,4 directorio o volumen lleno,5 geometría no soportada para escribir. Detalles inferiores siguen en estados FAT/ATA. Fallos de I/O no se reintentan automáticamente.

Consola: `save NOMBRE.TXT Texto` y `load NOMBRE.TXT`. Save acepta texto vacío; el tamaño efectivo queda limitado por la línea de63 caracteres, incluyendo comando y nombre. Se normaliza solamente el comando: el texto conserva mayúsculas/minúsculas. `dir`, `type` y `run` siguen apuntando al FAT16 original. No se añaden syscalls de escritura ni privilegios de usuario.

Persistencia usa un archivo de disco real del anfitrión, sin snapshot en el secundario y con cache=writethrough; cada operación hace FLUSH CACHE. El primario mantiene snapshot con base read-only. `prepare_persist28.py` crea exclusivamente un archivo nuevo; si existe, lo conserva sin formatearlo.

No es un filesystem transaccional: un corte entre escrituras puede dejar datos/clústeres huérfanos o FAT discordantes. Publicar el directorio al final evita anunciar éxito antes de verificar sus sectores, pero no garantiza atomicidad frente a pérdida de alimentación ni sustituye fsck. No se cubren subdirectorios, LFN, crecimiento de archivos, concurrencia SMP o journaling.
