# UDP/DNS 0.45 — ABI v1 y funcionamiento

## Módulos y compatibilidad

udp45.c implementa UDP sobre IPv4. dns45.c es un cliente recursivo mínimo IN/A con servidor configurable. Ninguno accede a PCI/MMIO, DMA ni a servicios Windows/Linux. Reutilizan ruta, ARP, envío IPv4 y reloj de 0.44. IPv4 ahora desmultiplexa protocolos 1 (ICMP) y 17 (UDP). El envío por partes coloca cabecera UDP y contenido en una sola trama y evita duplicar un datagrama de MTU completa en la pila.

Net44Info (0x89000, 312 bytes) y e1000 Info (0x88000, 2280 bytes) conservan sus layouts y firmas. Los contadores IPv4 previos ahora incluyen UDP. El contexto privado de 0.44 está limitado a los primeros 3072 bytes de su página; DNS usa el último KiB, 0x89c00..0x89fff. No hay asignaciones PMM/DMA adicionales.

La ruta UDP inicial reveló que la pila heredada de consola en 0x7000 no disponía de espacio seguro. Los accesos nativos a la pila de red, su observador RX y API operativas ahora emplean una pila supervisor propia en 0x9c000..0x9cfff, página previamente libre entre el tope exclusivo IST1 (0x9c000) y la guarda 0x9d000. No se modifica TSS, ISR, el código del núcleo ni los stacks de emergencia. Se preservan IF y RBP; las entradas anidadas conservan la pila en uso. El funcionamiento es UP y no reentrante.

La capacidad es 4096 bytes. La compilación comprueba rutas revisadas con margen de 512 bytes para adaptadores, alineación y driver: DNS TX 2632, DNS RX 2136, ICMP Reply 2376 bytes. No hay recursión de protocolos ni buffers variables sin límite. La página no añade una guarda inferior (la página previa pertenece a IST1); se exige presupuesto inferior a 3584 bytes. QEMU comprueba además que los 256 bytes inferiores permanecen intactos y que no cambian los metadatos heredados. Los fixtures históricos no se ejecutan simultáneamente con una pila de red activa.

## API DNS

`dns45.h` declara Dns45Info en 0x89c00. Magic 0x3534534e44415953, versión 1, tamaño 512. Se publica en el arranque sin activar e1000, configurar IP ni elegir resolver.

| Offset | Campo |
|---|---|
| 0 | magic u64 |
| 8,12 | version, size u32 |
| 16,20,24,28 | server, state, error, rcode u32 |
| 32,36,40 | result IPv4, ttl en segundos, attempts u32 |
| 44,48,52 | source_port, transaction_id, tick_hz u32 |
| 56,64,72 | ticks, last_rtt (ticks), generation u64 |
| 80 | counter[18] u64, orden en Dns45Counter |
| 224,232,240,248 | server_api, query_api, info_api, reservado u64 |
| 256 | name[254], nombre ASCII normalizado |
| 510 | padding[2] |

IPv4 numérica 0xAABBCCDD, igual a 0.44. ABI SysV AMD64, CPL0, un procesador. Las operaciones preservan IF; para una instantánea consistente, copiar la cabecera con interrupciones deshabilitadas. info devuelve un puntero const y no refresca la red; poll_api de Net44Info ejecuta el servicio de ambas versiones.

- `int server(uint32_t ipv4)`: configura el resolver y cancela el trabajo previo; cero lo desactiva. Rechaza IP no unicast, la propia IP y red/broadcast de la subred conocida. No consulta ARP ni transmite por sí mismo.
- `int query(const char *name)`: inicia una consulta. Devuelve 1 aceptada y 0 error inmediato. Requiere IP, controlador activo, observador RX asociado, servidor y ruta disponibles. Puntero supervisor legible bajo 2 MiB, cadena terminada y acotada. Se aceptan nombres ASCII de etiquetas de 1..63 caracteres alfanuméricos y guion interior, con longitud total hasta 253; se normalizan mayúsculas y punto final. No realiza búsqueda por sufijos ni IDNA (se puede usar un nombre ASCII punycode).
- `const volatile struct Dns45Info *info(void)`: consulta.

