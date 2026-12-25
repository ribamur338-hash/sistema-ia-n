/* Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
 * Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
 * Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
 * Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE. */
/* INTERFAZ.MOD: the look of Sistema IA Ñ on nucleo2 (user, 2026-11-14: "la apariencia de system ai como modulo",
 * "el nucleo llama al interface y aparece Sistema IA Ñ"). Started by the pack's ARRANQUE list.
 * It is the old kernel's Inicio page (frame/src/ui82_render.h) moved out of the kernel: the same artwork,
 * fonts and layout (web5/frame/src/ui82_assets.h, used as it is), drawn in a picture in RAM and copied to the
 * screen. Keys come through the link table. Esc goes to the console.
 * The AI is IA.MOD (include/ia.h): this page asks it and shows its news. Voice is not here yet. */
#include "../../include/kapi.h"
__attribute__((used)) const char mod_ayuda[] = "La pantalla de Sistema IA Ñ (Inicio y lamas); F1 desde la consola";
#include "../../include/raton.h"
typedef short int16_t;
typedef int int32_t;
/* The font is the asset's with the letters of the other languages added (fuente82.h, nucleo2/idiomas/fuente.py). */
#define font82_sizes font82_sizes_asset
#define font82_glyph font82_glyph_asset
#define font82_alpha font82_alpha_asset
#include "../../../web5/frame/src/ui82_assets.h"
#undef font82_sizes
#undef font82_glyph
#undef font82_alpha
#include "fuente82.h"
#define GLYPH82_DEFINED
#include "../../include/fuentes.h"
#include "../../include/teclas.h"
#include "../../include/ia.h"
#include "../../include/teclado.h"   /* Russian typed in Cyrillic in the box (user, 2026-12-09) */
#include "../../include/acceso.h"    /* the voice mode (2026-12-21) */
#include "../../include/volumen.h"   /* the volume, in the footer (2026-12-24) */
#include "../../include/bateria.h"   /* the laptop's battery (2026-12-22) */
#include "../../include/paquete.h"
static struct Fuentes fuentes = {FUENTES_MAGIC, 5, &font82_glyph[0][0], font82_alpha, font82_sizes, 0, 0, 0, 0};

void *memset(void *d, int c, unsigned long n) { u8 *p = d; while (n--) *p++ = (u8)c; return d; }
void *memcpy(void *d, const void *s, unsigned long n) { u8 *p = d; const u8 *q = s; while (n--) *p++ = *q++; return d; }

static u32 W, H, PITCH;          /* screen, pitch in bytes */
static volatile u8 *FB;
static u32 *BB;                  /* the picture in RAM, W*H */
static char input[128];
static u32 len, caret;
static const char *status_text = "Listo para ayudarte";
static u8 clock_now[6], clock_drawn[6];

/* Layout of the old Inicio: a 1536-wide design scaled to the screen, centred in height. */
static u32 x82(u32 x) { return x * W / 1536; }
static u32 vh82(void) { return W * 2 / 3; }
static u32 margin82(void) { return H > vh82() ? (H - vh82()) / 2 : 0; }
static u32 y82(u32 y) { return margin82() + y * W / 1536; }

static u32 mix82(u32 a, u32 b, u32 alpha) {
	u32 r = (((a >> 16) & 255) * (255 - alpha) + ((b >> 16) & 255) * alpha) / 255;
	u32 g = (((a >> 8) & 255) * (255 - alpha) + ((b >> 8) & 255) * alpha) / 255;
	u32 bl = ((a & 255) * (255 - alpha) + (b & 255) * alpha) / 255;
	return (r << 16) | (g << 8) | bl;
}
static u32 sample82(u32 x, u32 y) {
	u32 bit = (y * BG82_W + x) * 6, byte = bit >> 3, n = ((u32)bg82_index[byte] | ((u32)bg82_index[byte + 1] << 8)) >> (bit & 7);
	return bg82_palette[((y >> 5) * 24 + (x >> 5)) * 64 + (n & 63)];
}
static u32 bg82(u32 x, u32 y) {
	u32 m = margin82(), h = vh82();
	y = y <= m ? 0 : y - m;
	if (y >= h) y = h - 1;
	u32 sx = x * (BG82_W - 1) * 256 / (W - 1), sy = y * (BG82_H - 1) * 256 / (h - 1), ix = sx >> 8, iy = sy >> 8;
	u32 nx = ix + 1 < BG82_W ? ix + 1 : ix, ny = iy + 1 < BG82_H ? iy + 1 : iy;
	return mix82(mix82(sample82(ix, iy), sample82(nx, iy), sx & 255), mix82(sample82(ix, ny), sample82(nx, ny), sx & 255), sy & 255);
}
static void put82(int32_t x, int32_t y, u32 rgb) { if (x >= 0 && y >= 0 && (u32)x < W && (u32)y < H) BB[(u32)y * W + (u32)x] = rgb; }
static void alpha82(int32_t x, int32_t y, u32 color, u32 a) { if (x >= 0 && y >= 0 && (u32)x < W && (u32)y < H) BB[(u32)y * W + (u32)x] = mix82(BB[(u32)y * W + (u32)x], color, a); }
static void restore82(u32 x, u32 y, u32 w, u32 h) {
	if (x >= W || y >= H) return;
	if (w > W - x) w = W - x;
	if (h > H - y) h = H - y;
	for (u32 j = y; j < y + h; j++) for (u32 i = x; i < x + w; i++) BB[j * W + i] = bg82(i, j);
}
/* Strings here are CP437, the fonts' own order (the old code81 turned UTF-8 into it). */
static u32 width82(const char *s, u32 f) { u32 w = 0; const u8 *al; while (*s) w += fuente_letra(&fuentes, f, &s, &al)->advance; return w; }
static void glyph82g(int32_t x, int32_t y, const struct Glyph82 *g, const u8 *al, u32 color) {
	for (u32 j = 0; j < g->h; j++) for (u32 i = 0; i < g->w; i++) {
		u32 n = j * g->w + i; u8 a = al[g->offset + n / 2]; a = (n & 1) ? a & 15 : a >> 4;
		if (a) alpha82(x + g->dx + (int32_t)i, y + g->dy + (int32_t)j, color, a * 17u);
	}
}
/* The language (idioma.c, user 2026-12-05): every text of this page goes through it on its way to the screen. */
void idioma_inicio(const struct Kapi *k, struct Fuentes *fu);
void idioma_fin(void);
u32 idioma_actual(void);
int idioma_poner(u32 l);
const char *idioma_texto(const char *s);
static void text82_raw(u32 x, u32 y, const char *s, u32 f, u32 color) {
	const u8 *al;
	while (*s) { const struct Glyph82 *g = fuente_letra(&fuentes, f, &s, &al); if (x + g->advance >= W) break; glyph82g((int32_t)x, (int32_t)y, g, al, color); x += g->advance; }
}
static void text82(u32 x, u32 y, const char *s, u32 f, u32 color) { text82_raw(x, y, idioma_texto(s), f, color); }
static void center82(u32 y, const char *s, u32 f, u32 color) { s = idioma_texto(s); u32 w = width82(s, f); text82_raw(w < W ? (W - w) / 2 : 4, y, s, f, color); }
static void line82(int32_t x0, int32_t y0, int32_t x1, int32_t y1, u32 color, u32 a) {
	int32_t dx = x1 > x0 ? x1 - x0 : x0 - x1, dy = y1 > y0 ? y0 - y1 : y1 - y0, sx = x0 < x1 ? 1 : -1, sy = y0 < y1 ? 1 : -1, err = dx + dy;
	for (u32 n = 0; n < 8192; n++) { alpha82(x0, y0, color, a); if (x0 == x1 && y0 == y1) break; int32_t e = 2 * err; if (e >= dy) { err += dy; x0 += sx; } if (e <= dx) { err += dx; y0 += sy; } }
}
static void circle82(int32_t cx, int32_t cy, int32_t r, u32 color, u32 a, u32 filled) {
	for (int32_t y = -r - 1; y <= r + 1; y++) for (int32_t x = -r - 1; x <= r + 1; x++) {
		int32_t d = x * x + y * y;
		if (d <= r * r && (filled || d >= (r - 2) * (r - 2))) alpha82(cx + x, cy + y, color, a);
	}
}
static void flush(u32 x, u32 y, u32 w, u32 h) {
	if (x >= W || y >= H) return;
	if (w > W - x) w = W - x;
	if (h > H - y) h = H - y;
	for (u32 j = y; j < y + h; j++) {
		volatile u32 *d = (volatile u32 *)(FB + (u64)j * PITCH) + x;
		const u32 *s = BB + j * W + x;
		for (u32 i = 0; i < w; i++) d[i] = s[i];
	}
}

