# Servicios nativos — SYSTEM AI0.10

Continúan submit/release/query y los resultados de los cuatro módulos, con aislamiento de memoria0.09. Se incorpora prevención de usuario: [scheduler_abi.md](scheduler_abi.md). Referencia exacta del contrato anterior: reference/0.09/include/services_abi.md.

- services_submit(RDI=ID, RSI=token, RDX=payload): RAX1 encolado;0 rechazo.
- services_run_one(): RAX1 completado,2 suspendido por temporizador y aún pendiente,0 vacío/error. No interpretar cualquier no-cero como finalización.
- services_release(RDI=ID): RAX1 descargado/ya vacío,0 pendiente/error.
- services_query(): RAX0xC000, vista de supervisión de solo consulta para clientes del núcleo.
- scheduler_run(RDI=presupuesto≤1024) despacha por turnos automáticamente hasta presupuesto/vacío/error.
- scheduler_cancel(RDI=ID) retira los trabajos y páginas de una instancia detenida entre cuantos.

El módulo solo puede terminar mediante el trampolín INT80; no se le exponen operaciones privilegiadas. Run_one preserva registros callee-saved de la convención nativa SysV. Los trabajos preemptados conservan token, memoria y contexto; no se duplican ni se marcan completados. Los fallidos/cancelados se distinguen de los completados.

Encabezado SYSAISVC versión3,128 bytes, offsets anteriores conservados: ready+12, last_error+16, capacidades+20/+24, pendientes+32, instancias+40, completadas+48, fallidas/canceladas+56, entradas+64..88, páginas+96, excepciones+104, aislamiento+120. Errores0..9 conservados;10 cuanto agotado y11 cancelación explícita. RAM dinámica se consulta en +96×4096: instancia preparada8páginas/32KiB, más la página de grupo cuando esté concedida.

Cancelación solo desde núcleo, fuera de una instancia activa; no equivale a descargar con pending>0. El grupo compartido sigue requiriendo revocación explícita. En reposo no hay instancias opcionales, el temporizador está parado/enmascarado y el núcleo queda en HLT. No se añaden IA ni servicios externos.


Actualización0.11: [syscalls_abi.md](syscalls_abi.md) añade INT0x81 para solicitudes de usuario. INT0x80 sigue terminando tareas; las llamadas normales regresan al usuario sin reiniciar el temporizador. Los contratos de memoria, despacho y cancelación anteriores se mantienen.

Extensión 0.12: [IPC entre módulos](ipc_abi.md), llamadas 4/5 y limpieza de mensajes al descargar instancias. El contrato anterior se conserva.
