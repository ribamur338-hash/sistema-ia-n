# SYSTEM AI 0.46 — TCP cliente, ABI v1

## Independencia y recursos

src/tcp46.c implementa el cliente activo, estados y consola. Reutiliza el adaptador IPv4/ARP de los módulos previos; no accede a PCI, puertos, MMIO ni memoria DMA directamente. El emisor IPv4 por partes admite protocolo 6 y cabecera TCP de hasta 60 bytes. ICMP y UDP conservan sus entradas y formatos.

La cabecera está en 0x8c000 y el contexto completo cabe en una página protegida, reservada previamente dentro del primer MiB. Incluye TX de 512 bytes, RX circular de 2048 bytes y cuatro registros TIME_WAIT. Esta página era exclusivamente de fixtures históricos del asignador DMA; no se ejecutan esos fixtures simultáneamente con la red de producción. No se asignan páginas PMM/DMA nuevas y no se modifican los ABI previos (Net44Info, DNS45 ni e1000).

Todas las entradas operativas de la API usan la pila privada de protocolos 0x9c000..0x9cfff, preservan IF/RBP y conservan la pila actual en llamadas anidadas. El servicio permanece fuera de las ISR, despertado por el PIT existente ~100 Hz. Diseño supervisor UP; no es reentrante ni soporta SMP. El presupuesto de pila comprobado incluye un margen de 512 bytes: TCP TX 2592, TCP RX 2496, TCP timer 2424 bytes; todas las rutas revisadas quedan por debajo de 3584 de 4096 bytes. QEMU también verifica margen inferior y metadatos heredados.

## Cabecera pública

include/tcp46.h define Tcp46Info: magic 0x3634504354415953, versión 1, tamaño 256, publicado desde el arranque sin activar e1000 ni abrir conexiones. IPv4 numéricas 0xAABBCCDD, ABI SysV AMD64, CPL0. Para una instantánea consistente se copia la cabecera con interrupciones deshabilitadas.

| Offset | Campo |
|---|---|
| 0 | magic u64 |
| 8,12,16,20 | version, size, state, error u32 |
| 24,28,32 | remote_ip, remote_port, local_port u32 |
| 36,40,44 | snd_una, snd_nxt, rcv_nxt u32 |
| 48,52,56,60 | peer_window, rx_available, tx_pending, mss u32 |
| 64,72,80 | ticks, deadline, generation u64 |
| 88 | counter[16] u64, orden en Tcp46Counter |
| 216,224,232,240,248 | connect_api, send_api, receive_api, close_api, info_api u64 |

Los puertos están en campos u32 por alineación de ABI; se validan como 1..65535. tx_pending incluye espacio de secuencia SYN/FIN (un byte cada uno), no solo datos. deadline es significativo durante una espera activa; no es un tiempo de bloqueo del llamante. generation identifica un nuevo intento de conexión.

## Operaciones

- int connect(uint32_t ip,uint32_t port): 1 intento aceptado, 0 error inmediato. Requiere configuración IP, NIC activo, observador asociado y ruta. No admite la propia IP local. Resuelve el próximo salto por ARP y emite SYN. Consultar state hasta ESTABLISHED o error. Se elige puerto local efímero variando contador/TSC; no se reutiliza una tupla TIME_WAIT vigente. No se afirma entropía criptográfica de ISN/puerto.
- int send(const uint8_t *data,uint32_t length): devuelve bytes aceptados o 0 error. Requiere ESTABLISHED/CLOSE_WAIT, sin cierre solicitado ni segmento pendiente. Longitud 1..min(512,MSS,ventana del peer). El puntero debe ser supervisor legible bajo 2 MiB. Se copia en TX antes de retornar; aceptar no significa que el peer lo haya reconocido todavía. No segmenta una escritura grande ni la pone en cola: el llamante debe dividirla y esperar tx_pending=0. Con ventana cero devuelve WINDOW, sin aceptar ni guardar datos nuevos.
- int receive(uint8_t *destination,uint32_t capacity): devuelve 0 si no hay datos, -1 si el destino es inválido, o bytes copiados. Se valida memoria supervisor RW bajo 2 MiB y se devuelven bytes exactos. Reabre la ventana anunciada después de consumir. Puede vaciar datos ya recibidos tras cierre/error; rx_available=0 en CLOSE_WAIT/CLOSED después de FIN indica EOF. En ESTABLISHED, cero significa sin datos actualmente.
- int close(void): 1 cierre aceptado/ya completado, 0 error. Espera a reconocer todos los datos pendientes y envía FIN; si el peer cerró antes, usa LAST_ACK. Consultar estados; no bloquea. Durante ARP/SYN_SENT cancela el intento local. En error limpia ese estado a CLOSED. TIME_WAIT ya representa cierre completado, con la tupla retenida. Las retransmisiones/cierre por pérdida no garantizan que el peer reciba el último reset de abandono.
- const volatile struct Tcp46Info *info(void): no refresca. poll_api de Net44Info sirve TCP junto con ICMP y DNS.