static u32 bar_x82(void) { return x82(234); }
static u32 bar_y82(void) { return y82(610); }
static u32 bar_w82(void) { return x82(1302) - bar_x82(); }
static u32 bar_h82(void) { return x82(105); }
static u32 text_x82(void) { return bar_x82() + x82(190); }
static u32 text_right82(void) { return bar_x82() + bar_w82() - x82(155); }
/* The microphone button (2026-12-22; until then it was only a drawing): what ACCESO.MOD is doing, by colour. */
static u32 mic_drawn; static const struct Kapi *KK;
static u32 mic_state(void) { struct Acceso *x = (struct Acceso *)KK->find("acceso"); return x && x->magic == ACCESO_MAGIC && x->version >= 3 && !x->boton ? (x->pausa ? 0 : x->estado < 2 ? 5 : x->estado) : x && x->magic == ACCESO_MAGIC && x->version >= 2 && x->boton ? (x->pulsado || x->estado == 4 ? (x->estado < 2 ? 5 : x->estado) : x->estado >= 9 ? x->estado : 0) : 0; }
static u32 mic_color(u32 s) { return s == 2 ? 0x1fa65a : s == 3 ? 0x35e884 : s == 4 ? 0x3f8cff : s == 5 || s == 6 ? 0xd99a2b : s >= 9 ? 0xb23a3a : 0x52667e; }
static const char *mic_text(u32 s) { return s == 2 ? "Te escucho: habla" : s == 3 ? "Te estoy oyendo..." : s == 4 ? "Entendiendo lo que has dicho..." : s == 5 || s == 6 ? "Preparando el micr\242fono..." : s == 9 ? "No encuentro ning\243n micr\242fono" : s == 10 ? "Falta el archivo del o\241do (Acceso/oido.bin)" : 0; }
static void mic82(int32_t cx, int32_t cy, u32 color) {
	int32_t r = W >= 800 ? 4 : 3;
	circle82(cx, cy - 6, r, color, 255, 0);
	line82(cx - r, cy - 6, cx - r, cy + 2, color, 255); line82(cx + r, cy - 6, cx + r, cy + 2, color, 255);
	line82(cx - r, cy + 2, cx + r, cy + 2, color, 255); line82(cx - r - 4, cy - 1, cx - r - 4, cy + 5, color, 255); line82(cx + r + 4, cy - 1, cx + r + 4, cy + 5, color, 255);
	line82(cx - r - 4, cy + 5, cx, cy + 9, color, 255); line82(cx, cy + 9, cx + r + 4, cy + 5, color, 255); line82(cx, cy + 9, cx, cy + 14, color, 255); line82(cx - 5, cy + 14, cx + 5, cy + 14, color, 255);
}
/* The input bar, as ui82_input. */
/* One letter of what is typed in the box, drawn if draw; its advance. A Chinese character typed with pinyin
 * (include/teclado.h, three bytes) is its 16x16 letter grown to the font's size. */
