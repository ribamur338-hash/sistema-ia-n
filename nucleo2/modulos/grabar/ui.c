/* Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
 * Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
 * Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
 * Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE. */
/* GRABAR.MOD's window (Herramientas > Grabar pantalla, "grabar lama"): how long and how many pictures per second,
 * start or stop, and the last recording (to watch it with the system's player). Starting closes the window, so
 * the system is used as always while it records; coming back here stops it. Esc or F1 close it. */
#include "../../include/ventana.h"
#include "../../include/idioma.h"
#include "grabar.h"
#define FONT ((const volatile u8 *)0xb000)
#define PW 12u
#define PH 18u
static const u32 DUR[5] = {30, 60, 120, 300, 600};
static const char *const DUR_T[5] = {"30 s", "1 min", "2 min", "5 min", "10 min"};
static const u32 FPS[3] = {2, 5, 10};
static const char *const FPS_T[3] = {"2", "5", "10"};
static u32 k_, bx, by, bw, bh, dsel = 1, fsel = 1, px, py, under_on, under[PW * PH], *saved;
static const struct Kapi *KK; static u64 KK_ticks(void) { return KK->ticks(); }
static u32 slen(const char *t) { u32 n = 0; while (t[n]) n++; return n; }
static void rect(u32 x0, u32 y0, u32 w, u32 h, u32 c) { for (u32 j = 0; j < h; j++) for (u32 i = 0; i < w; i++) px_set(x0 + i, y0 + j, c); }
/* The system's letters (code page 437), k times their size. */
static void txt(u32 x, u32 y, const char *t, u32 c) {
	t = idioma_tr(K, t);   /* include/idioma.h */
	while (*t) { u16 rows[16]; u32 w = idioma_letra16(K, &t, rows);
		for (u32 r = 0; r < 16; r++) { u32 b = rows[r]; if (!b) continue; for (u32 i = 0; i < w; i++) if (b & (0x8000u >> i)) for (u32 a = 0; a < k_; a++) for (u32 e = 0; e < k_; e++) px_set(x + i * k_ + e, y + r * k_ + a, c); }
		x += w * k_; }
}
static u32 shape(u32 x, u32 y) { if (y < 12) return x > y ? 0 : (x == 0 || x == y || y == 11) ? 1 : 2; if (y < PH && x >= 3 && x <= 6) return (x == 3 || x == 6 || y == PH - 1) ? 1 : 2; return 0; }
static void ptr_hide(void) { if (!under_on) return; for (u32 j = 0; j < PH; j++) for (u32 i = 0; i < PW; i++) if (shape(i, j)) px_set(px + i, py + j, under[j * PW + i]); under_on = 0; }
static void ptr_show(void) { if (under_on) return; for (u32 j = 0; j < PH; j++) for (u32 i = 0; i < PW; i++) { u32 s = shape(i, j); if (s) { under[j * PW + i] = px_get(px + i, py + j); px_set(px + i, py + j, s == 1 ? 0 : 0xffffff); } } under_on = 1; }
/* Buttons: index, place. 0-4 duration, 5-7 pictures/s, 8 the big one, 9 watch the last one. */
static void btn(u32 i, u32 *x, u32 *y, u32 *w, u32 *h) {
	u32 k = k_;
	if (i < 5) { *x = bx + 24 * k + i * 84 * k; *y = by + 74 * k; *w = 78 * k; *h = 28 * k; }
	else if (i < 8) { *x = bx + 24 * k + (i - 5) * 84 * k; *y = by + 136 * k; *w = 78 * k; *h = 28 * k; }
	else if (i == 8) { *x = bx + 24 * k; *y = by + 186 * k; *w = bw - 48 * k; *h = 40 * k; }
	else { *x = bx + bw - 24 * k - 120 * k; *y = by + 244 * k; *w = 120 * k; *h = 26 * k; }
}
/* only = 1: just the line that says how it goes (while recording, twice a second), not the whole window
 * (user, 2026-11-27: the screen was drawn again all the time). */