Una nueva conexión descarta los datos RX no consumidos de la anterior. Deben leerse antes si interesan. Hay una sola conexión y no existen handles de sockets. Hasta cuatro registros TIME_WAIT permiten reutilizar el cliente con puertos distintos; si no queda una plaza libre, connect devuelve BUSY hasta que caduque alguna.

Estados: 0 CLOSED; 1 ARP; 2 SYN_SENT; 3 ESTABLISHED; 4 FIN_WAIT1; 5 FIN_WAIT2; 6 CLOSING; 7 TIME_WAIT; 8 CLOSE_WAIT; 9 LAST_ACK; 10 FAILED.

Errores: 0 OK; 1 IP sin configurar; 2 controlador/observador; 3 ruta; 4 argumento; 5 ocupado; 6 TX; 7 timeout ARP; 8 retransmisiones agotadas; 9 RST válido; 10 ventana insuficiente; 11 cambio de configuración IP; 12 timeout de cierre; 13 destino RX inválido. El último error de operación puede permanecer mientras la conexión siga establecida; no todo error de uso aborta el flujo.

Contadores: segmentos TX/RX, bytes TX/RX, retransmisiones, checksum, formato/longitud, secuencia, ACK, tupla ajena, resets aceptados, timeouts, duplicados, RX sin capacidad, conexiones establecidas y cierres. Bytes TX son bytes de datos emitidos, incluidas retransmisiones; RX cuenta solo bytes nuevos entregados al búfer, no duplicados. SEG_RX cuenta segmentos con formato/opciones/checksum válidos antes de descartar una tupla ajena.

## Validación y flujo

Checksum obligatorio con pseudocabecera IPv4 y longitud TCP. Se valida data offset 20..60, límites, bits reservados, combinaciones de flags y longitudes de opciones. URG no se admite. Se ofrece únicamente MSS=512 en SYN; MSS del peer limita cada escritura. Opciones desconocidas bien formadas se omiten y no se negocian opciones avanzadas.

El SYN+ACK debe reconocer exactamente el SYN. El ACK final perdido se recupera respondiendo a SYN+ACK duplicado. En conexión se comprueba la tupla y el rango de recepción; ACK por encima de snd_nxt no acredita datos. ACK parciales retienen únicamente el sufijo no reconocido. Comparaciones de secuencia usan aritmética modular; se prueba el cruce de 2^32.

RX entrega un flujo en orden: descarta fuera de orden y envía ACK de rcv_nxt, sin cola de reordenamiento. Se recortan solapamientos ya recibidos y se suprimen duplicados. La ventana anunciada refleja el espacio RX real, incluido cero cuando se llena. No se acepta FIN fuera de la ventana. Un RST establecido solo aborta si SEQ coincide exactamente con rcv_nxt; otro RST provoca ACK de desafío. Un RST de SYN_SENT requiere el ACK correcto del SYN.

Un segmento de datos puede incluir FIN: se consume primero el contenido nuevo y luego un byte de secuencia FIN. Hay estados de cierre activo, pasivo y simultáneo. Los duplicados de FIN se reconocen sin repetir datos. TIME_WAIT conserva la tupla y el último ACK durante 2 MSL (MSL=120 s); FIN duplicado reinicia el plazo. Una nueva conexión con otro puerto no altera ese registro.

## Retransmisiones y plazos

ARP: tres intentos a intervalos de 100 ticks. TCP: un solo segmento pendiente, RTO inicial 100 ticks (~1 s), SRTT/RTTVAR con suavizado 1/8 y 1/4, mínimo 100 y máximo 1600 ticks; se evita muestrear RTT de segmentos retransmitidos (Karn). Cada expiración duplica RTO, hasta el límite. Máximo tres emisiones por segmento, incluida la inicial; después se comunica timeout y se abandona la conexión, con RST de mejor esfuerzo cuando procede.

No hay fast retransmit, SACK ni ventana de congestión creciente: se mantiene como máximo un segmento de un MSS pendiente. La API no acepta datos nuevos cuando el peer anuncia ventana insuficiente y no implementa persistencia para una cola de escrituras que no existe. FIN_WAIT2 y un cierre en espera de ventana disponen de 3000 ticks (~30 s). No hay keepalive ni timeout de lectura bloqueante; receive es inmediato.

Los plazos usan el reloj del invitado, no avanzan mientras QEMU está pausado y pueden retrasarse durante otros comandos bloqueantes. Cambiar IP cancela el flujo y las tuplas TIME_WAIT anteriores. Detener el NIC termina una conexión activa con error; no quedan DMA nuevos del módulo.

Alcance mínimo, no implementación completa de todos los requisitos de [RFC 9293](https://www.rfc-editor.org/rfc/rfc9293.txt) o [RFC 6298](https://www.rfc-editor.org/rfc/rfc6298.txt). Sin listen/servidor, TLS, IPv6, fragmentación IPv4, traducción de errores ICMP, SMP ni múltiples conexiones activas.
