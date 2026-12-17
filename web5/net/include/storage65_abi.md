# Inventario 0.65

Entrada exacta `disk list`, salida por callback existente. Blob residente PIE sin estado global mutable; puerta N45_GATE conserva IF y usa pila protegida de 4096 bytes. Comienza en página independiente tras el final TLS, evitando sus páginas RW/NX. No modifica mapas de TLS ni reserva de certificados.

Recorre segmento PCI 0, buses 0..255, dispositivos 0..31 y funciones convencionales según el bit multifunción. Muestra clase de almacenamiento 01, BDF, vendor/device, clase/subclase/progIF, command e interfaz. No cubre segmentos PCI adicionales ni ARI. Guarda/restaura CF8; CFC solo se lee. No habilita controladores, modifica BAR ni accede a MMIO o DMA.

Solo sondea maestro/esclavo en los canales legacy de un único controlador IDE habilitado en modo compatible. Controladores ambiguos o canales nativos no se tocan. Guarda/restaura selección drive/head, no resetea ni modifica control de dispositivo. Órdenes permitidas EC y A1: IDENTIFY DEVICE/PACKET DEVICE, 256 palabras de entrada. No lee contenido de sectores ni escribe discos. Las escrituras a selectores y registros de órdenes son necesarias para consultar hardware; solo lectura se refiere a contenido y configuración persistente.

Espera acotada por PIT (cinco segundos por fase, límite adicional de iteraciones), con estados ausente/error/timeout/reloj no disponible. Comprueba checksum IDENTIFY cuando se anuncia. Capacidad usa LBA48 válido o LBA28 y tamaño lógico anunciado, con controles de desbordamiento. Sin garantía de identidad saludable: `identified` indica respuesta válida, no diagnóstico SMART. ATAPI no ejecuta paquetes READ CAPACITY. PCI no proporciona capacidad de discos AHCI/NVMe: se informa desconocida y controlador no implementado cuando procede.

Durante HTTP/TLS activo no se sondea ATA. No se alteran estructuras ATA, inventario PCI de arranque ni estado HTTP. No se implementan reintentos. La recuperación diferida de descargas 0.64 permanece sin modificaciones.

Referencias de implementación: https://raw.githubusercontent.com/qemu/qemu/master/hw/ide/core.c y https://www.qemu.org/docs/master/system/devices/nvme.html. Evidencia reproducible: test_storage65.py, docs/storage65-results.json y trazas por caso.
