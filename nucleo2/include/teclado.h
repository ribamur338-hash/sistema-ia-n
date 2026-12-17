/* Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
 * Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
 * Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
 * Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE. */
/* Typing in the language of the flags (user, 2026-12-09: "si yo escribo en ruso con alfabeto normal dobroye utro eso
 * ha de aparecer en cirilico"). With Russian chosen in Inicio, the Latin keys write Cyrillic by sound:
 * "dobroye utro" -> доброе утро, "privet" -> привет, "shchi" -> щи, "eto" -> это, "moy" -> мой, "vy" -> вы.
 *   single: a а  b б  c ц  d д  e е (э starting a word)  f ф  g г  h х  i и  j й  k к  l л  m м  n н  o о  p п
 *           q к  r р  s с  t т  u у  v в  w ш  x х  y ы (й after a vowel or starting a word)  z з  ' ь
 *   joined: sh ш  ch ч  zh ж  kh х  shch щ  ya я  yu ю  yo ё  ye е  ь' ъ
 * Text stays in the screen's bytes: a Cyrillic letter is the two-byte extra letter of ru (include/fuentes.h), whose
 * first 66 are А..я, Ё, ё in that order (nucleo2/idiomas/idiomas.py CIRILICO).
 * With Chinese chosen, pinyin: the letters typed stay as they are (the "composition", just before the cursor) and the
 * characters for its first syllable are offered, most used first: 1-9 or Space (the first) puts one in place of the
 * syllable, - and = go back and forward nine, Enter keeps the letters as they are ("nihao": 1 你, then 1 好).
 * A Chinese character in a text is three bytes: 0x1F, 32 + i / 224, 32 + i % 224, i its place among the 6,763 of
 * GB2312 in Sistema/Idiomas/zh.han (nucleo2/idiomas/chino.py), drawn 16 wide by tecla_letra16.
 * Header only, for INTERFAZ.MOD (the Inicio box) and IA.MOD (its window). */
#ifndef NUCLEO2_TECLADO_H
#define NUCLEO2_TECLADO_H
#include "idioma.h"
#define TECLA_RU 6   /* include/idioma.h: 6 ru, 7 zh */
#define TECLA_ZH 7
#define TECLA_HAN 0x1F

