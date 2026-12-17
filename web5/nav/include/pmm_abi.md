# Interfaz interna PMM v1

Estructura volatil de 128 bytes en 0x6100, firma SYSAIPMM, version 1. Descripcion C en `pmm_info.h` (documental, aun no compilada). Solo consultar/modificar a traves de esta interfaz; el cliente no debe editar los estados ni contadores. No existe motor de IA en esta fase.

| Entrada nativa | Entrada | Salida RAX |
|---|---|---|
| `pmm_query` | ninguna | 0x6100, puntero de informacion; revisar READY |
| `pmm_alloc` | ninguna | direccion fisica de una pagina libre de 4096 bytes; 0 si falla |
| `pmm_reserve` | RDI = direccion fisica alineada | 1 si la pagina concreta quedo reservada; 0 si falla |
| `pmm_free` | RDI = direccion fisica alineada | 1 si una pagina reservada vuelve a libre; 0 si falla |

Sus direcciones ejecutables estan en los campos alloc_entry/free_entry/reserve_entry/query_entry de la estructura. Son entradas nativas x86-64 con argumento RDI y resultado RAX; preservan RBX, RBP, R12-R15 y la pila. Los registros volatiles/flags pueden cambiar. No usar la convencion Windows x64 (RCX como primer argumento). Las llamadas nativas se han probado; aun no se ha probado un cliente compilado en C ni un futuro motor de IA.

`last_error`: 0 correcto; 1 no inicializado/mapa o metadatos no validos; 2 direccion no alineada; 3 fuera de capacidad fisica; 4 pagina protegida/no administrada; 5 pagina no reservada/doble liberacion; 6 ya reservada; 7 agotamiento. Un rechazo no cambia estados ni contadores. query no modifica el ultimo error.

Estados (un byte por pagina fisica): 0 protegida/no administrada, 1 libre, 2 reservada. El indice es direccion fisica / 4096. Tabla en 0x10000, 262144 bytes, capacidad de direcciones fisicas [0,1 GiB). Solo se habilitan paginas completas dentro de E820 tipo 1 habilitado y con direccion >=1 MiB. Firmware, huecos, ACPI, MMIO, primer MiB y direcciones superiores al limite no se entregan ni pueden liberarse. Los rangos E820 se validan por el modulo ya existente antes de inicializar el gestor.

La reserva inicial protege de forma conservadora todo el primer MiB: tablas de paginas, E820, hardware_info, pmm_info, resultados de pruebas, pila, cargador/nucleo, estados y area de evidencia. Antes de escribir metadatos se exige que [0x10000,0x90000) este contenido en RAM util E820. Estado del gestor: 0x6100..0x6180. Evidencia de pruebas: 0x6300..0x6B00 y copia de estados agotados en 0x50000..0x90000. La tabla de estados ocupa 256 KiB y la copia diagnostica otros 256 KiB; ambas estan dentro de la reserva inicial, sin doble resta del total administrable.

Es un gestor fisico de una CPU y un unico flujo, con interrupciones deshabilitadas. No ofrece exclusion mutua, aislamiento de procesos, pertenencia por cliente, bloques contiguos, heap, borrado automatico ni memoria virtual. La proteccion significa rechazo por la API, no proteccion MMU frente a escrituras arbitrarias del propio nucleo. Las paginas devueltas no se inicializan a cero. Administrar una direccion fisica no la convierte en puntero virtual: solo siguen mapeados por identidad [0,2 MiB). El ensayo de escritura lee y restaura un unico qword de una pagina reservada bajo ese limite; el resto de paginas se prueba mediante los estados, sin tocarlas como punteros.


## Integracion VMM 0.04

El codigo PMM de 0.03 sigue intacto. El VMM usa estados adicionales 3 (tabla fijada) y 4 (pagina mapeada); los estados distintos de 2 ya eran rechazados por pmm_free y los distintos de 1 por pmm_reserve. Solo VMM puede devolver 4 a 2 mediante unmap; entonces el cliente puede liberar la PA. Al finalizar las pruebas 0.04 quedan dos paginas reservadas para tablas; no son fugas. La afirmacion de solo 2 MiB mapeados corresponde a 0.03: 0.04 puede añadir su ventana virtual acotada, descrita en `vmm_abi.md`.

Actualización 0.15: el núcleo cargado desde 1 MiB se fija antes de la primera asignación con estado6 (imagen de arranque, no liberable). Se contabiliza como reservado y no se entrega a VMM. Véase boot_abi.md. Las APIs previas no cambian.

## Actualización 0.17: inicialización idempotente

Se reutilizan las operaciones nativas existentes, sin cambiar la ABI v1 ni su límite físico de1 GiB. pmm_init reconoce firma SYSAIPMM, versión/tamaño compatibles y READY; si ya está inicializado devuelve1 sin borrar estados, contadores, hint, punteros publicados ni last_error. En el primer arranque sigue recogiendo únicamente páginas completas E820 tipo1 habilitadas; no se reinterpreta el mapa mientras hay páginas en uso. Esta es una protección contra reinicialización accidental, no recuperación de metadatos corruptos ni soporte de hotplug.

Los estados3/4/5/6 pertenecen respectivamente a tablas, páginas mapeadas, memoria compartida fijada e imagen del núcleo. No se liberan con pmm_free; los subsistemas propietarios gestionan sus transiciones. El estado6 de la imagen es permanente durante este arranque. Se conserva la reserva del primer MiB, que incluye ahora también IPC, inventario PCI y evidencia de prueba.

La prueba nueva está en src/pmm17_tests.py, modo24, bloque supervisor [0x5B000,0x5C000). Guarda24 comparaciones y las PA temporales, sin mapearlas ni confundirlas con VA. Su imagen de prueba recalcula el checksum del cargador después de cambiar el selector; la imagen normal permanece intacta. Se verificaron operaciones básicas en la integración actual y persistencia de reservas al llamar pmm_init otra vez; no se repitió la suite histórica de agotamiento.
