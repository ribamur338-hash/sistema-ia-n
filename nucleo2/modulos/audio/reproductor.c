/* Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
 * Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
 * Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
 * Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE. */
/* Multimedia > Audio (2026-11-21): the sound files of the data disk in a list; Enter or a click plays one through
 * the "audio" service (in its own task: leaving the window, it goes on playing). Space stops it; + and - change the
 * volume; Esc goes back to the lamas; F1, to Inicio ("lamas.f1"). Same look as IMAGENES.MOD. */
#include "../../include/ventana.h"
#include "../../include/idioma.h"
#include "../../include/disco.h"
#include "../../include/audio.h"

#define C_BG 0x07101bu
#define C_BAR 0x0b1f33u
#define C_LINE 0x19cfffu
#define C_TEXT 0xe7edfau
#define C_SOFT 0x9ab7c9u
#define C_SEL 0x16405eu
#define C_CLOSE 0xc42b1cu
#define C_PLAY 0x2fd17au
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
 static u32 nf, sel, top; static int playing_i = -1;
static int ext_is(const char *n, u32 len, const char *e) { u32 k = 0; while (e[k]) k++; if (len <= k) return 0; for (u32 i = 0; i < k; i++) { char c = n[len - k + i]; if (c >= 'A' && c <= 'Z') c += 32; if (c != e[i]) return 0; } return 1; }
static void scan(void) {
	struct Disco *d = (struct Disco *)K->find("disco"); if (!d) { K->run("disco", ""); d = (struct Disco *)K->find("disco"); }
	nf = 0; if (!d || d->magic != DISCO_MAGIC || !d->abrir()) return;
	u32 total = d->total; if (!list_room(total)) { d->cerrar(); return; }
	for (u32 i = 0; i < total; i++) { const struct Entry *e = &d->dir[i]; if (!e->used || !e->bytes) continue; u32 n = 0; while (n < 95 && e->name[n]) n++;
		static const char *ext[] = {".wav", ".mp3", ".ogg", ".oga", ".opus", ".flac", ".m4a", ".aac", ".mka"};
		int ok = 0; for (u32 x = 0; x < sizeof ext / sizeof ext[0] && !ok; x++) ok = ext_is(e->name, n, ext[x]);
		if (!ok) continue;
		for (u32 k = 0; k <= n; k++) NAME[nf][k] = e->name[k]; BYTES[nf] = e->bytes; nf++; }
	d->cerrar();
}
static u32 put_dec(char *o, u32 k, u32 v, u32 w) { char b[12]; u32 m = 0; do { b[m++] = (char)('0' + v % 10); v /= 10; } while (v); while (m < w) b[m++] = '0'; while (m) o[k++] = b[--m]; return k; }
static u32 put_s(char *o, u32 k, const char *s) { while (*s) o[k++] = *s++; return k; }
static u32 rows(void) { return (P.height - TH - FH - 60 * S1) / RH; }
/* The bottom panel: what plays, how far, the volume. */
static void panel(struct Audio *a) {
	u32 y = P.height - FH - 56 * S1; fill(0, y, P.width, 56 * S1, C_BAR);
	char t[160]; u32 k = 0;
	if (a->sonando() && playing_i >= 0) { k = put_s(t, k, "Sonando: "); for (u32 i = 0; NAME[playing_i][i] && k < 120; i++) t[k++] = NAME[playing_i][i]; }
	else k = put_s(t, k, a->error[0] ? a->error : "Parado");
	t[k] = 0; str(14 * S1, y + 6 * S1, t, a->sonando() ? C_PLAY : C_SOFT, C_BAR, (P.width - 200 * S1) / CW);
	k = put_s(t, 0, "Volumen "); k = put_dec(t, k, a->vol, 1); k = put_s(t, k, " %"); t[k] = 0; str(P.width - 130 * S1, y + 6 * S1, t, C_TEXT, C_BAR, 16);
	u32 bx = 14 * S1, bw = P.width - 28 * S1 - 120 * S1, by = y + 30 * S1, bh = 10 * S1;
	fill(bx, by, bw, bh, 0x1b3550);
	if (a->sonando() && a->total_ms) { u32 f = (u32)((u64)bw * a->pos_ms / a->total_ms); if (f > bw) f = bw; fill(bx, by, f, bh, C_LINE); }
	k = 0; u32 p = a->sonando() ? a->pos_ms / 1000 : 0, tt = a->sonando() ? a->total_ms / 1000 : 0;
	k = put_dec(t, k, p / 60, 1); t[k++] = ':'; k = put_dec(t, k, p % 60, 2); k = put_s(t, k, " / "); k = put_dec(t, k, tt / 60, 1); t[k++] = ':'; k = put_dec(t, k, tt % 60, 2); t[k] = 0;
	str(bx + bw + 10 * S1, by - 3 * S1, t, C_TEXT, C_BAR, 16);
}
static void list(struct Audio *a) {
	ptr_hide(); bar_top("Multimedia - Audio");
	u32 y0 = TH + 4 * S1, R0 = rows(), cols = (P.width - 28 * S1) / CW;
	if (sel < top) top = sel; if (sel >= top + R0) top = sel - R0 + 1;
	for (u32 r = 0; r < R0; r++) {
		u32 i = top + r, y = y0 + r * RH, bg = i == sel && i < nf ? C_SEL : C_BG; fill(0, y, P.width, RH, bg);
		if (!nf && !r) { str(14 * S1, y + (RH - 16 * S1) / 2, a->listo ? "No hay archivos de sonido (.wav, .mp3, .ogg, .flac, .m4a...) en el disco de datos." : a->error, C_SOFT, bg, cols); continue; }
		if (i >= nf) continue;
		str(14 * S1, y + (RH - 16 * S1) / 2, NAME[i], (int)i == playing_i && a->sonando() ? C_PLAY : C_TEXT, bg, cols - 14);
		char s[16]; u32 k = 0; u64 b = BYTES[i]; k = put_dec(s, k, (u32)(b >= 1048576 ? b >> 20 : b >> 10), 1); k = put_s(s, k, b >= 1048576 ? " MiB" : " KiB"); s[k] = 0;
		str(P.width - 120 * S1, y + (RH - 16 * S1) / 2, s, C_SOFT, bg, 12);
	}
	fill(0, y0 + R0 * RH, P.width, P.height - FH - 56 * S1 - (y0 + R0 * RH), C_BG);
	panel(a);
	bar_foot("Intro o clic: tocar. Espacio: parar. + y -: volumen. Esc: lamas (sigue sonando). F1: Inicio.");
}

