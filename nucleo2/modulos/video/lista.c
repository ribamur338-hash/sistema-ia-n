/* Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
 * Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
 * Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
 * Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE. */
/* Multimedia > Video (2026-11-21): the videos of the data disk in a list; Enter or a click plays one on the whole
 * screen through the "video" service. While it plays: Space pauses, the arrows jump 10 s, Esc stops and comes back
 * to the list. Esc in the list goes back to the lamas; F1, to Inicio. Same look as IMAGENES.MOD. */
/* ventana.h brings its own memset/memcpy for modules without a C library; here musl's are linked. */
#define memset lista_memset
#define memcpy lista_memcpy
#include "../../include/ventana.h"
#include "../../include/idioma.h"
#undef memset
#undef memcpy
#include "../../include/disco.h"
#include "../../include/video.h"

#define C_BG 0x07101bu
#define C_BAR 0x0b1f33u
#define C_LINE 0x19cfffu
#define C_TEXT 0xe7edfau
#define C_SOFT 0x9ab7c9u
#define C_SEL 0x16405eu
#define C_CLOSE 0xc42b1cu
#define C_ERR 0xff7a6au
static u32 S1, TH, RH, FH, CW;
static void fill(u32 x, u32 y, u32 w, u32 h, u32 c) { for (u32 j = y; j < y + h && j < P.height; j++) { volatile u32 *r = P.fb + (u64)j * P.stride; for (u32 i = x; i < x + w && i < P.width; i++) r[i] = c; } }
static void glyph_rows(u32 x, u32 y, const u16 *rows, u32 w, u32 fg, u32 bg) {
	for (u32 r = 0; r < 16; r++) { u32 bits = rows[r]; for (u32 a = 0; a < S1; a++) { u32 yy = y + r * S1 + a; if (yy >= P.height) return; volatile u32 *row = P.fb + (u64)yy * P.stride;
		for (u32 k = 0; k < w; k++) { u32 c = bits & (0x8000u >> k) ? fg : bg; for (u32 b = 0; b < S1; b++) { u32 xx = x + k * S1 + b; if (xx < P.width) row[xx] = c; } } } }
}
static void glyph(u32 x, u32 y, u8 ch, u32 fg, u32 bg) { char q[2] = { (char)ch, 0 }; const char *p = q; u16 rows[16]; u32 w = idioma_letra16(K, &p, rows); glyph_rows(x, y, rows, w, fg, bg); }
/* A text, translated (include/idioma.h), in at most max cells; a Chinese letter takes two. */
static void str(u32 x, u32 y, const char *t, u32 fg, u32 bg, u32 max) {
	t = idioma_tr(K, t);
	for (u32 i = 0; i < max && *t; ) { u16 rows[16]; u32 w = idioma_letra16(K, &t, rows), n = w / 8; if (i + n > max) break; glyph_rows(x + i * CW, y, rows, w, fg, bg); i += n; }
}
static void bar_top(const char *t) { fill(0, 0, P.width, TH, C_BAR); fill(0, TH - S1, P.width, S1, C_LINE); str(14 * S1, (TH - 16 * S1) / 2, t, C_LINE, C_BAR, (P.width - 120 * S1) / CW);
	fill(P.width - 44 * S1, 0, 44 * S1, TH - S1, C_CLOSE); glyph(P.width - 26 * S1, (TH - 16 * S1) / 2, 'X', 0xffffff, C_CLOSE);
	if (ventana_puede()) fill(P.width - 72 * S1, TH / 2, 12 * S1, 2 * S1, 0xffffff);   /* "-", to minimise (include/minimo.h) */ }
static void bar_foot(const char *t) { fill(0, P.height - FH, P.width, FH, C_BAR); str(14 * S1, P.height - FH + (FH - 16 * S1) / 2, t, C_SOFT, C_BAR, (P.width - 28 * S1) / CW); }
static const char ARROW[19][13] = {
	"X............", "XX...........", "XWX..........", "XWWX.........", "XWWWX........", "XWWWWX.......", "XWWWWWX......",
	"XWWWWWWX.....", "XWWWWWWWX....", "XWWWWWWWWX...", "XWWWWWWWWWX..", "XWWWWWWXXXXX.", "XWWWXWWX.....", "XWWXXWWX.....",
	"XWX..XWWX....", "XX...XWWX....", "X.....XWWX...", "......XWWX...", ".......XX...."};
