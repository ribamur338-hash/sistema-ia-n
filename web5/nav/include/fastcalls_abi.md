# ABI SYSCALL/SYSRET, SYSTEM AI 0.24

ExtensiÃƒÂ³n compatible de ABI versiÃƒÂ³n 1, una CPU x86-64. RAX selecciona servicio; RDI, RSI y RDX contienen argumentos. RAX devuelve resultado no negativo o errno negativo de 64 bits. RCX y R11 se modifican por SYSCALL; los restantes registros generales se conservan. Retorno por SYSRETQ a CPL3.

| RAX | Servicio | Argumentos | Resultado |
|---|---|---|---|
| 0 | GET_VERSION | RDI=RSI=RDX=0 | 0x1800: major<<16, minor<<8, patch; 0.24.0 |
| 1 | EXIT | RDI=estado 0..255, RSI=RDX=0 | Finaliza la invocaciÃƒÂ³n activa; no retorna |
| 2 | BUFFER_PUT | RDI=origen usuario, RSI=longitud 1..256, RDX=0 | Bytes guardados en el buffer privado del nÃƒÂºcleo |
| 3 | BUFFER_GET | RDI=destino usuario, RSI=capacidad 1..256, RDX=0 | Bytes copiados; 0 si estÃƒÂ¡ vacÃƒÂ­o |

BUFFER_PUT sustituye completamente el contenido anterior y borra la cola sobrante. BUFFER_GET no consume el contenido: permite recuperarlo varias veces. La capacidad debe cubrir toda la longitud almacenada; si es menor, retorna -28 sin escribir. Se valida toda la capacidad de destino declarada, incluso cuando el contenido sea menor o vacÃƒÂ­o. Los errores no alteran el buffer del nÃƒÂºcleo ni el destino de usuario. No se admiten tamaÃƒÂ±os cero, truncamientos ni copias parciales.

## Permisos y errores

Capacidades por ID: VERSION=1, EXIT=2, BUFFER_PUT=4, BUFFER_GET=8. La polÃƒÂ­tica inicial conserva VERSION|EXIT (3), por lo que buffers requieren concesiÃƒÂ³n explÃƒÂ­cita del nÃƒÂºcleo. `fastcalls_set_policy(RDI=ID 0..3, RSI=mÃƒÂ¡scara 0..15)` solo opera fuera de una instancia activa; rechaza bits desconocidos. El usuario no elige identidad ni un buffer ajeno. Las polÃƒÂ­ticas son por servicio y permanecen hasta su modificaciÃƒÂ³n; los datos son por instancia y se borran al descargarla.

- -1 EPERM: capacidad ausente; se comprueba antes de examinar el buffer.
- -14 EFAULT: rango no autorizado, no canÃƒÂ³nico, con overflow, sin mapeo o permisos insuficientes.
- -22 EINVAL: longitud/capacidad fuera de 1..256 o RDX reservado distinto de cero.
- -28 ENOSPC: capacidad vÃƒÂ¡lida pero insuficiente para el contenido.
- -38 ENOSYS: nÃƒÂºmero de syscall desconocido.

EXIT finaliza la invocaciÃƒÂ³n actual. Si hay otras tareas del mismo servicio, su instancia y buffer siguen activos; al no quedar tareas, el ciclo existente descarga y borra el buffer. La cancelaciÃƒÂ³n o fallo tambiÃƒÂ©n pasan por la misma limpieza.

## ValidaciÃƒÂ³n antes de copiar

Se reutiliza `sys_user_range`, sin reconstruir PMM, VMM o aislamiento: suma direcciÃƒÂ³n+longitud sin overflow; rango completo de usuario [0x80000000,0x80006000); CR3 real del mÃƒÂ³dulo; cuatro niveles de tablas; flags P/U y, al escribir, RW efectivo; frames que pertenecen a cÃƒÂ³digo, datos, pila o memoria compartida concedida por ACL. Cada pÃƒÂ¡gina del rango se verifica antes de tocar un byte.

La lectura de cÃƒÂ³digo RX o memoria compartida RO explÃƒÂ­citamente autorizada es vÃƒÂ¡lida. La escritura requiere RW en todos los niveles; cÃƒÂ³digo, guardas, huecos, memoria supervisor y memoria compartida sin concesiÃƒÂ³n suficiente se rechazan. Los rangos que cruzan pÃƒÂ¡ginas solo se copian si todas son vÃƒÂ¡lidas.

La copia usa memoria ya mapeada, una CPU y IF deshabilitado en nÃƒÂºcleo; no existen cambios concurrentes de mapas durante validaciÃƒÂ³n/copia. No se retienen punteros de usuario ni se asignan pÃƒÂ¡ginas. SMP, memoria paginable o copia bloqueante necesitarÃƒÂ­an sincronizaciÃƒÂ³n y recuperaciÃƒÂ³n adicionales; no estÃƒÂ¡n implementados.

## Estado y transiciÃƒÂ³n existentes

La entrada autentica la instancia, cambia a pila de nÃƒÂºcleo, valida RIP/RSP y sus mapeos antes de SYSRET y sanea RFLAGS. Contextos de retorno invÃƒÂ¡lidos cancelan solo el mÃƒÂ³dulo. Los errores de buffer retornan al usuario normalmente.

EFER.SCE, STAR=0x0048004000000000, LSTAR=entrada nativa, FMASK=0x47700; selectores de entrada 0x40/0x48, retorno 0x5B/0x53. Permanecen GDT, TSS, IST y las puertas INT anteriores.

La pÃƒÂ¡gina supervisor ya reservada en 0x5E000 contiene contadores PUT/GET en +0x280/+0x288, cuatro longitudes uint64 en +0x300 y cuatro slots privados de 256 bytes en +0x400. `fastbuffers_release(ID)` borra longitud y 256 bytes desde `services_release`, antes de liberar frames. No hay crecimiento del pool dinÃƒÂ¡mico.
