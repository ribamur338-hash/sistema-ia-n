# Enumeración PCI nativa — SYSTEM AI 0.16

PCI Configuration Mechanism1 mediante IN/OUT de 32 bits en CF8/CFC, en CPL0, con una CPU e IF0 durante el arranque. La dirección es 0x80000000 | bus<<16 | device<<11 | function<<8 | offset, con offsets DWORD alineados. Se escribe exclusivamente el selector CF8; CFC solo se lee. Al finalizar se restaura el valor previo de CF8 y se registra su lectura de retorno. No existe syscall que permita a usuario acceder a esos puertos.

## Recorrido y campos

Se recorren los 256 buses del segmento0 y 32 dispositivos por bus. Primero se consulta la función0; VendorID FFFF indica ausencia. Si está presente y su cabecera marca multifunción (bit7), se examinan las otras siete funciones aunque algunas estén ausentes. Las funciones válidas se ordenan naturalmente por bus/dispositivo/función. Los buses secundarios se recorren igualmente; su numeración debe estar configurada por firmware. No se asignan buses ni recursos.

Se leen únicamente DWORDs de configuración en offsets 0 (VendorID/DeviceID), 8 (clase/subclase/interfaz/revisión), C (cabecera) y 4 (command/status). Las lecturas de este último no se usan para activar dispositivos. No se escriben comandos, BAR, IRQ, registros de puente o bus mastering; tampoco se sondea el tamaño de BAR mediante escrituras.

Cada línea de diagnóstico contiene BDF hexadecimal, VendorID:DeviceID, nombre conocido o unknown, hdr (bits0..6 del Header Type), mf (bit7), cls=clase:subclase:interfaz y un nombre básico de clase. Header0 es formato normal, 1 puente PCI y 2 CardBus. La clase base06 comprende varios tipos de puente; no implica por sí sola cabecera1. La revisión y command/status quedan en el inventario interno.

Las etiquetas de fabricante cubren Intel (8086), QEMU/Bochs (1234), RedHat (1AF4), RedHat/QEMU (1B36) y Realtek (10EC). No son una base completa de fabricantes ni identifican el modelo comercial de todos los dispositivos. Los IDs numéricos se conservan incluso si el nombre no se conoce. Los nombres de clase cubren bases00..0C; el resto aparece como other manteniendo sus números exactos.

## Inventario protegido

Bloque reservado supervisor de 4096 bytes en [0x59000,0x5A000), sin frames PMM adicionales. Está separado del IPC [0x58000,0x58800) y forma parte del primer MiB protegido. El buffer de carga temporal de 0.15 ya no se usa cuando se escribe este inventario.

Cabecera de64 bytes:

| Offset | Tipo | Contenido |
|---:|---|---|
| 0 | char[8] | SYSAIPCI |
| 8,10 | uint16 | versión1, cabecera64 |
| 12 | uint32 | registros almacenados |
| 16 | uint32 | funciones presentes detectadas |
| 20 | uint32 | registros omitidos por capacidad |
| 24 | uint32 | capacidad128 |
| 28 | uint32 | lecturas DWORD de configuración |
| 32,36 | uint32 | CF8 previo y lectura tras restaurarlo |
| 40,48 | uint64 | cursor y comienzo de fila VGA posteriores al diagnóstico |
| 56 | uint32 | completado=1 |

Desde +64 hay hasta128 registros de16 bytes: bus/dispositivo/función/cabecera cruda (uint8 en +0..3), VendorID/DeviceID (uint16 en +4/+6), revisión/interfaz/subclase/clase (uint8 en +8..11) y command/status (uint16 en +12/+14). Un inventario truncado no provoca escrituras fuera de rango: continúan el recuento total y el diagnóstico E9 de todos los detectados.

## Salida y límites

La lista completa va al puerto de diagnóstico E9, que QEMU captura. La salida VGA se limita a las filas disponibles antes de la21; si se llena, la última fila se sustituye por el resumen y quedan filas para los mensajes posteriores. Se guarda/restaura ese cursor desde la inicialización del núcleo; print_loop y los otros subsistemas no se modifican.

El mecanismo está pensado para PC BIOS/QEMU con configuración PCI convencional: no incorpora ACPI/MCFG, ECAM, múltiples segmentos, ARI, configuración extendida de4096 bytes, hotplug, reasignación de puentes/recursos ni controladores funcionales. Tampoco enumera dispositivos exclusivamente ACPI/ISA/USB a partir de este inventario. Una futura enumeración concurrente necesitará sincronizar CF8/CFC. No se anuncia soporte de hardware físico probado.

Prueba focalizada: test_pci.py --case base y --case topology. Compara el inventario con QMP query-pci; el programa invitado no usa QMP. Se validan cabecera1, dispositivo en bus secundario y función3 con huecos. No se forzaron cabecera2/CardBus, agotamiento de128 registros ni desbordamiento de las filas VGA.

Referencias: [Intel, acceso PCI CAM/ECAM, sección22.5](https://cdrdv2-public.intel.com/332093/pentium-celeron-n-series-datasheet-vol-2.pdf); [QEMU, IDs de dispositivos](https://www.qemu.org/docs/master/specs/pci-ids.html); [QEMU, definiciones PCI](https://github.com/qemu/qemu/blob/master/include/hw/pci/pci.h).