static u32 letra82(const char **s, u32 f, u32 x, u32 y, u32 color, int draw) {
	const u8 *p = (const u8 *)*s;
	if (p[0] == TECLA_HAN && p[1] >= 32 && p[2] >= 32) {
		*s += 3;
		u32 t = font82_sizes[f], i = (p[1] - 32u) * 224 + p[2] - 32u;
		const struct Idioma *I = idioma_de(KK);
		if (draw && I && I->version >= 3 && I->han_rows && i < I->han_count) {
			const u16 *r = I->han_rows + i * 16;
			for (u32 yy = 0; yy < t; yy++) for (u32 xx = 0; xx < t; xx++)
				if (r[yy * 16 / t] & (0x8000u >> (xx * 16 / t))) put82((int32_t)(x + 1 + xx), (int32_t)(y + 2 + yy), color);
		}
		return t + 2;
	}
	const u8 *al; const struct Glyph82 *g = fuente_letra(&fuentes, f, s, &al);
	if (draw) glyph82g((int32_t)x, (int32_t)y, g, al, color);
	return g->advance;
}
static void draw_input(void) {
	u32 bx = bar_x82(), by = bar_y82(), w = bar_w82(), h = bar_h82(), r = h / 2;
	restore82(bx - 12, by - 12, w + 24, h + 24);
	for (u32 y = 0; y < h; y++) for (u32 x = 0; x < w; x++) {
		int32_t dx = x < r ? (int32_t)(r - x) : x >= w - r ? (int32_t)(x - (w - r)) : 0, dy = (int32_t)y - (int32_t)r;
		u32 d = (u32)(dx * dx + dy * dy);
		if (d > r * r) continue;
		u32 border = d > (r - 2) * (r - 2) || y < 2 || y >= h - 2;
		u32 tint = mix82(0x124472, 0xc8a8c6, x * 255 / w);
		u32 color = border ? mix82(0x35daff, 0xdde9ff, x * 255 / w) : tint;
		put82((int32_t)(bx + x), (int32_t)(by + y), mix82(bg82(bx + x, by + y), color, border ? 220 : 94));
	}
	int32_t cy = (int32_t)(by + h / 2), mx = (int32_t)(bx + x82(96)), sx = (int32_t)(bx + w - x82(90)), radius = (int32_t)x82(56);
	circle82(mx, cy, radius + 5, 0x15caff, 20, 1); circle82(mx, cy, radius, mic_color(mic_drawn), 195, 1); circle82(mx, cy, radius, 0x6feaff, 240, 0); mic82(mx, cy, 0x031d3a);
	circle82(sx, cy, radius, 0x506587, 145, 1); circle82(sx, cy, radius, 0xd5d9ff, 70, 0);
	for (int32_t t = 0; t < 2; t++) { line82(sx - 3 + t, cy - 9, sx + 6 + t, cy, 0xffffff, 255); line82(sx + 6 + t, cy, sx - 3 + t, cy + 9, 0xffffff, 255); }
	/* A letter may be two or three bytes (Cyrillic or Chinese typed, include/teclado.h): drawn and skipped whole. */
	u32 f = 1, x = text_x82(), y = by + (h - font82_sizes[f]) / 2 - 2, first = caret, width = 0;
	for (;;) {
		u32 d = tecla_previa(input, first);
		if (!d) break;
		const char *s = input + first - d;
		u32 a = letra82(&s, f, 0, 0, 0, 0);
		if (width + a >= text_right82() - text_x82() - 8) break;
		first -= d; width += a;
	}
	if (!len) text82(x, y, "Escribe tu petici\242n...", f, 0xc4d7ed);
	u32 cx = x;
	for (const char *s = input + first; s < input + len;) {
		const char *o = s;
		u32 a = letra82(&s, f, 0, 0, 0, 0);
		if (x + a >= text_right82()) break;
		s = o; letra82(&s, f, x, y, 0xffffff, 1);
		x += a;
		if ((u32)(s - input) == caret) cx = x;
	}
	if (caret == first) cx = text_x82();
	line82((int32_t)cx, (int32_t)y, (int32_t)cx, (int32_t)(y + font82_sizes[f] + 2), 0xeeffff, 255);
	flush(bx - 12, by - 12, w + 24, h + 24);
}
static void draw_status(void) {
	u32 y = y82(751), h = x82(140);
	restore82(bar_x82(), y, bar_w82(), h);
	/* Chinese being composed: its characters to choose (include/teclado.h) in place of the status. */
	char cd[80];
	if (tecla_candidatos(KK, input, caret, cd, sizeof cd)) {
		u32 w = 0, x;
		for (const char *s = cd; *s;) w += letra82(&s, 1, 0, 0, 0, 0);
		x = w < W ? (W - w) / 2 : 4;
		for (const char *s = cd; *s;) x += letra82(&s, 1, x, y, 0xffffff, 1);
	} else center82(y, status_text, 1, 0xd5e6ff);
	flush(bar_x82(), y, bar_w82(), h);
}
static void two(char *s, u32 v) { s[0] = (char)('0' + v / 10 % 10); s[1] = (char)('0' + v % 10); }
/* The laptop's battery, at the left of the clock (BATERIA.MOD, 2026-12-22). */
static u32 bat_key(void) { struct Bateria *b = (struct Bateria *)KK->find("bateria"); return b && b->magic == BATERIA_MAGIC && b->lista && b->puesta ? 1000 + b->porcentaje * 4 + (b->cargando ? 2 : 0) + (b->enchufado ? 1 : 0) : 0; }
static u32 bat_drawn;
static void draw_battery(void) {
	u32 k = bat_key(), x = W - 290, y = margin82() + 12; bat_drawn = k;
	restore82(x, y, 130, 44);
	if (k) {
		u32 p = (k - 1000) / 4, col = (k & 1) ? 0x4be08a : p <= 15 ? 0xff5a4a : 0xffffff; int32_t bx = (int32_t)x + 2, by = (int32_t)y + 12;
		line82(bx, by, bx + 36, by, 0xffffff, 255); line82(bx, by + 17, bx + 36, by + 17, 0xffffff, 255); line82(bx, by, bx, by + 17, 0xffffff, 255); line82(bx + 36, by, bx + 36, by + 17, 0xffffff, 255);
		for (int32_t j = 5; j < 13; j++) for (int32_t i = 37; i < 40; i++) put82(bx + i, by + j, 0xffffff);
		for (int32_t j = 3; j < 15; j++) for (int32_t i = 3; i < 3 + (int32_t)(31 * p + 99) / 100; i++) put82(bx + i, by + j, col);
		char s[8]; u32 n = 0; if (p >= 100) s[n++] = '1'; if (p >= 10) s[n++] = (char)('0' + p / 10 % 10); s[n++] = (char)('0' + p % 10); s[n++] = ' '; s[n++] = '%'; if (k & 2) s[n++] = '+'; s[n] = 0;
		text82(x + 50, y + 11, s, 0, col == 0x4be08a ? 0xffffff : col);
	}
	flush(x, y, 130, 44);
}
static void draw_clock(void) {
	u32 x = W - 150, y = margin82() + 12;
	restore82(x, y, 150, 83);
	char s[12];
	two(s, clock_now[3]); s[2] = ':'; two(s + 3, clock_now[4]); s[5] = 0;
	text82(x, y, s, 3, 0xffffff);
	two(s, clock_now[0]); s[2] = '/'; two(s + 3, clock_now[1]); s[5] = '/'; s[6] = '2'; s[7] = '0'; two(s + 8, clock_now[2]); s[10] = 0;
	text82(x, y + 43, s, 0, 0xffffff);
	flush(x, y, 150, 83);
	for (int i = 0; i < 6; i++) clock_drawn[i] = clock_now[i];
}
/* Where "Escritorio F4" (0) and "Consola  Esc" (1) start: measured, so a longer language does not overlap them (as
 * before in Spanish: 260 and 130 from the right edge, or less). */