Estados: 0 idle; 1 esperando ARP; 2 esperando DNS; 3 resuelto; 4 error; 5 timeout. result y ttl solo son válidos en estado 3. Se devuelve la primera A que pertenezca al nombre consultado o a una cadena CNAME de la sección Answer; el TTL es el mínimo de esa cadena. No existe caché ni caducidad automática del resultado mostrado.

Errores: 0 OK; 1 nombre; 2 servidor; 3 IP sin configurar; 4 controlador/observador; 5 ruta; 6 ocupado; 7 TX; 8 timeout ARP; 9 timeout DNS; 10 reservado para paquete inválido; 11 RCODE (valor en rcode); 12 TC/truncado; 13 sin A para el nombre; 14 cancelación; 15 cadena CNAME fuera de límite. Los paquetes inválidos se descartan y cuentan mientras la consulta continúa esperando: no completan una consulta ni provocan liberar memoria o reutilizar datos como una respuesta válida.

Una consulta pendiente no se sustituye por otra. Cambiar servidor o ejecutar dns cancel cancela; un cambio de generación IP también cancela/invalida la consulta y resultado previos. Una parada del controlador mientras se espera termina en error. generation marca cambios de configuración/consulta.

## UDP

udp45_send forma datagramas de hasta 1472 bytes de datos (MTU IPv4 1500), con puertos no nulos y checksum de pseudocabecera IPv4, cabecera UDP y datos. Si la suma calculada es cero se transmite 0xffff. El adaptador llamante proporciona la MAC del siguiente salto ya resuelto por ARP.

RX exige longitud UDP >=8 y exactamente igual al payload IPv4, puerto destino no nulo y checksum correcto cuando está presente. Checksum cero se admite y cuenta, como permite UDP sobre IPv4. El relleno Ethernet queda fuera gracias a total_length IPv4. No hay fragmentación, ICMP Port Unreachable, sockets de usuario ni una tabla de múltiples puertos: el único consumidor registrado es DNS; lo demás se descarta y contabiliza.

## Validación y plazos DNS

Se solicita RD=1, QDCOUNT=1, IN/A, puerto servidor 53 y un puerto local 49152..65535. ID/puerto varían mediante ticks, contador y TSC; esto no constituye una fuente criptográfica ni autenticación DNSSEC. Los reintentos mantienen el mismo datagrama de la transacción.

La recepción debe coincidir en IP del servidor, puertos, ID, QR/opcode/bits reservados, pregunta, tipo y clase. El nombre se compara sin distinguir mayúsculas. Decodificación con límites de mensaje, etiquetas, expansión y pasos; los punteros de compresión deben apuntar hacia atrás dentro del mensaje. Se validan hasta 32 registros, longitudes RDATA y final exacto del mensaje. Las cadenas CNAME se limitan a ocho alias dentro de la misma respuesta; no se inicia otra consulta de seguimiento. No se aceptan A de nombres ajenos ni glue de Additional como resultado.

DNS UDP máximo 512 bytes, sin EDNS. TC genera error explícito; no hay fallback TCP. RCODE distinto de cero se comunica por separado. Respuestas tardías o de otra transacción se descartan. Solo hay una consulta pendiente y no se conservan punteros RX prestados.

ARP: tres intentos a intervalos de 100 ticks, después timeout. DNS: máximo dos envíos, separados por 200 ticks, timeout tras otros 200 ticks sin respuesta. El reloj es el PIT existente, ~100 Hz, y no avanza con el invitado pausado. Los contadores incluyen UDP RX/TX, longitudes/checksum, checksum cero, puerto sin consumidor, consultas/respuestas, malformados/no coincidentes, timeout DNS/ARP, errores del servidor, cancelación, ocupado, nombre inválido, TX fallido y consultas resueltas. RESPONSE_RX cuenta cabeceras/preguntas correlacionadas antes de validar todos los RR; una respuesta con RR malformados también incrementa MALFORMED.

Referencias: [RFC 768](https://www.rfc-editor.org/rfc/rfc768.txt), [RFC 1035](https://www.rfc-editor.org/rfc/rfc1035.txt). Se implementa el subconjunto descrito, no un resolver DNS completo.
