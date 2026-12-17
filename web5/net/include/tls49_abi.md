> Actualización 0.67: TLS residente reenlazado en 0x22a000 dentro del núcleo de 2–3 MiB; datos RW/NX mediante PT 0xa000. Certificados, arena y pila mantienen sus direcciones. Límite de carga 1 MiB. Consulte boot_abi.md; las direcciones históricas del texto siguiente describen la versión original.

# TLS49 — Primera conexión TLS nativa

Objetivo: establecer y cerrar una conexión TLS 1.2 autenticada. wolfSSL 5.9.4 realiza todo el protocolo TLS, X.509 y las operaciones criptográficas. No se implementa criptografía propia, HTTP sobre TLS ni una API de sesiones persistentes/datos de aplicación.

## Dependencia y perfil

Fuentes oficiales en third_party/wolfssl-5.9.4, commit 3c5eead44904df64e6a5a1f4ebdce377d35a849a. Se mantienen sin cambios y se comprueban los 754 hashes de third_party/wolfssl-5.9.4-lock.json. Licencia del proveedor incluida en COPYING (GPLv3 o posterior; el proveedor también ofrece licencia comercial). El portado va en src/tls_port y src/tls49.c, separado del código del núcleo.

Perfil TLS 1.2 exclusivamente, ECDHE P-256, autenticación ECDSA y AES-128-GCM/SHA-256: ECDHE-ECDSA-AES128-GCM-SHA256. SNI y Extended Master Secret habilitados; sin TLS 1.0/1.1, PSK ni cifrado anónimo. Matemáticas y AES se compilan desde la implementación C de wolfSSL, sin instrucciones SIMD ni ensamblador dependiente del SO. No se anuncia este perfil como implementación general de todas las suites o autoridades de Internet, ni como una evaluación de resistencia a todos los canales laterales.

compile_tls.py y el emisor de imagen verifican la procedencia, CA y hashes; las opciones efectivas quedan en native/tls/effective-defines.txt. La compilación rechaza NO_CERTS, NO_ASN, NO_ASN_TIME, NO_ASN_TIME_CHECK, WOLFSSL_NO_ASN_STRICT, WOLFSSL_TRUST_PEER_CERT, OPENSSL_COMPATIBLE_DEFAULTS y HAVE_ANON. Se mantienen las aserciones internas del proveedor: una violación interna detiene el invitado con fallo, sin marcar autenticación correcta.

## Entropía, UTC y verificación

- CUSTOM_RAND_GENERATE_SEED llama a la API Entropy481 existente. Solo recibe bytes de virtio-rng. La expansión DRBG es la de wolfCrypt; no existe un PRNG alternativo del portado. Una falta de fuente, timeout o error de lectura falla de forma cerrada. El buffer de semilla se borra al fallar.
- USER_TIME/XTIME llama a Utc482.read; la conversión gmtime y las comprobaciones de vigencia son las propias de wolfSSL. Se exige UTC válida antes de abrir TCP y antes de declarar éxito; un fallo de reloj se propaga, sin fecha por defecto ni uso de uptime como fecha. El PIT solo gobierna los plazos de espera.
- WOLFSSL_VERIFY_PEER se configura siempre y no se instala callback de verificación. Se carga únicamente la CA explícita y se llama wolfSSL_check_domain_name con el nombre esperado, además de SNI. Tras el handshake se exige un resultado de verificación cero y la versión TLSv1.2. No se usan excepciones de fecha, firma o confianza para conseguir conexiones.

El estado válido de RTC y la calidad de entropía conservan el límite de confianza de la plataforma: QEMU/anfitrión controlados, rng-builtin sin -seed/replay y RTC configurado en UTC. El perfil presupone el PIT/IRQ0 operativo de la consola; no se debe llamar desde ISR ni con un temporizador detenido. No autentica la hora del anfitrión ni ofrece protección de rollback de instantáneas vivas. No implementa consultas de revocación OCSP/CRL; el alcance probado es la CA local controlada y los casos X.509 descritos abajo.

## Almacén de confianza controlado

