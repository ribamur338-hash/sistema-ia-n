/* Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
 * Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
 * Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
 * Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE. */
/* IMAGENES.MOD: Multimedia > Imagenes (user, 2026-11-19: "en lamas hay que habilitar las opciones"). The pictures
 * of the data disk (JPEG, PNG, GIF, BMP), in a list; Enter shows one on the whole screen, fitted, and the arrows go
 * to the one before or after. The decoders are the browser's (js/imagen.c in the pack entry MOTOR), loaded here as
 * NAV.MOD and the AI load it; BMP is read here. Esc goes back (from the picture to the list, from the list to the
 * lamas); F1 goes to Inicio ("lamas.f1"). */
#include "../../include/ventana.h"
#include "../../include/idioma.h"
#include "../../include/disco.h"
__attribute__((used)) const char mod_ayuda[] = "Visor de im\240genes del disco de datos (lamas: Multimedia > Im\240genes)";

/* ---- Screen helpers (as SISTEMA.MOD's) ---- */
#define C_BG 0x07101bu
#define C_BAR 0x0b1f33u
#define C_LINE 0x19cfffu
#define C_TEXT 0xe7edfau
#define C_SOFT 0x9ab7c9u
#define C_SEL 0x16405eu
#define C_CLOSE 0xc42b1cu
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

/* ---- The pictures of the disk ---- */
/* As many rows as files the disk has (2026-12-20: they were 512 at most). */
static char (*NAME)[96]; static u64 *LBA, *BYTES, list_pages; static u32 list_cap;
static int list_room(u32 n) {
	if (n <= list_cap) return 1;
	if (NAME) K->free(NAME, list_pages);
	list_pages = ((u64)n * 112 + 4095) / 4096; NAME = K->alloc(list_pages); list_cap = NAME ? n : 0;
	BYTES = (u64 *)(NAME + list_cap); LBA = BYTES + list_cap; return NAME != 0;
}
static void list_free(void) { if (NAME) K->free(NAME, list_pages); NAME = 0; list_cap = 0; }
 static u32 nf, sel, top;
