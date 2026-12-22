/* Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
 * Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
 * Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
 * Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE. */
/* El lector de libros en voz alta (2026-12-22). Programa portátil, como la agenda: lo de fuera llega por struct LbHost
 * (memoria, disco, la voz, la letra del sistema) y dibuja en una imagen 0x00RRGGBB.
 * Pantallas: la lista de libros del disco (con lo leído de cada uno) y el libro, que se lee en voz alta por trozos
 * (de la frase actual al final de su párrafo), con el trozo resaltado. Se recuerda por dónde iba cada libro
 * (Libros/marcas.txt). Teclas: Espacio/Intro leer o pausa; flechas frase y párrafo; RePág/AvPág diez párrafos;
 * Inicio/Fin; + y - la velocidad; V la voz; A el tamaño de letra; Esc a la lista. El ratón: los botones de abajo,
 * y un clic en el texto lee desde esa frase. */
#ifndef LIBRO_H
#define LIBRO_H
#include "formatos.h"
#ifndef GLYPH82_DEFINED
#define GLYPH82_DEFINED
struct Glyph82 { uint32_t offset; uint16_t w, h, advance; short dx, dy; };
#endif
struct LbHost {
	void *(*alloc)(uint64_t bytes);
	void (*free)(void *p, uint64_t bytes);
	int (*load)(const char *name, uint8_t **data, uint64_t *bytes);   /* alloc(bytes + 1) */
	int (*save)(const char *name, const char *data, uint64_t bytes);
	uint32_t (*list)(char (*names)[96], uint32_t most);              /* the books on the disk */
	int (*say)(const char *utf8);                                     /* 1 = it will be said */
	void (*hush)(void);
	int (*talking)(void);
	void (*voice)(int woman); int (*woman)(void);
	void (*speed)(uint32_t v); uint32_t (*get_speed)(void);           /* 100 normal; more = slower */
	void (*busy)(const char *what);
	void (*log)(void);                                                /* keep the record of times; may be 0 */
	void (*warm)(void);                                               /* get the voice ready; may be 0 */                                   /* "Abriendo..." while a book is read */
	const struct Glyph82 *glyph; const uint8_t *alpha;               /* [5][256] CP437, 14 18 24 32 44 px */
};
enum { LK_ARRIBA = 0x110001, LK_ABAJO, LK_IZQ, LK_DER, LK_REPAG, LK_AVPAG, LK_INICIO, LK_FIN };
static const struct LbHost *LH;
static void *lb_alloc(lb_u64 n) { return LH->alloc(n); }
static void lb_free(void *p, lb_u64 n) { if (p) LH->free(p, n); }

