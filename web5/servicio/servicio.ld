/* Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
 * Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
 * Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
 * Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE. */
ENTRY(servicio_entry)
SECTIONS { . = 0x68000000; .text : { *(.text.entry) *(.text*) *(.rodata*) } /DISCARD/ : { *(.comment*) *(.eh_frame*) *(.note*) } }
