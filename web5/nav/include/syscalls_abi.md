# Llamadas al sistema — SYSTEM AI 0.11, ABI de usuario v1

Entrada nativa x86-64: INT0x81, puerta de interrupción DPL3/selector núcleo0x18/IST0. Se utiliza TSS.RSP0=0x98000, conservando aislamiento y planificación0.10. INT0x80 sigue siendo exclusivamente terminación de tarea, compatible con RET al trampolín anterior. No se configura SYSCALL/SYSRET ni se imita una ABI Linux/Windows.

## Contrato de usuario

RAX=número de llamada; RDI/RSI/RDX=argumentos. RAX devuelve resultado no negativo o errno negativo de64bits. Se preservan los demás GPR, selectores, estado SIMD y RFLAGS de usuario mediante el marco y retorno IRETQ; solo RAX cambia. Argumentos no usados se ignoran. No se devuelve ningún puntero al núcleo. El llamante debe comprobar RAX con interpretación int64, sin confundir -errno con una cuenta de bytes positiva.

| Número | Operación | Argumentos | Resultado |
|---:|---|---|---|
| 0 | GET_ID | Ninguno | ID real del módulo activo, obtenido del control de núcleo |
| 1 | WRITE_LOG | RDI=buffer, RSI=longitud1..64 | Bytes consumidos; texto al diagnóstico E9 con prefijo USR: y fin de línea |
| 2 | GET_STATS | RDI=salida, RSI=32 exactamente |32bytes: cuatro uint64 little-endian, ID/pending/completed/TSC del propio módulo |
| 3 | REQUEST_SERVICE | RDI=destino0..3, RSI=token no nulo, RDX=payload uint64 |0 si quedó encolado; es asíncrono, no el resultado del trabajo |

WRITE_LOG sustituye cada byte fuera de ASCII imprimible32..126 por punto, incluidos controles, saltos de línea y bytes UTF-8 no ASCII. No interpreta formatos, escapes, rutas ni comandos y no modifica el cursor VGA. Su límite es por llamada; no se ofrece una terminal UTF-8 ni una cuota de registro por cliente.

GET_STATS solo expone datos del llamante. Pending incluye el trabajo actual. TSC corresponde a intervalos ya contabilizados, no un porcentaje CPU ni un reloj calibrado. REQUEST_SERVICE utiliza el catálogo/cola existente: no carga código suministrado por el usuario. Tokens pendientes duplicados se rechazan, incluso entre IDs según la política global previa; pueden reutilizarse una vez completados. No se ofrece esperar resultado, cancelar otras tareas, mapear PA, conceder memoria ni cambiar permisos desde usuario.

## Permisos

Solo se atiende origen CPL3 con instancia aislada activa e ID válido; un origen diferente devuelve -EPERM sin operación. GET_ID es implícito para cada módulo. El resto usa capacidades estáticas por ID: bit0 LOG, bit1 STATS, bit2 SUBMIT. SUBMIT requiere además un bit por destino0..3 en su máscara de servicios.

Por defecto cada módulo solo recibe STATS; LOG y SUBMIT están desactivados. El administrador de núcleo puede invocar syscalls_set_policy(RDI=ID, RSI=bits0..2, RDX=destinos bits0..3), únicamente fuera de una instancia activa. Devuelve1/0; rechaza IDs/bits inválidos y destinos sin SUBMIT. No es una syscall ni está accesible al usuario. No se heredan capacidades del solicitante al módulo receptor; el receptor utiliza su propia política.

Las políticas están en memoria supervisor, se leen de nuevo en cada llamada y no se aceptan identidades o permisos declarados por el usuario. Se comprueba permiso antes de examinar el buffer o ejecutar el servicio. Este modelo distingue módulos, no cuentas de usuario externas, sesiones de navegador ni derechos por petición individual.

## Validación de memoria

