/* Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
 * Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
 * Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
 * Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE. */
ENTRY(tls49_run)
SECTIONS {
 . = 0x22a000;
 .text : { *(.text.entry) *(.text*) }
 .rodata : { *(.rodata*) }
 . = ALIGN(4096);
 __tls_writable_start = .;
 .data : { *(.data*) }
 .bss : { __tls_bss_start = .; *(.bss*) *(COMMON) __tls_bss_end = .; }
 __tls_end = .;
 /DISCARD/ : { *(.comment*) *(.eh_frame*) *(.note*) }
}
