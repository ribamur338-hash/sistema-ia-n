# PS/2 0.66

`mouse` es un comando exacto: muestra estado, ID y longitud de paquete, disponibilidad de rueda, mÃ¡scara de botones, X/Y/rueda acumulados y contadores. A continuaciÃ³n consume los eventos pendientes (secuencia, dx, dy, rueda, botones). Una segunda consulta sin entrada no repite eventos. X positivo derecha, Y positivo arriba; rueda firmada segÃºn PS/2 (QEMU: arriba -1, abajo +1). L/R/M son bits 0/1/2.

Entrada nativa mouse66_run(op,arg): 0 inicializa, 1 imprime mediante callback SysV en arg, 2 recibe byte (bit8 seÃ±ala error de puerto). La puerta N45_GATE preserva IF/RBP y alinea pila protegida; UP, IRQ gate IF=0. No asigna memoria dinÃ¡mica ni aÃ±ade manejadores grÃ¡ficos. IRQ12 envÃ­a EOI al PIC esclavo y maestro; IRQ1 solo al maestro. Ambas rutas leen un byte del 8042 y distinguen AUX. Los bytes de teclado siguen en su cola existente; errores de puerto AUX reinician ensamblaje de paquete.

InicializaciÃ³n tras instalar IDT/PIC y antes de activar interrupciones: suspende reloj del teclado, conserva entrada pendiente en su cola, habilita puerto auxiliar, reset/ACK/BAT, defaults, stream, secuencia de frecuencias 200/100/80 y Get ID. ID0 conserva paquete de 3 bytes sin rueda; ID3 usa cuarto byte firmado. Se admite decodificaciÃ³n ID4 si lo anuncia, sin negociar extensiÃ³n Explorer. Restaura frecuencia100, habilita reportes, activa bit IRQ12/configuraciÃ³n AUX y restaura reloj del teclado. En fallos se bloquea AUX, IRQ12 permanece enmascarada y el teclado se reactiva. No reintenta comandos. Estado incluye etapa fallida y errores.

Esperas mediante PIT existente: entrada de controlador hasta 0,2 s; respuesta hasta 1 s; lÃ­mite adicional de 20 millones de iteraciones evita bloqueo si el reloj no progresa. Los lÃ­mites son por fase, no un plazo total. No reinicializa PIT ni PIC. Es un controlador BIOS/8042 convencional: no cubre USB/EC especÃ­ficos ni conexiÃ³n en caliente.

Estado supervisor mutable exclusivamente en 0x61400..0x61fff, cola dentro de State (assert de tamaÃ±o <=3072), cola teclado en 0x61100 sin solapamiento. Todo pertenece a la pÃ¡gina de consola ya reservada y limpiada en arranque. Paquetes sincronizados por bit3 inicial; errores de transmisiÃ³n descartan paquete parcial y overflow descarta paquete completo. No se promete detectar toda pÃ©rdida arbitraria de bytes. Sin datos nuevos no genera eventos ni salida espontÃ¡nea.

Cola FIFO 32 elementos: al llenarse descarta eventos nuevos e incrementa dropped; siempre actualiza botones, acumulados y nÃºmero de paquetes vÃ¡lidos. No hay escrituras de disco. La salida y el IRQ usan IF=0, por lo que la consulta es coherente y acotada a 32 eventos.

CompilaciÃ³n freestanding PIE sin datos globales escribibles ni relocaciones; presupuesto de pila auditado en native/mouse66_release-stack.json. Blob tras inventario0.65 en pÃ¡ginas RX, antes de 0x160000 (certificados), sin tocar pÃ¡ginas RW/NX TLS. Contrato de memoria anterior conservado.

Referencia primaria del dispositivo emulado: https://raw.githubusercontent.com/qemu/qemu/master/hw/input/ps2.c. Prueba real de IRQ/puerto mediante QMP input-send-event: test_mouse66.py; evidencia final en docs/mouse66-results.json. ID0 y fallos fÃ­sicos pendientes de verificaciÃ³n real.
