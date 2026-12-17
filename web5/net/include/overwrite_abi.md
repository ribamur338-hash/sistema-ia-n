# Sobrescritura FAT16 de pruebas0.29

`pfs_overwrite(RDI=nombre ASCII terminado en NUL, RSI=longitud0..512)` reemplaza exclusivamente un archivo existente. Origen fijo supervisor0x67000, RAX1 éxito/RAX0 error. Mantiene la identidad y geometría del volumen secundario autorizado en0.28 y restaura backend/flags/registros del llamante. No añade syscalls ni modifica el ATA primario.

Consola: `over NOMBRE.TXT Texto actualizado`; sin texto produce un archivo vacío. `save` sigue siendo solo creación y rechaza duplicados. Se conserva el límite de línea63 y la distinción mayúsculas/minúsculas del contenido.

Se rechazan directorios, etiquetas, archivos read-only, tamaño anterior mayor de512, cadenas anteriores distintas de un solo EOC y otra entrada raíz que refiera el mismo clúster inicial. El nuevo tamaño está limitado a512. El archivo debe existir; no hay creación implícita. No se ofrece fsck global de medios manipulados externamente o enlaces cruzados en cadenas multiclúster ajenas al formato de escritura soportado.

Orden de reemplazo no vacío:

1. Seleccionar un clúster libre diferente del anterior.
2. Escribir datos nuevos y marcar EOC en las dos FAT.
3. Cambiar tamaño y clúster en la entrada existente, conservando sus otros campos.
4. Tras verificar esa publicación, liberar el clúster anterior en las dos FAT.

Todos los sectores pasan por `aw_write_sector` de0.28 sin modificarlo: validación, PIO512, espera acotada, flush y readback. Un error en cualquier escritura devuelve0 y nunca genera el mensaje de actualización correcta. El archivo antiguo no se modifica durante la preparación de los datos nuevos. Un reemplazo vacío publica clúster0/tamaño0 antes de liberar la asignación antigua.

Se reutilizan los errores0.28; nuevos:6 archivo inexistente,7 fallo de limpieza después de publicación verificada. En código7 los datos nuevos ya se publicaron, pero no se completó la liberación anterior. La consola muestra el código como error. P+32 selecciona creación/reemplazo; uint64 P+40 guarda el clúster anterior y uint32 P+56 el valor escrito en las FAT. P sigue en0x65F00.

No hay journaling, rollback garantizado ni promesa frente a corte de energía/escrituras parciales. Un fallo de metadatos puede dejar asignaciones huérfanas o FAT discordantes; un fallo al verificar la escritura del directorio puede dejar incierta su publicación. No se reintenta automáticamente. El único fallo inyectado en esta fase ocurre en la escritura de los datos nuevos, antes de tocar metadatos, y conserva íntegramente el disco previo.