static u32 foot_x(u32 i) {
	u32 w1 = width82(idioma_texto("Consola  Esc"), 0), w0 = width82(idioma_texto("Escritorio F4"), 0);
	u32 x1 = W - 130; if (x1 + w1 > W - 12) x1 = W - 12 - w1;
	u32 x0 = W - 260; if (x0 + w0 > x1 - 24) x0 = x1 - 24 - w0;
	return i ? x1 : x0;
}
static int px = -1, py = -1;
static void draw_footer(void) {
	u32 y = H - 48;
	restore82(0, y, W, 48);
	for (u32 j = y; j < H; j++) for (u32 x = 0; x < W; x++) alpha82((int32_t)x, (int32_t)j, 0x04102a, 65);
	text82(20, y + 11, "Accesibilidad", 0, 0xffffff);
	text82(W < 1000 ? 140 : 170, y + 11, "Voz activada", 0, 0xd4e7ff);   /* 2026-11-22: VOZ.MOD, the AI says its answers */
	{ struct Volumen *v = volumen(KK, W); if (v) { v->pinta(BB, W, H, (W - v->ancho) / 2, y + 10); vol_visto = v->clave(); } }
	text82(foot_x(0), y + 11, "Escritorio F4", 0, 0xffffff);
	text82(foot_x(1), y + 11, "Consola  Esc", 0, 0xffffff);
	flush(0, y, W, 48);
}
/* 1 = something wrote over the volume (user, 2026-12-25, on the laptop: "ha desaparecido el control de volumen", back after the
 * lamas; what did it is not known): looked at once a second, on the screen itself, and the footer is drawn again. */
static int vol_borrado(void) {
	struct Volumen *v = volumen(KK, W); if (!v) return 0;
	u32 x0 = (W - v->ancho) / 2, y0 = H - 38, bad = 0;
	if (px >= 0 && (u32)px + 13 > x0 && (u32)px < x0 + v->ancho && (u32)py + 19 > y0) return 0;   /* the pointer is there */
	for (u32 y = y0; y < y0 + v->alto; y += 2) { volatile u32 *s = (volatile u32 *)(FB + (u64)y * PITCH); for (u32 x = x0; x < x0 + v->ancho; x += 3) bad += ((s[x] ^ BB[(u64)y * W + x]) & 0xffffff) != 0; }
	return bad > 8;
}
/* The flags (user, 2026-12-05), under the clock: Spanish, English, French, German, Italian, Portuguese, Russian, Chinese (the order of
 * idioma.h). A click changes every text. */
