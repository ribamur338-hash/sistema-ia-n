# SYSTEM AI 0.61 — espera ATA por tiempo transcurrido

## Causa demostrada

Los dos discos de ensayo fallidos de 0.60 contienen el primer sector correcto, pese a HTTP error18, download.error2 y writes0. El buffer de verificación permanece vacío: no se alcanzó el readback. La página de fallo de 0.59 muestra el mismo patrón; su disco fue reutilizado por el harness y no se correlaciona como prueba del mismo ensayo.

La reproducción instrumentada con el límite antiguo se detuvo en fase4 (espera posterior a WRITE SECTORS), reason3, status0xD0 y polls100000. BSY seguía activo; no se había emitido FLUSH CACHE ni comenzado la verificación. El límite era un número de consultas I/O, no una duración, por lo que dependía de la velocidad de sondeo y del tiempo de finalización del backend QEMU. No es corrupción del buffer, liberación prematura del módulo ni error TLS.

## Corrección

wait57 exige el mismo estado DRQ o sin DRQ que antes, pero contabiliza cinco segundos de relojes PIT (5965910). Lee el contador del canal0 ya configurado por cpu40_timer_start: modo2, divisor11932, frecuencia1193182. El gate de protocolos deshabilita IRQ; no se usa el contador software de ticks, que no progresaría durante la espera. El comando latch0 y las lecturas no cambian modo, divisor, máscaras PIC ni habilitan interrupciones.

Se suman diferencias descendentes módulo11932. Las vueltas completas no observadas por una desprogramación larga se subestiman, por lo que nunca adelantan el vencimiento; el plazo puede alargarse. Un valor fuera del rango o veinte millones de consultas sin alcanzar una salida válida producen reason5 (temporizador no utilizable). El guard es una salida de fallo, no una ruta de éxito. Esta corrección se valida en la configuración PIT nativa actual de una CPU.

BSY mantiene la espera; ERR/DF, dispositivo ausente y vencimiento siguen fallando. Se emite WRITE una sola vez; FLUSH y readback se ejecutan una sola vez tras su terminación. No hay reenvíos ni reintentos. La publicación sigue ocurriendo solo tras FLUSH y comparación íntegra; cualquier fallo conserva el selector del archivo anterior.

## Diagnóstico

Cola libre de la página HTTP, offset4000 (0x8dfa0), cinco u32: phase, reason, status, polls, elapsed_clocks. Una aserción estática separa esos veinte bytes del estado Http47 existente (3976 bytes). Fases1 direccionamiento,2 espera DRQ inicial,3 transferencia PIO,4 espera final de escritura,5 FLUSH,6 lectura,7 comparación,8 confirmación. Motivos1 dispositivo ausente,2 ERR/DF,3 plazo agotado,4 comparación distinta,5 temporizador/guard. reason se pone a cero al iniciar cada escritura. Los códigos públicos HTTP y download no cambian.

El formato de disco, bloques512, verificación y publicación atómica se conservan. Se recompila HTTPS58.MOD y se actualizan su hash esperado, núcleo compatible y medio FAT generado. TLS, certificados, parser HTTP y referencias0.60 no cambian.

## Pruebas dirigidas

El harness tests/wait61/harness.c ejecuta el helper de producción con I/O y tiempo simulados. Una misma secuencia BSY de100001 consultas hace fallar el límite antiguo y pasa con el nuevo antes del plazo. También cubre DRQ retrasado, BSY permanente, ERR, DF, dispositivo ausente/bus flotante, DRQ ausente y reloj detenido. Las esperas no emiten comandos ATA. Compilación del harness con clang -O2 -Wall -Wextra -Werror.

La integración test_write61.py ejecuta solo la secuencia de reproducción (GET HTTPS pequeño, retirada/recarga y descarga chunked TLS1.2 de524307 bytes). Conserva hash del contenido, readback completado, publicación, referencias a cero, PMM/PTE/código restaurados y stack/metadatos intactos. Cada ensayo mantiene evidencia e incidencias separadas. No se ejecutan suites históricas. test_write61_baseline.py documenta la reproducción con el artefacto instrumentado antiguo; no es una suite de la imagen corregida.
