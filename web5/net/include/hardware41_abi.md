# API RAM 0.41 — contrato de observación

Extensión aditiva de hardware39 v1 y CPU 0.40. Little endian, SysV x86-64 supervisor. Se invoca el **query_entry existente** de la cabecera hardware en 0x6600; conserva versión 1, tamaño 512, offsets anteriores y entrada de inicialización. Cada consulta actualiza RAM además de las observaciones previas.

## Descriptor dentro de los 512 bytes existentes

| Offset absoluto relativo a hardware | Campo |
|---|---|
| 472 | magic[8] = SYSAIR41 |
| 480,482 | version u16=1, snapshot_size u16=512 |
| 484 | flags u32 de la instantánea RAM |
| 488 | snapshot_address u64 = 0x8f200, dirección lineal del invitado supervisor |
| 496 | sample u64, coincide con la instantánea RAM |
| 504 | reservado u64=0 |

El descriptor mide 40 bytes. `snapshot_size` describe la estructura apuntada, no esos 40 bytes. La extensión CPU anterior conserva exactamente +312..+471 y sus flags. El bit nuevo `hardware.snapshot_flags & 0x20` indica RAM coherente y denominadores principales no nulos. Los bits anteriores no cambian. Los consumidores 0.40 ignoran el descriptor desconocido, que ocupa bytes antes reservados.

## Instantánea RAM en 0x8f200

512 bytes, dentro del primer MiB ya protegido; no consume páginas PMM. Offsets en decimal:

| Offset | Campo |
|---|---|
| 0 | magic[8] = SYSAIRM1 |
| 8,10 | version u16=1, size u16=512 |
| 12 | flags u32: 1 E820 válido, 2 PMM válido, 4 relación coherente |
| 16,20 | error u32 por bits, page_size u32=4096 |
| 24 | sample u64, contador propio de observaciones, módulo 2^64 |
| 32 | e820_usable_bytes u64: tipo 1 habilitado |
| 40 | e820_nonusable_described_bytes u64: otros tipos descritos; no representa RAM instalada ni reservada utilizable |
| 48 | low_excluded_bytes u64: RAM tipo 1 debajo de 1 MiB |
| 56 | above_pmm_limit_bytes u64: RAM tipo 1 desde 1 GiB |
| 64 | alignment_excluded_bytes u64: fragmentos de RAM tipo 1 que no forman páginas completas dentro del rango PMM |
| 72 | e820_eligible_bytes u64: páginas completas elegibles entre 1 MiB y 1 GiB |
| 80,88,96 | managed_bytes, free_bytes, occupied_bytes u64, ámbito PMM |
| 104 | reserved_pmm_bytes u64: estados 3/5/6; **incluido en occupied_bytes** |
| 112 | assigned_nonfixed_bytes u64: estados 2/4/7 |
| 120 | unmanaged_bytes u64: E820 utilizable menos PMM administrada |
| 128 | reserved_total_usable_bytes u64: baja + fragmentos + reserved_pmm_bytes |
| 136 | pmm_limit u64 = 1073741824 |
| 144 | protected_outside_pmm_bytes u64 = baja + fragmentos |
| 152..215 | ocho pmm_state_pages u64, índices 0..7 |
| 216..255 | diez porcentajes u32 en puntos básicos; tabla siguiente |
| 256,260 | e820_error, pmm_error u32 detallados |
| 264..511 | reservado, cero |

`pmm_state_pages[0]` cuenta posiciones de estado cero dentro de la capacidad de direcciones PMM. **No equivale a páginas RAM reservadas**: incluye huecos y direcciones sin RAM. Solo 1..7 forman el total administrado. Estados: 1 libre, 2 asignada/reserva genérica, 3 tabla fijada, 4 mapeada, 5 compartida fijada, 6 núcleo fijado, 7 DMA.

La reserva/fijación PMM se define como estados 3/5/6, no toda llamada histórica a `pmm_reserve`. PMM no distingue en estado 2 entre asignación y reserva genérica; ambas quedan como asignadas no fijadas. Esta limitación se expone sin inferir intención. El núcleo y las tablas se cuentan una vez en sus respectivos estados, sin volver a sumar sus tamaños publicados por otros módulos. Un buffer DMA cuenta sus páginas únicas, no suma descriptores/capacidades sobre páginas compartidas.

## Porcentajes y denominadores

