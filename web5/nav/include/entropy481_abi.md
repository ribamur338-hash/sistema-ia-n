# Entropy481 — servicio nativo de entropía, API v1

Módulo freestanding x86-64, supervisor SysV AMD64, un procesador. Código en src/entropy481.c; contrato en entropy481.h. Sin libc, llamadas Windows/Linux, PRNG propio, mezcla criptográfica ni dependencia del núcleo para producir bytes. Utiliza PCI Mechanism1 y una cola virtio-rng por I/O legacy. El núcleo incorpora solo adaptadores de publicación/servicio/consola.

## Fuente y límite de confianza

El perfil suministrado conecta explícitamente `-object rng-builtin,id=entropy0 -device virtio-rng-pci,rng=entropy0,disable-modern=on,disable-legacy=off`. QEMU obtiene los datos mediante su proveedor criptográfico del anfitrión cuando funciona en modo normal. El invitado recibe esos bytes directamente y no los amplía. No usa TSC, PIT, marcas temporales ni números de secuencia como aleatoriedad. El PIT solo fija el plazo de espera del dispositivo.

Se confía en QEMU y en la fuente criptográfica del anfitrión. PCI identifica el dispositivo, pero no permite autenticar ni medir la calidad de su backend. No ejecutar este perfil con `-seed`, grabación/reproducción determinista, backend de pruebas predecible o sustitución del proveedor. El modo `-seed` de QEMU puede usar un generador determinista sin garantías criptográficas; el invitado no puede detectarlo. Las instantáneas con entropía almacenada pueden repetir bytes al restaurarse: este módulo no ofrece seguridad frente a rollback/clonado de una VM viva. Para uso criptográfico, arrancar una VM nueva con el perfil controlado; no restaurar ni clonar estado vivo con secretos/pool.

Los tests de variación o frecuencias no demuestran seguridad criptográfica. Aquí se verifica la procedencia y el consumo exacto de los bytes; la garantía de calidad depende de la fuente confiable configurada.

## API

Contexto público protegido en 0x8a800, magic SYSAI_ENTROPY481_MAGIC, version=1, size=160. Está en la mitad superior previamente libre de la página de metadatos xHCI; no solapa sus 16 registros de 128 bytes (0x8a000..0x8a7ff). El contexto privado completo cabe en 2048 bytes. La estructura no contiene los datos aleatorios entregados al consumidor.

- init_api: `int init(void)`. Devuelve 1 cuando la cola queda iniciada; aún puede no haber bytes disponibles. Es idempotente si está activa. Devuelve 0 y un error explícito si no encuentra fuente compatible o no puede iniciarla. No toma control de una cola/dispositivo ya iniciado por otro controlador.
- get_api: `int get(uint8_t *dst,uint32_t n)`. n debe estar entre 1 y 256. Devuelve 1 únicamente si ha escrito exactamente n bytes previamente recibidos de la fuente. Devuelve 0 sin modificar un destino válido cuando no hay suficientes bytes o hay un fallo. No entrega resultados parciales, no rellena con ceros, no recicla bytes ya consumidos y no genera datos de sustitución.
- poll_api: `int poll(void)`. Recoge como máximo una terminación y vuelve a enviar un buffer si hay espacio. No bloquea. La consola lo llama en cada vuelta; un consumidor supervisor sin consola debe llamarlo regularmente (get también realiza un poll). Devuelve 1 si el servicio sigue activo, 0 si no está activo o falla.
- stop_api: `int stop(void)`. Reinicia la cola, confirma el cese de DMA, borra la memoria y libera las tres páginas. Devuelve 0 si no puede confirmar la parada; retiene los recursos que aún podrían estar accesibles al dispositivo y los declara en error.
- info_api: devuelve puntero de solo lectura a Entropy481Info. No realiza I/O ni refresca el estado.

La inicialización es explícita: invocar init y comprobar su retorno antes de pedir bytes. IDLE/STOPPED no entregan datos. AGAIN significa entropía insuficiente ahora; reintentar después de dar tiempo a QEMU y atender poll, con un plazo propio del consumidor. No convertir el retorno 0 en éxito desde una biblioteca TLS. Esta fase no integra todavía TLS.

El buffer de salida debe pertenecer al llamador, estar en páginas supervisor RW presentes con mapeo identidad bajo 2 MiB y no solapar el contexto RNG ni sus páginas DMA. Se validan overflow, longitud, permisos y guardas. No hay syscall de usuario ni permiso para compartir estos punteros con ring3. Las entradas usan la pila protegida de protocolos, preservan IF y deshabilitan interrupciones durante cada operación corta. UP, sin llamadas concurrentes ni desde ISR; para copiar un snapshot coherente, preservar IF y deshabilitar interrupciones durante la copia.