#define FLAGS 8
#define FLAG_W 36u
#define FLAG_H 24u
#define FLAG_GAP 8u
static u32 flag_x(u32 i) { return W - 16 - FLAGS * FLAG_W - (FLAGS - 1) * FLAG_GAP + i * (FLAG_W + FLAG_GAP); }
static u32 flag_y(void) { return margin82() + 100; }
static u32 flag_rgb(u32 i, u32 x, u32 y) {
	switch (i) {
	case 0: return y < FLAG_H / 4 || y >= FLAG_H * 3 / 4 ? 0xaa151b : 0xf1bf00;                       /* Spain */
	case 1: {                                                                                     /* United Kingdom */
		int32_t cx = (int32_t)x * 2 - (int32_t)FLAG_W, cy = (int32_t)y * 2 - (int32_t)FLAG_H;     /* centred, doubled */
		int32_t d1 = (int32_t)x * (int32_t)FLAG_H - (int32_t)y * (int32_t)FLAG_W, d2 = (int32_t)x * (int32_t)FLAG_H - ((int32_t)FLAG_H - 1 - (int32_t)y) * (int32_t)FLAG_W;
		if (d1 < 0) d1 = -d1;
		if (d2 < 0) d2 = -d2;
		if (cx < 0) cx = -cx;
		if (cy < 0) cy = -cy;
		if (cx <= 4 || cy <= 4) return 0xc8102e;
		if (cx <= 8 || cy <= 8) return 0xffffff;
		u32 diag = (u32)(d1 < d2 ? d1 : d2);
		if (diag <= FLAG_W * 2) return 0xc8102e;
		if (diag <= FLAG_W * 5) return 0xffffff;
		return 0x012169; }
	case 2: return x < FLAG_W / 3 ? 0x0055a4 : x < FLAG_W * 2 / 3 ? 0xffffff : 0xef4135;              /* France */
	case 3: return y < FLAG_H / 3 ? 0x000000 : y < FLAG_H * 2 / 3 ? 0xdd0000 : 0xffce00;            /* Germany */
	case 4: return x < FLAG_W / 3 ? 0x009246 : x < FLAG_W * 2 / 3 ? 0xffffff : 0xce2b37;              /* Italy */
	case 5: {                                                                                     /* Portugal */
		int32_t dx = (int32_t)x * 5 - (int32_t)FLAG_W * 2, dy = (int32_t)y * 5 - (int32_t)FLAG_H * 5 / 2;   /* the sphere on the edge */
		if (dx * dx + dy * dy <= 30 * 30) return dx * dx + dy * dy <= 17 * 17 ? 0xda291c : 0xffe900;
		return x * 5 < FLAG_W * 2 ? 0x046a38 : 0xda291c; }
	case 6: return y < FLAG_H / 3 ? 0xffffff : y < FLAG_H * 2 / 3 ? 0x0039a6 : 0xd52b1e;              /* Russia */
	case 7: {                                                                                     /* China */
		static const u16 star[9] = { 0x010, 0x010, 0x038, 0x1ff, 0x0fe, 0x07c, 0x07c, 0x0c6, 0x082 };
		if (x >= 2 && x < 11 && y >= 2 && y < 11 && (star[y - 2] >> (10 - x)) & 1) return 0xffff00;
		if ((x == 13 || x == 14) && (y == 2 || y == 3 || y == 11 || y == 12)) return 0xffff00;
		if ((x == 15 || x == 16) && (y == 5 || y == 6 || y == 8 || y == 9)) return 0xffff00;
		return 0xee1c25; }
	default: return 0x808080;
	}
}
static void draw_flags(void) {
	u32 y0 = flag_y(), on = idioma_actual();
	restore82(flag_x(0) - 3, y0 - 3, FLAGS * (FLAG_W + FLAG_GAP) + 6, FLAG_H + 6);
	for (u32 i = 0; i < FLAGS; i++) {
		u32 x0 = flag_x(i);
		for (u32 y = 0; y < FLAG_H; y++) for (u32 x = 0; x < FLAG_W; x++) put82((int32_t)(x0 + x), (int32_t)(y0 + y), flag_rgb(i, x, y));
		u32 edge = i == on ? 0xffffff : 0x0b1f38, t = i == on ? 2 : 1;
		for (u32 k = 1; k <= t; k++) {
			for (u32 x = 0; x < FLAG_W + 2 * k; x++) { put82((int32_t)(x0 - k + x), (int32_t)(y0 - k), edge); put82((int32_t)(x0 - k + x), (int32_t)(y0 + FLAG_H - 1 + k), edge); }
			for (u32 y = 0; y < FLAG_H + 2 * k; y++) { put82((int32_t)(x0 - k), (int32_t)(y0 - k + y), edge); put82((int32_t)(x0 + FLAG_W - 1 + k), (int32_t)(y0 - k + y), edge); }
		}
	}
	flush(flag_x(0) - 3, y0 - 3, FLAGS * (FLAG_W + FLAG_GAP) + 6, FLAG_H + 6);
}
static int flag_at(int x, int y) {
	if (y < (int)flag_y() || y >= (int)(flag_y() + FLAG_H)) return -1;
	for (u32 i = 0; i < FLAGS; i++) if (x >= (int)flag_x(i) && x < (int)(flag_x(i) + FLAG_W)) return (int)i;
	return -1;
}
static void draw_all(void) {
	u32 big = W < 800 ? 2 : 3;
	restore82(0, 0, W, H);
	text82(32, margin82() + 10, "Sistema", big, 0xffffff);
	text82(32 + width82("Sistema ", big), margin82() + 10, "IA \245", big, 0x12b7ff);
	text82(32, margin82() + 53, "Tu sistema, tu asistente", 1, 0xd3e1f7);
	u32 f = W < 800 ? 3 : 4, w = width82("Sistema IA \245", f), x = (W - w) / 2;
	text82(x, y82(439), "Sistema", f, 0xffffff);
	text82(x + width82("Sistema ", f), y82(439), "IA \245", f, 0x08b8ff);
	center82(y82(524), "\250Qu\202 quieres hacer?", W < 800 ? 2 : 3, 0xffffff);
	flush(0, 0, W, H);
	draw_clock();
	draw_battery();
	draw_flags();
	draw_input();
	draw_status();
	draw_footer();
}

/* The pointer: an arrow drawn straight on the screen; what it covers comes back from the picture in RAM. */
static const char ARROW[19][13] = {
	"X............", "XX...........", "XWX..........", "XWWX.........", "XWWWX........", "XWWWWX.......", "XWWWWWX......",
	"XWWWWWWX.....", "XWWWWWWWX....", "XWWWWWWWWX...", "XWWWWWWWWWX..", "XWWWWWWXXXXX.", "XWWWXWWX.....", "XWWXXWWX.....",
	"XWX..XWWX....", "XX...XWWX....", "X.....XWWX...", "......XWWX...", ".......XX...."};
static void pointer_hide(void) { if (px >= 0) flush((u32)px, (u32)py, 13, 19); px = -1; }
static void pointer_show(int x, int y) {
	for (u32 j = 0; j < 19; j++) for (u32 i = 0; i < 13; i++) {
		char c = ARROW[j][i];
		if (c == '.' || (u32)x + i >= W || (u32)y + j >= H) continue;
		((volatile u32 *)(FB + (u64)(y + j) * PITCH))[x + i] = c == 'X' ? 0x000000 : 0xffffff;
	}
	px = x; py = y;
}
/* The AI (IA.MOD, include/ia.h): nothing is loaded at boot (user, 2026-12-03); the two buttons on the left switch the
 * AI and coder on and off. What is typed in the box is answered in its bubble over this page.
 * Its news go on the status line through "interfaz.estado". */
