/* Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
 * Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
 * Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
 * Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE. */
/* PANTALLA.MOD: the screen saver (user, 2026-12-24: "un salvapantallas para que no se quemen las pantallas", "es un modulo
 * propio", "sin que pare los programas"). INTERFAZ starts it; it stays in memory with a task of its own.
 * After some minutes with no key, no mouse and no sound: black, with a dim clock that changes place every few seconds.
 * The programs go on, and go on drawing: the page table entries of the screen (2 MiB pages, one per piece of screen) are
 * turned to ordinary memory that starts as a copy of the screen, so what they draw goes there unseen, and Remoto, Grabar
 * and the screenshots go on seeing it. The saver turns them back, with interrupts closed, only while it draws a piece.
 * When someone comes back that memory is copied to the screen: everything is as the programs have it at that moment.
 * The kernel is as it was: only those entries change, and they are put back exactly.
 * Console: pantalla [MINUTOS | no | ahora]. Kept in Sistema/pantalla.txt. */
#include "../../include/kapi.h"
#include "../../include/raton.h"
#include "../../include/teclas.h"
#include "../../include/audio.h"
#include "../../include/disco.h"
#include "../../include/pantalla.h"
__attribute__((used)) const char mod_ayuda[] = "pantalla [MINUTOS | no | ahora]  Salvapantallas: reloj sobre negro tras unos minutos sin uso";
void *memset(void *d, int c, unsigned long n) { u8 *p = d; while (n--) *p++ = (u8)c; return d; }
void *memcpy(void *d, const void *s, unsigned long n) { u8 *p = d; const u8 *q = s; while (n--) *p++ = *q++; return d; }
#define BIG 0x200000ull
#define PADDR 0x000FFFFFFFFFF000ull
#define CONFIG "Sistema/pantalla.txt"
#define DEFECTO 5u
static const struct Kapi *K;
static struct Pantalla P;
static void e9(const char *s) { while (*s) __asm__ volatile("outb %0,$0xe9" :: "a"(*s++)); }
static u64 cierra(void) { u64 f; __asm__ volatile("pushfq; popq %0; cli" : "=r"(f) :: "memory"); return f; }
static void abre(u64 f) { __asm__ volatile("pushq %0; popfq" :: "r"(f) : "memory", "cc"); }

