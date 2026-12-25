/* Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
 * Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
 * Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
 * Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE. */
/* VOLUMEN.MOD: the volume control of Inicio and of the lamas' footer (include/volumen.h). INTERFAZ starts it. It changes the
 * volume of AUDIO.MOD, the same as Sonido's bars and the voice; with the sound still off it shows the one kept on the disk, and
 * the first touch starts the sound. */
#include "../../include/kapi.h"
#include "../../include/audio.h"
#include "../../include/disco.h"
#include "../../include/fuentes.h"
#include "../../include/volumen.h"
__attribute__((used)) const char mod_ayuda[] = "volumen [0..100]  El volumen del sistema";
void *memset(void *d, int c, unsigned long n) { u8 *p = d; while (n--) *p++ = (u8)c; return d; }
void *memcpy(void *d, const void *s, unsigned long n) { u8 *p = d; const u8 *q = s; while (n--) *p++ = *q++; return d; }
static const struct Kapi *K;
static struct Volumen V;
#define BAR_X 34
#define BAR_W 100
static u32 kept = 80, read, before;     /* before: what the loudspeaker gives back */
static struct Audio *audio(void) { struct Audio *a = (struct Audio *)K->find("audio"); return a && a->magic == AUDIO_MAGIC ? a : 0; }
static void lee(void) {
	struct Disco *d = (struct Disco *)K->find("disco"); if (!d || d->magic != DISCO_MAGIC || !d->abrir()) return;
	static u8 t[512]; u32 e = d->buscar("Sistema/sonido.txt"), v = 0;
	if (e != DISCO_NADA && d->dir[e].bytes >= 11 && d->dir[e].bytes < 512 && d->leer(d->dir[e].lba, t, 1) && t[0] == 'a' && t[9] == '=') {
		for (u32 i = 10; t[i] >= '0' && t[i] <= '9' && v < 1000; i++) v = v * 10 + t[i] - '0';
		if (v >= 10 && v <= 100) kept = v;     /* less than 10 comes back as 80 after switching on (audio.c) */
	}
	d->cerrar(); read = 1;
}
static u32 ahora(void) { struct Audio *a = audio(); if (a) return a->vol; if (!read) lee(); return kept; }
static u32 clave(void) { return ahora() + 1; }
static void pon(u32 v) {
	struct Audio *a = audio(); if (!a) { K->run("audio", "callado"); a = audio(); }
	kept = v; if (a) a->volumen(v);
}
static u32 mezcla(u32 a, u32 b, u32 t) { u32 n = 255 - t; return (((a >> 16 & 255) * n + (b >> 16 & 255) * t) / 255) << 16 | (((a >> 8 & 255) * n + (b >> 8 & 255) * t) / 255) << 8 | ((a & 255) * n + (b & 255) * t) / 255; }
static u32 *B, BW, BH;
static void punto(int x, int y, u32 c, u32 a) { if (x >= 0 && y >= 0 && (u32)x < BW && (u32)y < BH) { u32 *p = B + (u64)y * BW + x; *p = mezcla(*p, c, a > 255 ? 255 : a); } }
/* A disc, or a ring of 2 pixels, in 1/16 of a pixel; side: 1 = only its right part (the waves of the loudspeaker). */
static u32 raiz(u32 v) { u32 r = 0; while ((r + 1) * (r + 1) <= v) r++; return r; }
static void disco(int cx, int cy, int r, u32 c, int ring, int side) {
	for (int j = -r - 1; j <= r + 1; j++) for (int i = side ? r / 2 : -r - 1; i <= r + 1; i++) {
		if (side && (j > i || -j > i)) continue;
		int d = (int)raiz((u32)(i * i + j * j) * 256), o = r * 16 + 8 - d; if (o <= 0) continue; if (o > 16) o = 16;
		if (ring) { int n = d - (r - 2) * 16 - 8; if (n <= 0) continue; if (n < o) o = n; }
		punto(cx + i, cy + j, c, (u32)o * 16);
	}
}
static void pinta(u32 *bb, u32 w, u32 h, u32 x0, u32 y0) {
	B = bb; BW = w; BH = h; u32 v = ahora(); int x = (int)x0, y = (int)y0 + 14; u32 c = v ? 0xffffff : 0x8ea6cc;
	/* The loudspeaker: its box, its cone, and one, two waves, or a cross. */
	for (int j = -3; j <= 3; j++) for (int i = 2; i < 7; i++) punto(x + i, y + j, c, 255);
	for (int i = 7; i < 13; i++) for (int j = -(i - 3); j <= i - 3; j++) punto(x + i, y + j, c, 255);
	if (!v) for (int i = 0; i < 9; i++) for (int e = 0; e < 2; e++) { punto(x + 16 + i + e, y - 4 + i, 0xff7a6a, 255); punto(x + 16 + i + e, y + 4 - i, 0xff7a6a, 255); }
	else { disco(x + 11, y, 7, c, 1, 1); if (v > 50) disco(x + 11, y, 12, c, 1, 1); }
	int k = BAR_X + (int)(BAR_W * v / 100);
	for (int i = BAR_X; i <= BAR_X + BAR_W; i++) for (int j = -2; j <= 2; j++) { int corner = (i == BAR_X || i == BAR_X + BAR_W) && (j == -2 || j == 2); if (!corner) punto(x + i, y + j, i <= k ? 0x19cfff : 0xffffff, i <= k ? 255 : 70); }
	disco(x + k, y, 7, 0xffffff, 0, 0);
	const struct Fuentes *F = (const struct Fuentes *)K->find("interfaz.fuentes"); if (!F || F->magic != FUENTES_MAGIC) return;
	char t[6]; u32 n = 0; if (v >= 100) t[n++] = '1'; if (v >= 10) t[n++] = (char)('0' + v / 10 % 10); t[n++] = (char)('0' + v % 10); t[n] = 0;
	int tx = x + BAR_X + BAR_W + 13, ty = y - 9;
	for (const char *s = t; *s;) {
		const u8 *al; const struct Glyph82 *g = fuente_letra(F, 0, &s, &al);
		for (u32 j = 0; j < g->h; j++) for (u32 i = 0; i < g->w; i++) { u32 q = j * g->w + i; u8 a = al[g->offset + q / 2]; a = (q & 1) ? a & 15 : a >> 4; if (a) punto(tx + g->dx + (int)i, ty + g->dy + (int)j, 0xffffff, a * 17u); }
		tx += g->advance;
	}
}
static u32 en_barra, movido;
static void raton(int x, u32 fase) {
	if (fase == 0) {
		en_barra = x >= BAR_X - 8; movido = 1;
		if (!en_barra) { u32 v = ahora(); if (v) { before = v; pon(0); } else pon(before ? before : 60); }
	}
	if (fase < 2 && en_barra) { int v = (x - BAR_X) * 100 / BAR_W; v = v < 0 ? 0 : v > 100 ? 100 : v; if ((u32)v != ahora()) pon((u32)v); }
	if (fase == 2 && movido) { movido = 0; struct Audio *a = audio(); if (a && a->version >= 3) a->guardar(); }
}
u64 mod_main(const struct Kapi *k, const char *args) {
	struct Volumen *v = (struct Volumen *)k->find("volumen"); const char *s = args ? args : ""; while (*s == ' ') s++;
	K = k;
	if (!v) {
		if (!KAPI_HAS(k, keep)) return 1;
		V.magic = VOLUMEN_MAGIC; V.version = 1; V.ancho = 172; V.alto = 28; V.clave = clave; V.pinta = pinta; V.raton = raton;
		k->publish("volumen", (u64)&V); k->keep();
	}
	if (*s == 'i') return 0;
	if (*s >= '0' && *s <= '9') { u32 n = 0; while (*s >= '0' && *s <= '9' && n < 1000) n = n * 10 + (u32)(*s++ - '0'); pon(n > 100 ? 100 : n); struct Audio *a = audio(); if (a && a->version >= 3) a->guardar(); }
	k->print("Volumen: "); k->print_dec(ahora()); k->print(" %\n");
	return 0;
}