static inline int tecla_ruso(const struct Kapi *k) { const struct Idioma *i = idioma_de(k); return i && i->actual == TECLA_RU; }
/* Cyrillic code point -> its index in ru's extra letters (0..65), or -1. */
static inline int ru_indice(u32 cp) { if (cp >= 0x410 && cp < 0x450) return (int)(cp - 0x410); if (cp == 0x401) return 64; if (cp == 0x451) return 65; return -1; }
static inline u32 ru_cp(u32 i) { return i < 64 ? 0x410 + i : i == 64 ? 0x401 : 0x451; }
/* Chinese chosen and its tables loaded (INTERFAZ.MOD idioma.c). */
static inline const struct Idioma *tecla_zh(const struct Kapi *k) {
	const struct Idioma *i = idioma_de(k);
	return i && i->actual == TECLA_ZH && i->version >= 3 && i->han_count && i->pin_count && i->han_rows && i->pin ? i : 0;
}
/* Chinese code point -> its place in zh.han, or ~0. */
static inline u32 han_indice(const struct Idioma *I, u32 cp) {
	u32 lo = 0, hi = I->han_count;
	while (lo < hi) { u32 m = (lo + hi) / 2, v = I->han_cp[m]; if (v == cp) return m; if (v < cp) lo = m + 1; else hi = m; }
	return ~0u;
}
/* The bytes of the letter ending at pos: 3 for a Chinese character, 2 for a two-byte letter, else 1 (0 at the start). */
static inline u32 tecla_previa(const char *b, u32 pos) {
	if (!pos) return 0;
	if (pos >= 3 && (u8)b[pos - 3] == TECLA_HAN && (u8)b[pos - 2] >= 32 && (u8)b[pos - 1] >= 32) return 3;
	if (pos >= 2 && (u8)b[pos - 2] >= 1 && (u8)b[pos - 2] <= 8 && (u8)b[pos - 1] >= 32) return 2;
	return 1;
}
/* The Cyrillic letter (code point, lower case) ending at pos and whether it is a capital; 0 if it is not one. */
static inline u32 tecla_cir(const char *b, u32 pos, int *mayus) {
	if (tecla_previa(b, pos) != 2 || (u8)b[pos - 2] != 1) return 0;
	u32 i = (u8)b[pos - 1] - 32u;
	if (i >= 66) return 0;
	u32 cp = ru_cp(i);
	*mayus = cp < 0x430 && cp != 0x451;
	if (cp == 0x401) return 0x451;
	return cp < 0x430 ? cp + 0x20 : cp;
}
/* Takes `drop` bytes away before pos and puts `put` (0..2 bytes) there. */
static inline void tecla_cambia(char *b, u32 *len, u32 *pos, u32 drop, const u8 *put, u32 np) {
	u32 at = *pos - drop;
	for (u32 i = *pos; i <= *len; i++) b[i - drop] = b[i];
	*len -= drop;
	for (u32 i = *len + 1; i-- > at;) b[i + np] = b[i];
	for (u32 i = 0; i < np; i++) b[at + i] = (char)put[i];
	*len += np; *pos = at + np;
}
static inline int ru_vocal(u32 cp) { return cp == 0x430 || cp == 0x435 || cp == 0x451 || cp == 0x438 || cp == 0x43e || cp == 0x443 || cp == 0x44b || cp == 0x44d || cp == 0x44e || cp == 0x44f; }
/* ---- Chinese ---- */
static struct { u32 comp, page; } tecla_py;   /* letters of pinyin just before the cursor; page of nine shown */
static inline void tecla_nueva(void) { tecla_py.comp = 0; tecla_py.page = 0; }
/* The syllable of zh.pin named by the n letters at s: its {first, n}, or 0. */
static inline const u32 *pin_busca(const struct Idioma *I, const char *s, u32 n) {
	u32 lo = 0, hi = I->pin_count;
	while (lo < hi) {
		u32 m = (lo + hi) / 2; const char *name = (const char *)I->pin + m * 16; int d = 0;
		for (u32 i = 0; i < 8 && !d; i++) { u8 a = i < n ? (u8)s[i] : 0, c = (u8)name[i]; d = a != c ? (a < c ? -1 : 1) : 0; if (!a && !c) break; }
		if (!d) return (const u32 *)(name + 8);
		if (d < 0) hi = m; else lo = m + 1;
	}
	return 0;
}
/* The first syllable of the composition: the longest of its letters that is one; its length in *n, or 0. */
static inline const u32 *pin_silaba(const struct Idioma *I, const char *b, u32 pos, u32 *n) {
	u32 st = pos - tecla_py.comp, most = tecla_py.comp < 6 ? tecla_py.comp : 6;
	for (u32 l = most; l; l--) { const u32 *r = pin_busca(I, b + st, l); if (r) { *n = l; return r; } }
	*n = 0; return 0;
}
static inline const u16 *pin_cand(const struct Idioma *I) { return (const u16 *)(I->pin + I->pin_count * 16); }
/* Puts candidate d (0..8) of the page shown in place of the syllable; 0 if there is none. */
static inline int pin_elige(const struct Idioma *I, char *b, u32 *len, u32 *pos, u32 cap, u32 d) {
	u32 sl; const u32 *r = pin_silaba(I, b, *pos, &sl);
	u32 j = tecla_py.page * 9 + d;
	if (!r || j >= r[1] || *len + 3 >= cap) return 0;
	u32 h = pin_cand(I)[r[0] + j];
	u8 three[3] = {TECLA_HAN, (u8)(32 + h / 224), (u8)(32 + h % 224)};
	u32 at = *pos - tecla_py.comp + sl;
	tecla_cambia(b, len, &at, sl, three, 3);
	*pos = *pos - sl + 3; tecla_py.comp -= sl; tecla_py.page = 0;
	return 1;
}
/* The candidates to show while composing ("1你 2泥 3拟 ... >"), in the screen's bytes; 0 when there are none. */
static inline u32 tecla_candidatos(const struct Kapi *k, const char *b, u32 pos, char *o, u32 cap) {
	if (!tecla_py.comp || cap < 64) return 0;
	const struct Idioma *I = tecla_zh(k);
	if (!I) return 0;
	u32 sl, n = 0; const u32 *r = pin_silaba(I, b, pos, &sl);
	if (!r) return 0;
	if (tecla_py.page) { o[n++] = '<'; o[n++] = ' '; }
	for (u32 d = 0; d < 9 && n + 8 < cap; d++) {
		u32 j = tecla_py.page * 9 + d; if (j >= r[1]) break;
		u32 h = pin_cand(I)[r[0] + j];
		o[n++] = (char)('1' + d); o[n++] = (char)TECLA_HAN; o[n++] = (char)(32 + h / 224); o[n++] = (char)(32 + h % 224); o[n++] = ' ';
	}
	if ((tecla_py.page + 1) * 9 < r[1] && n + 2 < cap) o[n++] = '>';
	o[n] = 0;
	return n;
}
/* Enter while composing keeps the letters and ends it: 1 if it did (the caller does not send). */
static inline int tecla_intro(void) { if (!tecla_py.comp) return 0; tecla_nueva(); return 1; }
static inline int tecla_chino(const struct Idioma *I, char *b, u32 *len, u32 *pos, u32 cap, u8 c) {
	u8 one = c;
	if ((c >= 'a' && c <= 'z') && tecla_py.comp < 30) { tecla_cambia(b, len, pos, 0, &one, 1); tecla_py.comp++; tecla_py.page = 0; return 1; }
	if (tecla_py.comp) {
		if (c >= '1' && c <= '9') { pin_elige(I, b, len, pos, cap, c - '1'); return 1; }
		if (c == ' ') { if (pin_elige(I, b, len, pos, cap, 0)) return 1; tecla_nueva(); }
		else if (c == '-' || c == ',') { if (tecla_py.page) tecla_py.page--; return 1; }
		else if (c == '=' || c == '.') { u32 sl; const u32 *r = pin_silaba(I, b, *pos, &sl); if (r && (tecla_py.page + 1) * 9 < r[1]) tecla_py.page++; return 1; }
		else tecla_nueva();
	}
	tecla_cambia(b, len, pos, 0, &one, 1);
	return 1;
}
/* One letter of an 8x16 text, also a Chinese character (16 wide); *s moves past it (include/idioma.h). */
__attribute__((noinline, unused)) static u32 tecla_letra16(const struct Kapi *k, const char **s, u16 rows[16]) {
	const u8 *p = (const u8 *)*s;
	if (p[0] == TECLA_HAN && p[1] >= 32 && p[2] >= 32) {
		*s += 3;
		const struct Idioma *I = idioma_de(k);
		u32 i = (p[1] - 32u) * 224 + p[2] - 32u;
		if (I && I->version >= 3 && I->han_rows && i < I->han_count) { for (u32 r = 0; r < 16; r++) rows[r] = I->han_rows[i * 16 + r]; return 16; }
		const char *q = "?"; return idioma_letra16(k, &q, rows);
	}
	return idioma_letra16(k, s, rows);
}
__attribute__((noinline, unused)) static u32 tecla_ancho16(const struct Kapi *k, const char *s) { u32 w = 0; u16 r[16]; while (*s) w += tecla_letra16(k, &s, r); return w; }
/* ---- Any language ---- */
/* Writes key c (code page 437) at pos, in Cyrillic when Russian is chosen, by pinyin when Chinese is; 0 if there was
 * no room. Text ends in 0. */
