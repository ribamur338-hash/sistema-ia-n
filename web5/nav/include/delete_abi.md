# Borrado FAT16 de pruebas0.30

`pfs_delete(RDI=nombre ASCII terminado en NUL)` devuelve RAX1 únicamente tras completar y verificar todas las escrituras. RAX0 indica error. Utiliza el mismo marco de registros/flags y el backend protegido de las API persistentes anteriores. No añade syscall ni modifica sus motores de almacenamiento.

`del NOMBRE.TXT` opera solo sobre el secundario maestro autorizado: serie SYSAI028FATTEST, marcador, capacidad y geometría FAT16 de pruebas0.28. No admite rutas, argumentos extra o comodines. El nombre se normaliza/valida mediante fat_load/fat_name existentes. Los comandos dir/type/run conservan el volumen original.

Antes de escribir, fat_load verifica el BPB, raíz, tamaño y cadena completa, incluidos ciclos, rango, terminación y concordancia de FAT. Se admiten archivos vacíos o hasta64KiB, con clústeres de512 bytes. Se rechazan directorios, etiquetas y archivos read-only. Se comprueba además que las cadenas de otros archivos raíz no compartan los clústeres del archivo víctima, usando fat_next y su bitmap de validación. Si hay directorios u otros propietarios mayores de64KiB cuyo alcance no pueda verificarse con este contrato raíz, se rechaza la operación.

La entrada existente se marca E5, sin modificar sus otros campos, y se escribe su sector por aw_write_sector. Solo después de verificarlo se liberan todos los clústeres de la cadena previamente validada, escribiendo cero en ambas FAT mediante pfs_set_cluster. Un archivo vacío solo requiere marcar el directorio. El sector0 nunca se escribe.

Errores reutilizados:1 validación/nombre/I/O,5 formato o atributos/propiedad no admitidos,6 archivo inexistente,7 fallo al liberar la cadena después de marcar el directorio. Ningún error imprime el mensaje de borrado correcto. En error7 el archivo puede estar ya eliminado y quedar recuperación pendiente. P+96 guarda uint64 número de clústeres; P+112 es uint32 fase:0 antes de verificar el directorio,1 marcado con liberación pendiente,2 completado. P=0x65F00; el backend siempre se restaura a cero al salir.

No hay journaling ni rollback garantizado: un fallo posterior a marcar puede dejar clústeres huérfanos o FAT discordantes. Un fallo durante escritura/flush/readback del directorio puede dejar incierto si se publicó la marca. El fallo inyectado en las pruebas es un error inmediato del backend en esa primera escritura: no modifica el disco ni libera clústeres. No se fuerza un error de limpieza parcial ni un corte de alimentación.

Las pruebas nuevas operan en tests/delete-030-volume.img, copia exclusiva del FAT16 habitual a la que el anfitrión añade un archivo fragmentado y uno vacío. La preparación rechaza sobrescribir una fixture existente. No modifica los archivos disks/fat16-test.img ni los volúmenes originales. El lanzador normal run.bat sigue conectando el FAT16 habitual, donde el comando del ya está disponible.