static u32 hidden;               /* the lamas have the screen: the news are kept, not drawn */
static char status_buf[200];
static void estado(const char *t) {
	u32 i = 0; for (; t[i] && i + 1 < sizeof status_buf; i++) status_buf[i] = t[i]; status_buf[i] = 0;
	status_text = status_buf; if (!hidden) draw_status();
}
static struct Ia *ia(void) { struct Ia *a = (struct Ia *)KK->find("ia"); return a && a->magic == IA_SRV_MAGIC ? a : 0; }
static void donde(u32 v) { struct Acceso *x = (struct Acceso *)KK->find("acceso"); if (x && x->magic == ACCESO_MAGIC && x->version >= 3) x->donde = v; }
static u32 ask_ai, loading; static u64 loading_at;
static u32 voice_ready;  /* 1 = switched on by "enciende la IA": "ya puedo contestarte" once it is on */
static u32 voice_wait;   /* 1 = a spoken question waits for the AI being switched on, 2 = it is being switched on */
static void copy_frase(struct Acceso *ac, const char *f) { u32 i = 0; for (; f[i] && i < sizeof ac->pedida - 1; i++) ac->pedida[i] = f[i]; ac->pedida[i] = 0; }
/* ---- The two switches (user, 2026-12-03): 0 the AI, 1 coder; under "Tu sistema, tu asistente" ---- */
static u32 want[2];              /* asked with a click, not sent yet: 1 = on, 2 = off */
static u32 off_sent[2], sw_drawn[2] = {~0u, ~0u};
/* Coder is not on the laptop (user, 2026-12-22): there only the AI has its switch. A laptop is known by its battery. */
static u32 sw_n(void) { return KK->find("bateria") ? 1 : 2; }
static u32 sw_w(void) { u32 w = x82(330); return w < 230 ? 230 : w; }
static u32 sw_h(void) { u32 h = x82(84); return h < 48 ? 48 : h; }
static u32 sw_y(u32 i) { return margin82() + 96 + i * (sw_h() + 14); }
static u32 sw_loaded(struct Ia *a, u32 i) { return a && (i ? a->programacion : a->cargada) ? 1 : 0; }
/* 0 off, 1 loading, 2 on, 3 going off */
static u32 sw_state(struct Ia *a, u32 i) {
	if (!a || a->version < 3) return 0;
	if (want[i] == 1 || a->cargando == i + 1) return a->cargando == i + 1 && a->parar ? 3 : 1;
	if (!sw_loaded(a, i)) return 0;
	return want[i] == 2 || (off_sent[i] && a->ocupada) ? 3 : 2;
}
static void draw_switch(u32 i, u32 st) {
	static const char *const what[2][4] = {
		{"IA apagada", "IA: cargando...", "IA encendida", "IA: apagando..."},
		{"Coder apagada", "Coder: cargando...", "Coder encendida", "Coder: apagando..."}};
	static const u32 edge[4] = {0x7f93ad, 0xef9f27, 0x5dcaa5, 0xef9f27}, dot[4] = {0x5c6b80, 0xef9f27, 0x5dcaa5, 0xef9f27};
	u32 bx = 32, by = sw_y(i), w = sw_w(), h = sw_h(), r = h / 2;
	restore82(bx, by, w, h);
	for (u32 y = 0; y < h; y++) for (u32 x = 0; x < w; x++) {
		int32_t dx = x < r ? (int32_t)(r - x) : x >= w - r ? (int32_t)(x - (w - r)) : 0, dy = (int32_t)y - (int32_t)r;
		u32 d = (u32)(dx * dx + dy * dy);
		if (d > r * r) continue;
		u32 border = d > (r - 2) * (r - 2) || y < 2 || y >= h - 2;
		alpha82((int32_t)(bx + x), (int32_t)(by + y), border ? edge[st] : 0x10294f, border ? 230 : 170);
	}
	circle82((int32_t)(bx + r + 4), (int32_t)(by + r), (int32_t)(h / 6), dot[st], 255, 1);
	text82(bx + r + 4 + h / 6 + 14, by + (h - font82_sizes[1]) / 2 - 2, what[i][st], 1, 0xffffff);
	flush(bx, by, w, h);
	sw_drawn[i] = st;
}
static const char *idle_status(struct Ia *a) { return !a ? "La IA no est\240 en el sistema" : sw_loaded(a, 0) || sw_loaded(a, 1) ? "Listo para ayudarte" : sw_n() == 1 ? "IA apagada" : "Las IAs est\240n apagadas"; }
static void draw_home(struct Ia *a) { draw_all(); for (u32 i = 0; i < sw_n(); i++) draw_switch(i, sw_state(a, i)); }
static void sw_click(struct Ia *a, u32 i) {
	if (!a || a->version < 3) return;
	if (want[i]) want[i] = 0;                                  /* not sent yet: never mind */
	else if (a->cargando == i + 1) a->parar = 1;               /* it stops loading and gives its memory back */
	else want[i] = sw_loaded(a, i) ? 2 : 1;
}
static void submit(void) {
	struct Ia *a = ia();
	if (len && a) { u32 i = 0; for (; i < len && i < 200; i++) a->pregunta[i] = input[i]; a->pregunta[i] = 0; ask_ai = 1; }
	else status_text = idle_status(a);
	len = caret = 0; input[0] = 0; tecla_nueva();
	draw_status();
}