trust/tls49/ca.der es la única raíz, con huella SHA-256 fijada en manifest.json y en el manifiesto del módulo. Es una CA dedicada al laboratorio local, no un almacén general del anfitrión o del navegador. No se importan automáticamente certificados de wolfSSL, del servidor ni del sistema operativo. La imagen contiene solo su certificado público.

Los certificados y claves de servidor en tests/tls49-server-fixtures son credenciales de prueba locales, identificadas como laboratory_only; no deben usarse como credenciales de producción ni extender esta CA de laboratorio a servicios reales. La clave privada de CA no se guarda y no hay claves privadas de servidor/CA en la imagen del invitado.

prepare_tls49_lab.py exige --replace-lab-trust para rotar expresamente la raíz de laboratorio y sus fixtures. Nunca se ejecuta automáticamente al construir o probar. Requiere cryptography solo en el anfitrión para emitir material de prueba. Después de una rotación hay que recompilar: los hashes impiden mezclar una CA/configuración nueva con un binario antiguo. Una CA distinta para otro entorno requiere revisión y cambio explícito de los archivos de confianza y su huella; no hay comando para confiar en un certificado recibido durante un handshake.

## Transporte y memoria

TCP46 conserva su ABI pública; tls49_bridge.c añade acceso interno exclusivo con propietario 49 y puertas que preservan IF. HTTP y los consumidores TCP existentes no pueden apropiarse del flujo mientras TLS lo tiene reservado. Los callbacks de wolfSSL atienden lecturas/escrituras parciales y WANT_READ/WANT_WRITE sin saltarse el control de secuencias o retransmisiones TCP. La cancelación/error aborta solo la generación que pertenece al cliente y libera la reserva de propietario.

El módulo ELF está enlazado en 0x132000. Código/constantes permanecen RX; sus datos/BSS empiezan en una página separada RW/NX. El manifiesto declara su dirección y tamaño y la imagen verifica que no se exceda el límite de carga BIOS existente de 384 KiB; no se amplió ese límite.

Cada intento reserva exclusivamente 128 páginas PMM entre 0x180000 y 0x200000, comprobando que estén libres y mapeadas. Heap acotado de 0x180000 a 0x1ef000; guarda ausente en 0x1ef000; pila de 64 KiB entre 0x1f0000 y 0x200000. Las páginas de trabajo son supervisor RW/NX. Si el área no está libre, se rechaza el intento. Al finalizar se borran heap/pila, se restauran las PTE y se liberan las páginas; si una liberación falla se retiene su propiedad y se informa del error, sin reutilizarla como libre.

El portado C contiene solo memoria/cadenas/asignación de soporte, sin primitivas criptográficas. Los objetos emiten consumo estático de pila; stack-audit.json registra las mayores funciones. La guarda y las pruebas de memoria complementan esa revisión, sin afirmar un límite de profundidad a partir de una única función.

net45_stack.h reconoce la pila TLS solo mientras las 128 páginas están reservadas. De ese modo, los servicios RNG/UTC/TCP llamados desde TLS conservan la pila grande en lugar de sobrescribir una pila de protocolos que pudiera estar suspendida. Los llamadores habituales conservan la pila de protocolos anterior. El worker activa interrupciones para el PIT durante las esperas y las restaura al regresar; APIs UP, supervisor, no desde ISR, sin concurrencia.

## Interfaz mínima

Consola: `tls IP PUERTO NOMBRE` establece TLS y realiza cierre close_notify; `tls` consulta el último estado. IP numérica de transporte y nombre DNS esperado son independientes. No se omite la comprobación de nombre por conectar con una IP numérica. Sin DNS automático, IPv6, IDNA ni nombres arbitrarios con espacios. El comando mantiene el límite previo de 63 caracteres de consola.

Descriptor en 0x88d00, 272 bytes, magic TLS49_MAGIC y version=1. El puente TCP interno ocupa 0x88e40..0x88e87. Ambos se sitúan después de RTC482 y del descriptor RX44, antes de Net44 (0x89000). No se solapan con las estructuras anteriores.

