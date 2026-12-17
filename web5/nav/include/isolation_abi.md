# Aislamiento de módulos — SYSTEM AI 0.10

Actualización 0.10: [scheduler_abi.md](scheduler_abi.md). Se conservan permisos, compartición y contención de 0.09; se añade temporizador y contexto privado ampliado.


Alcance implementado: cuatro mÃ³dulos nativos existentes, una CPU, ejecuciÃ³n cooperativa por servicios. Ejecutan en CPL3 con CR3 privado por instancia. El gestor conserva sus funciones submit/run_one/release/query, deduplicaciÃ³n y ciclo bajo demanda; el cÃ³digo ya no se llama en ring0. IRQ0 y planificador descritos en scheduler_abi.md.

## Mapa de usuario

| VA/rango | Contenido | Permisos efectivos |
|---|---|---|
| 0x80000000..0x80001000 | CÃ³digo y trampolÃ­n INT 0x80 en +16 | Usuario R-X, no escritura |
| 0x80001000..0x80002000 | Contexto privado; acumulador en +128 | Usuario RW, NX |
| 0x80002000..0x80003000 | Guarda inferior de pila | Ausente |
| 0x80003000..0x80004000 | Pila privada; RSP inicial 0x80003FF8 | Usuario RW, NX |
| 0x80004000..0x80005000 | Hueco | Ausente |
| 0x80005000..0x80006000 | PÃ¡gina compartida solo si concedida | Usuario RO o RW, siempre NX |

Todo el resto de la PT de usuario estÃ¡ ausente. Cada raÃ­z tiene su PDPT/PD/PT: PML4[0] apunta a PDPT privado, PDPT[2] a PD privado y PD[0] a PT privada. La identidad heredada y ventana VMM se conservan con ancestros supervisor: ningÃºn alias bajo, pÃ¡gina de otro mÃ³dulo, tabla, nÃºcleo o estructura del sistema se hace accesible al usuario. No hay mapa recursivo de usuario. La VA de contexto coincide entre mÃ³dulos, pero sus PA son diferentes. Los cambios CR3 sin PCID y sin PTE globales de usuario invalidan TLB al cambiar instancia.

Cada instancia reserva siete pÃ¡ginas: contexto previo, cÃ³digo, pila y cuatro niveles de tablas. Se inicializan a cero antes de exponerlas. CÃ³digo RX separado de datos/pila NX: W^X en la vista de usuario. El alias supervisor de identidad heredado conserva sus permisos anteriores; no se afirma W^X para todo el nÃºcleo.

## Transiciones y contenciÃ³n

GDT conserva selectores previos y aÃ±ade cÃ³digo usuario 0x33 y datos 0x3B; lÃ­mite nuevo 63. TSS propia/LTR e IST1 se conservan. TSS.RSP0=0x98000, pila de entrada de nÃºcleo separada de la pila original y de IST1. No se utiliza la pila elegida por el mÃ³dulo para recibir una excepciÃ³n.

isolation_enter es privada del gestor: guarda RSP/CR3/registros de nÃºcleo y limpia los registros generales del usuario salvo RDI (contexto autorizado), RSI (payload) y RSP. IRETQ entra en CPL3 con IOPL=0 e IF=1. El RET normal llega a un trampolÃ­n de usuario con INT 0x80. Solo esa puerta es DPL3; ignora argumentos/punteros del mÃ³dulo y Ãºnicamente permite terminar la tarea, sin operaciones de memoria privilegiadas. El retorno recupera CR3 y pila del nÃºcleo antes de liberar recursos.

Una excepciÃ³n CPU de CPL3, con instancia activa, termina la instancia; NMI, DF y machine-check mantienen la ruta crÃ­tica. Los fallos CPL0 siguen usando los manejadores fatales previos. El registro de nÃºcleo previo no se sobrescribe para fingir una recuperaciÃ³n. Un cuanto de temporizador conserva la instancia y devuelve 2; una excepción de usuario sí termina esa instancia. El gestor retira los trabajos de la instancia infractora, los contabiliza como fallidos, libera sus pÃ¡ginas, devuelve 0 y last_error=9. Los trabajos de otros IDs permanecen pendientes. Nunca se intenta reanudar el RIP infractor. Una nueva solicitud puede crear una instancia nueva a partir del catÃ¡logo de confianza.

## ComparticiÃ³n explÃ­cita â€” interfaz solo de nÃºcleo

`isolation_grant(RDI=ID 0..3, RSI=0 revocar/1 RO/2 RW)` devuelve RAX=1 o 0. Solo puede invocarla cÃ³digo de nÃºcleo autorizado, entre despachos, con ninguna instancia activa. No existe syscall para que un mÃ³dulo se conceda permisos. Se ofrece una pÃ¡gina compartida de grupo acotado, no un mapeador de PA arbitrarias.

