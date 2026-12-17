/* Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
 * Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
 * Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
 * Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE. */
/* JS.BIN: code and constants at the engine's code page, variables at its data page (js/jsmapa.h). */
ENTRY(js_entries)
SECTIONS {
 . = 0x97600000;
 .text : { KEEP(*(.text.entry)) *(.text*) }
 .rodata : ALIGN(64) { *(.rodata*) }
 _code_end = .;
 . = 0x97400000;
 .data : ALIGN(64) { *(.data*) }
 _data_end = .;
 .bss : ALIGN(64) { *(.bss*) *(COMMON) }
 _bss_end = .;
 /DISCARD/ : { *(.comment*) *(.eh_frame*) *(.note*) }
}