/* ---- Lo pequeño ---- */
static int lb_len(const char *s) { int n = 0; while (s[n]) n++; return n; }
static void lb_scpy(char *d, const char *s, int cap) { int i = 0; while (s[i] && i < cap - 1) { d[i] = s[i]; i++; } d[i] = 0; }
static void lb_scat(char *d, const char *s, int cap) { int n = lb_len(d); lb_scpy(d + n, s, cap - n); }
static void lb_snum(char *d, lb_u64 v, int cap) { char t[24]; int k = 0; do { t[k++] = (char)('0' + v % 10); v /= 10; } while (v); char o[24]; int j = 0; while (k) o[j++] = t[--k]; o[j] = 0; lb_scat(d, o, cap); }
static int lb_seq(const char *a, const char *b) { while (*a && *a == *b) { a++; b++; } return *a == *b; }
static const char *lb_base(const char *n) { const char *b = n; for (; *n; n++) if (*n == '/') b = n + 1; return b; }
/* UTF-8 to the system font (code page 437) */
static int lb_cp437(const char **s) {
	const lb_u8 *p = (const lb_u8 *)*s; lb_u32 c = p[0];
	if (c < 0x80) { (*s)++; return (int)c; }
	if ((c & 0xe0) == 0xc0 && p[1]) { c = (c & 31) << 6 | (p[1] & 63); *s += 2; }
	else if ((c & 0xf0) == 0xe0 && p[1] && p[2]) { c = (c & 15) << 12 | (lb_u32)(p[1] & 63) << 6 | (p[2] & 63); *s += 3; }
	else if ((c & 0xf8) == 0xf0 && p[1] && p[2] && p[3]) { *s += 4; return '?'; }
	else { (*s)++; return '?'; }
	switch (c) {
	case 0xe1: return 0xa0; case 0xe9: return 0x82; case 0xed: return 0xa1; case 0xf3: return 0xa2; case 0xfa: return 0xa3;
	case 0xf1: return 0xa4; case 0xd1: return 0xa5; case 0xfc: return 0x81; case 0xdc: return 0x9a; case 0xbf: return 0xa8; case 0xa1: return 0xad;
	case 0xc9: return 0x90; case 0xe0: return 0x85; case 0xe8: return 0x8a; case 0xe7: return 0x87; case 0xc7: return 0x80; case 0xe4: return 0x84;
	case 0xf6: return 0x94; case 0xe2: return 0x83; case 0xea: return 0x88; case 0xee: return 0x8c; case 0xf4: return 0x93; case 0xfb: return 0x96;
	case 0xef: return 0x8b; case 0xeb: return 0x89; case 0xf2: return 0x95; case 0xf9: return 0x97; case 0xec: return 0x8d; case 0xc4: return 0x8e; case 0xd6: return 0x99;
	case 0xc1: return 'A'; case 0xcd: return 'I'; case 0xd3: return 'O'; case 0xda: return 'U'; case 0xc0: return 'A'; case 0xc8: return 'E';
	case 0xba: return 0xa7; case 0xaa: return 0xa6; case 0xab: return 0xae; case 0xbb: return 0xaf; case 0xb7: return 0xfa; case 0xb0: return 0xf8; case 0xdf: return 0xe1;
	case 0x2013: case 0x2014: case 0x2212: return '-'; case 0x2018: case 0x2019: case 0x201a: return '\''; case 0x201c: case 0x201d: case 0x201e: return '"';
	case 0x2026: return 0xfa; case 0x2022: return 0xf9; case 0x20ac: return 'E'; case 0xe6: return 0x91; case 0xc6: return 0x92; case 0xe5: return 0x86; case 0xc5: return 0x8f;
	}
	return '?';
}
static int lb_utf8_len(lb_u8 c) { return c < 0x80 ? 1 : (c & 0xe0) == 0xc0 ? 2 : (c & 0xf0) == 0xe0 ? 3 : (c & 0xf8) == 0xf0 ? 4 : 1; }

/* ---- El libro abierto ---- */
static char *TX; static lb_u64 TN, TCAP; static char NAME[96];
static lb_u64 cur, ce, view;          /* the piece being read [cur, ce), and the first paragraph on screen */
static int playing, said, tsize = 2;
static char msg[160];

/* Abbreviations that do not end a sentence. */
static const char *const ABBR[] = {"sr","sra","srta","sres","dr","dra","d","dna","ud","uds","vd","vds","etc","pag","pags","num","cap","vol","fig","ej","av","avda",
	"prof","lic","ing","arq","mr","mrs","ms","st","vs","aprox","tel","art","op","cit","ibid","p","pp","ss","sig","gral","excmo","ilmo","sto","sta","no",0};
