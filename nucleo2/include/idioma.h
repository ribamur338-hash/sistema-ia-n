/* Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
 * Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
 * Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
 * Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE. */
/* The language of the screens (user, 2026-12-05: "la traducción se hará centralizada en la primera página con iconos
 * de banderitas y clicando la banderita el texto se adapta a ese idioma sustituyendo el de por defecto, que es el
 * mío"; "todos los textos de la página de inicio, de las lamas y de las ventanas que se vayan generando").
 * INTERFAZ.MOD publishes it as "idioma" while Inicio is up. Spanish is the default and needs no file; the others are
 * read from the data disk, Sistema/Idiomas/<code>.txt: one line per text, "spanish<TAB>translation", in the screen
 * font's code page (437), made by nucleo2/idiomas/idiomas.py. A number in a text is written '#' there: the
 * translation of "Red: estado 2 error 9" is found under "Red: estado # error #" and gets the numbers back in order.
 * A module translates each text just before drawing it: s = idioma_tr(K, s). Without the service, or with a text
 * that is not in the file, the Spanish text stays. */
#ifndef NUCLEO2_IDIOMA_H
#define NUCLEO2_IDIOMA_H
#define IDIOMA_MAGIC 0x414d4449u /* "IDMA" */
#define IDIOMAS 8                /* 0 es, 1 en, 2 fr, 3 de, 4 it, 5 pt, 6 ru, 7 zh */
struct Idioma {
	u32 magic, version;          /* version 1 */
	volatile u32 actual;         /* 0..IDIOMAS-1 */
	u32 pad;
	const char *(*tr)(const char *s);   /* the text in the language in use; s itself if there is none */
	int (*poner)(u32 idioma);           /* change it (and remember it on the disk); 1 = done */
	/* version 2: the extra letters for the windows' 8x16 font (the BIOS one at 0xB000), same numbers as the
	 * interface's (include/fuentes.h), from Sistema/Idiomas/<code>.f16. */
	const struct IdiomaLetra16 *volatile ext16;
	volatile u32 ext16_count, pad2;
	/* version 3 (2026-12-09): with Chinese chosen, its 6,763 characters to type with pinyin (include/teclado.h),
	 * from Sistema/Idiomas/zh.han and zh.pin (nucleo2/idiomas/chino.py); 0 otherwise. */
	const u16 *volatile han_cp;          /* [han_count] code points, sorted */
	const u16 *volatile han_rows;        /* [han_count][16] */
	const u8 *volatile pin;              /* [pin_count] {char[8]; u32 first; u32 n}, then u16 candidates */
	volatile u32 han_count, pin_count;
};
/* kind 0: rows[] (pixels from bit 15 rightwards), w 8 or 16 wide. kind 1: made from the BIOS font itself: the letter
 * `base` with the mark that `acc` has over `plain` (as á over a), raised over a capital when it would touch it. */
struct IdiomaLetra16 { u8 kind, w, base, acc, plain, pad[3]; u16 rows[16]; };
static inline const struct Idioma *idioma_de(const struct Kapi *k) {
	const struct Idioma *i = (const struct Idioma *)k->find("idioma");
	return i && i->magic == IDIOMA_MAGIC ? i : 0;
}
static inline const char *idioma_tr(const struct Kapi *k, const char *s) {
	const struct Idioma *i = idioma_de(k);
	return i && i->actual ? i->tr(s) : s;
}
/* One letter of an 8x16 text: rows[16] (pixels from bit 15 rightwards) and its width, 8 or 16; *s moves past it.
 * A two-byte extra letter that the language does not have is drawn as '?'. */
__attribute__((noinline, unused)) static u32 idioma_letra16(const struct Kapi *k, const char **s, u16 rows[16]) {
	const volatile u8 *font = (const volatile u8 *)0xB000;
	u8 c = (u8)**s;
	if (c) (*s)++;
	if (c >= 1 && c <= 8) {
		u8 d = (u8)**s;
		if (d) (*s)++;
		const struct Idioma *I = idioma_de(k);
		u32 n = (u32)(c - 1) * 224 + (d >= 32 ? d - 32u : 0);
		c = '?';
		if (I && I->version >= 2 && I->ext16 && n < I->ext16_count) {
			const struct IdiomaLetra16 *e = &I->ext16[n];
			if (e->kind == 0) { for (u32 r = 0; r < 16; r++) rows[r] = e->rows[r]; return e->w == 16 ? 16 : 8; }
			u32 top = 16, mark_bottom = 0, below = 0;
			for (u32 r = 0; r < 16; r++) if (font[e->base * 16 + r] && top == 16) top = r;
			u8 m[16];
			for (u32 r = 0; r < 16; r++) { m[r] = font[e->acc * 16 + r] ^ font[e->plain * 16 + r]; if (m[r]) { if (r < 8) mark_bottom = r + 1; else below = 1; } }
			u32 up = mark_bottom > top ? mark_bottom - top : 0;
			for (u32 r = 0; r < 16; r++) rows[r] = (u16)(font[e->base * 16 + r] << 8);
			for (u32 r = 0; r < 16; r++) if (m[r]) { if (r < 8) { if (r >= up) rows[r - up] |= (u16)(m[r] << 8); } else rows[r] |= (u16)(m[r] << 8); }
			(void)below;
			return 8;
		}
	}
	for (u32 r = 0; r < 16; r++) rows[r] = (u16)(font[(u32)c * 16 + r] << 8);
	return 8;
}
/* The width of an 8x16 text in pixels (k = 1), the text as it is (translate it first). */
__attribute__((noinline, unused)) static u32 idioma_ancho16(const struct Kapi *k, const char *s) {
	u32 w = 0; u16 rows[16];
	while (*s) w += idioma_letra16(k, &s, rows);
	return w;
}
/* For the console (the kernel's own font, code page 437 only): the translation if it has no extra letters
 * (include/fuentes.h, bytes 1..8), else the Spanish text. */
static inline const char *idioma_tr_consola(const struct Kapi *k, const char *s) {
	const char *t = idioma_tr(k, s);
	for (const char *p = t; *p; p++) if (*p >= 1 && *p <= 8) return s;
	return t;
}
/* How many 8-pixel cells a text takes once translated (for centring what is drawn). */
static inline u32 idioma_celdas(const struct Kapi *k, const char *s) { return idioma_ancho16(k, idioma_tr(k, s)) / 8; }
#endif
