# Planificador preventivo — SYSTEM AI 0.10

Una CPU, PC BIOS/QEMU, PIT 8254 canal0 y PIC 8259. IRQ0 real remapeada al vector 0x20 mediante puerta IDT DPL0. IRQ restantes del PIC enmascaradas. No APIC/HPET/SMP ni otros controladores. PIT modo0, cuenta11932 sobre reloj nominal1193182 Hz: cuanto aproximado10 ms. Se rearma al entrar/reanudar usuario, se confirma con EOI al recibir IRQ0 y se desarma/enmascara al volver al núcleo. No hay ticks periódicos en reposo.

## Llamadas de núcleo

| Entrada | Argumento | RAX |
|---|---|---|
| scheduler_run | RDI=presupuesto de despachos 0..1024 | Número de despachos realizados; se detiene por presupuesto, cola vacía o error de recursos |
| scheduler_cancel | RDI=ID 0..3, con ninguna instancia activa | 1 cancelación aceptada (también si ya vacía); 0 ID inválido/instancia activa |
| services_run_one | Sin argumentos, contrato anterior extendido | 1 tarea completada, 2 interrumpida por cuanto y todavía pendiente, 0 vacío/error |

Convención nativa preserva RBX/RBP/R12..R15. Solo código de núcleo autorizado invoca estas interfaces. El módulo no puede cancelar, reprogramar PIT, cambiar máscaras ni desactivar IF: CPL3 e IOPL0 lo impiden.

services_submit/release/query mantienen argumentos, deduplicación y propiedad. services_release rechaza tareas pendientes; cancel es una operación explícita distinta para retirar una instancia detenida entre cuantos. Cancela todos sus trabajos y devuelve las ocho páginas de cada instancia preparada. Las concesiones compartidas 0.09 conservan su vida explícita, no se revocan implícitamente por cancelar.

El selector recorre circularmente las 16 entradas; una tarea preemptada vuelve a pendiente sin contabilizarse como terminada. Si un ID tiene contexto suspendido, solo se elige el token correspondiente; no se arranca otro trabajo del mismo ID sobre ese contexto. Al completar/fallar se invalida el contexto. Un fallo aislado (error9) permite seguir despachando otros IDs. Errores de preparación/memoria detienen run en vez de hacer reintentos ocupando CPU.

El núcleo puede volver al control de administración tras cualquier presupuesto finito aunque haya un bucle infinito de usuario. No existe todavía una fuente externa de solicitudes ni un bucle completo de eventos de escritorio; el cliente de núcleo llama run cuando tiene trabajo. La prevención de usuario ocurre por IRQ, sin cooperación ni instrumentación del bucle.

## Contexto por instancia

Se añade un séptimo frame privado de infraestructura a los seis de 0.09: junto al contexto de datos suman ocho páginas (32 KiB) por instancia preparada. El frame nuevo está en META[ID]+48 y **no está mapeado como usuario**. Sigue fijado a esa instancia hasta terminar/cancelar; isodestructor libera los siete frames de infraestructura y services libera los datos.

| Offset en página de contexto salvado | Contenido |
|---:|---|
| 0..119 | R15,R14,R13,R12,R11,R10,R9,R8,RDI,RSI,RBP,RBX,RDX,RCX,RAX |
| 120..159 | Marco CPU RIP,CS,RFLAGS,RSP,SS |
| 160..167 | Selectores DS,ES,FS,GS |
| 168 | Cuantos interrumpidos de esta instancia (uint64) |
| 176 | Contexto reanudable, 0/1 (uint64) |
| 184 | Token de trabajo asociado (uint64) |
| 512..1023 | FXSAVE64: x87/MMX, XMM0..XMM15 y MXCSR |

CR3 se conserva en la metadata propia. TSS.RSP0 sigue0x98000: la IRQ cambia a pila de núcleo antes de guardar registros y no depende del RSP de usuario. Se restauran CR3, los registros/selector/marco y FPU/SSE antes de IRETQ al punto suspendido. El núcleo mantiene IF0; solo la ejecución CPL3 sale con IF1, IOPL0. No se cambia de tarea dentro de una sección del núcleo ni se activan IRQ anidadas.

El área [0x9C000,0x9D000), separada de IST1 y bajo el primer MiB reservado, contiene el estado FX del núcleo y una plantilla limpia. Se amplía la validación E820 a ese extremo antes de usarla. CR4.OSFXSR/OSXMMEXCPT y CR0.MP/NE se habilitan con EM/TS desactivados. Se exige FXSR/SSE2; fallo de inicialización detiene el arranque de forma cerrada. XSAVE/AVX y bases TLS FS/GS variables no se habilitan ni soportan.

## Estado del planificador en 0xC500 (256 bytes)

uint64 en offsets: +0 IRQ0 recibidas, +8 preempciones de usuario, +16 cursor de cola, +24 reanudaciones, +32 solicitudes de cancelación aceptadas, +40 IRQ recibidas sobre núcleo, +56 temporizador armado, +72 entrada run, +80 entrada cancel, +88 cuenta PIT11932, +96 un tick por cuanto, +104 ready, +112 último CR3 interrumpido. Firma SYSAISCH en +128. Es una interfaz interna específica de0.10, no un ABI de aplicaciones.

Servicios usa encabezado SYSAISVC versión3/tamaño128. Error10 corresponde a cuanto agotado (retorno2, no fallo de tarea);11 señala cancelación explícita aceptada. Error9 sigue identificando excepción aislada. +56 cuenta trabajos fallidos/cancelados y +96 páginas dinámicas reales; tiempo TSC por módulo suma intervalos de despacho y sobrecostes asociados, no porcentaje exacto de CPU.

## Límites

Solo usuario es preventivo: una operación larga o un error del propio núcleo todavía puede bloquearlo. El cuanto nominal no es una garantía de tiempo real; latencia del emulador, EOI pendiente y trabajo del núcleo pueden variar el tiempo efectivo. Sin prioridades, plazos, SMP, E/S bloqueante ni sleep de tareas. Una tarea infinita permanece runnable hasta cancelación/política explícita, pero no monopoliza la CPU frente a otros trabajos elegibles. Fallos de kernel/DF siguen siendo críticos como en0.09.

Preservación verificada dinámicamente: GPR seleccionados, progreso, RIP/flags/pila y XMM0 entre tareas; los demás registros y x87/MMX usan el formato completo FXSAVE64 y el marco guardado, sin afirmar un ensayo exhaustivo de cada valor de cada registro. No se repiten pruebas generales del núcleo. Fuentes técnicas: [Intel SDM, volúmenes2/3](https://www.intel.com/content/www/us/en/developer/articles/technical/intel-sdm.html) y [PCH8254](https://edc.intel.com/content/www/xl/es/design/platforms/core-processor-series-3-datasheet-volume-1-of-2/002/8254-timers/).


Actualización0.11: [syscalls_abi.md](syscalls_abi.md) añade INT0x81 para solicitudes de usuario. INT0x80 sigue terminando tareas; las llamadas normales regresan al usuario sin reiniciar el temporizador. Los contratos de memoria, despacho y cancelación anteriores se mantienen.