u64 mod_main(const struct Kapi *k, const char *args) {
	(void)args;

	if (!KAPI_HAS(k, rtc)) { k->print("INTERFAZ necesita una tabla de enlaces mas nueva.\n"); return 1; }
	const struct BootInfo *b = k->boot_info();
	if (!b->framebuffer || b->bpp != 32 || b->width < 640 || b->height < 480) { k->print("INTERFAZ: sin pantalla grafica de 32 bits.\n"); return 2; }
	W = b->width; H = b->height; PITCH = b->pitch; FB = (volatile u8 *)b->framebuffer;
	u64 pages = ((u64)W * H * 4 + 4095) / 4096;
	BB = k->alloc(pages);
	if (!BB) { k->print("INTERFAZ: sin memoria para la pantalla.\n"); return 3; }
	/* The interface calls the modules it needs (user, 2026-11-14): the USB driver for the keyboard and mouse. */
	if (!k->find("usb.buscar")) k->run("usb", "");
	/* Herramientas' own (2026-11-27): the screenshot key, and the link with the Lenovo and the daily backup when
	 * they were asked for. Once per boot (UTIL.MOD stays in memory). */
	if (!k->find("util.captura")) k->run("util", "inicio");
	k->publish("interfaz.fuentes", (u64)&fuentes);
	volatile struct Teclas *t = (volatile struct Teclas *)k->find("teclas");
	u32 tail = t ? t->head : 0;
	volatile struct Raton *m = (volatile struct Raton *)k->find("raton");
	void (*usb_scan)(void) = (void (*)(void))k->find("usb.buscar");
	k->rtc(clock_now);
	KK = k;
	idioma_inicio(k, &fuentes);                            /* the language chosen last time (Sistema/Idiomas/elegido.txt) */
	k->publish("interfaz.estado", (u64)estado);
	if (!k->find("bateria") && en_paquete(k, "BATERIA.MOD")) k->run("bateria", "auto");   /* before the first drawing: sw_n */
	if (!k->find("pantalla") && en_paquete(k, "PANTALLA.MOD")) k->run("pantalla", "inicio");   /* the screen saver (2026-12-24) */
	if (!k->find("volumen") && en_paquete(k, "VOLUMEN.MOD")) k->run("volumen", "inicio");
	if (!k->find("termico") && en_paquete(k, "TERMICO.MOD")) k->run("termico", "inicio");   /* the ten minutes of its window */
	if (!k->find("acceso")) k->run("acceso", "inicio");   /* before the first drawing: loading the voice writes on the console */
	status_text = idle_status(ia());
	draw_home(ia());
	/* The network, in a task of IA.MOD; no model is loaded (2026-12-03). Once it is up Inicio is drawn again whole:
	 * the network service writes on the console. */
	{ struct Ia *a = ia(); if (a && !k->find("red") && a->orden("auto fondo")) { loading = 1; loading_at = k->ticks(); } }
	/* The voice mode (2026-12-21): ACCESO.MOD greets with recorded sentences and listens, if Acceso/modo_voz.txt is
	 * on the data disk; otherwise it goes away at once. */
	if (m && m->magic == RATON_MAGIC && m->ready) pointer_show(m->x, m->y);
	u64 last = k->ticks(), seen = m ? m->packets : 0;
	u32 buttons = 0, open_lamas = 0;
	for (;;) {
		struct Ia *a = ia();
		/* 1 = the network is starting, 2 = it is there: a second more for what it writes, and Inicio whole again. */
		if (loading) {
			if (loading == 1 && k->find("red")) { loading = 2; loading_at = k->ticks(); }
			else if (k->ticks() - loading_at > (loading == 2 ? 1500 : 40000)) { loading = 0; pointer_hide(); draw_home(a); if (m && m->ready) pointer_show(m->x, m->y); }
		}
		/* The switches: one order at a time, in a task of IA.MOD, so Inicio keeps answering. A question already typed
		 * goes first if there is an AI on to answer it. */
		if (a && !a->ocupada) {
			u32 on = sw_loaded(a, 0) || sw_loaded(a, 1);
			off_sent[0] = off_sent[1] = 0;
			for (u32 i = 0; i < 2 && !(ask_ai && on); i++) if (want[i]) {
				static const char *const order[2][2] = {{"fondo encender ia", "fondo apagar ia"}, {"fondo encender coder", "fondo apagar coder"}};
				u32 w = want[i];
				if (a->orden(order[i][w - 1])) { want[i] = 0; off_sent[i] = w == 2; }
				break;
			}
		}
		/* The voice mode (2026-12-21): a question spoken to ACCESO.MOD is asked as if typed. The AI is switched on only
		 * now (it works on demand); a recorded sentence says so, and another one if it cannot be (none installed). */
		{
			struct Acceso *ac = (struct Acceso *)k->find("acceso");
			if (ac && ac->magic == ACCESO_MAGIC && ac->version >= 3) {
				ac->donde = 1;
				if (ac->abrir) {   /* a program asked by voice (2026-12-23) */
					pointer_hide(); hidden = 1; ac->donde = 3; ac->abrir = 0;
					k->publish("lamas.f1", 0); k->publish("lamas.consola", 0);
					if (ac->palabra[0] == 'l' && ac->palabra[1] == 'a') ac->donde = 2;
					k->run(ac->palabra, ac->argumentos);
					k->publish("lamas.f1", 0); hidden = 0;
					while (k->trykey() >= 0) {}
					if (k->find("lamas.consola") && !ac->cerrando) break;
					status_text = idle_status(a); draw_home(a);
					if (t) tail = t->head;
					if (m) { seen = m->packets; buttons = m->buttons; if (m->ready) pointer_show(m->x, m->y); }
					ac->donde = 1; continue;
				}
			}
			if (ac && ac->magic == ACCESO_MAGIC) {
				if (ac->cerrar) ac->cerrar = 0;                        /* "adiós" with no bubble open: nothing to close */
				if (ac->nuevo && a && !ask_ai && !voice_wait) {
					u32 i = 0; for (; i < 200 && ac->pregunta[i]; i++) a->pregunta[i] = ac->pregunta[i];
					a->pregunta[i] = 0; ac->nuevo = 0; ask_ai = 1;
					if (!sw_loaded(a, 0)) { voice_wait = 1; if (a->cargando != 1) want[0] = 1; copy_frase(ac, "despertando"); }
					else ac->ia_manda = 1;                         /* from now on the AI answers and acts */
				}
				/* "Enciende la inteligencia artificial", with no question: it is switched on and says it is ready. */
				if (ac->encender && a && !voice_wait) {
					ac->encender = 0;
					if (sw_loaded(a, 0)) { ac->ia_manda = 1; copy_frase(ac, "lista"); }
					else { voice_wait = 1; voice_ready = 1; if (a->cargando != 1) want[0] = 1; copy_frase(ac, "despertando"); }
				}
				if (!a) voice_wait = 0;
				else if (voice_wait == 1 && (want[0] || a->cargando == 1)) voice_wait = 2;   /* the order went out */
				if (a && voice_wait && sw_loaded(a, 0)) { voice_wait = 0; ac->ia_manda = 1; if (voice_ready) copy_frase(ac, "lista"); voice_ready = 0; }
				else if (a && voice_wait == 2 && !want[0] && a->cargando != 1 && !a->ocupada) { voice_wait = 0; voice_ready = 0; ask_ai = 0; a->pregunta[0] = 0; copy_frase(ac, "no_hay_ia"); }
			}
		}
		{ u32 ms = mic_state(); if (ms != mic_drawn) { int ox = px, oy = py; mic_drawn = ms; status_text = mic_text(ms) ? mic_text(ms) : idle_status(a); pointer_hide(); draw_input(); draw_status(); if (ox >= 0) pointer_show(ox, oy); } }
		for (u32 i = 0; i < sw_n(); i++) { u32 st = sw_state(a, i); if (st != sw_drawn[i]) { int ox = px, oy = py; pointer_hide(); draw_switch(i, st); if (ox >= 0) pointer_show(ox, oy); } }
		/* A question for the AI: its bubble takes the screen and gives Inicio back. Typed while the AI is still loading,
		 * it waits until it is free. With both off only a plain "abre X" is done: it needs no model. */
		/* The bubble left with its answer going on (2026-12-24: F4, a program opened by voice) comes back. */
		int again = 0;
		if (a && a->version >= 4 && a->burbuja && !open_lamas && !ask_ai && !voice_wait && (a->respondiendo || !a->ocupada)) {
			struct Acceso *ac = (struct Acceso *)k->find("acceso");
			again = !(ac && ac->magic == ACCESO_MAGIC && ((ac->version >= 3 && (ac->abrir || ac->cerrando)) || ac->nuevo));
		}
		if (a && (again || (ask_ai && !a->ocupada && !voice_wait))) {
			u32 on = sw_loaded(a, 0) || sw_loaded(a, 1);
			const char *after = 0;
			pointer_hide();
			ask_ai = 0; draw_input();
			if (on || again) { donde(4); a->orden("ventana inicio"); }
			else { hidden = 1; if (!a->orden("directo")) { a->pregunta[0] = 0; after = "Las IAs est\240n apagadas: enciende una con su bot\242n"; } hidden = 0; }
			while (k->trykey() >= 0) {}
			status_text = after ? after : idle_status(a);
			draw_home(a);
			if (t) tail = t->head;
			if (m) { seen = m->packets; buttons = m->buttons; if (m->ready) pointer_show(m->x, m->y); }
			if (a->tecla == TK_F4) open_lamas = 1;
			continue;
		}
		if (m && m->magic == RATON_MAGIC && m->packets != seen) {
			seen = m->packets;
			int x = m->x, y = m->y;
			u32 b2 = m->buttons, down = (b2 & 1) && !(buttons & 1);
			buttons = b2;
			if (x != px || y != py) { pointer_hide(); pointer_show(x, y); }
			{ struct Volumen *v = volumen(k, W); if (v && vol_raton(v, (int)(W - v->ancho) / 2, (int)H - 38, x, y, b2, down)) down = 0; }
			if (down) {
				u32 bx = bar_x82(), by = bar_y82(), w = bar_w82(), h = bar_h82();
				int fl = flag_at(x, y);
				if (fl >= 0) {
					pointer_hide();
					if (!idioma_poner((u32)fl)) status_text = "No encuentro ese idioma en el disco (Sistema/Idiomas)";
					else status_text = idle_status(a);
					draw_home(a); pointer_show(x, y);
				}
				else if ((u32)y >= by && (u32)y < by + h && (u32)x >= bx && (u32)x < bx + x82(96) + x82(62)) k->run("acceso", "boton");
				else if ((u32)y >= by && (u32)y < by + h && (u32)x > text_right82() + 8 && (u32)x < bx + w) { pointer_hide(); submit(); draw_input(); pointer_show(x, y); }
				else if ((u32)x >= 32 && (u32)x < 32 + sw_w() && (u32)y >= sw_y(0) && (u32)y < sw_y(0) + sw_h()) sw_click(a, 0);
				else if (sw_n() > 1 && (u32)x >= 32 && (u32)x < 32 + sw_w() && (u32)y >= sw_y(1) && (u32)y < sw_y(1) + sw_h()) sw_click(a, 1);
				else if ((u32)y >= H - 48 && (u32)x >= (foot_x(1) < W - 140 ? foot_x(1) - 10 : W - 140)) break;
				else if ((u32)y >= H - 48 && (u32)x >= (foot_x(0) < W - 270 ? foot_x(0) - 10 : W - 270)) open_lamas = 1;
			}
		}
		{ struct Volumen *v = volumen(k, W); if (v && v->clave() != vol_visto) { int ox = px, oy = py; pointer_hide(); draw_footer(); if (ox >= 0) pointer_show(ox, oy); } }
		while (t && tail != t->head) { u8 sc = t->ring[tail & 63]; tail++; if (sc == TK_F4) open_lamas = 1; if (sc == TK_F2) k->run("acceso", "boton"); }   /* F2: the microphone, as its button (it was so in the first screen) */
		if (open_lamas) {
			open_lamas = 0;
			pointer_hide();
			k->publish("lamas.consola", 0);
			hidden = 1; donde(2);
			k->run("lamas", "");                     /* the lamas call the other modules */
			hidden = 0;
			{ struct Acceso *ac = (struct Acceso *)k->find("acceso"); if (k->find("lamas.consola") && !(ac && ac->magic == ACCESO_MAGIC && ac->version >= 3 && ac->cerrando)) break; }
			draw_home(a);
			if (t) tail = t->head;
			if (m) { seen = m->packets; buttons = m->buttons; if (m->ready) pointer_show(m->x, m->y); }
			continue;
		}
		long c = k->trykey();
		if (c < 0) {
			u64 now = k->ticks();
			if (now - last >= 1000) {
				last = now;
				if (usb_scan) usb_scan();
				if (vol_borrado()) { int ox = px, oy = py; pointer_hide(); draw_footer(); if (ox >= 0) pointer_show(ox, oy); }
				if (bat_key() != bat_drawn) { int ox = px, oy = py; u32 low = bat_key(); pointer_hide(); draw_battery(); if (low && !(low & 1) && (low - 1000) / 4 <= 10) { status_text = "Queda poca bater\241a: enchufa el cargador"; draw_status(); } if (ox >= 0) pointer_show(ox, oy); }
				k->rtc(clock_now);
				if (clock_now[4] != clock_drawn[4] || clock_now[3] != clock_drawn[3] || clock_now[0] != clock_drawn[0]) { int ox = px, oy = py; pointer_hide(); draw_clock(); if (ox >= 0) pointer_show(ox, oy); }
			}
			__asm__ volatile("hlt");
			continue;
		}
		if (c == 27) { struct Acceso *ac = (struct Acceso *)k->find("acceso"); if (ac && ac->magic == ACCESO_MAGIC && ac->version >= 3 && ac->cerrando) continue; break; }
		int ox = px, oy = py;
		pointer_hide();
		u32 composing = tecla_py.comp;
		if (c == 8) tecla_borra(input, &len, &caret);
		else if (c == 10) { if (!tecla_intro()) submit(); }   /* Enter while composing Chinese keeps its letters */
		else if (c >= 32 && c < 256) tecla_escribe(k, input, &len, &caret, sizeof input, (u8)c);   /* Cyrillic, Chinese */
		draw_input();
		if (composing || tecla_py.comp) draw_status();
		if (ox >= 0) pointer_show(ox, oy);
	}
	pointer_hide(); donde(0);
	/* An AI may still be loading: its news no longer have where to go. */
	hidden = 1;
	k->publish("interfaz.estado", 0);
	idioma_fin();
	k->free(BB, pages);
	k->cls();
	return 0;
}