static inline int tecla_escribe(const struct Kapi *k, char *b, u32 *len, u32 *pos, u32 cap, u8 c) {
	if (*len + 3 >= cap) return 0;
	u8 one = c;
	const struct Idioma *Z = tecla_zh(k);
	if (Z) return tecla_chino(Z, b, len, pos, cap, c);
	tecla_nueva();
	if (!tecla_ruso(k)) { tecla_cambia(b, len, pos, 0, &one, 1); return 1; }
	static const u16 L[26] = {0x430, 0x431, 0x446, 0x434, 0x435, 0x444, 0x433, 0x445, 0x438, 0x439, 0x43a, 0x43b, 0x43c,
	                          0x43d, 0x43e, 0x43f, 0x43a, 0x440, 0x441, 0x442, 0x443, 0x432, 0x448, 0x445, 0x44b, 0x437};
	u32 lc = c >= 'A' && c <= 'Z' ? c + 32u : c;
	int up = c >= 'A' && c <= 'Z', pm = 0;
	u32 prev = tecla_cir(b, *pos, &pm), cp = 0, drop = 0;
	/* A letter joined to the one before it takes its place and keeps its case. */
	if (lc == 'h') cp = prev == 0x441 ? 0x448 : prev == 0x446 ? 0x447 : prev == 0x437 ? 0x436 : prev == 0x43a ? 0x445 : 0;
	else if (prev == 0x439 || prev == 0x44b) cp = lc == 'a' ? 0x44f : lc == 'u' ? 0x44e : lc == 'o' ? 0x451 : lc == 'e' ? 0x435 : 0;
	else if (lc == '\'' && prev == 0x44c) cp = 0x44a;
	if (cp) {
		drop = 2; up = pm;
		/* ш + ч (s h c h) is щ. */
		if (cp == 0x447 && *pos >= 2) { int pm2 = 0; if (tecla_cir(b, *pos - 2, &pm2) == 0x448) { drop = 4; cp = 0x449; up = pm2; } }
	} else if (lc >= 'a' && lc <= 'z') {
		u8 before = *pos ? (u8)b[*pos - 1] : ' ';
		int word_start = !prev && (before == ' ' || before == '\n' || before == '(' || before == '"' || before == '-');
		cp = L[lc - 'a'];
		if (lc == 'e' && word_start) cp = 0x44d;
		if (lc == 'y' && (word_start || ru_vocal(prev))) cp = 0x439;
	} else if (lc == '\'') cp = 0x44c;
	else { tecla_cambia(b, len, pos, 0, &one, 1); return 1; }
	if (up) cp = cp == 0x451 ? 0x401 : cp - 0x20;
	u8 two[2] = {1, (u8)(32 + ru_indice(cp))};
	tecla_cambia(b, len, pos, drop, two, 2);
	return 1;
}
/* Backspace: the whole letter before pos (one letter of the composition while composing). */
static inline void tecla_borra(char *b, u32 *len, u32 *pos) {
	u32 d = tecla_py.comp ? 1 : tecla_previa(b, *pos);
	if (tecla_py.comp) { tecla_py.comp--; tecla_py.page = 0; }
	if (d && *pos >= d) { u8 z = 0; tecla_cambia(b, len, pos, d, &z, 0); }
}
/* The code point of the letter at *s typed in the language in use (Cyrillic, Chinese), moving past it; 0 if the byte
 * there starts none (then *s is not moved). For turning a typed line to UTF-8. */
