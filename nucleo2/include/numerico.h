/* Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
 * Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
 * Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
 * Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE. */
/* The numeric keypad (user, 2026-12-23, on the laptop: "el teclado numerico no chuta"). Its keys come as the arrows and
 * Home, End... do but without the 0xE0 before them. The character of key K, or 0 when it is not the keypad's, or when
 * Num Lock is off (OFF: starts at 0, so it is on) or Shift is held: then they are arrows, as on any PC. */
#pragma once
static u8 numerico(u8 k, int e0, int off, int shift) {
	static const char pad[] = "789-456+1230.";
	if (e0) return k == 0x35 ? '/' : 0;
	if (k == 0x37) return '*';
	if (k == 0x4a) return '-';
	if (k == 0x4e) return '+';
	if (k < 0x47 || k > 0x53 || off || shift) return 0;
	return (u8)pad[k - 0x47];
}
