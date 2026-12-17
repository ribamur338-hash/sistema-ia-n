> Extensión 0.68: stage2 configura VBE antes de leer el núcleo y captura fuente BIOS. La reserva convencional validada llega a 0xc000; 0x9000 contiene datos VBE, 0xb000 la fuente RO/NX. Se conserva el formato v2, límite de 1 MiB y núcleo en 2–3 MiB. Consulte frame68_abi.md.

# Arranque nativo BIOS 0.67 — contrato v2

Imagen raw de disquete 1,44 MiB: 80 cilindros, dos cabezas, 18 sectores/pista. Stage1 en LBA0; stage2 en LBA1..8; núcleo desde LBA9. Stage1 sigue ocupando 97 bytes; stage2 1356 bytes de código/datos (máximo 0xf00 antes de la cabecera en 0x8f00). Python genera instrucciones nativas; no participa en el arranque del invitado.

## Carga y mapa

El límite inclusivo es 0x100000 bytes. Base y entrada fijas: 0x200000. El destino máximo exclusivo es 0x300000. El núcleo se emite y TLS se reenlaza para sus nuevas direcciones; no se copia un binario antiguo sin relocalizar. TLS nativo comienza en 0x22a000 y conserva su separación de código y datos. Las reservas de certificados 0x160000..0x16b000, módulo HTTPS 0x170000 y arena/pila TLS 0x180000..0x200000 permanecen fuera del núcleo incluso al límite.

Antes de leer el núcleo, stage2 valida cabecera, tamaño exacto, redondeos a página/sector, destino, entrada y LBA. Recoge E820 completo y valida cobertura tipo1 habilitada, sin solapamientos reservados, para los intervalos [0x500,0x501), [0x1000,0xb000), [0x10000,0x9f000), [0x100000,0x101000) y el destino completo redondeado. Se incluyen tablas, pila/cargador, bounce, metadatos y los bytes temporales de prueba A20. Cada rango debe estar cubierto por una sola entrada usable; la política conservadora sobre mapas fragmentados se mantiene.

Cada INT13/AH02 lee un sector a ES:0 con ES=0x2000: buffer [0x20000,0x20200), sin cruzar 64 KiB. A20 se habilita antes de las copias. Tras la primera lectura se comprueba su funcionamiento restaurando los bytes usados, y se borra el destino redondeado. Por cada sector se entra en protegido32 con segmentos planos, se copia min(512,bytes pendientes), y se vuelve a real16 mediante descriptor de código16 y salto lejano si quedan sectores. Se restablecen DS/ES/SS y pila antes de otra lectura BIOS. No hay reintentos ni llamadas BIOS en long mode.

La última copia verifica FNV-1a32 sobre todos los bytes reales en destino. Solo tras coincidir se crean tablas y se entra en long mode. El buffer ya no se necesita al inicializar PMM y puede reutilizarse como metadatos.

## Handoff

Cabecera de 64 bytes en 0x8f00, copiada al bloque de 128 bytes de 0x6200:

| Offset | Campo |
|---:|---|
| 0 | magic SYSAIBT2, ocho bytes |
| 8 / 10 | versión **2** / tamaño 64 (uint16) |
| 12 | LBA núcleo = 9 |
| 16 | bytes exactos, 1..1048576 |
| 20 | FNV-1a32 esperado |
| 24 / 28 | carga / entrada = 0x200000 |
| 32 | bytes redondeados a 4096 |
| 36 | buffer BIOS = 0x20000 |
| 40 | ceil(bytes/512) |
| 44..63 | reservado, cero en imágenes generadas |
| 64 | progreso: 1 cabecera, 2 E820, 3 lectura/copia, 4 integridad |
| 68 | FNV observado |
| 72 | páginas fijadas por el núcleo |
| 76 | carácter de error |
| 80 | bytes reales copiados (0 antes de cargar) |

Los campos desde +12 son uint32. El formato v2 distingue la semántica de buffer y la nueva base; una cabecera v1 no se acepta por el cargador nuevo. Las imágenes 0.66 preservadas conservan su propio cargador compatible.

## Reservas y protecciones

PML4/PDPT/PD iniciales permanecen en 0x1000/0x2000/0x3000. PD[0] mantiene identidad de 0..2 MiB; stack_guards sustituye ese huge page por PT 0x4000, manteniendo ausentes las tres guardas previas. PD[1] usa la nueva PT estática en 0xa000 (primer MiB protegido), con únicamente las páginas redondeadas del núcleo; el resto no está presente.

Antes de cualquier asignación PMM, boot_reserve_kernel comprueba handoff y kernel_file_end, preflight de todas las páginas y tamaños acotados. Fija frames desde 512 como estado6 no liberable, ajusta contabilidad y deja el hint en frame256 para seguir asignando infraestructura en el pool bajo 2 MiB. No se considera libre ninguna página del núcleo. Certificados conservan estado8 y el resto de propietarios mantienen su contrato.

VMM marca las páginas del núcleo supervisor RO, activa CR0.WP y NXE. La preparación TLS cambia exclusivamente sus páginas de datos a supervisor RW/NX usando PT 0xa000; código/constantes siguen RX. Los contextos de usuario heredan las tablas supervisor. DMA conserva el pool usable de 1..2 MiB, comprueba solapamientos con la base real del núcleo y estados PMM; el callback RX valida la nueva base del handoff. No se amplía arbitrariamente el rango de buffers públicos.

El ratón se inicializa después de cpu40_timer_start: sus esperas acotadas requieren que PIT ya esté programado. El parser y binario PS/2 permanecen iguales.

## Verificación y límites

El generador rechaza archivos de más de 1 MiB antes de escribir una imagen. Stage2 detiene con H (cabecera), E (memoria), D (BIOS), A (A20) o C (integridad), sin ejecutar el núcleo. Reserva incoherente produce BOOT RESERVATION ERROR. FNV no es firma criptográfica ni Secure Boot.

`test_loader67.py` prueba solo arranque normal, exactamente 1 MiB, corrupción final, exceso de un byte y rechazo del generador. Usa breakpoint GDB hardware local en 0x200000 para comparar la copia íntegra por SHA-256 y bytes antes de ejecutarla. Después verifica PMM, PTE, CR0.WP, guardas, ratón, inventario, e1000 y carga/liberación HTTPS. La imagen de tamaño máximo contiene relleno determinista de prueba; la imagen distribuida contiene el núcleo normal. No se fuerzan fallos físicos BIOS/A20 ni se repiten suites históricas. Perfil verificado: PC/BIOS/QEMU TCG, un CPU, 32 MiB.

Referencia de protección de páginas/segmentos: [Intel SDM](https://www.intel.com/content/www/us/en/developer/articles/technical/intel-sdm.html). Evidencias y alcance: docs/loader67-results.json y docs/loader67-source-audit.json.