static inline u32 tecla_cp(const struct Kapi *k, const char **s) {
	const u8 *p = (const u8 *)*s;
	if (p[0] == TECLA_HAN && p[1] >= 32 && p[2] >= 32) {
		*s += 3; const struct Idioma *I = idioma_de(k); u32 i = (p[1] - 32u) * 224 + p[2] - 32u;
		return I && I->version >= 3 && I->han_cp && i < I->han_count ? I->han_cp[i] : '?';
	}
	if (p[0] >= 1 && p[0] <= 8 && p[1] >= 32) { *s += 2; u32 i = (p[0] - 1u) * 224 + p[1] - 32u; return i < 66 && tecla_ruso(k) ? ru_cp(i) : '?'; }
	return 0;
}
/* The bytes that show code point cp in a window in the language in use (Cyrillic, Chinese); 0 if it has none. */
static inline u32 tecla_de_cp(const struct Kapi *k, u32 cp, u8 o[3]) {
	int ri = ru_indice(cp);
	if (ri >= 0 && tecla_ruso(k)) { o[0] = 1; o[1] = (u8)(32 + ri); return 2; }
	const struct Idioma *I = tecla_zh(k);
	if (I && cp >= 0x2E80) { u32 h = han_indice(I, cp); if (h != ~0u) { o[0] = TECLA_HAN; o[1] = (u8)(32 + h / 224); o[2] = (u8)(32 + h % 224); return 3; } }
	return 0;
}
#endif