Antes de copiar se valida el **rango completo**: longitud, suma sin desbordamiento, intervalo de usuario canónico[0x80000000,0x80006000), CR3 real perteneciente a la instancia y cuatro niveles de paginación. Se comprueban P/U y R/W de todos los ancestros/hojas, sin páginas enormes en esta ruta; el frame de cada hoja debe coincidir con el código, datos o pila de ese módulo, o con el grupo expresamente concedido por su ACL y fijado por PMM.

Leer código RX o un grupo RO está permitido. Escribir exige RW efectivo: GET_STATS rechaza código RX, grupo RO, guardas, huecos y direcciones del núcleo aunque este pudiera acceder a ellas en CPL0. Se aceptan rangos que cruzan páginas únicamente si **todas** son apropiadas. Si la segunda página falla, no se escribe parcialmente la primera.

No se confía solo en el número de dirección virtual. No se traduce un puntero arbitrario del usuario en acceso privilegiado. Durante validación/copia el núcleo conserva IF0 y una sola CPU; el usuario no puede cambiar tablas/políticas y no existe remapeo concurrente. Un port SMP, páginas paginables o llamadas bloqueantes requerirá nueva sincronización, fijación de frames y recuperación de copy faults; esta implementación no cubre esas condiciones.

## Errores estables

- -1 EPERM: origen, capacidad o destino no autorizado.
- -14 EFAULT: buffer no autorizado, ausente, no escribible, no canónico o con overflow.
- -22 EINVAL: longitud inválida, destino fuera de rango o token cero.
- -38 ENOSYS: número de llamada no implementado.
- -17 EEXIST: token pendiente duplicado.
- -11 EAGAIN: cola llena.

Los rechazos no copian datos ni producen trabajo nuevo; sí actualizan contadores de diagnóstico. El error de usuario no se transforma en excepción fatal de núcleo. No se ofrece copiar cadenas sin longitud ni estructuras con punteros anidados.

## Interacción con preempción

La puerta guarda GPR antes de usarlos, ejecuta CLD y vuelve mediante IRETQ al RIP posterior al INT. Preserva DF del usuario en su marco; DF no dirige las operaciones del núcleo. Las rutas no usan FPU/SIMD. No rearman, desarman ni prolongan el temporizador: una IRQ pendiente durante el handler se atiende al volver a CPL3/IF1. Por ello un bucle de GET_ID sigue siendo preventivo; no puede renovar su cuanto con cada llamada.

## Estado interno y pruebas

Bloque esencial de256bytes[0xC600,0xC700), bajo el primer MiB reservado, sin frames dinámicos adicionales. Firma SYSAISYS, versión1/tamaño128 en cabecera. uint64: +16entradas,+24éxitos,+32rechazos,+40permiso,+48memoria,+56argumentos,+64desconocida,+72solicitudes aceptadas,+80bytes de entrada registrados,+96rechazos por token/capacidad. Cuatro políticas de16bytes desde +128, cada una uint64 caps/targets. Es solo diagnóstico del núcleo, no se expone directamente a usuario.

La prueba usa byte de modo22, cabecera/records en0xEA00/0xEB00 y snapshots de datos/contexto en0x50000..0x52000, áreas de evidencia previamente reservadas. Sus fixtures de código se inyectan desde el núcleo de prueba, no mediante la API de usuario. Se comprueban y restauran al finalizar.

EAGAIN por agotamiento completo de la cola, todos los patrones de bits inválidos de la interfaz administrativa y SMP no se forzaron en esta fase. No se declara validación exhaustiva de todas las combinaciones. La cola sigue limitada a16 y no añade cuotas individuales o autorización de payloads para futuros servicios privilegiados; esos protocolos deberán diseñarse cuando existan. El núcleo sigue siendo la base de confianza.

Referencia técnica: [Intel SDM, volumen3A](https://cdrdv2-public.intel.com/812386/253668-sdm-vol-3a.pdf), puertas IDT, cambios de privilegio y marco de interrupción de64bits.

Extensión 0.12: [IPC entre módulos](ipc_abi.md), llamadas 4/5 y limpieza de mensajes al descargar instancias. El contrato anterior se conserva.
