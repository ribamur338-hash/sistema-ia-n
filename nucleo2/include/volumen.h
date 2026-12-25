/* Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
 * Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
 * Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
 * Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE. */
/* The volume of Inicio and of the lamas' footer (user, 2026-12-24: "un control de volumen que ira en inicio y en la parte de
 * abajo de las lamas, algo sencillo"). VOLUMEN.MOD publishes it as "volumen"; the page draws it where it wants and hands it the
 * mouse: a click on the loudspeaker mutes and gives the sound back, the bar is clicked or dragged. */
#ifndef NUCLEO2_VOLUMEN_H
#define NUCLEO2_VOLUMEN_H
#define VOLUMEN_MAGIC 0x314c4f56u /* "VOL1" */
struct Volumen {
	u32 magic, version, ancho, alto;
	u32 (*clave)(void);                                       /* changes when it must be drawn again */
	void (*pinta)(u32 *bb, u32 w, u32 h, u32 x, u32 y);       /* over what the page has in its picture there */
	void (*raton)(int x, u32 fase);                           /* x from its left edge; 0 pressed, 1 held, 2 let go (kept on the disk) */
};
static inline struct Volumen *volumen(const struct Kapi *k, u32 w) { struct Volumen *v = w >= 900 ? (struct Volumen *)k->find("volumen") : 0; return v && v->magic == VOLUMEN_MAGIC ? v : 0; }
/* The mouse of a page: 1 = it was for the volume. */
__attribute__((unused)) static u32 vol_cogido, vol_visto;
static inline int vol_raton(struct Volumen *v, int x0, int y0, int x, int y, u32 b, u32 down) {
	if (!v) return 0;
	if (down && x >= x0 && x < x0 + (int)v->ancho && y >= y0 && y < y0 + (int)v->alto) { vol_cogido = 1; v->raton(x - x0, 0); return 1; }
	if (!vol_cogido) return 0;
	if (b & 1) v->raton(x - x0, 1); else { vol_cogido = 0; v->raton(x - x0, 2); }
	return 1;
}
#endif
