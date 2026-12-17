# Extensión CPU 0.40 de la API de hardware

Se mantiene hardware39 v1 en 0x6600, 512 bytes, little endian. `query_entry` en +240 sigue apuntando a la consulta nativa. La extensión ocupa +312..+471, dentro de la cola reservada. La versión base, tamaño, magic SYSAIH39 y offsets de datos anteriores permanecen iguales. Los consumidores anteriores ignoran campos reservados y bits de flags desconocidos.

`hw->snapshot_flags & 0x10` significa que el porcentaje del último intervalo está disponible. Este bit se calcula de nuevo en cada consulta; no queda pegado tras detener la fuente. Comprobar además magic/version/size de la extensión al detectarla por primera vez. La cabecera `hardware40.h` incluye la cabecera antigua y define el accessor `sysai_cpu40(hw)`.

Offsets siguientes relativos al **inicio de la extensión**, en decimal:

| Offset | Campo |
|---|---|
| 0 | magic[8] = SYSAIC40 |
| 8,10 | version u16=1, size u16=160 |
| 12 | status u32: 0 calentamiento, 1 válido, 2 no disponible |
| 16 | percent u32: 0..100 válido, UINT32_MAX sin dato |
| 20 | window_ticks u32=100 |
| 24 | sequence u64: ventanas cerradas desde el inicio/reinicio |
| 32 | window_end_tick u64: contador total al cerrar la ventana |
| 40,48 | busy_ticks, idle_ticks u64: última ventana completa |
| 56,64 | busy_pit_clocks, idle_pit_clocks u64 |
| 72 | window_pit_clocks u64=1193200 cuando existe ventana |
| 80,84 | pit_hz u32=1193182, pit_divisor u32=11932 |
| 88 | age_ticks u64: muestras recibidas desde la última ventana |
| 96 | logical_cpus u32=1 |
| 100..159 | reservado |

`percent = floor(100 * busy_ticks / (busy_ticks+idle_ticks))`; las dos clases suman exactamente 100 muestras cuando hay validez. Tiempos estimados en segundos = pit_clocks / pit_hz. Son unidades de tiempo nominal del PIT, no ciclos CPU, nanosegundos medidos ni tiempo de pared garantizado. No comparar muestras de épocas distintas por secuencia; al reiniciar sequence vuelve a cero. Sin ventana no interpretar los contadores como una medición completa.

`query_entry` devuelve el puntero prestado de la estructura completa, con una copia consistente de CPU y datos anteriores. Copiar los 512 bytes antes de retenerlos o emitir otra consulta. La CPU actual es única; se excluyen IRQ durante lectura/publicación y se restaura IF del llamante. La API sigue siendo supervisor SysV x86-64, sin nuevo syscall.

## Contrato interno del módulo

Estado propio en 0x8f000..0x8f0ff, dentro de la reserva supervisor del primer MiB, sin consumo de páginas PMM. Esta estructura es privada; los consumidores usan exclusivamente la API de hardware.

- `cpu40_start()` reinicia y habilita una época sin dato completo; preserva flags y registros.
- `cpu40_stop()` deshabilita e invalida la última medida; no cambia el PIT/PIC.
- `cpu40_idle()` y `cpu40_busy()` son marcadores sin cambios de registros/flags, con llamante en CLI. Idle se llama inmediatamente antes de STI/HLT; busy al salir de reposo y al entrar en IRQ1.
- `cpu40_tick()` toma una muestra, cierra/publica cada 100 y limpia el marcador ocioso. El adaptador lo llama dentro de IRQ0, después de guardar GPR y con IF=0. Puede modificar RAX/RCX/RDX y flags; no modifica registros no volátiles ni utiliza SIMD.
- `cpu40_read(RDI=destino supervisor de 160 bytes)` rellena la extensión y devuelve RAX=1 si válida, 0 si no. Preserva registros no volátiles e IF. La dirección de destino debe estar validada por el adaptador; no es una API para punteros de usuario.

Solo el adaptador del planificador programa PIT/PIC y comprueba que el planificador esté listo. El módulo no llama al núcleo ni conoce la dirección de la estructura de hardware. No reprograma el PIT en cada query ni en cada quantum una vez activo. Las funciones de preempción/cancelación siguen usando el contexto original; no se replanifica desde interrupciones del núcleo.

## Interpretación de validez

Una ventana completa y fuente activa son condiciones de validez. Un valor 0 válido significa que las 100 muestras observaron reposo; no se reutiliza cero para representar ausencia de medición. Detener invalida inmediatamente el dato y reiniciar obliga a reunir otras 100 muestras. La consulta no incorpora la ventana parcial al porcentaje ni extrapola datos.

El tiempo se estima por muestreo a unos 100 Hz. Sesgo de muestreo, interrupciones fusionadas durante periodos CLI/IRQ0 enmascarada y pausas del emulador pueden afectar la correspondencia con tiempo real. La API no detecta ni reconstruye esas pérdidas, ni certifica cobertura continua. El valor representa al procesador del invitado y no al anfitrión ni a un sistema SMP.