static int lb_abbr(lb_u64 dot) {
	lb_u64 s = dot; while (s && ((TX[s - 1] >= 'a' && TX[s - 1] <= 'z') || (TX[s - 1] >= 'A' && TX[s - 1] <= 'Z') || (lb_u8)TX[s - 1] >= 0x80)) s--;
	lb_u64 l = dot - s; if (!l || l > 6) return 0;
	if (l == 1 && TX[s] >= 'A' && TX[s] <= 'Z') return 1;   /* an initial: J. R. R. Tolkien */
	char w[8]; int k = 0; for (lb_u64 j = s; j < dot && k < 7; j++) { lb_u8 c = (lb_u8)TX[j]; if (c >= 0x80) { if (c == 0xc3 && j + 1 < dot) { lb_u8 d = (lb_u8)TX[++j]; c = d == 0xb1 ? 'n' : d == 0xa1 ? 'a' : d == 0xba ? 'u' : d == 0xa9 ? 'e' : d == 0xad ? 'i' : d == 0xb3 ? 'o' : '?'; } else c = '?'; } w[k++] = (char)lb_lower(c); }
	w[k] = 0; for (int a = 0; ABBR[a]; a++) if (lb_seq(w, ABBR[a])) return 1;
	return 0;
}
static int lb_closing(lb_u64 i) {   /* a closing quote or bracket at i: its bytes */
	lb_u8 c = (lb_u8)TX[i]; if (c == '"' || c == '\'' || c == ')' || c == ']') return 1;
	if (c == 0xc2 && i + 1 < TN && (lb_u8)TX[i + 1] == 0xbb) return 2;   /* » */
	if (c == 0xe2 && i + 2 < TN && (lb_u8)TX[i + 1] == 0x80 && ((lb_u8)TX[i + 2] == 0x9d || (lb_u8)TX[i + 2] == 0x99)) return 3;   /* ” ’ */
	return 0;
}
/* Where the sentence that starts at s ends (past its mark and closing quotes, before the space). */
static lb_u64 lb_sent_end(lb_u64 s) {
	lb_u64 i = s;
	while (i < TN) {
		lb_u8 c = (lb_u8)TX[i];
		if (c == '\n') return i;
		int mark = c == '.' || c == '?' || c == '!' ? 1 : (c == 0xe2 && i + 2 < TN && (lb_u8)TX[i + 1] == 0x80 && (lb_u8)TX[i + 2] == 0xa6) ? 3 : 0;
		if (mark) {
			lb_u64 j = i + (lb_u64)mark; while (j < TN && (TX[j] == '.' || TX[j] == '?' || TX[j] == '!')) j++;
			int q; while (j < TN && (q = lb_closing(j))) j += (lb_u64)q;
			if ((j >= TN || TX[j] == ' ' || TX[j] == '\n') && !(c == '.' && mark == 1 && j == i + 1 && lb_abbr(i))) return j;
			i = j; continue;
		}
		if (i - s > 700 && c == ' ') return i;   /* very long: cut at a space */
		i += (lb_u64)lb_utf8_len(c);
	}
	return TN;
}
static lb_u64 lb_skip(lb_u64 i) { while (i < TN && (TX[i] == ' ' || TX[i] == '\n')) i++; return i; }
static lb_u64 lb_par_start(lb_u64 i) { while (i && TX[i - 1] != '\n') i--; return i; }
static lb_u64 lb_par_end(lb_u64 i) { while (i < TN && TX[i] != '\n') i++; return i; }
static lb_u64 lb_next_par(lb_u64 i) { i = lb_par_end(i); return i < TN ? i + 1 : TN; }
static lb_u64 lb_prev_par(lb_u64 i) { i = lb_par_start(i); return i ? lb_par_start(i - 1) : 0; }
static lb_u64 lb_next_sent(lb_u64 i) { lb_u64 e = lb_sent_end(i); return lb_skip(e); }
static lb_u64 lb_prev_sent(lb_u64 i) {
	lb_u64 p = lb_par_start(i);
	if (p == i) { if (!i) return 0; p = lb_par_start(i - 1); }
	lb_u64 last = p; for (lb_u64 s = p; s < i && s < TN;) { last = s; lb_u64 n = lb_next_sent(s); if (n <= s) break; s = n; }
	return last;
}
static lb_u64 lb_sent_at(lb_u64 x) { lb_u64 s = lb_par_start(x); for (;;) { lb_u64 n = lb_next_sent(s); if (n > x || n <= s || n >= TN || TX[n - 1] == '\n') return s; s = n; } }
/* The piece to say: from cur, whole sentences to the end of the paragraph, 1500 bytes at most. */
static lb_u64 lb_piece_end(lb_u64 s) {
	lb_u64 pe = lb_par_end(s), e = lb_sent_end(s);
	while (e < pe) { lb_u64 n = lb_sent_end(lb_skip(e)); if (n > pe || n - s > 1500) break; e = n; }
	return e > s ? e : pe;
}

