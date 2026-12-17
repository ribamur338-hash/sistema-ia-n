# Paginación nativa x86-64 — SYSTEM AI 0.18, ABI VMM v1 extendida

La jerarquía activa es PML4 → PDPT → PD → PT, con CR3=0x1000 y CR4.LA57 desactivado. Se reutilizan PML4/PDPT del arranque y PD/PT asignadas con el PMM de0.17. La API opera en [0x40000000,0x40200000): 512 páginas de4 KiB, 2 MiB simultáneos; no es un asignador de VA arbitrarias. El espacio de usuario y su aislamiento mantienen sus jerarquías propias anteriores.

## Contrato

Información en0xD000,128 bytes, firma SYSAIVMM, versión1. Se conservan las entradas/layout anteriores y su convención nativa RDI/RSI/RDX, retorno RAX y preservación de RBX/RBP/R12..15. No es la ABI Windows x64. El encabezado C es documental; no se ha compilado un cliente C nuevo.

| Entrada | Argumentos | Resultado |
|---|---|---|
| vmm_map | RDI=VA, RSI=PA, RDX=permisos | 1 éxito;0 rechazo |
| vmm_unmap | RDI=VA | PA retirada o0 si se rechaza; no libera el frame |
| vmm_query | RDI=VA, puede incluir desplazamiento | RAX=PA+offset, RDX=PTE real;0/0 si falla |
| vmm_info | ninguno | RAX=0xD000; revisar ready |

Map/unmap exigen alineación de4 KiB y VA dentro de la ventana. Solo se admite una PA reservada y sin mapear por PMM (estado2), dentro de [1 MiB,1 GiB). Un éxito cambia estado2→4; unmap retira la PTE y devuelve estado4→2, conservando la propiedad. Solo después puede pmm_free liberar el frame. No se permiten duplicados de VA ni de PA en esta ventana.

## Permisos

| RDX | Uso | Bits efectivos de la hoja |
|---:|---|---|
| 0 | lectura, sin ejecución (RO/NX) | P=1,RW=0,US=0,NX=1 |
| 2 | lectura/escritura, sin ejecución (RW/NX) | P=1,RW=1,US=0,NX=1 |
| 8 | lectura/ejecución (RX) | P=1,RW=0,US=0,NX=0 |

Los valores0/2 mantienen su contrato anterior. El bit8 del argumento es una bandera de esta ABI: no se copia como PWT en la PTE. Se rechazan W+X (10), banderas de usuario y valores desconocidos. En paginación normal x86 una página presente es legible; no se ofrece memoria ejecutable sin lectura ni solo escritura.

Se conservan EFER.NXE y CR0.WP, y se invalida la VA con INVLPG después de cada map/unmap válido. Cambiar permisos requiere desmapear y volver a mapear. Un rechazo no reemplaza PTE, cambia propiedad, invalida TLB ni libera frames. No se añade una ruta de protección que altere permisos sin comprobar propiedad.

## Núcleo y regiones críticas

Tras preparar VMM se elimina RW de todas las PTE de la imagen cargada desde1 MiB y se recarga CR3. La imagen plana completa queda supervisor/RX: código y constantes legibles/ejecutables, sin datos internos modificables en esas páginas. El estado mutable continúa en las estructuras bajas anteriores. El campo antes reservado +120 publica kernel_rx_pages. Los demás offsets y el tamaño de la estructura no cambian.

El PMM0.17 permanece exacto. Sus estados0/3/5/6 —regiones no administradas, tablas, memoria compartida fijada e imagen— impiden ofrecer esas PA a vmm_map; estado4 impide liberar un frame aún mapeado. La API tampoco puede reemplazar las VA de arranque, guardas, núcleo, IPC, PCI o firmware, porque están fuera de su ventana. El núcleo es la base de confianza: aún puede editar sus propias tablas directamente; no se afirma protección frente a código CPL0 malicioso.

Los permisos son de cada VA. Los alias supervisor heredados bajo2 MiB conservan sus permisos anteriores salvo las páginas de imagen ahora RX. Por ello el rechazo W+X de la API no constituye W^X global frente a todos los alias físicos de la RAM baja. Las pruebas RX/RO/NX usan frames desde2 MiB, fuera de la identidad inicial, para comprobar los permisos sin ese alias.

## Recursos, errores y alcance

Se mantienen dos frames de tablas fijados hasta apagar. La API no amplía el mapa de VA, no crea procesos ni modifica IPC/preempción. Tablas nuevas deben estar bajo2 MiB para poder inicializarlas por identidad; esta limitación y la inicialización privada de arranque se conservan. No se ofrece reinicialización VMM en caliente.

last_error:0 correcto,1 inicialización/NX/jerarquía no disponible,2 VA inválida,3 PA inválida,4 permisos inválidos,5 VA ocupada,6 estado PMM no autorizado,7 página ausente. vmm_info no modifica last_error.

Una CPU, operaciones del núcleo serializadas, sin SMP/shootdown, heap, demanda de páginas, MMIO, caché configurable ni asignación dinámica de jerarquías para VA arbitrarias. Las rutinas no ejecutan copy faults recuperables ni autorizan a CPL3 a mapear memoria del núcleo.

## Prueba específica

Modo25 ejecuta27 comparaciones de la integración nueva y devuelve al arranque normal: RW real, ejecución RX, lectura RO, transiciones con INVLPG, rechazos de alias/W+X/núcleo/reservas y recuperación de los dos frames. Modos26/27/28, en QEMU independientes, provocan respectivamente escritura RO, ejecución NX y escritura de imagen del núcleo. El manejador #PF previo registra el error y detiene sin reanudar. No se modifica el manejador ni se repiten las suites históricas.

Los registros están en [0x5C000,0x5D000), separados de PCI/IPC/PMM y protegidos por la reserva del primer MiB. Incluyen las PTE vivas y enlaces de la jerarquía antes del desmontaje. El verificador conserva snapshots y permite --recheck sin nuevos arranques.

Referencia de permisos y cuatro niveles: [Intel SDM, volumen3A](https://cdrdv2-public.intel.com/874249/253668-090-sdm-vol-3a.pdf). Las garantías declaradas se limitan a los mecanismos implementados y las pruebas indicadas.
