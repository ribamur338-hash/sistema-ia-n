# Servicios de páginas CPL3 — 0.78

Disponibles mediante INT 0x81 para aplicaciones ABI1, ABI2 y programas CPL3 de consola. SDK: app78.h. No requieren cambiar el encabezado del paquete. La identidad procede del proceso en ejecución, no de un identificador enviado por la aplicación.

| RAX | Operación | RDI | RSI | RDX | Resultado RAX |
|---|---|---|---|---|---|
| 9 | Reservar páginas | número de páginas | 0 | 0 | dirección virtual o error negativo |
| 10 | Liberar reserva | dirección virtual original | número original de páginas | 0 | 0 o error negativo |

Errores: -1 si el contexto no está autorizado; -22 para argumentos inválidos o liberación que no coincide con una reserva propia; -12 si no hay cuota, espacio virtual contiguo o páginas físicas suficientes. Interpretar el resultado como entero **de 64 bits con signo**. Una dirección como 0x80080000 es un éxito positivo.

Cada página tiene 4096 bytes. El intervalo de heap comienza en 0x80080000; contiene tantas posiciones como max_pages_per_process. Una reserva ocupa páginas virtuales contiguas, aunque sus páginas físicas pueden ser distintas y no contiguas. No hay garantía de dirección fija ni de que una liberación permita reutilizar una dirección diferente. El mismo valor virtual en dos procesos identifica memoria distinta.

La reserva se publica cuando se han obtenido todas las páginas: un fallo devuelve las páginas intermedias y no cambia la reserva del proceso. Se exige devolver una reserva completa; no se admiten fracciones, punteros interiores, tamaños distintos ni dobles liberaciones. Los punteros dejan de ser válidos al liberar. Los servicios de IPC verifican cada página y rechazan buffers liberados o huecos. Un acceso directo a una página liberada provoca un fallo de la aplicación.

Permisos: usuario, lectura/escritura, sin ejecución. El propietario y las tablas pertenecen al núcleo. Las páginas se limpian al reservar y liberar; se invalidan las traducciones TLB al cambiar un mapeo. La salida, el cierre o una excepción eliminan todas las reservas de ese proceso y devuelven su cuota. No permiten liberar código, datos iniciales, pila inicial, páginas de otro proceso ni memoria del núcleo.

Configurar app78_limits.json y recompilar con build.bat. Los máximos aceptados son 48 por proceso y 192 globales. El valor global puede ser menor que el individual. Cuenta páginas de heap de los cuatro slots CPL3; no sustituye los topes de regiones ABI2 ni garantiza disponibilidad física. El asignador físico existente sigue limitado al área accesible por su mapeo directo.