u64 reproductor(const struct Kapi *k) {
	if (!ventana_abrir(k)) return 1;
	struct Audio *a = (struct Audio *)k->find("audio");
	if (!a || a->magic != AUDIO_MAGIC) return 1;
	S1 = P.width >= 1600 ? 2 : 1; CW = 8 * S1; TH = 30 * S1; RH = 18 * S1; FH = 24 * S1;
	fill(0, 0, P.width, P.height, C_BG);
	k->publish("lamas.f1", 0);
	scan(); sel = top = 0; list(a);
	if (raton->ready) ptr_show(raton->x, raton->y);
	u32 buttons = raton->buttons; u64 seen = raton->packets, last = k->ticks(); u32 was = a->sonando();
	for (;;) {
		if (raton->packets != seen) {
			seen = raton->packets; int x = raton->x, y = raton->y; u32 b = raton->buttons, down = (b & 1) && !(buttons & 1); buttons = b;
			if (x != px || y != py) { ptr_hide(); ptr_show(x, y); }
			if (down) {
				if ((u32)y < TH && (u32)x >= P.width - 44 * S1) break;
				if ((u32)y < TH && (u32)x >= P.width - 88 * S1 && ventana_puede()) { ptr_hide(); ventana_minimizar(); ptr_show(raton->x, raton->y); seen = raton->packets; buttons = raton->buttons; continue; }
				if ((u32)y >= TH + 4 * S1) { u32 r = ((u32)y - TH - 4 * S1) / RH; u32 i = top + r; if (r < rows() && i < nf) { if (i == sel) { if (a->tocar(NAME[i])) playing_i = (int)i; } sel = i; list(a); } }
			}
		}
		/* The panel, four times a second, while something plays (or when it has just stopped). */
		if (k->ticks() - last >= 250) { last = k->ticks(); u32 now = a->sonando(); if (now || was != now) { int h = px >= 0; int ox = px, oy = py; if (h) ptr_hide(); if (was != now) list(a); else panel(a); if (h) ptr_show(ox, oy); } was = now; }
		int c = tecla_cruda();
		if (c < 0) { k->dormir(10); continue; }
		if (c >= 0x80 || c == 0xe0) continue;
		if (c == 0x3b) { k->publish("lamas.f1", 1); break; }
		if (c == 0x01) break;
		if (c == 0x48 && sel) { sel--; list(a); }
		else if (c == 0x50 && sel + 1 < nf) { sel++; list(a); }
		else if (c == 0x49) { sel = sel > rows() ? sel - rows() : 0; list(a); }
		else if (c == 0x51) { sel = sel + rows() < nf ? sel + rows() : (nf ? nf - 1 : 0); list(a); }
		else if (c == 0x1c && nf) { if (a->tocar(NAME[sel])) playing_i = (int)sel; list(a); }
		else if (c == 0x39) { a->parar(); list(a); }
		else if (c == 0x0d || c == 0x1b || c == 0x4e) { a->volumen(a->vol + 10 > 100 ? 100 : a->vol + 10); panel(a); }
		else if (c == 0x0c || c == 0x35 || c == 0x4a) { a->volumen(a->vol >= 10 ? a->vol - 10 : 0); panel(a); }
	}
	ptr_hide();
	teclas_vaciar(); while (k->trykey() >= 0) {}
	list_free();
	return 0;
}

