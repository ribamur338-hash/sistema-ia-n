# IPC nativo — SYSTEM AI 0.12

Extensión compatible de la puerta INT 0x81 de 0.11. RAX selecciona la operación; RDI/RSI/RDX son argumentos. RAX devuelve resultado o errno negativo de 64 bits. El resto de registros y el marco de usuario se conservan mediante el handler existente. INT 0x80 sigue terminando trabajos. No se utiliza una ABI de Windows o Linux.

## Operaciones

| RAX | Operación | Argumentos | Resultado |
|---:|---|---|---|
| 4 | IPC_SEND | RDI=destino 0..3, RSI=buffer de entrada, RDX=longitud 1..64 | 0 si se copió y encoló |
| 5 | IPC_RECV | RDI=buffer de salida, RSI=capacidad 16..80; RDX ignorado | 16+longitud si se recibió un mensaje |

El mensaje recibido contiene dos uint64 little-endian: emisor auténtico en +0, longitud en +8; en +16 comienzan exactamente longitud bytes binarios. No se copian punteros, no se interpretan cadenas ni se ejecuta el contenido. La identidad del emisor procede del módulo activo autenticado por el núcleo; no existe argumento para suplantarla ni para recibir desde el buzón ajeno.

SEND copia el contenido antes de regresar: las modificaciones posteriores del buffer original no afectan al mensaje. RECV toma el mensaje más antiguo del buzón propio. Si la capacidad no basta para cabecera y datos devuelve EMSGSIZE, conservando tanto el mensaje como el buffer. Una memoria inválida tampoco consume ni modifica el mensaje. Se valida el rango completo de bytes realmente utilizados; la capacidad sobrante no se escribe ni necesita estar mapeada. El éxito consume el mensaje y borra su registro del núcleo. Una recepción vacía devuelve inmediatamente EAGAIN.

**Encolar no confirma entrega.** No hay espera, ACK automático ni persistencia. El ejemplo de prueba intercambia un ACK explícito como mensaje de aplicación.

## Permisos y extremos vivos

Se deniega por defecto todo intercambio. El administrador del núcleo configura ipc_set_policy(RDI=ID, RSI=máscara de destinos autorizados, RDX=máscara de emisores aceptados); cada máscara tiene cuatro bits. La llamada interna devuelve 1/0, valida ID/máscaras y solo se admite sin ejecución de usuario activa. No es accesible desde CPL3. Las capacidades LOG/STATS/SUBMIT anteriores no conceden derechos IPC ni se heredan entre módulos.

Enviar A→B exige simultáneamente el bit B en send_mask[A] y el bit A en receive_mask[B]. RECV vuelve a comprobar ambos permisos antes de entregar. Las políticas residen exclusivamente en memoria supervisor y no pueden modificarse mediante mensajes. Cambiar una política purga todos los mensajes que involucren a ese ID, aunque los nuevos permisos sean más amplios; evita mantener autorizaciones antiguas pendientes. La configuración permanece por ID del catálogo hasta otro cambio explícito.

El receptor debe tener instancia preparada y al menos un trabajo pendiente/activo. Un ID autorizado pero descargado devuelve ENOTCONN: el IPC no inicia servicios ni mantiene instancias residentes. La identidad es la del catálogo fijo de cuatro módulos, no una identidad de usuario externo.

## Límites, orden y ausencia de bloqueo

Hay cuatro plazas por receptor: una por emisor, incluidos envíos a sí mismo cuando estén autorizados. En total hay 16 registros, cada uno con 64 bytes máximos de datos. Una pareja con un mensaje pendiente recibe EAGAIN al intentar otro: no puede sobrescribirlo ni ocupar la plaza de otro emisor. Un receptor que no lee solo retiene sus plazas acotadas. Las plazas y sus recursos no dependen de una reserva solicitada por el usuario.

La secuencia de encolado establece FIFO dentro de cada receptor. Se examinan como máximo cuatro plazas. El contador de secuencia se reinicia cuando no quedan mensajes; en su límite uint64 se devuelve EAGAIN hasta vaciar el conjunto. Este límite no se ha forzado en pruebas.

