# Módulos de disco0.25

`run NOMBRE.BIN` admite nombres8.3, sin rutas, comodines ni argumentos. FAT16 realiza sus validaciones existentes antes de que el cargador examine el contenido. No se ejecutan archivos vacíos ni binarios planos sin cabecera.

Cabecera little-endian de32 bytes:

| Offset | Campo | Valor |
|---|---|---|
|0|8 bytes magic|`SYSAIAPP`|
|8|uint16 versión|1|
|10|uint16 tamaño de cabecera|32|
|12|uint32 longitud de código|1..4094|
|16|uint32 entrada|0|
|20|uint32 checksum|FNV-1a32 del código, mismo algoritmo que el cargador existente|
|24|uint32 flags|0|
|28|uint32 reservado|0|

El tamaño del archivo debe ser exactamente32+longitud. El checksum detecta corrupción; no acredita autoría ni confianza. Todo código se trata como no confiable y solo se ejecuta en CPL3. `prepare_run25.module(code)` construye el contenedor.

Se usa el slot3 existente si no tiene contexto, trabajos ni concesión compartida. Se asigna el contexto por PMM y se llama a `isolation_prepare`; después se copia el código al frame RX propio, con trampolín INT80 en los últimos2 bytes y retorno de pila ajustado. No se cambia el algoritmo de aislamiento, el planificador ni las syscalls. No hay salto/call del núcleo al contenido del archivo.

Entrada: RIP0x80000000, CS0x33, SS0x3B, IF1 e IOPL0 por el IRETQ existente. RDI0x80001000 identifica el contexto RW/NX; pila propia RW/NX con guarda. El código puede usar RET o INT80 para terminar. El valor uint64 en contexto+128 se conserva como resultado en slot3+48. Continúan disponibles INT81 y SYSCALL según sus ABI; INT81 recibe únicamente STATS y no puede solicitar otros servicios. Las capacidades predeterminadas de SYSCALL se conservan. No se conceden páginas compartidas ni I/O privilegiado.

Ejecución síncrona, hasta128 despachos del planificador existente; una instancia aún pendiente se cancela. No es un plazo de reloj exacto. Finalización, excepción y cancelación liberan contexto y siete frames de aislamiento, y restauran CR3 del núcleo. El código no puede cambiar las tablas supervisor. Se restaura la máscara de teclado al regresar a la consola.

Estado protegido en0x66000: uint32 started+0, error+4 y uint64 contador de fallos previo+8. Comparte scratch de pruebas ATA históricas, que nunca corren junto a esta consola. Errores:1 FAT/nombre/lectura,2 formato/checksum/extensión,3 slot ocupado/concesión,4 recursos/preparación,5 excepción de usuario,6 presupuesto agotado. Los códigos FAT detallados siguen en0x6800C.

Límites: un módulo de disco activo, código de una página, sin ELF/PE, relocaciones, segmentos adicionales ni argumentos. El cargador BIOS0.15 continúa intacto; el contenedor de usuario es una extensión diferente. ATA y FAT16 mantienen exactamente sus fuentes de0.24 y nunca escriben sectores.
