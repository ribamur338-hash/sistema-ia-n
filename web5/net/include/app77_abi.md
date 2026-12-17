# Aplicaciones gráficas ABI2 — 0.77

Cabecera de 48 bytes `<8sHH9I>`: SYSAIAPP, versión 2, cabecera 48, bytes de código, entrada 0, FNV32 del código, flags 2, reservado 0, páginas de datos, páginas de pila, reservado 0, reservado 0. FNV detecta corrupción, no autentica al autor. Se comprueban longitud completa, reservas, límites y checksum antes de ejecutar. ABI1 conserva su formato y disposición anteriores.

Regiones ABI2 de páginas de 4096 bytes:

| Región | Dirección base | Permisos |
|---|---:|---|
| Código | 0x80000000 | Usuario RX |
| Datos | 0x80020000 | Usuario RW-NX |
| Pila | 0x80040000 | Usuario RW-NX |

Solo se mapean las páginas solicitadas. Los huecos entre regiones y las páginas fuera de sus extensiones quedan sin mapear; hay guardas por debajo y por encima de la pila. RSP inicial es el final de la pila solicitada menos 8; RDI señala los datos. Las páginas se inicializan a cero. Se reservan dos bytes de retorno INT80 en el extremo del código: páginas de código = ceil((bytes+2)/4096).

Límites independientes de 1..16 páginas en app77_limits.json, inicialmente 8. Código máximo efectivo = min(max_code_pages*4096-2, 65536-48). Los topes son compilados por compile_memory77.py; el constructor comprueba que fuente y configuración coinciden con el módulo nativo. Falta de memoria produce rechazo con liberación de lo ya reservado, sin iniciar el proceso.

Los procesos conservan PML4/PDPT/PD/PT y contexto guardado privados, además de sus páginas de código/datos/pila. Una instancia usa 5+codigo+datos+pila páginas físicas en total. Las ampliaciones se registran en descriptores supervisores protegidos de 512 bytes por proceso, en 0x6F000..0x6F7FF; la raíz FAT16 termina antes de esa zona. Las hojas siempre pertenecen al proceso y no comparten páginas entre aplicaciones.

IPC mantiene los mensajes de 0.76, pero valida todas las páginas atravesadas por un buffer, sus propietarios físicos, permisos efectivos y CR3. Los buffers de eventos y dibujo pueden cruzar páginas. SYSCALL/SYSRET valida todo el código y la pila configurados. Se conservan las políticas restrictivas: ampliar memoria no concede servicios ni permisos nuevos. No hay concesiones compartidas para ABI2.

Al cerrar o fallar se vuelve al CR3 del núcleo y se liberan las páginas adicionales antes de las páginas básicas. El rollback parcial y el cierre borran el descriptor; la generación y las colas gráficas siguen invalidándose como en 0.76. Una página supervisora reutilizable del gestor gráfico continúa retenida, no una por reinicio. Dos aplicaciones, un procesador; no se añade malloc ni memoria compartida.
