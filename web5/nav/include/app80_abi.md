# SYSTEM AI 0.80 — Notificaciones CPL3 sobre memoria compartida

Extensión aditiva de INT81. Se conservan las llamadas 0..16, los contenedores ABI1/ABI2, los heaps privados y la API de memoria compartida de 0.79. Incluir `app80.h` con el SDK de la aplicación.

| INT81 | SDK | RDI | RSI | RDX | Resultado |
|---|---|---|---|---|---|
| 17 | `app_event_grant` | handle compartido | token de destino | permisos | 0 |
| 18 | `app_event_notify` | handle compartido | token de destino | 0 | 0 |
| 19 | `app_event_wait` | handle compartido | 0 | 0 | 1 al recibir |

RAX contiene la operación y el resultado firmado. Las demás entradas y registros conservan el contrato INT81. Cada llamada autentica CPL3, proceso activo y CR3. No se reciben punteros de usuario ni se copian payloads: la aplicación coloca los datos en el objeto compartido y después notifica.

Permisos independientes: `APP_EVENT_NOTIFY=1`, `APP_EVENT_WAIT=2`, combinación 3; 0 revoca. Solo el propietario del objeto puede concederlos. El destinatario necesita además autorización de memoria compartida vigente. Crear un objeto autoriza al propietario para ambas operaciones; todos los demás procesos quedan denegados, aunque tengan acceso RO/RW a sus páginas. NOTIFY no concede WAIT, ni WAIT concede NOTIFY.

El token es el de `app_process_token(slot)` de 0.79: vincula slot y generación. No basta conocer un handle o reutilizar un slot. El emisor debe tener NOTIFY sobre ese objeto; el receptor, WAIT. Ambos necesitan la autorización de memoria correspondiente. El cambio de permisos de eventos cancela la espera del afectado y descarta sus notificaciones pendientes. Cualquier cambio de permisos de memoria de un destinatario retira también sus permisos de eventos y pendientes. El propietario conserva sus permisos implícitos.

Cada notificación incrementa un contador del destinatario en ese objeto. Una espera consume exactamente una y devuelve 1. Si ya había notificaciones, retorna inmediatamente; si no había, guarda la continuación del proceso y deja su trabajo en estado bloqueado 3. El planificador selecciona únicamente trabajos ejecutables de estado 1: no se hace polling en CPL3 ni se reanuda periódicamente al proceso para consultar un indicador. Sin trabajo, la consola conserva su ruta STI/HLT y el temporizador sigue activo. Notificar cambia el trabajo a ejecutable y su RAX guardado a 1. La prueba verifica contextos y contadores de ejecución inmóviles mientras avanza el temporizador.

En el núcleo actual de una CPU, comprobación del contador, registro de espera, suspensión y entrega se serializan con interrupciones deshabilitadas. No hay una ventana entre comprobar y dormir que pueda perder una señal. Los datos escritos antes de INT81 quedan disponibles al receptor cuando vuelve de WAIT; la aplicación debe coordinar qué datos consume. Una notificación no concede acceso a memoria ni sustituye la coordinación de buffers entre productores.

Límite de **64 notificaciones pendientes por destinatario y objeto**, sin desbordamiento ni reserva dinámica por señal. Con el contador lleno, NOTIFY devuelve `-11` y no altera el contador. Se conservan los cuatro objetos compartidos de hasta cuatro páginas. Los metadatos de eventos caben en la página de gestión ya existente; no añaden páginas PMM. Solo existe una continuación bloqueada por proceso.

Cancelación y cierre:

- Revocar permisos de eventos o cambiar permisos de memoria despierta al afectado con `-1`.
- Liberar el objeto o terminar su propietario despierta a sus receptores con `-125` (ECANCELED), antes de recuperar páginas y metadatos.
- Terminar un proceso elimina su trabajo bloqueado, permisos, espera y contador pendiente. Si desaparece el último **otro** notificador autorizado de un proceso que esperaba, este recibe `-32` (EPIPE). Las notificaciones ya aceptadas por otros receptores conservan su validez.
- Salida normal, cierre, cancelación y fallo usan la misma limpieza. Los procesos nuevos no heredan permisos ni esperas de generaciones anteriores.

Una aplicación gráfica bloqueada no procesa nuevos mensajes de teclado/ratón. Esc devuelve el foco a la consola sin reanudarla; cerrar la ventana cancela el proceso. El otro proceso y la consola siguen disponibles.

Errores: `-1` sin permiso/contexto válido; `-22` handle, token, permisos o argumentos inválidos; `-11` contador lleno; `-125` objeto destruido; `-32` último notificador terminado. La espera no tiene timeout; puede cancelarse mediante estas operaciones o terminando el proceso.

Ejemplo de configuración por el propietario:

```c
int64_t h = app_shared_create(1);
int64_t peer = app_process_token(3);
if (h > 0 && peer > 0) {
    app_shared_grant(h, peer, 1);         /* memoria RO para el vecino */
    app_event_grant(h, peer, APP_EVENT_WAIT);
    /* Publicar datos en el mapeo RW del propietario. */
    app_event_notify(h, peer);
}
/* El vecino, con el handle comunicado por la aplicación:
   app_shared_map(h); app_event_wait(h); leer los datos autorizados. */
```
