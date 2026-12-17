# Cliente aislado e IPC gráfico 0.75

## Ejecución y referencia

Client75.c se compila como ELF freestanding/PIE sin relocaciones/globales escribibles, entrada0x80000000, binario plano<=4096bytes. Native/client75_generated.h contiene bytes de catálogo de solo lectura, no una función llamada desde el núcleo. Al arrancar se copian a la página RX propia de la instancia. QEMU compara la página ejecutada con client75_release.bin y comprueba CPL3 y CR3 privado.

Se reutiliza aislamiento/scheduler nativos sin modificar sus fuentes. Servicio reservado3, dos trabajos: uno de bootstrap para preparar páginas privadas y uno persistente para el programa. Espacio de usuario: código RX0x80000000, contexto propio RW-NX0x80001000, guarda0x80002000, pila RW-NX0x80003000; ninguna otra hoja de usuario presente, sin concesión compartida. Ancestros de identidad/núcleo y VBE/fondo común son supervisor. IRET entra con IOPL0/IF1; OUT/CLI están prohibidos por CPU.

`client start`, `client stop`, `client`; `client test 1..7` reproduce pruebas de protección/IPC. Se requiere un hueco libre de los dos existentes y cola de servicios inicialmente vacía; no reemplaza referencias abiertas. Native/demo74 y su estado/funcionamiento permanecen intactos. Solo una instancia aislada. El cliente presenta dos rectángulos y texto C/K; no porta el editor completo de referencia.

## IPC nativo

Nuevas operaciones INT81, conservando ABI y operaciones0..5: 6=recibir Event75 de40bytes en buffer propio escribible; 7=publicar Frame75 de64bytes desde buffer propio legible; 8=ceder al núcleo conservando contexto. Retorno0/40 o errno negativo. Recibir vacío o con publicación pendiente devuelve EAGAIN, no bloquea. Sys_user_range existente verifica dirección, overflow, todos los ancestros/hojas y propiedad física efectiva antes de copiar. Tamaño exacto se verifica antes. Caller autenticado debe ser servicio3 activo, con contexto y generación coincidentes; no acepta destino/window elegidos por usuario.

Gfx75 es una página supervisora RW-NX fijada, asignada una vez bajo2MiB y referenciada por0x95e0, dentro de reserva Frame68 existente. No se mapea a usuario. Cola de8 Event75 por copia, máximo una entrega pendiente de respuesta. Event75 contiene secuencia uint32 y Message74 de36bytes sin punteros. CREATE/MOUSE/KEY/CLOSE se encolan; DRAW usa la última copia validada de comandos, evitando IPC por píxel. Captura/posición/foco se aplican al volver al núcleo, con filtro de ventana vigente para no robar foco o captura a una referencia. Rueda permanece como evento público PS/2 previo.

Frame75: version/sequence/actions/count uint32; dos Rect75(x,y,w,h uint16,rgb uint32); texto20bytes; text_x/text_y uint16. Exige versión1, secuencia pendiente, máximo2rectángulos no vacíos dentro de196×94, RGB24, texto ASCII terminado y completamente dentro del cliente, acciones conocidas y sin pares incompatibles. Copia completa a scratch después de preflight, validación acotada y publicación a caché supervisora solo si todo pasa. Un rechazo no sustituye la imagen válida. Usuario modifica deliberadamente su buffer después de enviar; QEMU comprueba que la copia del compositor no cambia.

Puntero supervisor0x95e8 publica exclusivamente el validador C regular para el handler INT81. Usa la pila protegida de syscall y no N45_GATE: el compositor puede estar suspendido en su pila al ejecutar usuario. No dibuja ni llama al compositor durante syscall. Pintado y acciones ocurren en service75 tras restaurar CR3 del núcleo. Gate/IPC se serializan IF=0/UP. No hay acceso directo del cliente a VRAM ni llamadas de función de usuario a ayudantes gráficos del núcleo.

## Planificación, cierre y memoria

Cooperación mediante syscall8 y preempción PIT existente (~10ms). Máximo8 despachos por pasada de consola; sin trabajo pendiente no se ejecuta el cliente. Se conservan/restauran máscaras PIC alrededor del scheduler para mantener teclado/ratón. Publicación inválida no reinicia ni rearma el quantum. Desbordar la cola cancela solo el cliente con error8; no se añaden reintentos de publicación que oculten fallos.

CLOSE se entrega por IPC antes del retorno INT80 del cliente; el servicio libera sus8páginas (contexto+7infraestructura). Stop/fallo cancela la instancia y recompone su área sin afectar referencias. La página de gestor IPC se retiene para diagnóstico/reutilización, no se acumula por reinicio. Se limpian cola/caché al iniciar; contexto+generación impiden reutilizar mensajes de una activación antigua.

El fondo común sigue con el mapeo/desmontaje anterior, pero asigna sus datos desde3MiB y restaura el hint PMM: libera el margen bajo2MiB que necesita el aislamiento previo. Tablas siguen bajas, supervisor RW-NX, y datos de fondo fijados como antes. No se concede el fondo común a usuario. Se conservan fuentes de loader/VBE, cursor, Mouse66, scheduler, aislamiento, IPC0..5 y clientes de referencia. Compilación de núcleo limita pila C+presupuesto externo a3072bytes de la página4096, dejando libres1024 para FX/contexto existente. El validador de syscall usa otra pila protegida.

## Pruebas dirigidas y límites

Test_user75.py: std32 prueba IPC, dibujo, entrada, cierre/reinicio, permisos/copia/binario, mensajes malformados y seis fallos aislados. Modos1/2/5 intentan escribir VRAM virtual/compositor/código de núcleo; modo6 lee VRAM física; modos3/4 ejecutan OUT/CLI. Se contrastan vector, CR2, error PF de usuario, RIP en código propio, CR3 privado, páginas recuperadas y referencia/consola vivas. No se registra CS en el log histórico de64bytes: el camino isolation_fault se alcanza solo para CPL3 y el caso normal también publica CPL leído en usuario bajo validación de origen de syscall.

Modo7 verifica EFAULT/EINVAL para buffers supervisor, tamaños, geometría y secuencia; después envía una única imagen válida como parte explícita del caso negativo. Cirrus24 verifica intercambio/dibujo/entrada/permisos/copia/cierre/referencia sin repetir las seis instrucciones ilegales. Fallback desactiva handoff VBE en una imagen separada y verifica consola/estado unavailable. Hashes de discos e imagen inalterados. Resultados finales y evidencias en docs/user75-results.json y docs/user75-protection-evidence.json.

Sin suites históricas ni hardware físico probado. No es un lanzador genérico de aplicaciones, no hay cliente externo arbitrario, múltiples clientes, SMP o pruebas exhaustivas de todos los syscalls. Aislamiento basado en paginación/CPL existentes, no en ocultar direcciones. Esta versión prueba el cliente integrado y las rutas de ataque indicadas; no declara una auditoría completa de seguridad del sistema.
