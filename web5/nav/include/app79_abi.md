# SYSTEM AI 0.79 — Memoria compartida CPL3

Extensión aditiva de INT81; no cambia el contenedor ABI1/ABI2 ni las syscalls 0..10. Incluir `app79.h` después del SDK de la aplicación. Se conservan los heaps privados de 0.78.

RAX contiene la operación y el resultado firmado; RDI, RSI y RDX son argumentos. El núcleo conserva los demás registros. Todos los servicios autentican el CPL3, el proceso despachado y su CR3. Las operaciones son atómicas respecto del planificador en el núcleo actual de una CPU.

| INT81 | SDK | RDI | RSI | RDX | Resultado |
|---|---|---|---|---|---|
| 11 | `app_shared_create` | páginas | 0 | 0 | handle positivo |
| 12 | `app_shared_grant` | handle | token de destino | permiso | 0 |
| 13 | `app_shared_map` | handle | 0 | 0 | dirección virtual local |
| 14 | `app_shared_unmap` | handle | 0 | 0 | 0 |
| 15 | `app_shared_release` | handle | 0 | 0 | 0 |
| 16 | `app_process_token` | slot 0..3 | 0 | 0 | token positivo del proceso vivo |

Permisos: 0 revoca, 1 lectura, 2 lectura/escritura. Solo el creador concede, cambia permisos o destruye el objeto. La creación autoriza al creador como RW; todos los demás procesos quedan sin acceso. Ni conocer un handle ni compartir una dirección virtual concede acceso. La autorización no mapea automáticamente: el destinatario debe llamar a `app_shared_map`.

El token vincula slot y generación: `(generación << 2) | slot`. Se obtiene explícitamente antes de conceder acceso; un token antiguo se rechaza aunque el slot se reutilice. Las aplicaciones gráficas ocupan los slots 2 y 3. Las concesiones no se heredan al reiniciar una aplicación. No se admiten concesiones a uno mismo: el propietario conserva RW.

Cada cambio de permiso, incluida una bajada RW a RO, retira el mapeo anterior. Un permiso nuevo requiere volver a mapear. Revocar impide tanto el acceso directo como el uso de esa región en syscalls. `unmap` es idempotente para un proceso autorizado y conserva su permiso; puede mapear de nuevo. `release` es exclusivo del propietario y destruye el objeto para todos; una segunda liberación devuelve error.

Hay como máximo **4 objetos de 1..4 páginas** de 4096 bytes: 16 páginas compartidas más una página de metadatos del núcleo cuando hay objetos. Estos topes son independientes de las cuotas privadas de 0.78 y siguen sujetos a disponibilidad física. Si falla la reserva, se deshacen las páginas parciales antes de publicar el handle. Las páginas se entregan a cero y son siempre NX. El handle es monotónico durante el arranque, no se reutiliza y falla antes de desbordar el rango positivo.

Las direcciones locales comienzan en `0x80100000`. Cada slot de objeto tiene un paso de ocho páginas; como máximo cuatro están mapeadas y las restantes actúan como separación sin acceso. La coincidencia de direcciones entre procesos no supone compartir un objeto. Los buffers de syscalls verifican identidad física, concesión vigente y permisos de todas las páginas, incluidos rangos que cruzan páginas.

Salir, cerrar o fallar retira los mapeos y permisos del proceso. Si era propietario, revoca todos los destinatarios y libera el objeto; no hay transferencia implícita de propiedad. Se invalidan las traducciones locales con INVLPG; un destinatario inactivo recarga CR3 antes de ejecutar. Las páginas se borran al devolverlas al asignador. Los metadatos se liberan con el último objeto.

Errores: `-1` sin autorización o consulta de un proceso no vivo; `-22` argumentos, token o handle inválidos; `-12` sin capacidad o memoria. Un acceso directo sin mapeo, una escritura RO o una ejecución NX provoca el fallo normal de la aplicación, sin detener al vecino ni al núcleo. La aplicación debe coordinar su uso de buffers con revocaciones y destrucciones.

Ejemplo de propietario:

```c
int64_t h = app_shared_create(2);
int64_t va = h > 0 ? app_shared_map(h) : h;
int64_t peer = app_process_token(3);
if (h > 0 && va > 0 && peer > 0)
    app_shared_grant(h, peer, 1); /* lectura; el vecino mapea h */
/* Coordinar la comunicación del handle con el destinatario. */
if (h > 0) app_shared_release(h);
```

