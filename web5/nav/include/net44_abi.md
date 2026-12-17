# SYSTEM AI 0.44 — API nativa de red v1

## Arquitectura

- arp44.c: Ethernet/IPv4 ARP, ocho vecinos con caducidad de 6000 ticks.
- ipv4_44.c: validación de cabecera, checksum, destino y ruta local/gateway.
- icmp44.c: Echo Request/Reply, correlación de respuestas y transacciones pendientes acotadas.
- net44.c: configuración, contadores, servicio y consola.
- net44_link.c: único adaptador que conoce el ABI e1000 y el reloj existente.
- net44.py: adaptadores supervisor mínimos. El núcleo solo publica el módulo; la consola llama al servicio fuera de interrupciones.

El enlace sigue siendo el controlador 0.43. Su estructura de 2280 bytes, API, contadores y asignador DMA permanecen compatibles. Una extensión genérica independiente en 0x88a00 (`e1000_rx44.h`, 64 bytes) añade un observador de cada trama RX aceptada. Se invoca antes de devolver el descriptor al NIC, para no perder las primeras tramas cuando poll procesa hasta ocho. No altera el formato previo y conserva la última trama de 0.43.

El observador recibe un puntero prestado y longitud, válidos solo durante la llamada. No debe retener el puntero, llamar a poll, detener/reiniciar el dispositivo ni reconfigurar el observador. Puede transmitir una respuesta síncrona. `bind_api` acepta un observador supervisor dentro del núcleo cargado, preserva IF y rechaza sustituir un propietario existente; NULL lo desregistra. Es una interfaz de confianza CPL0, con un consumidor y un procesador.

El servicio de consola procesa hasta ocho descriptores en cada vuelta y se despierta mediante el PIT existente (~100 Hz). No añade trabajo de red a las ISR. También puede invocarse desde la API. Durante otras operaciones largas que ocupen la consola el servicio puede retrasarse: no se garantiza recepción continua mientras se ejecuta código de usuario o comandos bloqueantes. No se implementa concurrencia SMP.

## Consulta y operaciones

`net44.h` define `struct Net44Info`, en 0x89000, tamaño 312, magic 0x343454454e415953, versión 1. La cabecera se publica desde el arranque sin activar el NIC ni configurar una dirección. Toda la información privada y las colas residen en la misma página protegida de 4096 bytes, sin asignaciones dinámicas adicionales. Los fixtures históricos que utilizan 0x88000..0x89fff no se combinan con una pila activa.

| Offset | Campo |
|---|---|
| 0 | magic u64 |
| 8,12 | version, size u32 |
| 16,20 | configured, error u32 |
| 24,28,32 | IP, máscara, gateway u32 |
| 36,40,44 | ping_state, ping_target, ping_next_hop u32 |
| 48,56,64,72 | ticks, last_rtt, ping_sent_tick, generation u64 |
| 80 | counter[24] u64, orden definido por Net44Counter |
| 272,280,288,296 | configure_api, ping_api, poll_api, info_api u64 |
| 304,308 | tick_hz=100, reservado u32 |

Las IPv4 se expresan numéricamente como 0xAABBCCDD (10.44.0.2 = 0x0a2c0002); los paquetes usan orden de red. ABI SysV AMD64, supervisor CPL0, UP. Las operaciones preservan IF mediante CLI; para copiar una instantánea consistente se deben deshabilitar interrupciones. info no refresca; usar poll si hace falta una lectura actualizada.

- `int configure(uint32_t ip,uint32_t mask,uint32_t gateway)`: 1 éxito, 0 error. Valida y aplica los tres campos de forma atómica. Rechaza máscaras no contiguas, prefijos /0, /31, /32, direcciones no unicast, red/broadcast y gateway fuera de la subred o igual a la IP local. Gateway cero indica sin ruta por defecto; los tres campos cero desconfiguran. No activa el NIC. Cada cambio válido vacía vecinos y transacciones pendientes e incrementa generation; conserva contadores.
- `int ping(uint32_t destination)`: 1 aceptado/completado localmente, 0 error inmediato. Requiere configuración y NIC activo. Una transacción pendiente; no se sobreescribe con otra. Ping a la IP propia se completa localmente con RTT cero, sin incrementar contadores de tramas Ethernet/ICMP.
- `int poll(void)`: procesa RX y plazos, devuelve descriptores recogidos (incluidos descartes del NIC), no número de respuestas ICMP.
- `const volatile struct Net44Info *info(void)`: consulta la cabecera.

