# UTC482 — servicio UTC mediante RTC CMOS, API v1

Módulo nativo x86-64 freestanding, supervisor SysV AMD64, UP. Código en src/utc482.c y contrato en utc482.h. Independiente de los módulos de red/entropía y del reloj PIT; el núcleo solo publica la entrada y el comando de consola. Sin libc, dependencia Windows/Linux, asignación dinámica ni DMA.

## Perfil de plataforma y confianza

PC/QEMU con RTC MC146818, puertos CMOS 0x70/0x71 y registro de siglo 0x32. Los lanzadores fijan explícitamente `-rtc base=utc,clock=host`. El proveedor interpreta el RTC como UTC: no aplica zona local ni horario de verano y rechaza DSE=1. No puede deducir una zona horaria de los campos RTC ni autenticar la hora que suministra el anfitrión. La validez aquí es coherencia, formato y calendario, no prueba criptográfica de exactitud ni protección frente a cambios de hora, rollback de VM o manipulación del anfitrión.

El siglo es obligatorio. No hay pivote 1970/2000, año de compilación, fecha por defecto, consulta de red ni extrapolación con TSC/PIT. Si 0x32 no contiene un siglo válido, falla. Este índice es el contrato PC/QEMU de esta versión: en otro equipo se necesita determinarlo desde la descripción de plataforma/ACPI y revisar el portado. No se anuncia soporte universal de todas las variantes CMOS.

El servicio es el único consumidor de CMOS del invitado. Accede con IF deshabilitado, usando la puerta de pila compartida que preserva IF. El perfil mantiene NMI habilitada y ningún manejador NMI accede a CMOS. Escribe únicamente el selector 0x70 con bit7=0; no presume que ese puerto sea legible para restaurar un índice/NMI previo (QEMU devuelve 0xff). No escribe datos/control en 0x71, no modifica la fecha, no activa IRQ8 y no lee el registro C, cuya lectura reconoce interrupciones. Un futuro consumidor CMOS/NMI debe compartir la misma política y exclusión.

## Lectura y validación

Cada consulta realiza como máximo cuatro intentos. Cada snapshot espera UIP=0 con límite de 10000 lecturas de A y verifica el divisor de 32 kHz esperado. Rechaza VRT=0 (D), SET=1 (B), DSE=1 y el divisor detenido/no soportado. Lee segundos, minutos, hora, día, mes, año y siglo; vuelve a comprobar UIP y estabilidad de B/D. Exige dos snapshots completos idénticos. Si no consigue coherencia, devuelve UIP o UNSTABLE sin esperar indefinidamente ni detener el reloj.

B.DM selecciona binario o BCD. En BCD valida ambos nibbles, también en siglo y año. B.24H selecciona 24 horas o 12 horas con bit PM; 12 AM se convierte a 0 y 12 PM a 12, mientras 0/13 en modo 12 horas y PM en modo 24 horas se rechazan. Valida segundo/minuto 0..59, hora 0..23, mes 1..12 y día según mes y reglas gregorianas: divisible entre 4 salvo siglos no divisibles entre 400. No admite segundos intercalares codificados como 60.

Rango publicado: 1970-01-01 a 9999-12-31. Convierte a segundos Unix UTC sin signo de 64 bits, sin el límite de 2038. Calcula el día de semana ISO (1 lunes..7 domingo) a partir de la fecha; no depende de la convención variable del registro CMOS de weekday. reserved siempre es 0.

## API

Utc482Info se publica en 0x88b00, dentro de espacio protegido libre del área de metadatos e1000, después de sus 2280 bytes y del descriptor RX44 en 0x88a00..0x88a3f. UTC ocupa 512 bytes de reserva máxima, sin solaparse con la siguiente página Net44 0x89000. El descriptor público tiene 144 bytes y la imagen normal no usa su cola de reserva. La fixture diagnóstica ocupa solo 0x88c00..0x88cff en su imagen específica.

Comprobar magic SYSAI_UTC482_MAGIC, version=1 y size=144. init del arranque solo publica los punteros, con estado UNREAD y sin una fecha válida.