static void draw(struct Grab *g, int only) {
	u32 k = k_, x, y, w, h; char t[128]; u32 n;
	ptr_hide();
	if (only) goto status;
	rect(bx + 4 * k, by + 4 * k, bw, bh, 0x334155); rect(bx, by, bw, bh, 0xf8fafc);
	rect(bx, by, bw, 34 * k, 0x0f172a); rect(bx, by + 34 * k, bw, k, 0x22d3ee);
	txt(bx + 14 * k, by + 9 * k, "Grabar pantalla", 0xffffff); 
	/* 2026-12-18: "-" and X, as in the other programs. */
	rect(bx + bw - 44 * k, by, 44 * k, 34 * k, 0xc42b1c); txt(bx + bw - 26 * k, by + 9 * k, "X", 0xffffff);
	if (ventana_puede()) { rect(bx + bw - 88 * k, by, 44 * k, 34 * k, 0x334155); rect(bx + bw - 73 * k, by + 17 * k, 14 * k, 2 * k, 0xffffff); }
	txt(bx + 24 * k, by + 50 * k, "Duraci\242n:", 0x334155);
	for (u32 i = 0; i < 5; i++) { btn(i, &x, &y, &w, &h); u32 on = i == dsel; rect(x, y, w, h, on ? 0x1e293b : 0xe2e8f0); rect(x, y + h - k, w, k, on ? 0x22d3ee : 0x94a3b8); txt(x + (w - idioma_celdas(K, DUR_T[i]) * 8 * k) / 2, y + (h - 16 * k) / 2, DUR_T[i], on ? 0xffffff : 0x1b2333); }
	txt(bx + 24 * k, by + 112 * k, "Fotos por segundo:", 0x334155);
	for (u32 i = 0; i < 3; i++) { btn(5 + i, &x, &y, &w, &h); u32 on = i == fsel; rect(x, y, w, h, on ? 0x1e293b : 0xe2e8f0); rect(x, y + h - k, w, k, on ? 0x22d3ee : 0x94a3b8); txt(x + (w - idioma_celdas(K, FPS_T[i]) * 8 * k) / 2, y + (h - 16 * k) / 2, FPS_T[i], on ? 0xffffff : 0x1b2333); }
	btn(8, &x, &y, &w, &h);
	const char *big = g->estado == 1 ? "Parar la grabaci\242n" : g->estado == 2 ? "Guardando el v\241deo..." : "Empezar a grabar";
	rect(x, y, w, h, g->estado == 1 ? 0xdc2626 : g->estado == 2 ? 0x64748b : 0x15803d); txt(x + (w - idioma_celdas(K, big) * 8 * k) / 2, y + (h - 16 * k) / 2, big, 0xffffff);
	/* What is going on. */
status:
	rect(bx + 24 * k, by + 240 * k, bw - 48 * k, 50 * k, 0xf8fafc);
	if (g->estado == 1) {
		u32 s = (u32)((KK_ticks() - g->inicio_ms) / 1000);
		n = 0; const char *p = "Grabando: "; while (*p) t[n++] = *p++;
		t[n++] = (char)('0' + s / 60 % 10); t[n++] = ':'; t[n++] = (char)('0' + s % 60 / 10); t[n++] = (char)('0' + s % 10);
		p = " de "; while (*p) t[n++] = *p++; u32 d = g->segundos; t[n++] = (char)('0' + d / 60 % 10); t[n++] = ':'; t[n++] = (char)('0' + d % 60 / 10); t[n++] = (char)('0' + d % 10); t[n] = 0;
		txt(bx + 24 * k, by + 248 * k, t, 0xb91c1c);
	} else if (g->estado == 2) {
		n = 0; const char *p = "Guardando: foto "; while (*p) t[n++] = *p++; u32 v = g->hechas, dg[10], m = 0; do { dg[m++] = v % 10; v /= 10; } while (v); while (m) t[n++] = (char)('0' + dg[--m]); t[n] = 0;
		txt(bx + 24 * k, by + 248 * k, t, 0x334155);
	} else {
		if (g->error[0]) txt(bx + 24 * k, by + 248 * k, g->error, 0xb91c1c);
		if (g->nombre[0]) { txt(bx + 24 * k, by + 268 * k, g->nombre, 0x15803d); btn(9, &x, &y, &w, &h); rect(x, y, w, h, 0x1e293b); txt(x + (w - idioma_celdas(K, "Ver") * 8 * k) / 2, y + (h - 16 * k) / 2, "Ver", 0xffffff); }
		else if (!g->error[0]) txt(bx + 24 * k, by + 248 * k, "Al empezar se cierra. Vuelve aqu\241 para pararla.", 0x64748b);
	}
	ptr_show();
}
static u32 hit(u32 mx, u32 my) { for (u32 i = 0; i < 10; i++) { u32 x, y, w, h; btn(i, &x, &y, &w, &h); if (mx >= x && mx < x + w && my >= y && my < y + h) return i; } return 99; }
u64 grabar_ventana(const struct Kapi *k, struct Grab *g) {
	if (!ventana_abrir(k)) return 1;
	KK = k; k_ = P.width >= 1600 ? 2 : 1; bw = 460 * k_; bh = 300 * k_; bx = (P.width - bw) / 2; by = (P.height - bh) / 2;
	/* The choices of the last recording come back. */
	for (u32 i = 0; i < 5; i++) if (DUR[i] == g->segundos) dsel = i;
	for (u32 i = 0; i < 3; i++) if (FPS[i] == g->fps) fsel = i;
	u64 pages = ((u64)(bw + 8 * k_) * (bh + 8 * k_) * 4 + 4095) / 4096; saved = k->alloc(pages);
	if (saved) for (u32 j = 0; j < bh + 8 * k_; j++) for (u32 i = 0; i < bw + 8 * k_; i++) saved[j * (bw + 8 * k_) + i] = px_get(bx + i, by + j);
	px = (u32)raton->x; py = (u32)raton->y; u32 buttons = raton->buttons, last_state = 99; u64 last = 0;
	teclas_vaciar(); draw(g, 0);
	int play = 0;
	for (;;) {
		int c = tecla_cruda();
		if (c == 0x01 || c == 0x3b) break;                      /* Esc, F1 */
		u32 act = 99;
		if (c == 0x1c) act = 8;                                  /* Intro: the big button */
		if (c == 0x4b && g->estado == 0 && dsel) { dsel--; draw(g, 0); }
		if (c == 0x4d && g->estado == 0 && dsel < 4) { dsel++; draw(g, 0); }
		if (c == 0x48 && g->estado == 0 && fsel < 2) { fsel++; draw(g, 0); }
		if (c == 0x50 && g->estado == 0 && fsel) { fsel--; draw(g, 0); }
		u32 nx = (u32)raton->x, ny = (u32)raton->y, b = raton->buttons, pressed = b & ~buttons & 1; buttons = b;
		if (nx != px || ny != py) { ptr_hide(); px = nx; py = ny; ptr_show(); }
		if (pressed && py >= by && py < by + 34 * k_ && px < bx + bw) {
			if (px >= bx + bw - 44 * k_) break;
			if (px >= bx + bw - 88 * k_ && ventana_puede()) { ptr_hide(); ventana_minimizar(); draw(g, 0); continue; }
		}
		if (pressed) act = hit(px, py);
		if (act < 5 && g->estado == 0) { dsel = act; draw(g, 0); }
		else if (act >= 5 && act < 8 && g->estado == 0) { fsel = act - 5; draw(g, 0); }
		else if (act == 8) {
			if (g->estado == 1) { g->parar(); draw(g, 0); }
			else if (g->estado == 0) { if (g->empezar(DUR[dsel], FPS[fsel])) break; draw(g, 0); }
		}
		else if (act == 9 && g->estado == 0 && g->nombre[0]) { play = 1; break; }
		/* The time and the state, twice a second. */
		u64 now = k->ticks(); if (g->estado != last_state) { if (last_state != 99) draw(g, 0); last = now; last_state = g->estado; } else if (g->estado && now - last >= 500) { draw(g, 1); last = now; }
		__asm__ volatile("hlt");
	}
	ptr_hide();
	if (saved) { for (u32 j = 0; j < bh + 8 * k_; j++) for (u32 i = 0; i < bw + 8 * k_; i++) px_set(bx + i, by + j, saved[j * (bw + 8 * k_) + i]); k->free(saved, pages); saved = 0; }
	teclas_vaciar();
	if (play) { char v[128] = "tocar "; u32 n = 6; for (u32 i = 0; g->nombre[i] && n < 127; i++) v[n++] = g->nombre[i]; v[n] = 0; k->run("video", v); }
	return 0;
}
