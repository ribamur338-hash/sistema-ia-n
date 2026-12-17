/* Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
 * Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
 * Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
 * Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE. */
ENTRY(_start)
SECTIONS {
	. = 0x100000;
	.text : { *(.text) }
	.bss (NOLOAD) : { *(.bss) }
	/DISCARD/ : { *(.comment) *(.note*) }
}
