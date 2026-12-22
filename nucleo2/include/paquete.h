/* Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
 * Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
 * Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
 * Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE. */
/* Is this module in the boot pack? What only the image for other PCs carries is asked for this way. */
#ifndef NUCLEO2_PAQUETE_H
#define NUCLEO2_PAQUETE_H
static int en_paquete(const struct Kapi *k, const char *name) {
	const struct BootInfo *b = k->boot_info(); const u8 *p = (const u8 *)b->pack; if (!p) return 0;
	for (u32 i = 0; i < *(const u32 *)(p + 16); i++) { const u8 *e = p + 64 + i * 20; u32 j = 0; while (name[j] && e[j] == name[j]) j++; if (!name[j] && !e[j]) return 1; }
	return 0;
}
#endif