static u32 under[19][13]; static int px = -1, py = -1;
static void ptr_hide(void) { if (px < 0) return; for (u32 j = 0; j < 19; j++) for (u32 i = 0; i < 13; i++) if (ARROW[j][i] != '.' && (u32)px + i < P.width && (u32)py + j < P.height) P.fb[(u64)(py + j) * P.stride + px + i] = under[j][i]; px = -1; }
static void ptr_show(int x, int y) { for (u32 j = 0; j < 19; j++) for (u32 i = 0; i < 13; i++) { char c = ARROW[j][i]; if (c == '.' || (u32)x + i >= P.width || (u32)y + j >= P.height) continue; volatile u32 *p = P.fb + (u64)(y + j) * P.stride + x + i; under[j][i] = *p; *p = c == 'X' ? 0 : 0xffffff; } px = x; py = y; }

/* As many rows as files the disk has (2026-12-20: they were 512 at most). */
static char (*NAME)[96]; static u64 *BYTES, list_pages; static u32 list_cap;
static int list_room(u32 n) {
	if (n <= list_cap) return 1;
	if (NAME) K->free(NAME, list_pages);
	list_pages = ((u64)n * 112 + 4095) / 4096; NAME = K->alloc(list_pages); list_cap = NAME ? n : 0;
	BYTES = (u64 *)(NAME + list_cap); return NAME != 0;
}
static void list_free(void) { if (NAME) K->free(NAME, list_pages); NAME = 0; list_cap = 0; }
 static u32 nf, sel, top; static const char *msg;
