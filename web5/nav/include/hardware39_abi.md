# ABI hardware39 v1

Dirección 0x6600, 512 bytes, little endian, ABI supervisor SysV x86-64. Primera llamada: init; uso posterior: query. Ambas devuelven RAX = puntero a SysaiHardware39. Preservan RBX/RBP/R12–R15 y RFLAGS/IF; registros volátiles pueden cambiar. Init limpia y reconstruye el inventario, reiniciando la secuencia; no debe usarse para tomar muestras ordinarias. No se reserva memoria ni se accede a registros de dispositivos. DF debe estar limpio conforme a SysV. El inventario reside en RAM supervisor; const es un contrato, no una barrera contra código privilegiado malicioso.

| Offset decimal | Contenido |
|---|---|
| 0 | magic de 8 bytes SYSAIH39 |
| 8,10,12 | version u16=1, size u16=512, ready u32=1 |
| 16,20,24,28 | max CPUID básico, firma leaf1 EAX, leaf1 EBX, max extendido, u32 |
| 32 | fabricante, 16 bytes con NUL |
| 48,52 | leaf1 ECX/EDX |
| 56,60,64 | leaf7 subleaf0 EBX/ECX/EDX |
| 68,72,76 | leaf80000001 ECX/EDX, brand_valid u32 |
| 80–127 | reservado, cero |
| 128 | contador de instantáneas u64 |
| 136,144 | RAM E820 utilizable y utilizable sobre primer MiB, bytes u64 |
| 152,160,168 | PMM administradas/libres/ocupadas, páginas u64 |
| 176,184 | preempciones/reanudaciones de usuario u64 |
| 192 | observación RDTSC u64, si soportado |
| 200,208,216 | PMM administradas/libres/ocupadas, bytes u64 |
| 224 | CPUID 80000008 EAX u32: bits físicos [7:0], virtuales [15:8] |
| 228 | reservado |
| 232 | snapshot_flags u32: bit0 RAM, bit1 PMM, bit2 scheduler, bit3 TSC válidos |
| 236 | reservado |
| 240,248 | direcciones de query/init u64 |
| 256 | marca CPUID, 48 bytes más NUL; vacía si brand_valid=0 |
| 305–511 | reservado |

CPU: se comprueba la existencia de cada hoja antes de consultarla. x86-64 garantiza CPUID en la arquitectura de destino. Las capacidades ausentes quedan a cero. leaf1 EBX [23:16] es una indicación de procesadores lógicos por paquete cuando la arquitectura la hace válida; no equivale a un censo de núcleos online. Solo se identifica el procesador bootstrap; no se inicia SMP. Las máscaras de la cabecera permiten a futuros consumidores interpretar SSE, SSE2, AES, NX, long mode, XSAVE y AVX, sin activarlos.

Proveedores de solo lectura: hardware_info_v1 0x6000 (firma SYSAIHW NUL, versión/tamaño 1/128 y contabilidad válida), pmm_info_v1 0x6100 (SYSAIPMM, 1/128, ready), scheduler 0xC500 con firma SYSAISCH en +128. No hay versión en el contrato scheduler heredado. Cambiar una ABI de proveedor requiere actualizar este adaptador. Un proveedor con firma incompatible no entrega valores válidos. El módulo confía en contratos inicializados por código supervisor; no vuelve a sanear un mapa E820 malicioso ni protege contra modificaciones privilegiadas concurrentes.

Consulta excluye IRQ durante la copia y restaura IF. El puntero describe el último snapshot y cambia en la siguiente consulta; copiar sus 512 bytes antes de retenerlo. En el sistema UP actual no hay ejecución concurrente del núcleo durante ese uso. El contador sample se incrementa módulo 2^64. Los flags se deben comprobar antes de interpretar valores de uso. Un cero sin validez no significa cero consumo.