/* ---- The screen's page table entries ---- */
static u64 FB, bytes, first; static u32 W, H, PITCH, np;
static u64 *pd[16], was[16]; static u64 shadow;   /* shadow: 2 MiB aligned, as many pieces as the screen */
static void inval(u32 i) { u64 a = first + i * BIG; for (u32 j = 0; j < 512; j++) __asm__ volatile("invlpg (%0)" :: "r"(a + j * 4096ull) : "memory"); }
static void real(u32 i) { *pd[i] = was[i]; inval(i); }
static void hidden(u32 i) { *pd[i] = (shadow + i * BIG) | 0x83; inval(i); }
static int tables(void) {
	u64 cr3; __asm__ volatile("mov %%cr3, %0" : "=r"(cr3));
	const struct BootInfo *b = K->boot_info(); if (!b || !b->framebuffer || b->bpp != 32) return 0;
	FB = b->framebuffer; W = b->width; H = b->height; PITCH = b->pitch; bytes = (u64)PITCH * H;
	first = FB & ~(BIG - 1); np = (u32)((FB + bytes - first + BIG - 1) / BIG); if (np > 16) return 0;
	for (u32 i = 0; i < np; i++) {
		u64 a = first + i * BIG, *t = (u64 *)(cr3 & PADDR), e = t[a >> 39 & 511]; if (!(e & 1)) return 0;
		e = ((u64 *)(e & PADDR))[a >> 30 & 511]; if ((e & 0x81) != 1) return 0;
		pd[i] = (u64 *)(e & PADDR) + (a >> 21 & 511); if ((*pd[i] & 0x81) != 0x81) return 0;
	}
	if (!shadow) { u64 p = (u64)K->alloc(np * 512 + 511); if (!p) return 0; shadow = (p + BIG - 1) & ~(BIG - 1); }
	return 1;
}
/* 64 bytes at a time: the screen is slow to read in small pieces. */
static void copia(u64 d, u64 s, u64 n) {
	u64 k = n / 64; n -= k * 64;
	while (k--) { __asm__ volatile("movups (%0),%%xmm0; movups 16(%0),%%xmm1; movups 32(%0),%%xmm2; movups 48(%0),%%xmm3;"
		"movups %%xmm0,(%1); movups %%xmm1,16(%1); movups %%xmm2,32(%1); movups %%xmm3,48(%1)" :: "r"(s), "r"(d) : "xmm0", "xmm1", "xmm2", "xmm3", "memory"); s += 64; d += 64; }
	for (; n >= 4; n -= 4, s += 4, d += 4) *(volatile u32 *)d = *(volatile u32 *)s;
}
static void part(u32 i, u64 *a, u64 *n) { u64 x = first + i * BIG, y = x + BIG; if (x < FB) x = FB; if (y > FB + bytes) y = FB + bytes; *a = x; *n = y - x; }
static void esconde(void) {
	for (u32 i = 0; i < np; i++) { u64 a, n; part(i, &a, &n); u64 f = cierra(); was[i] = *pd[i]; copia(shadow + (a - first), a, n); hidden(i); abre(f); K->dormir(1); }
}
static void ensena(void) {
	for (u32 i = 0; i < np; i++) { u64 a, n; part(i, &a, &n); u64 f = cierra(); real(i); copia(a, shadow + (a - first), n); abre(f); }
}
/* A block on the real screen, a few rows each time. */
static void bloque(u32 x, u32 y, u32 w, u32 h, u32 c) {
	if (x >= W || y >= H) return; if (x + w > W) w = W - x; if (y + h > H) h = H - y;
	while (h) {
		u32 m = h > 16 ? 16 : h; u64 f = cierra(); for (u32 i = 0; i < np; i++) real(i);
		for (u32 j = 0; j < m; j++) { volatile u32 *p = (volatile u32 *)(FB + (u64)(y + j) * PITCH) + x; for (u32 i = 0; i < w; i++) p[i] = c; }
		__asm__ volatile("sfence" ::: "memory"); for (u32 i = 0; i < np; i++) hidden(i); abre(f); y += m; h -= m;
	}
}
/* ---- The clock, of seven strokes ---- */
static u32 u;   /* a stroke's width */
static void cifra(u32 x, u32 y, u32 n, u32 c) {
	static const u8 S[10] = {0x3f, 0x06, 0x5b, 0x4f, 0x66, 0x6d, 0x7d, 0x07, 0x7f, 0x6f}; u32 s = S[n % 10], l = 4 * u;
	if (s & 1) bloque(x + u, y, l, u, c); if (s & 2) bloque(x + u + l, y + u, u, l, c); if (s & 4) bloque(x + u + l, y + 2 * u + l, u, l, c);
	if (s & 8) bloque(x + u, y + 2 * u + 2 * l, l, u, c); if (s & 16) bloque(x, y + 2 * u + l, u, l, c); if (s & 32) bloque(x, y + u, u, l, c);
	if (s & 64) bloque(x + u, y + u + l, l, u, c);
}
static void reloj(u32 x, u32 y) {
	u8 t[6]; K->rtc(t); u32 c = 0x4a6580, d = 8 * u;
	cifra(x, y, t[3] / 10, c); cifra(x + d, y, t[3] % 10, c); bloque(x + 2 * d, y + 3 * u, u, u, c); bloque(x + 2 * d, y + 7 * u, u, u, c);
	cifra(x + 2 * d + 3 * u, y, t[4] / 10, c); cifra(x + 3 * d + 3 * u, y, t[4] % 10, c);
}
/* ---- Someone is there: a key, the mouse, or sound (music, a video, Tomás or Lucía speaking) ---- */
static u64 k_seen, m_seen;
static int alguien(void) {
	volatile struct Raton *m = (volatile struct Raton *)K->find("raton"); volatile struct Teclas *s = (volatile struct Teclas *)K->find("teclas.scan");
	struct Audio *a = (struct Audio *)K->find("audio"); u64 mp = m ? m->packets : 0, kh = s ? s->head : 0;
	int is = mp != m_seen || kh != k_seen; m_seen = mp; k_seen = kh;
	return is || (a && a->magic == AUDIO_MAGIC && a->listo && (a->en_cola() || a->sonando()));
}
static void protege(void) {
	if (!tables()) { e9("[pantalla: no se puede]\n"); return; }
	u64 t0 = K->ticks(); esconde(); P.activo = 1; bloque(0, 0, W, H, 0);
	e9("[pantalla: puesta]\n");
	u = W >= 3000 ? 16 : W >= 1600 ? 9 : 6; u32 cw = 34 * u, ch = 11 * u, x = 0, y = 0, on = 0; u64 last = 0, seed = t0 | 1;
	/* What asked for it, a click or a key, is still moving. */
	while (K->ticks() - t0 < 1200) { alguien(); K->dormir(50); }
	while (!alguien()) {
		if (!on || K->ticks() - last >= 8000) {
			if (on) bloque(x, y, cw, ch, 0);
			seed = seed * 6364136223846793005ull + 1442695040888963407ull;
			x = (u32)((seed >> 33) % (W - cw)); y = (u32)((seed >> 13 & 0xfffff) % (H - ch)); reloj(x, y); on = 1; last = K->ticks();
		}
		K->dormir(40);
	}
	ensena(); P.activo = 0; e9("[pantalla: quitada]\n");
}
/* ---- The minutes, kept on the data disk ---- */
static struct Disco *disco(void) { struct Disco *d = (struct Disco *)K->find("disco"); return d && d->magic == DISCO_MAGIC ? d : 0; }
static u32 numero(const char *s) { u32 v = 0; while (*s >= '0' && *s <= '9' && v < 10000) v = v * 10 + (u32)(*s++ - '0'); return v; }
static int lee(void) {
	struct Disco *d = disco(); if (!d || !d->abrir()) return 0; static u8 b[512];
	u32 e = d->buscar(CONFIG); if (e != DISCO_NADA && d->dir[e].bytes && d->dir[e].bytes < 512 && d->leer(d->dir[e].lba, b, 1)) P.minutos = numero((const char *)b);
	d->cerrar(); return 1;
}
static int guarda(u32 v) {
	char t[16]; u32 n = 0, k = 0; char r[8]; do r[k++] = (char)('0' + v % 10); while (v /= 10); while (k) t[n++] = r[--k]; t[n++] = '\n';
	struct Disco *d = disco(); if (!d || !d->abrir()) return 0; static u8 b[512]; memset(b, 0, 512); memcpy(b, t, n); int ok = d->escribir(CONFIG, b, n); d->cerrar(); return ok;
}
static void task(void *arg) {
	(void)arg; u64 t0 = K->ticks(), idle = t0; int read = 0;
	for (;;) {
		if (!read && K->ticks() - t0 > 5000) read = lee() || K->ticks() - t0 > 60000;
		if (alguien()) idle = K->ticks();
		if (P.ahora || (P.minutos && K->ticks() - idle >= (u64)P.minutos * 60000)) { P.ahora = 0; protege(); idle = K->ticks(); }
		K->dormir(200);
	}
}
static int word(const char *s, const char *w) { while (*w && *s == *w) { s++; w++; } return !*w && (!*s || *s == ' '); }
u64 mod_main(const struct Kapi *k, const char *args) {
	struct Pantalla *p = (struct Pantalla *)k->find("pantalla"); const char *s = args ? args : ""; while (*s == ' ') s++;
	K = k;
	if (!p) {
		if (!KAPI_HAS(k, tarea_fin)) return 1;
		p = &P; P.magic = PANTALLA_MAGIC; P.version = 1; P.minutos = DEFECTO;
		if (k->tarea(task, 0, 8) < 0) { k->print("Salvapantallas: no hay sitio para otra tarea\n"); return 1; }
		k->publish("pantalla", (u64)&P); k->keep();
	}
	if (p->magic != PANTALLA_MAGIC || word(s, "inicio")) return 0;
	if (word(s, "ahora")) { p->ahora = 1; return 0; }
	if (word(s, "no") || (*s >= '0' && *s <= '9')) { u32 v = word(s, "no") ? 0 : numero(s); if (v > 240) v = 240; p->minutos = v; if (!guarda(v)) k->print("Salvapantallas: no se pudo guardar en el disco\n"); }
	if (p->minutos) { k->print("Salvapantallas: a los "); k->print_dec(p->minutos); k->print(" minutos sin uso\n"); } else k->print("Salvapantallas: quitado\n");
	return 0;
}