static int ext_is(const char *n, u32 len, const char *e) { u32 k = 0; while (e[k]) k++; if (len <= k) return 0; for (u32 i = 0; i < k; i++) { char c = n[len - k + i]; if (c >= 'A' && c <= 'Z') c += 32; if (c != e[i]) return 0; } return 1; }
static void scan(void) {
	static const char *ext[] = {".mp4", ".m4v", ".mov", ".mkv", ".webm", ".avi", ".mpg", ".mpeg", ".ts", ".ogv", ".ogg"};
	struct Disco *d = (struct Disco *)K->find("disco"); if (!d) { K->run("disco", ""); d = (struct Disco *)K->find("disco"); }
	nf = 0; if (!d || d->magic != DISCO_MAGIC || !d->abrir()) return;
	u32 total = d->total; if (!list_room(total)) { d->cerrar(); return; }
	for (u32 i = 0; i < total; i++) { const struct Entry *e = &d->dir[i]; if (!e->used || !e->bytes) continue; u32 n = 0; while (n < 95 && e->name[n]) n++;
		int ok = 0; for (u32 x = 0; x < sizeof ext / sizeof ext[0] && !ok; x++) ok = ext_is(e->name, n, ext[x]);
		if (!ok) continue;
		for (u32 k = 0; k <= n; k++) NAME[nf][k] = e->name[k]; BYTES[nf] = e->bytes; nf++; }
	d->cerrar();
}
static u32 put_dec(char *o, u32 k, u32 v) { char b[12]; u32 m = 0; do { b[m++] = (char)('0' + v % 10); v /= 10; } while (v); while (m) o[k++] = b[--m]; return k; }
static u32 rows(void) { return (P.height - TH - FH - 30 * S1) / RH; }
static void list(void) {
	ptr_hide(); bar_top("Multimedia - V\241deo");
	u32 y0 = TH + 4 * S1, R0 = rows(), cols = (P.width - 28 * S1) / CW;
	if (sel < top) top = sel; if (sel >= top + R0) top = sel - R0 + 1;
	for (u32 r = 0; r < R0; r++) {
		u32 i = top + r, y = y0 + r * RH, bg = i == sel && i < nf ? C_SEL : C_BG; fill(0, y, P.width, RH, bg);
		if (!nf && !r) { str(14 * S1, y + (RH - 16 * S1) / 2, "No hay v\241deos (.mp4, .mkv, .webm, .avi, .mpg, .ogv...) en el disco de datos.", C_SOFT, bg, cols); continue; }
		if (i >= nf) continue;
		str(14 * S1, y + (RH - 16 * S1) / 2, NAME[i], C_TEXT, bg, cols - 14);
		char s[16]; u32 k = 0; u64 b = BYTES[i]; k = put_dec(s, k, (u32)(b >= 1048576 ? b >> 20 : b >> 10)); const char *u = b >= 1048576 ? " MiB" : " KiB"; while (*u) s[k++] = *u++; s[k] = 0;
		str(P.width - 120 * S1, y + (RH - 16 * S1) / 2, s, C_SOFT, bg, 12);
	}
	u32 yb = y0 + R0 * RH; fill(0, yb, P.width, P.height - FH - yb, C_BG);
	if (msg) str(14 * S1, P.height - FH - 22 * S1, msg, C_ERR, C_BG, cols);
	bar_foot("Intro o clic: ver. Viendo: espacio pausa, flechas 10 s, Esc para. Esc: lamas. F1: Inicio.");
}
static void watch(struct Video *v, u32 i) {
	ptr_hide(); msg = 0;
	if (!v->tocar(NAME[i], 0, 0, 0, 0)) { msg = v->error; list(); return; }
	teclas_vaciar();
	while (v->sonando()) {
		int c = tecla_cruda();
		if (c < 0) { K->dormir(20); continue; }
		if (c == 0xe0 || c >= 0x80) continue;
		if (c == 0x01) { v->parar(); break; }
		if (c == 0x39) v->pausa();
		else if (c == 0x4d) v->saltar(10);
		else if (c == 0x4b) v->saltar(-10);
		else if (c == 0x48) v->saltar(60);
		else if (c == 0x50) v->saltar(-60);
	}
	if (v->error[0]) msg = v->error;
	fill(0, 0, P.width, P.height, C_BG); list();
	if (raton->ready) ptr_show(raton->x, raton->y);
}
u64 lista(const struct Kapi *k) {
	if (!ventana_abrir(k)) return 1;
	struct Video *v = (struct Video *)k->find("video");
	if (!v || v->magic != VIDEO_MAGIC) return 1;
	S1 = P.width >= 1600 ? 2 : 1; CW = 8 * S1; TH = 30 * S1; RH = 18 * S1; FH = 24 * S1;
	fill(0, 0, P.width, P.height, C_BG);
	k->publish("lamas.f1", 0);
	scan(); sel = top = 0; msg = 0; list();
	if (raton->ready) ptr_show(raton->x, raton->y);
	u32 buttons = raton->buttons; u64 seen = raton->packets;
	for (;;) {
		if (raton->packets != seen) {
			seen = raton->packets; int x = raton->x, y = raton->y; u32 b = raton->buttons, down = (b & 1) && !(buttons & 1); buttons = b;
			if (x != px || y != py) { ptr_hide(); ptr_show(x, y); }
			if (down) {
				if ((u32)y < TH && (u32)x >= P.width - 44 * S1) break;
				if ((u32)y < TH && (u32)x >= P.width - 88 * S1 && ventana_puede()) { ptr_hide(); ventana_minimizar(); ptr_show(raton->x, raton->y); seen = raton->packets; buttons = raton->buttons; continue; }
				if ((u32)y >= TH + 4 * S1) { u32 r = ((u32)y - TH - 4 * S1) / RH, i = top + r; if (r < rows() && i < nf) { if (i == sel) { watch(v, i); seen = raton->packets; buttons = raton->buttons; } else { sel = i; list(); } } }
			}
		}
		int c = tecla_cruda();
		if (c < 0) { k->dormir(10); continue; }
		if (c >= 0x80 || c == 0xe0) continue;
		if (c == 0x3b) { k->publish("lamas.f1", 1); break; }
		if (c == 0x01) break;
		if (c == 0x48 && sel) { sel--; list(); }
		else if (c == 0x50 && sel + 1 < nf) { sel++; list(); }
		else if (c == 0x49) { sel = sel > rows() ? sel - rows() : 0; list(); }
		else if (c == 0x51) { sel = sel + rows() < nf ? sel + rows() : (nf ? nf - 1 : 0); list(); }
		else if (c == 0x1c && nf) watch(v, sel);
	}
	ptr_hide();
	teclas_vaciar(); while (k->trykey() >= 0) {}
	list_free();
	return 0;
}
