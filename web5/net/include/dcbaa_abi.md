# DCBAA ABI 0.38

Metadata protegida en 8E000, página de 4096 bytes dentro de la reserva baja del núcleo, sin solaparse con 8B000 (DMA), 8C000 (resultados de pruebas) ni 8D000 (temporal de fragmentación). Nunca se entrega como memoria DMA. Datos little endian; offsets de esta tabla en decimal.

Cabecera de 64 bytes: magic u64=4141424344494153h; version u32=38 (+8); ready u32 (+12); punteros SysV create/query/free u64 a +16/+24/+32; tres u64 reservados a +40. Dieciséis registros de 64 bytes a partir de +64.

| Offset de registro | Campo |
|---|---|
| 0,4,8,12 | state, BDF, MaxSlots, entries (u32) |
| 16,20,24,28 | bytes útiles, capacity DMA, error, verificación zero (u32) |
| 32,40 | handle DMA, PA inicial (u64) |
| 48–63 | reservado |

`int create(uint32_t index)` consulta el snapshot nativo xHCI (5A000), valida MaxSlots 1..255 y reserva (MaxSlots+1)*8 bytes con alineación 64. Devuelve 1/0. Índices 0..15, además menores que el número de xHCI almacenados. No enumera ni activa hardware.
`const Dcbaa *query(uint32_t index)` devuelve metadata activa solo si valida dimensiones, bloque DMA, alineación y todas las entradas cero. Devuelve cero ante fallo; se preserva la reserva para diagnóstico/liberación.
`int free(uint32_t index)` valida propiedad/capacidad y borra/libera el bloque completo, 1/0. No exige que el contenido siga a cero, pues la tabla nunca está instalada. Al éxito state=2 y handle=PA=0.

La entrada 0 es reservada para futura asociación de scratchpads; permanece a cero igual que las entradas 1..MaxSlots. No se reservan Device Contexts ni scratchpad buffers. `zero` es el resultado de la última comprobación o del borrado al liberar, no una garantía frente a modificaciones posteriores de código privilegiado.

La metadata activa retiene el handle: dma_free devuelve cero/error 0Ch para ese handle. Solo free DCBAA pasa transitoriamente a state=3 bajo exclusión IRQ y autoriza su liberación. Si falla la validación no cambia la propiedad; si falla la liberación DMA, vuelve a state=1 con error. No hay ruta de instalación en DCBAAP.

Create/query/free preservan IF y usan exclusión IRQ; API monoprocesador para código supervisor de confianza. No es un mecanismo de sincronización con hardware ni una interfaz de usuario. Una tabla creada a partir de un snapshot no se cambia automáticamente tras `usb`; create detecta cambios BDF/MaxSlots y conserva la reserva anterior.