connect_api tiene firma `int connect(uint32_t ip,uint32_t port,const char *hostname)` y realiza la operación completa de forma síncrona. Devuelve 1 solo tras autenticación y cierre correcto, 0 al fallar. hostname: ASCII LDH, etiquetas hasta 63 y cadena NUL de hasta 127 caracteres, en memoria supervisor presente/mapeada identidad bajo 2 MiB; se valida y copia antes de usarla. info_api devuelve const volatile Tls49Info y no atiende I/O. El estado no representa una sesión abierta reutilizable: este primer cliente se cierra después de demostrar la conexión.

Estado 0 inactivo, 1 iniciando, 2 TCP, 3 handshake, 4 autenticado/cerrando, 5 terminado, 6 error. Éxito final requiere state=5, authenticated=1, protocol=0x0303, error=0 y verify_result=0. Un fallo posterior de cierre también invalida el resultado final. No se transmiten datos de aplicación en esta fase.

Errores del módulo: 1 argumentos, 2 configuración/puente, 3 entropía, 4 UTC, 5 TCP ocupado, 6 conexión TCP, 7 inicialización/memoria wolfSSL, 8 CA, 9 configuración de nombre/SNI, 10 timeout, 11 handshake/verificación (consultar wolf_error), 12 cierre, 13 memoria de plataforma, 99 aserción interna (detención). wolf_error y verify_result mantienen el detalle del proveedor; no se transforma un error en éxito.

Plazo total de conexión/handshake: 2000 ticks (~20 s); espera inicial de entropía/semilla: 200 (~2 s); cierre: 500 (~5 s). Son tiempos del invitado, no avanzan cuando QEMU está pausado y requieren PIT activo.

Layout little endian:

| Offset | Campo | Tipo |
|---|---|---|
| 0 | magic | u64 |
| 8,12 | version,size | u32 |
| 16,20 | state,error | u32 |
| 24,28 | wolf_error,verify_result | i32 |
| 32,36,40,44 | ip,port,authenticated,protocol | u32 |
| 48,56 | ticks,deadline | u64 |
| 64,72,80 | attempts,successes,failures | u64 |
| 88,96 | rng_bytes,utc_reads | u64 |
| 104,112,120 | arena_pages,heap_used,heap_peak | u64 |
| 128,136 | connect_api,info_api | u64 |
| 144 | hostname NUL | char[128] |

attempts cuenta intentos con argumentos válidos, successes los completados y failures trabajos que entraron al worker y fallaron; los rechazos previos de configuración/reserva pueden no sumar failures. rng_bytes y utc_reads son por intento y reflejan llamadas correctas al proveedor nativo. heap_peak contabiliza payload de asignaciones redondeadas, sin cabeceras del asignador. Los datos de resultado no contienen claves ni semillas.

## Comprobación nueva

39/39 comprobaciones sobre la imagen final: 28 con servidor TLS real en 127.0.0.1, 5 sin fuente RNG y 6 con el RTC real de QEMU inhibido mediante SET en una prueba controlada. Solo tests nuevos de TLS e integración, sin repetir HTTP/TCP/RNG/UTC independientes.

El servidor confirma TLSv1.2, ECDHE-ECDSA-AES128-GCM-SHA256, SNI tls.local y cierre TLS correcto. Nombre incorrecto, caducidad, CA no confiable y firma de certificado alterada abortan el handshake, con authenticated=0 y sin datos de aplicación. Las alertas observadas son bad_certificate, certificate_expired y unknown_ca según el caso. Tras los rechazos, una nueva conexión válida funciona. La ausencia RNG o UTC inválida se rechaza antes de iniciar TCP. También se verifican liberación de páginas, restauración de guardas/PTE, ausencia de corrupción del inventario y hash de imagen sin cambios.

Referencias oficiales: [wolfSSL 5.9.4](https://github.com/wolfSSL/wolfssl/releases/tag/v5.9.4-stable), [guía de portado](https://www.wolfssl.com/docs/porting-guide/). El resultado probado es un cliente mínimo de laboratorio; no se presenta como HTTPS completo o una pila TLS general para producción.
