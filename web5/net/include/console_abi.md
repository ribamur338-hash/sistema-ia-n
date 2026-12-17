# Consola nativa â€” SYSTEM AI 0.24

Entrada local de nÃºcleo, VGA 80x25 y teclado PS/2 del PC BIOS. Arranca tras inicializar los servicios existentes. Indicador `AI> `; comandos exactos, sin distinguir mayÃºsculas ni aceptar argumentos. Intro ejecuta, Retroceso elimina un carÃ¡cter y no borra el indicador; una lÃ­nea vacÃ­a muestra otro indicador.

| Comando | OperaciÃ³n |
|---|---|
| help | Lista los cinco comandos |
| version | Muestra SYSTEM AI 0.24 |
| mem | Consulta `pmm_query` y muestra pÃ¡ginas libres, reservadas/asignadas y administradas; pÃ¡gina fÃ­sica de 4096 bytes |
| pci | Lee el inventario ya detectado en 0x59000: bus:dispositivo.funciÃ³n, vendor:device y clase/subclase/progif, total y almacenados |
| disk | Identifica ATA primario maestro y muestra modelo, sectores y capacidad; operación solo de lectura |
| dir | Lista archivos 8.3 de la raíz FAT16 con tamaño en bytes |
| type NOMBRE.TXT | Lee y muestra el archivo completo, hasta 64 KiB; sin rutas |
| clear | Borra las 2000 celdas VGA y sitÃºa el indicador en la esquina superior izquierda |

`mem` informa contadores del gestor fÃ­sico, no memoria virtual accesible ni la RAM completa del firmware. Regiones protegidas no administradas quedan fuera de estos contadores. `pci` no reenumera ni escribe configuraciÃ³n; la lista almacenada conserva su lÃ­mite anterior de 128 registros.

## ImplementaciÃ³n acotada

No habÃ­a controlador de teclado: se aÃ±ade IRQ1 (vector 33, puerta DPL0/selector 0x18), reutilizando PIC/IDT existentes. El handler conserva registros, lee estado/dato de 8042, descarta trÃ¡fico AUX/errores, encola scancode y envÃ­a EOI. La traducciÃ³n y los comandos se procesan fuera del handler. Cola circular: 64 posiciones, 63 utilizables; si se llena, descarta y contabiliza sin sobrescribir memoria.

PS/2 set 1 traducido, configuraciÃ³n BIOS/QEMU, habilitaciÃ³n del puerto y de IRQ1 mediante 8042 con esperas acotadas. Se mantienen los mecanismos de excepciones existentes. Si el controlador no responde, muestra diagnÃ³stico y detiene la consola sin espera infinita.

Estado supervisor reservado en 0x61000..0x62000 (dentro del primer MiB ya protegido), sin pÃ¡ginas PMM nuevas. Firma SYSACON2, ready+8, modificadores+12, prefijos+16/+20, longitud+24, head/tail+28/+32, descartes de cola+36, scancodes+40, comandos+44, scrolls+48, caracteres descartados+52, cursor en celdas+56, configuraciÃ³n 8042+60, contadores de cinco comandos+64..80 y desconocidos+84. LÃ­nea en +128 (63 caracteres y NUL), cola en +256.

La pantalla usa B8000, atributos 0x0F, borrado 0x07, ajuste de lÃ­nea y scroll acotado; el cursor hardware se actualiza por 3D4/3D5. Duplica salida en E9 para diagnÃ³stico. No modifica el impresor de arranque o de excepciones.

En reposo comprueba la cola con CLI y ejecuta STI/HLT de forma conjunta para evitar perder el despertar. Solo IRQ1 queda desenmascarada; IRQ0 permanece enmascarada y el planificador existente no se modifica. Estos comandos no lanzan mÃ³dulos ni cambian mapas de memoria.

## LÃ­mites

Una CPU, PC BIOS/QEMU con PS/2 y VGA texto. Sin USB/HID, UEFI, distribuciÃ³n espaÃ±ola, Unicode, historial, autocompletado o navegaciÃ³n por flechas. Mapa ASCII bÃ¡sico de teclado US: Shift/Caps para letras; sÃ­mbolos/dÃ­gitos usan el mapa base. Los prefijos extendidos se descartan. MÃ¡ximo 63 caracteres; el exceso se ignora y contabiliza hasta Intro. Comandos desconocidos generan un mensaje y permiten continuar. Una rÃ¡faga que exceda la cola puede perder teclas; se contabiliza. No se afirma soporte de equipos fÃ­sicos.

Extensión 0.23: contador de `disk` en estado +88; `help` lista seis comandos. `disk` llama a `ata_identify` y no lee archivos ni modifica sectores. Detalles y errores en `ata_abi.md`.

Extensión 0.24: contadores dir/type en +92/+96. type acepta un único nombre corto. Sin rutas, comodines o subdirectorios. Contrato y límites en fat16_abi.md.