## Layout little endian

| Offset | Campos | Tipo |
|---|---|---|
| 0 | magic | u64 |
| 8,12 | version,size | u32 |
| 16,20,24,28 | state,error,bdf,io | u32 |
| 32,36,40,44 | queue_size,available,pending,source | u32 |
| 48,56 | ticks,deadline | u64 |
| 64,72,80,88 | requests,delivered,received,failures | u64 |
| 96,104 | generation,queue_pa | u64 |
| 112,120,128,136,144 | init_api,get_api,poll_api,stop_api,info_api | u64 |
| 152 | reserved | u64 |

Estados: 0 IDLE, 1 ABSENT, 2 READY (hay algún byte, no garantiza n solicitados), 3 WAIT (ningún byte), 4 FAILED, 5 STOPPED. source=1 significa virtio-rng activo; verificar también state. queue_pa=0 indica ausencia de páginas reservadas. available cuenta bytes disponibles, no una estimación independiente de bits de entropía. pending es 0/1. requests cuenta intentos de get, delivered bytes entregados y received solo bytes escritos por el dispositivo; fallos graves cuentan en failures. generation aumenta al iniciar o parar; los contadores son acumulativos durante el arranque.

Errores: 0 OK, 1 NO_SOURCE, 2 INVENTORY, 3 UNSUPPORTED, 4 PCI, 5 BUSY, 6 MEMORY, 7 QUEUE, 8 AGAIN, 9 ARGUMENT, 10 TIMEOUT, 11 DEVICE, 12 DMA_RETAINED. Tras get fallido, leer tanto state como error; un servicio no iniciado no garantiza un error nuevo. Las consultas info no borran errores. init idempotente tampoco borra el último error de get.

## Cola, memoria y errores

Usa el inventario PCI general 0.16 con límites verificados; exige que no haya registros omitidos. Solo soporta 1af4:1005, subsistema 4, BAR0 de I/O legacy asignado por firmware, sin MSI-X activo. Un virtio-rng exclusivamente moderno (1af4:1044) devuelve UNSUPPORTED. No escribe BARs ni toma control de otros dispositivos. Conserva el selector CF8 y escribe PCI COMMAND como WORD para evitar W1C en STATUS.

Una cola split de tamaño potencia de dos, 1..128; descriptor 0 siempre device-writable y sin cadenas. No negocia características opcionales, packed ring, IOMMU ni interrupciones. Valida incremento de used.idx, id=0 y longitud 1..256. El tamaño real recibido puede ser menor que el solicitado: solo esos bytes se acreditan. Las barreras x86 ordenan descriptor/avail y la lectura de used/datos.

Reserva tres páginas físicas contiguas libres del PMM entre 1 y 2 MiB, comprobando que están mapeadas: descriptor/avail, used y staging DMA. Son propiedad del servicio hasta que se confirma reset y queue PFN=0; PCI bus mastering se desactiva antes de liberar memoria y después se restaura COMMAND. No reutiliza el asignador DMA de xHCI/e1000 ni sus handles. Se mantienen todas las reservas PMM previas.

Pool circular de 512 bytes; petición máxima 256. Se borra el staging después de consumir una terminación y se borran los bytes del pool al entregarlos. Al parar o fallar se descarta todo el pool, incluso si había bytes válidos. La cola pendiente vence a los 1000 ticks PIT nominales (~10 s); el plazo es tiempo del invitado y no avanza si el reloj se detiene. get/poll siempre son no bloqueantes. Una respuesta inválida, pérdida de dispositivo o reset requerido provoca fallo cerrado. Si no se puede confirmar el cese de DMA, se conserva la asignación en FAILED/DMA_RETAINED en vez de devolverla al PMM.

## Referencias

- [Virtio 1.2: dispositivo de entropía, cola e interfaz legacy](https://docs.oasis-open.org/virtio/virtio/v1.2/virtio-v1.2.html).
- [QEMU: opciones rng-builtin y virtio-rng](https://www.qemu.org/docs/master/system/invocation.html).
- [Backend rng-builtin](https://github.com/qemu/qemu/blob/master/backends/rng-builtin.c) y [proveedor guest-random](https://github.com/qemu/qemu/blob/master/util/guest-random.c), incluida la ruta determinista que debe excluirse del perfil criptográfico.