Valores `floor(numerador * 10000 / denominador)`, entre 0 y 10000. 100 puntos básicos equivalen a 1 %, 10000 a 100,00 %. La multiplicación y división usan un intermedio de 128 bits con MUL/DIV nativos, evitando overflow de 64 bits. **UINT32_MAX significa no disponible**, incluido denominador cero. No confundir con un cero válido. El truncado independiente puede dejar 99,99 % al sumar porcentajes de partes.

| Offset | Campo | Numerador | Denominador | Validez necesaria |
|---|---|---|---|---|
| 216 | usable_bp | E820 utilizable | E820 utilizable | E820 |
| 220 | managed_bp | PMM administrada | E820 utilizable | relación coherente |
| 224 | unmanaged_bp | fuera de PMM | E820 utilizable | relación coherente |
| 228 | occupied_bp | PMM ocupada | PMM administrada | PMM |
| 232 | free_bp | PMM libre | PMM administrada | PMM |
| 236 | reserved_pmm_bp | PMM reservada/fijada | PMM administrada | PMM |
| 240 | assigned_nonfixed_bp | PMM asignada no fijada | PMM administrada | PMM |
| 244 | reserved_total_bp | reserva total utilizable | E820 utilizable | relación coherente |
| 248 | protected_bp | baja + fragmentos | E820 utilizable | E820 |
| 252 | above_limit_bp | utilizable sobre límite PMM | E820 utilizable | E820 |

Los bytes PMM son exactos en páginas físicas de 4096 bytes. Los bytes E820 conservan fracciones de página. No sumar valores de ámbitos distintos: PMM pertenece a E820 y reservada/fijada pertenece a ocupada. Identidades, cuando flags=7:

    administrada = libre + ocupada
    ocupada = reservada_pmm + asignada_no_fijada
    fuera_pmm = baja + fragmentos + sobre_limite
    utilizable = administrada + fuera_pmm
    reserva_total = baja + fragmentos + reservada_pmm
    utilizable = libre + asignada_no_fijada + reserva_total + sobre_limite

## Validación, errores y lecturas parciales

Bit 1 de flags valida las cifras E820 y porcentajes de ámbito E820 no combinados. Bit 2 valida cifras/porcentajes PMM. Bit 4 solo se activa con ambos proveedores válidos, cobertura E820 de cada página y total elegible coincidente con PMM. Con flags=3 hay datos válidos por separado, pero no se publica la relación ni reserva total como válidas. Comprobar flags y sentinel antes de interpretar valores; ceros sin su flag no significan cero consumo.

Errores en +16: bit0 E820, bit1 PMM, bit2 relación incoherente. Error E820 detallado: 1 número de entradas fuera de 1..128; 2 orden/solapamiento/fin que desborda; 3 acumulación que desborda; 4 cabecera, estado completo, tamaño de entrada o capacidad incompatibles. Atributo deshabilitado o longitud cero se ignoran.

Error PMM detallado: 1 contrato incompatible (firma, versión, ready, tamaño de página, capacidad, dirección/tamaño del mapa, límite o base); 2 contadores incompatibles; 3 estado desconocido >7; 4 página administrada bajo 1 MiB; 5 histograma de estados no coincide con contadores. La relación falla si la cobertura o cantidad de páginas no coincide con E820, aun cuando cada proveedor sea válido por separado.

Cada actualización limpia primero la instantánea y sentinels, excluye IRQ y termina publicando descriptor/flags. Los proveedores se leen, no se modifican. El módulo C no llama al núcleo, al PMM ni a servicios del anfitrión. Conserva RBX/RBP/R12–R15 según SysV; el adaptador protege IF/RFLAGS y alinea la pila antes de invocarlo. Puede modificar registros volátiles.

La instantánea y los punteros son prestados: copiar los 512 bytes de hardware y los 512 RAM antes de otra consulta. El descriptor y la instantánea RAM llevan el mismo sample. El sample RAM es independiente del contador de consultas hardware y del número de intervalos CPU; no deben compararse numéricamente como si fueran el mismo reloj. No existe retención, memoria dinámica, syscall de usuario ni protección frente a código supervisor malicioso.

Solo se contempla el modelo monoprocesador BIOS actual. No detecta RAM instalada no descrita como utilizable por E820, no añade memoria por encima del límite PMM ni cambia políticas de asignación. No hay soporte de hotplug/SMP. El recorrido acotado con IRQ excluida conserva las limitaciones de contabilidad por muestreo CPU documentadas en 0.40.