- read_api: `int read(struct Utc482Time *dst)`. Lee físicamente el RTC, valida y devuelve 1 con exactamente 40 bytes de resultado. Devuelve 0 ante fallo y deja un destino válido sin cambios. El consumidor solo debe usar dst cuando retorna 1. No devuelve una fecha anterior como alternativa.
- refresh_api: `int refresh(void)`. Igual lectura/validación, pero solo actualiza el descriptor; retorna 1 si es válida y 0 si falla.
- info_api: `const volatile struct Utc482Info *info(void)`. Solo observa el último resultado, sin I/O ni refresco. Para obtener la hora actual hay que llamar read/refresh; el snapshot no avanza solo.

Ante cualquier error se publica INVALID, se ponen value y flags a cero y se conserva el código de fallo. Cero con INVALID no representa una fecha; la fecha real del epoch, 1970-01-01T00:00:00Z, sí puede tener unix_seconds=0 con VALID y retorno 1. Al recuperarse el dispositivo, una nueva consulta válida vuelve a VALID.

El buffer debe ser propiedad del llamador y estar en memoria supervisor RW presente con mapeo identidad por debajo de 2 MiB. Se comprueban límites, permisos, overflow, guardas y solapamiento con la reserva UTC. No hay syscall de usuario ni soporte SMP/reentrancia/llamadas desde ISR. Para copiar el descriptor con coherencia desde otro servicio, preservar IF y deshabilitar interrupciones durante la copia. Las entradas read/refresh usan la pila protegida existente de 4096 bytes y restauran IF y registros no volátiles.

## Layout little endian

| Offset | Campo | Tipo |
|---|---|---|
| 0 | magic | u64 |
| 8,12 | version,size | u32 |
| 16,20,24,28 | state,error,flags,century_register | u32 |
| 32,40,48,56 | attempts,successes,failures,generation | u64 |
| 64..88 | year,month,day,hour,minute,second,weekday | siete u32 |
| 92 | value.reserved | u32 |
| 96 | value.unix_seconds | u64 |
| 104,112,120 | read_api,refresh_api,info_api | u64 |
| 128,132,136,140 | raw_b,raw_d,retries,reserved | u32 |

Utc482Time independiente usa los offsets del valor anteriores menos 64 y mide 40 bytes.

Estados: 0 UNREAD, 1 VALID, 2 INVALID. Errores: 0 OK, 1 POINTER, 2 BATTERY, 3 UIP, 4 UNSTABLE, 5 BCD, 6 DATE, 7 FORMAT, 8 STOPPED, 9 CENTURY. Flags de una lectura válida: 1 FROM_BCD, 2 FROM_12H, 4 HAS_CENTURY, 8 UTC_PROFILE. UTC_PROFILE expresa la configuración de plataforma, no una autenticación de zona/tiempo.

attempts cuenta consultas físicas; successes/failures los resultados y generation cada consulta. Un rechazo de puntero aumenta failures e invalida el descriptor sin efectuar lectura física ni aumentar attempts/generation. retries es el intento usado en la última consulta física (1..4). raw_b/raw_d son diagnóstico, no una fecha de respaldo.

## Pruebas nuevas

Dos arranques QEMU: imagen de diagnóstico con fixtures y la imagen final normal. Las fixtures sustituyen solo Reader por un banco de registros controlado y ejecutan el mismo snap/query/decode/read_into; no escriben el RTC real ni aparecen en la imagen final. Verifican BCD/binario, 12/24h, epoch, 2038, años bisiestos, límites, nibbles inválidos, siglo ausente, batería, SET/divisor, DSE, UIP persistente/transitorio, snapshots inconsistentes, punteros inválidos y rechazo sin alterar destino ni publicar valores anteriores. Ambas imágenes consultan también el CMOS real de QEMU.

52/52 comprobaciones correctas: 45 en la imagen diagnóstica y 7 en la imagen final. Incluyen fecha/epoch/weekday, avance del RTC sin extrapolación, ausencia de fixture en release y conservación de PMM/metadatos/pila. Las pruebas reales fijan una base UTC conocida en QEMU; el arranque habitual usa UTC del anfitrión. Sin repetición de las suites de red/entropía ni conexiones externas.

## Referencias de plataforma

- [QEMU: RTC y configuración de hora](https://www.qemu.org/docs/master/system/invocation.html).
- [Emulación MC146818 de QEMU](https://github.com/qemu/qemu/blob/master/hw/rtc/mc146818rtc.c): formatos, siglo 0x32, estado, UIP y efectos de puertos CMOS.
- [Analog Devices: UIP, SET y consideraciones RTC](https://www.analog.com/en/resources/design-notes/design-considerations-for-analog-devices-realtime-clocks.html).
