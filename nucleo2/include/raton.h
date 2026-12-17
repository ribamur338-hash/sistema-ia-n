/* Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
 * Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
 * Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
 * Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE. */
/* The mouse, as the driver publishes it (k->find("raton")). Position in screen pixels, clamped to the screen;
 * buttons: bit 0 left, 1 right, 2 middle; packets counts reports (a change means something happened). */
#ifndef NUCLEO2_RATON_H
#define NUCLEO2_RATON_H
#define RATON_MAGIC 0x4e544152u /* "RATN" */
struct Raton {
	u32 magic, ready;
	int x, y;
	u32 buttons, pad;          /* pad: the wheel's clicks added up (up positive), when the mouse gives them (2026-11-22) */
	u64 packets;
};
#endif
