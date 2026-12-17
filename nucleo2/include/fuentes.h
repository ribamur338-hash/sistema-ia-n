/* Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
 * Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
 * Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
 * Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE. */
/* The interface's fonts (the old Inicio's, ui82_assets.h), lent to other modules as "interfaz.fuentes" so
 * they are not copied into each one. Five sizes (14, 18, 24, 32, 44 px), 256 CP437 glyphs each, 4-bit alpha. */
#ifndef NUCLEO2_FUENTES_H
#define NUCLEO2_FUENTES_H
#define FUENTES_MAGIC 0x54454e46u /* "FNET" */
#ifndef GLYPH82_DEFINED
#define GLYPH82_DEFINED
struct Glyph82 {u32 offset; u16 w, h, advance; short dx, dy;};
#endif
struct Fuentes {
	u32 magic, count;              /* count = 5 */
	const struct Glyph82 *glyph;   /* [5][256] */
	const u8 *alpha;
	const u16 *sizes;              /* [5] */
	/* 2026-12-05 (the flags of Inicio, include/idioma.h): the letters of the language in use that the 256 lack
	 * (Russian, Chinese, ã õ...), from Sistema/Idiomas/<code>.fnt. In a text, letter i is two bytes:
	 * 1 + i / 224, then 32 + i % 224. ext_count 0 = none. */
	const struct Glyph82 *volatile ext_glyph;   /* [5][ext_count] */
	const u8 *volatile ext_alpha;
	volatile u32 ext_count, pad;
};
#define FUENTE_EXT(c) ((c) >= 1 && (c) <= 8)    /* first byte of a two-byte letter */
/* The glyph and its alpha for the letter at s (one or two bytes); advances s. */
static inline const struct Glyph82 *fuente_letra(const struct Fuentes *F, u32 f, const char **s, const u8 **alpha) {
	u8 c = (u8)**s; (*s)++;
	*alpha = F->alpha;
	if (FUENTE_EXT(c)) {
		u8 d = (u8)**s; if (d) (*s)++;
		u32 i = (u32)(c - 1) * 224 + (d >= 32 ? d - 32u : 0), n = F->ext_count;
		if (i < n && F->ext_glyph) { *alpha = F->ext_alpha; return &F->ext_glyph[f * n + i]; }
		return &F->glyph[f * 256 + '?'];
	}
	return &F->glyph[f * 256 + c];
}
#endif