/* ---- Marcas: por dónde va cada libro ---- */
#define LB_MARKS "Libros/marcas.txt"
#define LB_NMARK 400
static struct { char name[96]; lb_u64 pos, len; } MK[LB_NMARK]; static int NMK;
static void lb_marks_load(void) {
	NMK = 0; lb_u8 *d; lb_u64 n; if (!LH->load(LB_MARKS, &d, &n)) return;
	for (lb_u64 i = 0; i < n && NMK < LB_NMARK;) {
		lb_u64 e = i; while (e < n && d[e] != '\n') e++;
		lb_u64 t1 = i; while (t1 < e && d[t1] != '\t') t1++;
		if (t1 < e && t1 - i < 95) { lb_cpy(MK[NMK].name, d + i, t1 - i); MK[NMK].name[t1 - i] = 0; lb_u64 v = 0, w = 0, j = t1 + 1; while (j < e && d[j] >= '0' && d[j] <= '9') v = v * 10 + (d[j++] - '0'); if (j < e) j++; while (j < e && d[j] >= '0' && d[j] <= '9') w = w * 10 + (d[j++] - '0'); MK[NMK].pos = v; MK[NMK].len = w; NMK++; }
		i = e + 1;
	}
	LH->free(d, n + 1);
}
static int lb_mark_find(const char *name) { for (int k = 0; k < NMK; k++) if (lb_seq(MK[k].name, name)) return k; return -1; }
static void lb_marks_save(void) {
	if (!TX || !NAME[0]) return;
	int k = lb_mark_find(NAME);
	if (k < 0) { if (NMK == LB_NMARK) { for (int j = 1; j < NMK; j++) MK[j - 1] = MK[j]; NMK--; } k = NMK++; lb_scpy(MK[k].name, NAME, 96); }
	MK[k].pos = cur; MK[k].len = TN;
	static char b[LB_NMARK * 130]; b[0] = 0;
	for (int j = 0; j < NMK; j++) { lb_scat(b, MK[j].name, sizeof b); lb_scat(b, "\t", sizeof b); lb_snum(b, MK[j].pos, sizeof b); lb_scat(b, "\t", sizeof b); lb_snum(b, MK[j].len, sizeof b); lb_scat(b, "\n", sizeof b); }
	LH->save(LB_MARKS, b, (lb_u64)lb_len(b));
}

/* ---- La voz ---- */
static void lb_speak(void) {
	cur = lb_skip(cur); if (cur >= TN) { playing = 0; lb_scpy(msg, "Fin del libro.", sizeof msg); return; }
	ce = lb_piece_end(cur);
	static char b[1700]; lb_u64 n = ce - cur; if (n > sizeof b - 1) n = sizeof b - 1;
	lb_cpy(b, TX + cur, n); b[n] = 0;
	said = LH->say(b);
	if (!said) { playing = 0; lb_scpy(msg, "No hay voz: hace falta VOZ.MOD y el sonido.", sizeof msg); }
}
static void lb_stop(void) { if (playing) { LH->hush(); playing = 0; } said = 0; }
static void lb_go(lb_u64 to) { int was = playing; lb_stop(); cur = to < TN ? to : TN; ce = cur; if (was) { playing = 1; lb_speak(); } else ce = lb_piece_end(lb_skip(cur)); }