static int ext_is(const char *n, u32 len, const char *e) { u32 k = 0; while (e[k]) k++; if (len <= k) return 0; for (u32 i = 0; i < k; i++) { char c = n[len - k + i]; if (c >= 'A' && c <= 'Z') c += 32; if (c != e[i]) return 0; } return 1; }
static struct Disco *disco(void) { struct Disco *d = (struct Disco *)K->find("disco"); if (!d) { K->run("disco", ""); d = (struct Disco *)K->find("disco"); } return d && d->magic == DISCO_MAGIC ? d : 0; }
static int scan(void) {
	struct Disco *d = disco(); nf = 0; if (!d || !d->abrir()) return 0;
	u32 total = d->total; if (!list_room(total)) { d->cerrar(); return 0; }
	for (u32 i = 0; i < total; i++) { const struct Entry *e = &d->dir[i]; if (!e->used || !e->bytes) continue; u32 n = 0; while (n < 95 && e->name[n]) n++;
		/* The backgrounds (.bin files in Fondos, user 2026-11-24: "un fondo es una imagen") are pictures too. */
		int fondo = n > 7 && e->name[0] == 'F' && e->name[1] == 'o' && e->name[2] == 'n' && e->name[3] == 'd' && e->name[4] == 'o' && e->name[5] == 's' && e->name[6] == '/' && ext_is(e->name, n, ".bin");
		if (!fondo && !ext_is(e->name, n, ".jpg") && !ext_is(e->name, n, ".jpeg") && !ext_is(e->name, n, ".png") && !ext_is(e->name, n, ".gif") && !ext_is(e->name, n, ".bmp")) continue;
		for (u32 k = 0; k <= n; k++) NAME[nf][k] = e->name[k]; LBA[nf] = e->lba; BYTES[nf] = e->bytes; nf++; }
	d->cerrar(); return 1;
}
/* ---- The decoders: the browser's engine in a region of its own ---- */
#define WR_BYTES 0x8000000ull
#define WR_DATA 0x7400000ull
#define WR_CODE 0x7600000ull
#define IMG_MAGIC 0x31474d49u
struct ImgJob {u32 magic, len; const u8 *data; u64 top, end; void (*yield)(void); u32 w, h; u32 *px; u32 frames, pad2; u16 delay[48];};
static u8 *R;
static const u8 *pack_entry(const char *name, u32 *bytes) {
	const struct BootInfo *b = K->boot_info(); if (!b->pack) return 0; const u8 *p = (const u8 *)b->pack; u32 count = *(const u32 *)(p + 16);
	for (u32 i = 0; i < count; i++) { const char *n = (const char *)(p + 64 + i * 20); u32 k = 0; while (name[k] && n[k] == name[k]) k++; if (!name[k] && (k == 12 || !n[k])) { *bytes = *(const u32 *)(p + 64 + i * 20 + 16); return p + *(const u32 *)(p + 64 + i * 20 + 12); } }
	return 0;
}
static int engine(void) {
	if (R) return 1;
	u32 bytes = 0; const u8 *m = pack_entry("MOTOR", &bytes);
	if (!m || bytes < 64 || *(const u64 *)m != 0x31544f4d324e534aull) return 0;
	u32 code = *(const u32 *)(m + 8), data = *(const u32 *)(m + 12), bss = *(const u32 *)(m + 16), nrel = *(const u32 *)(m + 20);
	if (64ull + code + data + nrel * 4ull > bytes || code > 0x200000 || data + bss > 0x100000) return 0;
	R = K->alloc(WR_BYTES / 4096); if (!R) return 0;
	move(R + WR_CODE, m + 64, code); move(R + WR_DATA, m + 64 + code, data); zero(R + WR_DATA + data, bss);
	const u32 *rel = (const u32 *)(m + 64 + code + data);
	for (u32 i = 0; i < nrel; i++) { u32 off = rel[i]; if ((off >= WR_DATA && off + 8 <= WR_DATA + data) || (off >= WR_CODE && off + 8 <= WR_CODE + code)) *(u64 *)(R + off) += (u64)R; }
	return 1;
}
/* The picture: its own area for the pixels and the decoders' work, freed with the next one. */
#define AREA_PAGES (160u * 256u)    /* 160 MiB: a 20-megapixel photo and its decoding */
static u8 *area; static u8 *file; static u64 file_pages;
static u32 PW, PHh; static u32 *PX; static const char *why;
static u32 rd16(const u8 *p) { return (u32)p[0] | (u32)p[1] << 8; }
static u32 rd32(const u8 *p) { return rd16(p) | rd16(p + 2) << 16; }
/* Uncompressed BMP, 24 or 32 bits. */
static int bmp(const u8 *f, u64 n) {
	if (n < 54 || f[0] != 'B' || f[1] != 'M') return 0;
	u32 off = rd32(f + 10), w = rd32(f + 18), hh = rd32(f + 22), bpp = rd16(f + 28), comp = rd32(f + 30); int up = 1;
	if ((int)hh < 0) { hh = (u32)-(int)hh; up = 0; }
	if ((bpp != 24 && bpp != 32) || (comp != 0 && comp != 3) || !w || !hh || w > 16384 || hh > 16384) return 0;
	u64 row = ((u64)w * (bpp / 8) + 3) & ~3ull; if (off + row * hh > n || (u64)w * hh * 4 > (u64)AREA_PAGES * 4096) return 0;
	PX = (u32 *)area; PW = w; PHh = hh;
	for (u32 y = 0; y < hh; y++) { const u8 *s = f + off + (up ? (u64)(hh - 1 - y) : y) * row; for (u32 x = 0; x < w; x++) { const u8 *q = s + x * (bpp / 8); PX[(u64)y * w + x] = (u32)q[2] << 16 | (u32)q[1] << 8 | q[0]; } }
	return 1;
}
/* The Inicio background (Fondos/barco.bin, NAV.MOD's format): 878 x 493, 16 x 16 squares of 8 colours each (a
 * palette of 55 x 31 squares from byte 32), then 3 bits per pixel from byte 54592. */