La primera concesiÃ³n reserva y borra la pÃ¡gina; las siguientes la comparten conforme a su ACL. PMM estado 5 la fija, por lo que pmm_free y VMM no pueden reclamarla mientras estÃ© concedida. Revocar actualiza la PT de la instancia inactiva; el prÃ³ximo cambio CR3 elimina cualquier traducciÃ³n anterior. Al retirar la Ãºltima concesiÃ³n, se desasocia la pÃ¡gina y se devuelve al PMM (5â†’2â†’libre). Una concesiÃ³n tiene vida explÃ­cita y puede conservar datos entre reactivaciones; no desaparece por vaciar temporalmente la cola. Al arrancar no existe ninguna concesiÃ³n ni pÃ¡gina compartida residente.

No existen concedentes desde espacio usuario, subrangos ni varias pÃ¡ginas compartidas en esta fase. Ampliarlo necesita un contrato de capacidades nuevo; no se autoriza compartir pÃ¡ginas privadas/tablas mediante esta API.

## SupervisiÃ³n y registros

Encabezado servicios SYSAISVC ahora versiÃ³n 2, tamaÃ±o 128; offsets y firmas previas conservados. Campos aÃ±adidos: +56 trabajos fallidos, +96 pÃ¡ginas dinÃ¡micas realmente poseÃ­das (incluye contextos/tablas/cÃ³digo/pilas/compartida), +104 excepciones contenidas, +120 aislamiento listo. RAM dinÃ¡mica = pÃ¡ginas Ã—4096; ya no debe calcularse como instancias Ã—4096. No cambian los argumentos ni retornos de las cuatro entradas existentes, salvo el nuevo error 9. TSC sigue siendo tiempo transcurrido, no porcentaje CPU; ahora incluye transiciÃ³n/trampa de ejecuciÃ³n.

Control privado 0xE300, metadatos de cuatro instancias 0xE400, cuatro concesiones 0xE500; primer MiB protegido. Log 0xE600..0xEA00: primeras 16 excepciones, ocho uint64 por registro: ID, vector, error CPU normalizado, RIP, CR2 observado, RSP usuario, CR3 real y PA de contexto. CR2 solo identifica la direcciÃ³n del fallo en #PF; en #GP es un valor observado anterior y no debe interpretarse como direcciÃ³n de su causa. El contador sigue creciendo tras llenar el log, sin desbordarlo.

Pruebas, solo modo 20: cabecera 0xEA00 y comparaciones en 0xEB00..0xF000; snapshots de tablas vivas en 0x50000..0x58000 reutilizan un Ã¡rea de evidencia ya reservada, no RAM del usuario. El gestor no depende de esas pruebas.

## LÃ­mites

Sin preempciÃ³n, garantÃ­as de tiempo ni recuperaciÃ³n de bloqueos infinitos de CPU. El catÃ¡logo mantiene cuatro mÃ³dulos de enteros, no carga aplicaciones arbitrarias; no hay contrato de conservaciÃ³n/aislamiento de estado FPU/SIMD ni mitigaciones de canales laterales. No se anuncia un sandbox general de navegador. El aislamiento verificado es de accesos arquitectÃ³nicos a memoria y privilegios de los mÃ³dulos actuales. Datos compartidos RW no tienen aislamiento mutuo por definiciÃ³n: cada participante autorizado puede alterarlos.

PMM y su identidad actual exigen que los siete frames de infraestructura y el contexto de datos sean inferiores a 2 MiB. Si no hay recursos aptos, se revierte lo parcialmente asignado y se retiene el trabajo; no se ejecuta el mÃ³dulo sin aislamiento. Esas rutas de agotamiento/liberaciÃ³n fallida no se forzaron. Una inconsistencia interna al liberar tablas detiene el nÃºcleo, en lugar de continuar con propiedad incierta. El kernel y su cargador siguen siendo la base de confianza; esto no protege contra cÃ³digo malicioso ejecutado como nÃºcleo.

Referencia técnica consultada: [Intel SDM, volumen 3A](https://www.intel.com/content/www/us/en/developer/articles/technical/intel-sdm.html), protección por paginación, cambios de privilegio, TSS y entrega de excepciones.

Actualización0.11: [syscalls_abi.md](syscalls_abi.md) añade INT0x81 para solicitudes de usuario. INT0x80 sigue terminando tareas; las llamadas normales regresan al usuario sin reiniciar el temporizador. Los contratos de memoria, despacho y cancelación anteriores se mantienen.
