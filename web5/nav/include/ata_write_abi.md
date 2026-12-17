# ATA PIO controlado0.27

Extensión nativa x86-64 exclusivamente para pruebas. No reemplaza `ata.py`: el primario maestro0x1F0/0x3F6 y FAT16 mantienen solo lectura. La extensión únicamente usa0x170..0x177 y0x376, secundario maestro.

`aw_init()` devuelve RAX1 si encuentra un dispositivo ATA de512 bytes/sector, LBA habilitado, capacidad IDENTIFY exactamente2048 sectores, serie `SYSAI027SCRATCH` y los16 bytes `SYSAI027-TEST!!!` al comienzo del sector0. Ante otro dispositivo devuelve0 y deja ready=0. Reutiliza la comprobación PCI del controlador existente. Se desactivan IRQ del canal; no hay DMA ni cambio de bus mastering.

`aw_write_sector(RDI=LBA, RSI=512)` devuelve1 únicamente tras WRITE SECTORS0x30, finalización sin ERR/DF, FLUSH CACHE0xE7, READ SECTORS0x20 del mismo LBA y comparación íntegra de512 bytes. Devuelve0 en cualquier rechazo/fallo. Solo acepta LBA1..2047; valida además límite LBA28 y capacidad identificada. Sector0 queda reservado e inmutable. No acepta punteros: siempre toma exactamente512 bytes del buffer supervisor fijo0x64400 y lee la verificación en0x64600. Preserva registros callee-saved SysV.

Estado supervisor0x64000: uint32 ready+8, error+12, capacidad en sectores+16, escrituras verificadas+20, comandos emitidos+24, polls del último wait+28; uint8 status+32 y error ATA+33. IDENTIFY en0x64200, fuente0x64400, verificación0x64600 y marcador0x64800. Usa scratch reservado del primer MiB, sin nuevas páginas PMM. Las pruebas históricas que usan esas direcciones no se ejecutan conjuntamente.

Espera acotada a100.000 lecturas de estado alternativo por fase; detecta ausencia00/FF, BSY, DRQ, ERR y DF. No devuelve éxito por haber enviado los datos: espera finalización, flush y readback. Un error hardware, timeout o discrepancia revoca ready. Se requiere `aw_init` satisfactorio antes de otro intento. No hay reintento automático de una escritura cuyo resultado sea incierto ni rollback de sectores.

Errores:2 ausencia,3 timeout,4 ERR/DF,5 identidad/compatibilidad,6 LBA,7 no preparado,8 verificación distinta,9 longitud distinta de512. Los rechazos de argumentos no emiten comandos ni revocan una identificación válida. El estado de error ATA detallado solo es significativo tras ERR/DF.

La autorización es una restricción de laboratorio, no autenticación criptográfica de hardware. El ejecutor solo conecta un archivo virtual propio y conocido de1MiB; no acepta una ruta de disco como argumento. FAT16 se conecta como base read-only con snapshot y nunca recibe WRITE del nuevo controlador. No hay syscall ni comando de usuario para escribir; las pruebas son llamadas de núcleo en el modo focalizado36. El arranque normal no inicializa ni invoca el escritor.