static int fondo(const u8 *f, u64 n) {
	if (n != 216914u) return 0;
	PX = (u32 *)area; PW = 878; PHh = 493;
	for (u32 y = 0; y < 493; y++) for (u32 x = 0; x < 878; x++) {
		u32 bit = (y * 878 + x) * 3, at = 54592 + (bit >> 3), k = ((u32)f[at] | ((u32)f[at + 1] << 8)) >> (bit & 7) & 7;
		const u8 *p = f + 32 + (((y >> 4) * 55 + (x >> 4)) * 8 + k) * 4;
		PX[y * 878 + x] = (u32)p[0] | (u32)p[1] << 8 | (u32)p[2] << 16;
	}
	return 1;
}
static void unload(void) { if (file) { K->free(file, file_pages); file = 0; } }
static int load(u32 i) {
	unload(); why = 0;
	if (!area) area = K->alloc(AREA_PAGES);
	if (!area) { why = "Sin memoria para la imagen"; return 0; }
	u64 sec = (BYTES[i] + 511) / 512; file_pages = (sec * 512 + 4095) / 4096;
	if (BYTES[i] > (64ull << 20)) { why = "La imagen es demasiado grande (m\240s de 64 MiB)"; return 0; }
	file = K->alloc(file_pages);
	if (!file || (u64)file + file_pages * 4096 > 0x100000000ull) { unload(); why = "Sin memoria baja para leer el archivo"; return 0; }
	struct Disco *d = disco();
	if (!d || !d->abrir()) { why = "No se puede abrir el disco"; return 0; }
	int ok = d->leer(LBA[i], file, (u32)sec); d->cerrar();
	if (!ok) { why = "Error al leer el disco"; return 0; }
	if (bmp(file, BYTES[i]) || fondo(file, BYTES[i])) return 1;
	if (!engine()) { why = "Falta el motor de im\240genes (MOTOR) en el paquete"; return 0; }
	static struct ImgJob job; zero(&job, sizeof job);
	job.magic = IMG_MAGIC; job.len = (u32)BYTES[i]; job.data = file; job.top = (u64)area; job.end = (u64)area + (u64)AREA_PAGES * 4096; job.frames = 1;
	u32 r = ((u32 (*)(struct ImgJob *))(R + WR_CODE + 24))(&job);
	if (!r || !job.px || !job.w || !job.h) { why = "Formato no admitido o archivo da\244ado"; return 0; }
	PX = job.px; PW = job.w; PHh = job.h; return 1;
}
/* Fitted to the screen (never enlarged past twice), each screen point from the area of the picture it covers. */
static void show(u32 i) {
	ptr_hide();
	char t[140]; u32 k = 0; const char *a = "Im\240genes - "; while (*a) t[k++] = *a++; for (u32 j = 0; NAME[i][j] && k < 120; j++) t[k++] = NAME[i][j]; t[k] = 0;
	bar_top(t); bar_foot("Cargando...");
	u32 top0 = TH, H = P.height - TH - FH, W = P.width;
	fill(0, top0, W, H, 0);
	if (!load(i)) { str(20 * S1, top0 + 20 * S1, why ? why : "No se ha podido abrir", 0xff7a6a, 0, (W - 40 * S1) / CW); bar_foot("Flechas: anterior y siguiente. Esc vuelve a la lista."); return; }
	u64 sw = (u64)W * 1024 / PW, sh = (u64)H * 1024 / PHh, s = sw < sh ? sw : sh; if (s > 2048) s = 2048; if (!s) s = 1;
	u32 dw = (u32)((u64)PW * s / 1024), dh = (u32)((u64)PHh * s / 1024); if (!dw) dw = 1; if (!dh) dh = 1;
	u32 x0 = (W - dw) / 2, y0 = top0 + (H - dh) / 2;
	for (u32 y = 0; y < dh; y++) {
		u32 sy0 = (u32)((u64)y * PHh / dh), sy1 = (u32)((u64)(y + 1) * PHh / dh); if (sy1 <= sy0) sy1 = sy0 + 1; if (sy1 - sy0 > 4) sy1 = sy0 + 4;
		volatile u32 *row = P.fb + (u64)(y0 + y) * P.stride + x0;
		for (u32 x = 0; x < dw; x++) {
			u32 sx0 = (u32)((u64)x * PW / dw), sx1 = (u32)((u64)(x + 1) * PW / dw); if (sx1 <= sx0) sx1 = sx0 + 1; if (sx1 - sx0 > 4) sx1 = sx0 + 4;
			u32 r = 0, g = 0, b = 0, n = 0;
			for (u32 yy = sy0; yy < sy1 && yy < PHh; yy++) for (u32 xx = sx0; xx < sx1 && xx < PW; xx++) { u32 c = PX[(u64)yy * PW + xx]; r += (c >> 16) & 255; g += (c >> 8) & 255; b += c & 255; n++; }
			row[x] = n ? (r / n) << 16 | (g / n) << 8 | (b / n) : 0;
		}
	}
	char f[120]; k = 0; a = "Flechas: anterior y siguiente. Esc vuelve a la lista. "; while (*a) f[k++] = *a++;
	char nb[12]; u32 m = 0, v = PW; do nb[m++] = (char)('0' + v % 10); while (v /= 10); while (m) f[k++] = nb[--m]; f[k++] = ' '; f[k++] = 'x'; f[k++] = ' ';
	v = PHh; do nb[m++] = (char)('0' + v % 10); while (v /= 10); while (m) f[k++] = nb[--m]; f[k] = 0;
	bar_foot(f);
}
static u32 rows(void) { return (P.height - TH - FH - 8 * S1) / RH; }
static void list(void) {
	ptr_hide(); bar_top("Multimedia - Im\240genes del disco de datos");
	u32 y0 = TH + 4 * S1, R0 = rows(), cols = (P.width - 28 * S1) / CW;
	if (sel < top) top = sel; if (sel >= top + R0) top = sel - R0 + 1;
	for (u32 r = 0; r < R0; r++) {
		u32 i = top + r, y = y0 + r * RH, bg = i == sel && i < nf ? C_SEL : C_BG; fill(0, y, P.width, RH, bg);
		if (!nf && !r) { str(14 * S1, y + (RH - 16 * S1) / 2, "No hay im\240genes (.jpg, .png, .gif, .bmp) en el disco de datos.", C_SOFT, bg, cols); continue; }
		if (i >= nf) continue;
		str(14 * S1, y + (RH - 16 * S1) / 2, NAME[i], C_TEXT, bg, cols - 14);
		char s[16]; u32 k = 0; u64 b = BYTES[i]; u64 v = b >= 1048576 ? b >> 20 : b >> 10; char nb[12]; u32 m = 0; do nb[m++] = (char)('0' + v % 10); while (v /= 10); while (m) s[k++] = nb[--m];
		const char *u = b >= 1048576 ? " MiB" : " KiB"; while (*u) s[k++] = *u++; s[k] = 0; str(P.width - 120 * S1, y + (RH - 16 * S1) / 2, s, C_SOFT, bg, 12);
	}
	fill(0, y0 + R0 * RH, P.width, P.height - FH - (y0 + R0 * RH), C_BG);
	bar_foot("Flechas mueven; Intro o un clic la abre; Esc vuelve a las lamas; F1, a Inicio.");
}
u64 mod_main(const struct Kapi *k, const char *args) {
	if (!ventana_abrir(k)) return 1;
	S1 = P.width >= 1600 ? 2 : 1; CW = 8 * S1; TH = 30 * S1; RH = 18 * S1; FH = 24 * S1;
	fill(0, 0, P.width, P.height, C_BG);
	k->publish("lamas.f1", 0);
	scan(); sel = top = 0;
	/* "imagenes NOMBRE" (the explorer, 2026-11-24): that picture at once; Esc goes back to the explorer. */
	int viewing = 0, direct = 0;
	if (args && args[0]) for (u32 i = 0; i < nf; i++) { u32 k2 = 0; while (args[k2] && NAME[i][k2] == args[k2]) k2++; if (!args[k2] && !NAME[i][k2]) { sel = i; viewing = direct = 1; break; } }
	if (viewing) show(sel); else list();
	if (raton->ready) ptr_show(raton->x, raton->y);
	u32 buttons = raton->buttons; u64 seen = raton->packets;
	for (;;) {
		if (raton->packets != seen) {
			seen = raton->packets; int x = raton->x, y = raton->y; u32 b = raton->buttons, down = (b & 1) && !(buttons & 1); buttons = b;
			if (x != px || y != py) { ptr_hide(); ptr_show(x, y); }
			if (down) {
				if ((u32)y < TH && (u32)x >= P.width - 44 * S1) { if (viewing && !direct) { viewing = 0; list(); continue; } break; }
				if ((u32)y < TH && (u32)x >= P.width - 88 * S1 && ventana_puede()) { ptr_hide(); ventana_minimizar(); ptr_show(raton->x, raton->y); seen = raton->packets; buttons = raton->buttons; continue; }
				if (!viewing && (u32)y >= TH + 4 * S1) { u32 i = top + ((u32)y - TH - 4 * S1) / RH; if (i < nf) { if (i == sel) { viewing = 1; show(sel); } else { sel = i; list(); } } }
			}
		}
		int c = tecla_cruda();
		if (c < 0) { __asm__ volatile("hlt"); continue; }
		if (c >= 0x80 || c == 0xe0) continue;
		if (c == 0x3b) { k->publish("lamas.f1", 1); break; }
		if (c == 0x01) { if (viewing && !direct) { viewing = 0; list(); continue; } break; }
		if (viewing) {
			if ((c == 0x4b || c == 0x48) && sel) { sel--; show(sel); }
			else if ((c == 0x4d || c == 0x50) && sel + 1 < nf) { sel++; show(sel); }
			continue;
		}
		if (c == 0x48 && sel) { sel--; list(); }
		else if (c == 0x50 && sel + 1 < nf) { sel++; list(); }
		else if (c == 0x49) { sel = sel > rows() ? sel - rows() : 0; list(); }
		else if (c == 0x51) { sel = sel + rows() < nf ? sel + rows() : (nf ? nf - 1 : 0); list(); }
		else if (c == 0x1c && nf) { viewing = 1; show(sel); }
	}
	ptr_hide(); unload();
	if (area) { k->free(area, AREA_PAGES); area = 0; }
	if (R) { k->free(R, WR_BYTES / 4096); R = 0; }
	teclas_vaciar(); while (k->trykey() >= 0) {}
	list_free();
	return 0;
}
