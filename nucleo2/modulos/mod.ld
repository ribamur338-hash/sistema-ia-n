/* Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
 * Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
 * Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
 * Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE. */
/* nucleo2 module: linked at 0x40 (the 64-byte header goes in front), position independent. */
SECTIONS {
	. = 0x40;
	.text : { *(.text .text.*) }
	.rodata : { *(.rodata .rodata.*) }
	.data.rel.ro : { *(.data.rel.ro .data.rel.ro.*) }
	.data : { *(.data .data.*) *(.got .got.*) }
	.dynamic : { *(.dynamic) }
	.rela.dyn : { *(.rela.dyn) }
	_image_end = .;
	.bss : { *(.bss .bss.*) *(COMMON) }
	_end = .;
	/DISCARD/ : { *(.comment) *(.note*) *(.eh_frame*) *(.dynsym) *(.dynstr) *(.hash) *(.gnu.hash) *(.interp) }
}