/* ---- Dibujo ---- */
static lb_u32 *PX; static int W, H;
static lb_u32 lb_mix(lb_u32 a, lb_u32 b, lb_u32 t) { lb_u32 r = ((a >> 16 & 255) * (255 - t) + (b >> 16 & 255) * t) / 255, g = ((a >> 8 & 255) * (255 - t) + (b >> 8 & 255) * t) / 255, l = ((a & 255) * (255 - t) + (b & 255) * t) / 255; return r << 16 | g << 8 | l; }
static void lb_pt(int x, int y, lb_u32 c, lb_u32 a) { if (x >= 0 && y >= 0 && x < W && y < H) PX[y * W + x] = a >= 255 ? c : lb_mix(PX[y * W + x], c, a); }
static void lb_rect(int x0, int y0, int x1, int y1, lb_u32 c) { if (x0 < 0) x0 = 0; if (y0 < 0) y0 = 0; if (x1 > W) x1 = W; if (y1 > H) y1 = H; for (int y = y0; y < y1; y++) for (int x = x0; x < x1; x++) PX[y * W + x] = c; }
static int lb_lh(int f) { static const int a[5] = {14, 18, 24, 32, 44}; return a[f]; }
static int lb_glyph(int x, int y, int ch, int f, lb_u32 c) {
	const struct Glyph82 *g = &LH->glyph[f * 256 + ch];
	for (int j = 0; j < g->h; j++) for (int i = 0; i < g->w; i++) { int n = j * g->w + i; lb_u8 a = LH->alpha[g->offset + n / 2]; a = (n & 1) ? a & 15 : a >> 4; if (a) lb_pt(x + g->dx + i, y + g->dy + j, c, a * 17u); }
	return g->advance;
}
static int lb_adv(int ch, int f) { return LH->glyph[f * 256 + ch].advance; }
static int lb_text(int x, int y, const char *s, int f, lb_u32 c, int maxw) {
	int x0 = x; while (*s) { int ch = lb_cp437(&s); if (maxw > 0 && x - x0 + lb_adv(ch, f) > maxw) break; x += lb_glyph(x, y, ch, f, c); } return x - x0;
}
static int lb_text_w(const char *s, int f) { int w = 0; while (*s) w += lb_adv(lb_cp437(&s), f); return w; }
#define C_FONDO 0xf4efe4u
#define C_TEXTO 0x262626u
#define C_SUAVE 0x7a7266u
#define C_BARRA 0x334155u
#define C_LEE 0xfde68au
#define C_SEL 0xdbeafeu
static int lb_bar(void) { return lb_lh(1) + 14; }
/* The buttons along the bottom. */
static const char *const BTN[] = {"Leer / Pausa", "< Frase", "Frase >", "M\xc3\xa1s lento", "M\xc3\xa1s r\xc3\xa1pido", "Voz", "Letra", "Libros", 0};
static int btn_x[9], btn_w[9];
static void lb_buttons(void) {
	int h = lb_bar() + 8, y = H - h; lb_rect(0, y, W, H, 0xe7e0d2); int x = 12;
	for (int i = 0; BTN[i]; i++) { int w = lb_text_w(BTN[i], 1) + 24; btn_x[i] = x; btn_w[i] = w; lb_rect(x, y + 4, x + w, H - 4, C_BARRA); lb_text(x + 12, y + 4 + (h - 8 - lb_lh(1)) / 2, BTN[i], 1, 0xffffff, 0); x += w + 8; }
	btn_x[8] = 0;
}
static int lb_button_at(int px, int py) { if (py < H - lb_bar() - 8) return -1; for (int i = 0; BTN[i]; i++) if (px >= btn_x[i] && px < btn_x[i] + btn_w[i]) return i; return -1; }
static void lb_title(const char *t) {
	int h = lb_bar(); lb_rect(0, 0, W, h, C_BARRA); lb_text(14, (h - lb_lh(1)) / 2, t, 1, 0xffffff, W - 160);
}
/* Lines on screen: where each starts in the text (for the clicks). */
#define LB_ROWS 200
static lb_u64 row_at[LB_ROWS]; static int row_y[LB_ROWS], nrows;
static int lb_page(int draw, lb_u64 *last) {   /* lays out from view; returns 1 if [cur, ce) fits */
	int f = tsize, lh = lb_lh(f) + lb_lh(f) / 3, x0 = W / 12, x1 = W - W / 12, top = lb_bar() + 24, bottom = H - lb_bar() - 8 - lb_lh(1) - 18;
	int y = top; lb_u64 i = view; int fits = 0; nrows = 0;
	while (i < TN && y + lh <= bottom) {
		/* one line: as many words as fit */
		lb_u64 s = i, e = i, sp = 0; int w = 0;
		while (e < TN && TX[e] != '\n') { const char *q = TX + e; int ch = lb_cp437(&q); int a = lb_adv(ch, f); if (w + a > x1 - x0) break; w += a; e = (lb_u64)(q - TX); if (TX[e - 1] == ' ') sp = e; }
		if (e < TN && TX[e] != '\n' && sp > s) e = sp;
		if (nrows < LB_ROWS) { row_at[nrows] = s; row_y[nrows] = y; nrows++; }
		if (draw) {
			int x = x0;
			for (lb_u64 k = s; k < e;) { const char *q = TX + k; int ch = lb_cp437(&q); lb_u64 nk = (lb_u64)(q - TX); int a = lb_adv(ch, f);
				int on = k >= lb_skip(cur) && k < ce; if (on) lb_rect(x, y - 2, x + a, y + lb_lh(f) + 2, C_LEE);
				lb_glyph(x, y, ch, f, C_TEXTO); x += a; k = nk; }
		}
		if (e > lb_skip(cur) || e >= TN) { if (ce <= e || e >= TN) fits = 1; }
		y += lh; i = e;
		if (i < TN && TX[i] == '\n') { i++; y += lh / 2; } else while (i < TN && TX[i] == ' ') i++;
	}
	if (last) *last = i;
	return fits && lb_skip(cur) >= view;
}
static void lb_status(void) {
	int y = H - lb_bar() - 8 - lb_lh(1) - 12; lb_rect(0, y - 4, W, H - lb_bar() - 8, C_FONDO);
	char s[200]; s[0] = 0;
	lb_scat(s, playing ? "Leyendo" : "En pausa", sizeof s); lb_scat(s, "   ", sizeof s);
	lb_snum(s, TN ? cur * 100 / TN : 0, sizeof s); lb_scat(s, " % le\xc3\xad" "do   Voz: ", sizeof s); lb_scat(s, LH->woman() ? "mujer" : "hombre", sizeof s);
	lb_u32 v = LH->get_speed(); lb_scat(s, "   Velocidad: ", sizeof s); lb_scat(s, v >= 150 ? "muy lenta" : v > 110 ? "lenta" : v >= 90 ? "normal" : v >= 70 ? "r\xc3\xa1pida" : "muy r\xc3\xa1pida", sizeof s);
	if (msg[0]) { lb_scat(s, "   ", sizeof s); lb_scat(s, msg, sizeof s); }
	lb_text(W / 12, y, s, 1, C_SUAVE, W - W / 6);
}
static void lb_draw_book(void) {
	lb_rect(0, 0, W, H, C_FONDO);
	char t[140]; t[0] = 0; lb_scat(t, "Lector de libros  -  ", sizeof t); lb_scat(t, lb_base(NAME), sizeof t); lb_title(t);
	/* the piece being read always on screen: if not, its paragraph goes to the top */
	if (!lb_page(0, 0)) { view = lb_par_start(lb_skip(cur)); if (!lb_page(0, 0)) view = lb_skip(cur); }
	lb_page(1, 0); lb_status(); lb_buttons();
}

