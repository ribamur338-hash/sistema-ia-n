# HTTP47 — API v1

Supervisor SysV AMD64, monoprocesador. Cabecera pública `http47.h`; contexto protegido fijo 0x8d000..0x8dfff dentro de la reserva baja existente del núcleo. No es memoria DMA ni se entrega al PMM. Tamaño público 336 bytes, contexto privado <=4096. Las anteriores estructuras Net44Info, Dns45Info y Tcp46Info conservan dirección, tamaño, campos y punteros.

## Contrato

Comprobar magic SYSAI_HTTP47_MAGIC, version=1, size>=336. start_api es `int get(const char *url)` y info_api devuelve `const volatile struct Http47Info *`. URL ASCII terminada en NUL de hasta 191 caracteres, en memoria supervisor presente e idénticamente mapeada por debajo de 2 MiB; se verifica que los 192 bytes potenciales estén accesibles y que no sean páginas de usuario ni guardas. No hay syscall de usuario.

get devuelve 1 cuando empieza una operación asíncrona, 0 por rechazo o error inmediato. Si existe consulta pendiente, conserva esa consulta y devuelve 0. Hay que consultar state/error y generation para interpretar el resultado. El reloj de servicio avanza mediante la consola o Net44 poll_api; info_api solo observa y no realiza espera activa. DONE significa respuesta íntegra con cierre correcto, FAILED indica error. Los datos parciales nunca tienen COMPLETE. No se reintenta automáticamente un GET en otra conexión después de un fallo; TCP mantiene sus retransmisiones anteriores.

Las entradas GET usan la misma puerta de pila dedicada/CLI que TCP/DNS y conservan IF y registros no volátiles. El API es solo UP; para leer un snapshot coherente desde otro servicio supervisor, preservar IF y deshabilitar interrupciones durante la copia, sin llamar al cliente desde una ISR. Los buffers son préstamos de solo lectura, no NUL-terminated: usar longitudes y generation. Una nueva consulta invalida la anterior. header_address contiene la cabecera final original, sin respuestas 1xx; tras CRLFCRLF se añaden trailers de chunked con su CRLF. body_address contiene el cuerpo binario decodificado de chunked, sin modificar otros octetos.

## Campos little endian

| Offset | Campo | Tamaño |
|---|---|---|
| 0 | magic | u64 |
| 8,12 | version,size | u32 cada uno |
| 16,20,24,28 | state,error,status,flags | u32 cada uno |
| 32,36,40 | body_length,header_length,content_length | u32 cada uno |
| 44,48,52 | server_ip,port,tcp_generation (32 bits bajos) | u32 cada uno |
| 56,64,72 | ticks,deadline,generation | u64 cada uno |
| 80,88,96,104 | wire_rx,requests,completed,failed | u64 cada uno |
| 112,120 | start_api,info_api | u64 cada uno |
| 128,136 | header_address,body_address | u64 cada uno |
| 144 | url, NUL incluido | 192 bytes |

server_ip tiene formato numérico IPv4 en orden de red, como Net44/TCP46. content_length=0xffffffff cuando no se recibió Content-Length; para 304 puede ser solo metadato y superar el límite del cuerpo, que debe estar vacío. status es el código del servidor, separado del error del cliente. wire_rx incluye framing, informativas, chunks y trailers; body_length cuenta solo contenido. requests/completed/failed son acumulativos; wire_rx es por consulta. deadline usa ticks invitados nominales de 100 Hz. generation aumenta al iniciar un intento no ocupado.

Estados: 0 IDLE, 1 DNS, 2 CONNECT, 3 SEND, 4 HEADERS, 5 BODY, 6 CLOSING, 7 DONE, 8 FAILED. Flags: 1 HAS_LENGTH, 2 CHUNKED, 4 UNTIL_EOF, 8 COMPLETE, 16 INTERIM, 32 TRAILERS, 64 PARTIAL. El bit PARTIAL marca contenido disponible tras error; cualquier longitud de cabeceras en FAILED también puede ser parcial.

Errores: 0 OK, 1 URL, 2 SCHEME, 3 CONFIG, 4 BUSY, 5 DNS_ERROR, 6 TCP_ERROR, 7 TIMEOUT, 8 STATUS, 9 HEADER_ERROR, 10 FRAMING, 11 LIMIT, 12 TRUNCATED, 13 ENCODING, 14 EXTRA, 15 CANCEL, 16 OWNER. Consultar además las APIs DNS/TCP para detalle de transporte. Solo http:// es válido; nombres LDH e IPv4, puerto decimal 1..65535; sin userinfo ni IPv6. No hay redirección ni negociación TLS.

## Separación y recursos

`http47.c`: estado, URL, GET, límites temporales, API y presentación. `http47_parse.c`: analizador incremental acotado. `http47_link.c`: único adaptador del cliente hacia TCP. El núcleo solo incorpora el adaptador de consola y el servicio periódico existentes; no conoce HTTP.

TCP incorpora una reserva interna de propietario, sin cambiar ABI pública. HTTP la mantiene desde antes de DNS hasta terminar/cancelar; las operaciones públicas TCP de escritura/lectura se rechazan BUSY durante ese intervalo. La cancelación aborta solo la generación TCP que pertenece a HTTP y libera la reserva. TIME_WAIT se conserva. Un cambio de configuración IP cancela la consulta; cambiar/cancelar DNS mientras resuelve invalida su generación. No se asignan buffers de red nuevos ni DMA desde HTTP.

La página 0x8d000 era temporal de fixtures opcionales CPU40/RAM41/NET42/DMA. La imagen normal la dedica a HTTP. Si se ejecuta uno de esos fixtures que la sobrescribe, HTTP deja de atenderla y no borra sus evidencias; reiniciar la imagen normal restaura el cliente. Esos modos de prueba son excluyentes con la consulta HTTP. Las versiones preservadas mantienen sus fixtures originales. El servicio de HTTP no reinicializa esa página en cada tick.

Sin heap, recursión ni buffers MTU duplicados. El compilador emite consumo estático y compile_net44.py comprueba rutas GET/DNS/envío/error más margen de 512 bytes; native/net45-stack-budget.json conserva los cálculos. Las pruebas locales verifican además que la base reservada de pila y el estado PMM anterior permanezcan intactos.