No existen bucles de espera, operaciones bloqueantes ni asignación dinámica en SEND/RECV. Las copias están acotadas a 64 bytes de entrada y 80 de salida. El núcleo conserva IF0 durante validación y copia; las llamadas no rearman el temporizador. Una IRQ pendiente se atiende al retornar a CPL3. Se conserva la preempción existente: no se garantiza planificación en tiempo real ni que una aplicación receptora coopere con su propio protocolo.

## Memoria y recuperación

Se reutiliza sys_user_range de 0.11: suma sin overflow, intervalo de usuario, CR3 propietario, permisos P/U y R/W efectivos de los cuatro niveles y propiedad de los frames o concesiones compartidas explícitas. SEND exige lectura y RECV escritura. Guardas, direcciones de núcleo/no canónicas y código RX como salida se rechazan antes de copiar cualquier byte. No se mapea memoria del emisor dentro del receptor.

El bloque esencial reservado [0x58000,0x58800) ocupa 2048 bytes, sin nuevas páginas PMM dinámicas ni ampliación de tablas. Está dentro del primer MiB ya protegido: no solapa el estado PMM [0x10000,0x50000), tablas, núcleo, pilas ni TSS. Los snapshots de estas pruebas están en [0x50000,0x55000), separados del bloque. La identidad accesible en CPL0 sigue siendo supervisor para CPL3.

services_release llama a ipc_release después de comprobar que no quedan trabajos pendientes y antes de liberar frames. Se borran todos los mensajes cuyo emisor o receptor es la instancia descargada, incluidos payloads y metadatos; sirve para terminación normal y la ruta común de cancelación/aborto. Con varios trabajos del mismo módulo los mensajes pertenecen a la instancia, y permanecen hasta su descarga o consumo, no hasta cualquier fin de trabajo intermedio. La prueba verifica terminación normal del emisor y cancelación del receptor. No se forzó un nuevo fallo CPU durante IPC; la cancelación por fallo utiliza la misma ruta existente.

Las políticas administrativas persisten; los mensajes de una instancia anterior no se heredan al reactivar su ID. Al quedar vacío se recuperan las 16 plazas completas. El bloque esencial de 2 KiB permanece reservado al núcleo.

## Errores

| Resultado | Motivo |
|---:|---|
| -1 EPERM | Origen o pareja sin autorización |
| -14 EFAULT | Rango de memoria no autorizado |
| -22 EINVAL | Destino inválido, longitud fuera de 1..64 o capacidad fuera de 16..80 |
| -11 EAGAIN | Pareja ya ocupada, recepción vacía o secuencia agotada |
| -90 EMSGSIZE | El siguiente mensaje no cabe en la capacidad indicada |
| -107 ENOTCONN | Receptor autorizado sin instancia viva |

Los errores no consumen ni reemplazan mensajes ni escriben parcialmente la salida. Solo cambian los contadores generales de diagnóstico de syscall. Los rechazos IPC de tamaño/extremo usan +104 del bloque SYSAISYS; EAGAIN reutiliza +96.

## Estructura interna y comprobaciones

Bloque 0x58000: firma de 8 bytes SYSAIIPC, versión uint32 en +8. Contadores uint64: +16 enviados, +24 recibidos, +32 purgados, +40 pendientes, +48 secuencia. Desde +0x80, cuatro políticas de 16 bytes (send_mask/receive_mask). Desde +0x100, 16 registros de 96 bytes, índice destino*4+emisor: longitud +0, emisor +8, secuencia +16, payload de 64 bytes +24 y relleno de 8 bytes. Longitud cero denota plaza libre. El bloque es interno, no se exporta a usuario.

Prueba específica: python -B test_boot.py --ipc --tag ipc-012. Se usan fixtures de confianza inyectados por el núcleo de prueba en los frames de código propios; no hay cargador de código de usuario. Los retornos reales CPL3, payloads, canarios, buzones, IRQ y memoria liberada se comprueban externamente. El byte de prueba 23 se cambia únicamente en una copia de la imagen, conservando la imagen de arranque normal.

Límites actuales: una CPU, cuatro IDs fijos, ventanas de memoria existentes, mensajes volátiles y pequeños. No incluye SMP, espera con timeout, notificaciones, activación automática de servicios, descriptores transferibles, canales dinámicos, cifrado ni autenticación externa. El núcleo sigue siendo la base de confianza. La validación de payloads corresponde al protocolo de cada servicio, además de la protección de memoria y del transporte aquí implementadas.