/* ---- La lista de libros ---- */
#define LB_BOOKS 2000
static char (*BK)[96]; static lb_u32 NBK, bsel, btop; static int in_book;
static void lb_books(void) {
	if (!BK) BK = LH->alloc(sizeof(char[96]) * LB_BOOKS); if (!BK) { NBK = 0; return; }
	NBK = LH->list(BK, LB_BOOKS);
	for (lb_u32 i = 1; i < NBK; i++) for (lb_u32 j = i; j > 0; j--) {   /* by name, without the folder */
		const char *a = lb_base(BK[j - 1]), *b = lb_base(BK[j]); int k = 0; while (a[k] && lb_lower((lb_u8)a[k]) == lb_lower((lb_u8)b[k])) k++;
		if (lb_lower((lb_u8)a[k]) <= lb_lower((lb_u8)b[k])) break;
		char t[96]; lb_cpy(t, BK[j], 96); lb_cpy(BK[j], BK[j - 1], 96); lb_cpy(BK[j - 1], t, 96);
	}
	if (bsel >= NBK) bsel = 0;
}
static int lb_list_rows(void) { return (H - lb_bar() * 2 - 80) / (lb_lh(2) + 12); }
static void lb_draw_list(void) {
	lb_rect(0, 0, W, H, C_FONDO); lb_title("Lector de libros  -  elige un libro (flechas e Intro, o un clic)");
	int y = lb_bar() + 20, rh = lb_lh(2) + 12, rows = lb_list_rows(), x0 = W / 12;
	if (!NBK) { lb_text(x0, y, "No hay libros en el disco. Ponlos en la carpeta Libros (TXT, EPUB, PDF, DOCX, ODT, RTF, HTML, FB2, MOBI, AZW3, DOC...).", 1, C_SUAVE, W - 2 * x0); }
	if (bsel < btop) btop = bsel; if (rows > 0 && bsel >= btop + (lb_u32)rows) btop = bsel - (lb_u32)rows + 1;
	for (int r = 0; r < rows && btop + (lb_u32)r < NBK; r++) {
		lb_u32 i = btop + (lb_u32)r; if (i == bsel) lb_rect(x0 - 10, y - 4, W - x0 + 10, y + rh - 8, C_SEL);
		lb_text(x0, y, lb_base(BK[i]), 2, C_TEXTO, W * 6 / 10);
		char d[120]; d[0] = 0; int k = lb_mark_find(BK[i]);
		if (k >= 0 && MK[k].len) { lb_snum(d, MK[k].pos * 100 / MK[k].len, sizeof d); lb_scat(d, " % le\xc3\xad" "do   ", sizeof d); }
		const char *b = lb_base(BK[i]); if (b != BK[i]) { char f[96]; int l = (int)(b - BK[i]); lb_cpy(f, BK[i], (lb_u64)l); f[l] = 0; lb_scat(d, f, sizeof d); }
		lb_text(W * 7 / 10, y + (lb_lh(2) - lb_lh(1)), d, 1, C_SUAVE, W * 3 / 10 - x0);
		y += rh;
	}
	if (msg[0]) lb_text(x0, H - lb_bar() - 10, msg, 1, 0xb91c1c, W - 2 * x0);
	lb_rect(0, H - lb_bar(), W, H, C_BARRA); lb_text(14, H - lb_bar() + (lb_bar() - lb_lh(1)) / 2, "Intro abre   Esc sale   Los libros se buscan en todo el disco", 1, 0xffffff, 0);
}
static void lb_close_book(void) { lb_stop(); lb_marks_save(); if (LH->log) LH->log(); if (TX) LH->free(TX, TCAP); TX = 0; TN = TCAP = 0; in_book = 0; NAME[0] = 0; }
static void lb_open(lb_u32 i) {
	if (i >= NBK) return;
	LH->busy("Abriendo el libro...");
	lb_u8 *d; lb_u64 n; msg[0] = 0;
	if (!LH->load(BK[i], &d, &n)) { lb_scpy(msg, "No se ha podido leer el archivo.", sizeof msg); return; }
	struct LbOut t; lb_set(&t, 0, sizeof t); char err[128];
	int ok = lb_extract(BK[i], d, n, &t, err); LH->free(d, n + 1);
	if (!ok) { if (t.o) LH->free(t.o, t.cap); lb_scpy(msg, err[0] ? err : "No se ha podido abrir.", sizeof msg); return; }
	TX = t.o; TN = t.n; TCAP = t.cap; lb_scpy(NAME, BK[i], 96); in_book = 1; playing = 0; said = 0;
	int k = lb_mark_find(NAME); cur = k >= 0 && MK[k].len == TN && MK[k].pos < TN ? MK[k].pos : 0;
	view = lb_par_start(cur); ce = lb_piece_end(lb_skip(cur));
	lb_scpy(msg, k >= 0 && cur ? "Sigue donde lo dejaste. Espacio para leer." : "Espacio para leer.", sizeof msg);
}