Ping state: 0 inactivo; 1 esperando ARP; 2 esperando Echo Reply; 3 respuesta válida; 4 timeout; 5 fallo. error: 0 ninguno; 1 configuración; 2 controlador no disponible; 3 sin ruta; 4 transacción pendiente; 5 transmisión fallida; 6 timeout ARP; 7 timeout Echo; 8 sintaxis/argumento; 9 fallo de asociación RX. error describe la última operación, no cada descarte de paquetes; estos se distinguen en los contadores.

Los índices y nombres exactos de los 24 contadores están en net44.h. Incluyen ARP/IPv4 RX/TX; Echo Request/Reply RX/TX; longitudes, checksums IP/ICMP, fragmentos, protocolos no soportados, formato ARP, TX fallido, timeout ARP/Echo, sin ruta, configuración inválida, conflictos de IP, cola ocupada y Echo Reply que no coincide. Son acumulados desde el arranque. Los contadores del controlador 0.43 continúan contabilizando todas sus tramas.

## Política de protocolos y memoria

Una ruta local resuelve la MAC del destino; una ruta externa resuelve la MAC del gateway manteniendo la IP de destino final. ARP emite como máximo tres peticiones por transacción, separadas por 100 ticks. Si no llega respuesta, timeout tras otros 100 ticks; Echo Reply se espera hasta 300 ticks después de transmitir. Los plazos usan los ticks reales del invitado y no avanzan cuando QEMU está pausado. RTT tiene resolución aproximada de 10 ms.

Se comprueban tipo Ethernet, formato ARP, correspondencia SHA/MAC de origen, unicast, objetivo local y datos de respuesta. Las peticiones ARP probe con emisor 0.0.0.0 reciben respuesta sin crear vecino. Conflictos de IP se contabilizan; no existe detección activa RFC 5227 ni DHCP. Solo se aprenden vecinos válidos de la subred y dirigidos a la IP local.

MTU IPv4 1500, Ethernet sin VLAN. Solo datagramas IPv4 de cabecera de 20 bytes y sin fragmentación: se rechazan opciones y fragmentos y no se reensambla ni se reenvía. IPv4 total_length limita el checksum ICMP; el relleno Ethernet no se interpreta como datos. Se rechazan checksum, longitudes y códigos Echo incorrectos, y no se responde a Echo broadcast/multicast ni destinado a otra IP.

Echo Reply conserva identificador, secuencia y datos del Request y recalcula checksums; TX usa TTL 64 y DF. Una respuesta entrante debe coincidir en IP, identificador, secuencia, longitud y contenido con el ping pendiente. Hay una petición saliente y una respuesta entrante pendiente como máximo; esta última puede conservar hasta 1480 bytes ICMP mientras resuelve ARP. Un exceso se cuenta y descarta. Los buffers locales están acotados a MTU; el driver conserva la propiedad de DMA y el protocolo solo usa su API de envío.

No se implementan TCP/UDP, DNS, DHCP, ICMP error messages, reensamblado, opciones IPv4, IPv6, forwarding ni persistencia de configuración. El backend user de QEMU no equivale a una interfaz TAP: la recepción bidireccional se valida mediante peer Ethernet local, sin depender de la pila del host.

Referencias de formato: [RFC 826](https://www.rfc-editor.org/info/rfc826/), [RFC 791](https://www.rfc-editor.org/info/rfc791/), [RFC 792](https://www.rfc-editor.org/info/rfc792/). Se implementa el subconjunto descrito, no todos los requisitos de una pila IPv4 completa.