/* ---- Configuración > Sonido (2026-12-22, user: "un control para controlar volumen, el sonido que entra por micrófono y
 * de salida por altavoces"): two bars, dragged or moved with the arrows, a button that silences each, and what the
 * microphone hears now. Both volumes are kept on the disk when the window closes. ---- */
u32 a_escuchando(void);
static u32 cy_(u32 i) { return TH + 34 * S1 + i * 150 * S1; }
static u32 cx0(void) { return 40 * S1; }
static u32 cw_(void) { return P.width - 40 * S1 - 90 * S1 - cx0(); }
static void meter(struct Audio *a, int hears) {
	u32 y = cy_(1) + 76 * S1, w = cw_(), v = hears ? a->nivel : 0, n = 0; for (u32 t = v; t > 1; t = t * 3 / 4) n++;   /* by ear: each step a quarter less */
	if (n > 36) n = 36; u32 f = w * n / 36, c = v > 30000 ? 0xff5a4a : n > 20 ? C_PLAY : C_SOFT;
	fill(cx0(), y, f, 8 * S1, c); fill(cx0() + f, y, w - f, 8 * S1, 0x1b3550);
	fill(cx0(), y + 14 * S1, w, 16 * S1, C_BG);
	str(cx0(), y + 14 * S1, !hears ? "No encuentro ning\243n micr\242fono" : !a->vol_mic ? "Micr\242fono en silencio" : v > 30000 ? "Demasiado alto: baja el micr\242fono" : n > 20 ? "Se te oye bien" : "Habla: aqu\241 se ve lo que oye", v > 30000 ? 0xff5a4a : C_SOFT, C_BG, w / CW);
}
static void slider(struct Audio *a, u32 i, u32 on, u32 val) {
	u32 y = cy_(i), w = cw_(), f = w * val / 100; char t[16]; u32 k = put_dec(t, 0, val, 1); k = put_s(t, k, " %"); t[k] = 0; (void)a;
	fill(0, y - 6 * S1, P.width, 72 * S1, C_BG);
	str(cx0(), y, i ? "Micr\242fono (lo que entra)" : "Altavoces (lo que sale)", on ? C_LINE : C_TEXT, C_BG, 40);
	fill(cx0(), y + 32 * S1, f, 12 * S1, val ? C_LINE : C_SOFT); fill(cx0() + f, y + 32 * S1, w - f, 12 * S1, 0x1b3550);
	u32 kx = cx0() + f > 6 * S1 ? cx0() + f - 6 * S1 : 0; fill(kx, y + 26 * S1, 12 * S1, 24 * S1, on ? 0xffffff : C_TEXT);
	str(cx0() + w + 16 * S1, y + 30 * S1, t, C_TEXT, C_BG, 6);
	u32 bx = cx0() + w - 90 * S1; fill(bx, y - 4 * S1, 90 * S1, 22 * S1, C_SEL); str(bx + 9 * S1, y - 1 * S1, val ? "Silenciar" : "Activar", 0xffffff, C_SEL, 9);
}
u64 control_sonido(const struct Kapi *k) {
	if (!ventana_abrir(k)) return 1;
	struct Audio *a = (struct Audio *)k->find("audio"); if (!a || a->magic != AUDIO_MAGIC || a->version < 3) return 1;
	S1 = P.width >= 1600 ? 2 : 1; CW = 8 * S1; TH = 30 * S1; RH = 18 * S1; FH = 24 * S1;
	fill(0, 0, P.width, P.height, C_BG); k->publish("lamas.f1", 0); bar_top("Sonido");
	bar_foot("Arrastra las barras, o flechas: arriba y abajo eligen, izquierda y derecha cambian. Esc: volver.");
	u32 mine = !a_escuchando(); int hears = a->entrada && a->escuchar(1);
	u32 row = 0, drag = 2, before[2] = {a->vol, a->vol_mic}, first[2] = {a->vol, a->vol_mic};
	if (!before[0]) before[0] = 60; if (!before[1]) before[1] = 50;
	slider(a, 0, 1, a->vol); slider(a, 1, 0, a->vol_mic); meter(a, hears);
	str(cx0(), cy_(0) + 76 * S1, a->listo ? "Al soltar la barra suena un tono para que oigas c\242mo queda" : a->error, C_SOFT, C_BG, cw_() / CW);
	if (raton->ready) ptr_show(raton->x, raton->y);
	u32 buttons = raton->buttons; u64 seen = raton->packets, last = k->ticks(), save = 0; int beep = 0;
	for (;;) {
		u32 v[2] = {a->vol, a->vol_mic}; int set = -1; u32 nv = 0;
		if (raton->packets != seen) {
			seen = raton->packets; int x = raton->x, y = raton->y; u32 b = raton->buttons, down = (b & 1) && !(buttons & 1); buttons = b;
			if (x != px || y != py) { ptr_hide(); ptr_show(x, y); }
			if (down) {
				if ((u32)y < TH && (u32)x >= P.width - 44 * S1) break;
				if ((u32)y < TH && (u32)x >= P.width - 88 * S1 && ventana_puede()) {
					if (hears && mine) a->escuchar(0); if (v[0] != first[0] || v[1] != first[1]) { a->guardar(); first[0] = v[0]; first[1] = v[1]; }
					ptr_hide(); ventana_minimizar(); mine = !a_escuchando(); hears = a->entrada && a->escuchar(1); ptr_show(raton->x, raton->y); seen = raton->packets; buttons = raton->buttons; continue; }
				for (u32 i = 0; i < 2; i++) { u32 yy = cy_(i), bx = cx0() + cw_() - 90 * S1;
					if ((u32)y >= yy - 4 * S1 && (u32)y < yy + 18 * S1 && (u32)x >= bx && (u32)x < bx + 90 * S1) { set = (int)i; row = i; if (v[i]) { before[i] = v[i]; nv = 0; } else nv = before[i]; }
					else if ((u32)y >= yy + 20 * S1 && (u32)y < yy + 56 * S1 && (u32)x + 10 * S1 >= cx0() && (u32)x < cx0() + cw_() + 10 * S1) drag = i; }
			}
			if (drag < 2) {
				if (b & 1) { int d = x - (int)cx0(); if (d < 0) d = 0; nv = ((u32)d * 100 + cw_() / 2) / cw_(); if (nv > 100) nv = 100; set = (int)drag; row = drag; }
				else { if (!drag) beep = 1; drag = 2; }
			}
		}
		int c = tecla_cruda();
		if (c == 0x3b) { k->publish("lamas.f1", 1); break; }
		if (c == 0x01) break;
		if (c == 0x48 || c == 0x50) { row = c == 0x50; ptr_hide(); slider(a, 0, !row, v[0]); slider(a, 1, row, v[1]); ptr_show(raton->x, raton->y); }
		if (c == 0x4b) { set = (int)row; nv = v[row] > 5 ? v[row] - 5 : 0; beep = !row; }
		if (c == 0x4d) { set = (int)row; nv = v[row] < 95 ? v[row] + 5 : 100; beep = !row; }
		if (set >= 0 && nv != v[set]) { if (set) a->volumen_mic(nv); else a->volumen(nv); ptr_hide(); slider(a, 0, !row, a->vol); slider(a, 1, row, a->vol_mic); ptr_show(raton->x, raton->y); }
		if (beep && a->listo && a->en_cola() < 20) { static short t[4800]; for (u32 i = 0; i < 4800; i++) { u32 p = i % 80; int s = p < 40 ? (int)p * 500 - 10000 : (int)(80 - p) * 500 - 10000; t[i] = (short)(i < 480 ? s * (int)i / 480 : i > 4320 ? s * (int)(4800 - i) / 480 : s); } a->escribir(t, 4800, 48000, 1); }
		beep = 0;
		if (k->ticks() - last >= 100) { last = k->ticks(); int h = px >= 0, ox = px, oy = py; if (h) ptr_hide(); meter(a, hears); if (h) ptr_show(ox, oy); }
		if (c < 0) k->dormir(10);
	}
	(void)save;
	if (hears && mine) a->escuchar(0);
	if (a->vol != first[0] || a->vol_mic != first[1]) a->guardar();
	ptr_hide(); teclas_vaciar(); while (k->trykey() >= 0) {}
	return 0;
}