/* ---- Lo que llama el anfitrión ---- */
/* The voice is made ready (its model read from the disk) while a book is chosen: the first words come at once. */
static void lb_init(const struct LbHost *h, lb_u32 *px, int w, int hh) { LH = h; PX = px; W = w; H = hh; tsize = w >= 1600 ? 3 : 2; lb_marks_load(); lb_books(); if (LH->warm) LH->warm(); }
static void lb_draw(void) { if (in_book) lb_draw_book(); else lb_draw_list(); }
static void lb_action(int b) {
	if (b == 0) { if (playing) { lb_stop(); lb_marks_save(); msg[0] = 0; } else { playing = 1; msg[0] = 0; lb_speak(); } }
	else if (b == 1) lb_go(lb_prev_sent(lb_skip(cur)));
	else if (b == 2) lb_go(lb_next_sent(lb_skip(cur)));
	else if (b == 3 || b == 4) { lb_u32 v = LH->get_speed(); v = b == 3 ? (v < 200 ? v + 10 : v) : (v > 50 ? v - 10 : v); LH->speed(v); if (playing) lb_go(lb_skip(cur)); }
	else if (b == 5) { LH->voice(!LH->woman()); if (playing) lb_go(lb_skip(cur)); }
	else if (b == 6) tsize = tsize >= 4 ? 1 : tsize + 1;
	else if (b == 7) lb_close_book();
}
/* A key; 1 = close the program. */
static int lb_key(int k) {
	if (!in_book) {
		if (k == 27) return 1;
		if (k == LK_ARRIBA && bsel) bsel--; else if (k == LK_ABAJO && bsel + 1 < NBK) bsel++;
		else if (k == LK_REPAG) bsel = bsel > 10 ? bsel - 10 : 0; else if (k == LK_AVPAG) bsel = bsel + 10 < NBK ? bsel + 10 : (NBK ? NBK - 1 : 0);
		else if (k == LK_INICIO) bsel = 0; else if (k == LK_FIN) bsel = NBK ? NBK - 1 : 0;
		else if (k == 13 || k == ' ') lb_open(bsel);
		return 0;
	}
	msg[0] = 0;
	if (k == 27) { lb_close_book(); return 0; }
	if (k == ' ' || k == 13) lb_action(0);
	else if (k == LK_IZQ) lb_action(1); else if (k == LK_DER) lb_action(2);
	else if (k == LK_ARRIBA) lb_go(lb_prev_par(lb_skip(cur))); else if (k == LK_ABAJO) lb_go(lb_next_par(lb_skip(cur)));
	else if (k == LK_REPAG) { lb_u64 p = lb_skip(cur); for (int r = 0; r < 10; r++) p = lb_prev_par(p); lb_go(p); }
	else if (k == LK_AVPAG) { lb_u64 p = lb_skip(cur); for (int r = 0; r < 10 && p < TN; r++) p = lb_next_par(p); lb_go(p); }
	else if (k == LK_INICIO) lb_go(0); else if (k == LK_FIN) lb_go(lb_par_start(TN ? TN - 1 : 0));
	else if (k == '-') lb_action(3); else if (k == '+') lb_action(4);
	else if (k == 'v' || k == 'V') lb_action(5); else if (k == 'a' || k == 'A') lb_action(6);
	return 0;
}
static void lb_click(int x, int y) {
	if (!in_book) { int rh = lb_lh(2) + 12, r = (y - lb_bar() - 20 + 4) / rh; if (y >= lb_bar() + 16 && r >= 0 && btop + (lb_u32)r < NBK) { if (bsel == btop + (lb_u32)r) lb_open(bsel); else bsel = btop + (lb_u32)r; } return; }
	int b = lb_button_at(x, y); if (b >= 0) { lb_action(b); return; }
	for (int r = nrows - 1; r >= 0; r--) if (y >= row_y[r] - 4) { lb_u64 s = row_at[r]; int f = tsize, xx = W / 12;
		while (s < TN && TX[s] != '\n') { const char *q = TX + s; int a = lb_adv(lb_cp437(&q), f); if (xx + a > x) break; xx += a; s = (lb_u64)(q - TX); }
		int was = playing; lb_go(lb_sent_at(s)); if (!was) { playing = 1; lb_speak(); } return; }
}
/* Every few tenths of a second: when the piece was said, the next one. 1 = draw again. */
static int lb_tick(void) {
	if (!in_book || !playing) return 0;
	if (LH->talking()) return 0;
	cur = ce; lb_speak();
	static int n; if (++n % 8 == 0) { lb_marks_save(); if (LH->log) LH->log(); }
	return 1;
}
static void lb_quit(void) { if (in_book) lb_close_book(); if (BK) { LH->free(BK, sizeof(char[96]) * LB_BOOKS); BK = 0; } }
#endif
