/* Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
 * Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
 * Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
 * Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE. */
/* BATERIA.MOD (2026-12-22, user: "un modulo de control de la bateria para saber la carga que tiene"): reads the laptop's
 * battery from its embedded controller (ports 62h/66h) at the places its firmware uses (HP 15-fc1xxx, board 8EDB:
 * _BST, _BIF and _PSR of its DSDT). Only reads. Run by INTERFAZ.MOD, which draws it beside the clock; only in the
 * image for other PCs and only if the sound device says it is that board.
 *   bateria          everything it knows
 *   bateria prueba   the low battery alarm, to see and hear it */
#include "../../include/kapi.h"
#include "../../include/bateria.h"
#include "../../include/audio.h"
#include "../../include/voz.h"
#include "../../include/idioma.h"
__attribute__((used)) const char mod_ayuda[] = "bateria [prueba]  Carga de la bater\241a del port\240til; prueba: la alarma";
void *memset(void *d, int c, unsigned long n) { u8 *p = d; while (n--) *p++ = (u8)c; return d; }
static const struct Kapi *K; static struct Bateria A;
static u8 in(u16 p) { u8 v; __asm__ volatile("inb %1,%0" : "=a"(v) : "Nd"(p)); return v; }
static void out(u16 p, u8 v) { __asm__ volatile("outb %0,%1" :: "a"(v), "Nd"(p)); }
static u32 rd(u32 bdf, u32 o) { u32 v; u64 f; __asm__ volatile("pushfq; popq %0; cli" : "=r"(f)); __asm__ volatile("outl %0,%1" :: "a"(0x80000000u | bdf << 8 | o), "Nd"((u16)0xcf8)); __asm__ volatile("inl %1,%0" : "=a"(v) : "Nd"((u16)0xcfc)); if (f & 512) __asm__ volatile("sti"); return v; }
static int board(void) { for (u32 b = 0; b < 32; b++) for (u32 d = 0; d < 32; d++) for (u32 n = 0; n < 8; n++) { u32 x = b << 8 | d << 3 | n, v = rd(x, 0); if (v == ~0u) { if (!n) break; continue; } if (v == 0x15e21022 && rd(x, 0x2c) == 0x8edb103c) return 1; } return 0; }
static int w(u8 m, u8 v) { u64 t = K->ticks(); while ((in(0x66) & m) != v) { if (K->ticks() - t > 60) return 0; K->ceder(); } return 1; }
static int ec(u8 a) {
	if (in(0x66) == 0xff) return -1;
	for (int i = 0; i < 4 && (in(0x66) & 1); i++) in(0x62);
	if (!w(2, 0)) return -1; out(0x66, 0x80); if (!w(2, 0)) return -1; out(0x62, a); if (!w(1, 1)) return -1;
	return in(0x62);
}
static int ec2(u8 a) { for (int i = 0; i < 4; i++) { int h = ec(a + 1), l = ec(a), g = ec(a + 1); if (h < 0 || l < 0 || g < 0) return -1; if (h == g) return h << 8 | l; } return -1; }
#ifdef SIMULA
static int board_sim(void) { return 1; }
#define board board_sim
static int leer(void) {   /* the tests: 25 %, 19 %, 9 %, and the charger 5 s after the notice of the 9 % */
	static u64 t0; u64 t = K->ticks(); if (!t0) t0 = t; t -= t0;
	A.puesta = 1; A.porcentaje = t < 9000 ? 25 : t < 30000 ? 19 : 9; A.enchufado = t > 38000; A.cargando = A.enchufado; A.queda = 1; A.maxima = 1; return 1;
}
#else
static int leer(void) {
	int ac = ec(0x40), there = ec(0xa4), st = ec(0x82), left = ec2(0x85), full = ec2(0x72), des = ec2(0x70), cur = ec2(0x83), mv = ec2(0x87);
	if (ac < 0 || there < 0 || st < 0 || left < 0 || full < 0 || des < 0 || cur < 0 || mv < 0) return 0;
	if (cur & 0x8000) cur = 65536 - cur;
	A.enchufado = ac & 1; A.puesta = there & 1; A.cargando = (st & 2) != 0;
	if (full < 100 || full > 20000 || left > 20000) { if (A.puesta) return 0; left = 0; full = 1; }
	u32 p = ((u32)left * 100 + (u32)full / 2) / (u32)full; A.porcentaje = p > 100 ? 100 : p;
	A.queda = (u32)left; A.maxima = (u32)full; A.diseno = (u32)des; A.corriente = (u32)cur; A.voltios = (u32)mv;
	A.minutos = !A.enchufado && cur > 50 ? (u32)left * 60 / (u32)cur : 0;
	return 1;
}
#endif
/* The alarm (user, 2026-12-25, whose laptop had gone flat without a word: "hay que ponerle una alarma al control de bateria
 * para que me avise"). Unplugged: once at 20 %, and from 10 % down every two minutes: beeps, a notice over whatever is on the
 * screen and, if the voice is loaded and quiet, said aloud. Plugging the charger in takes it away. */
#define BAJA 20
#define MUY_BAJA 10
static void raya(const char *t) {
#ifdef SIMULA
	while (*t) out(0xe9, (u8)*t++);
#else
	(void)t;
#endif
}
static void pitidos(void) {
	static short p[17600]; u32 ph = 0;      /* 1.1 s at 16 kHz: high, low, high, low, a triangle wave that fades at both ends */
	struct Audio *a = (struct Audio *)K->find("audio");
	if (!a) { K->run("audio", "callado"); a = (struct Audio *)K->find("audio"); }
	if (!a || a->magic != AUDIO_MAGIC || !a->listo) { raya("[bateria: sin sonido]\n"); return; }
	for (u32 i = 0; i < 17600; i++) {
		u32 k = i / 4400, e = i % 4400, g = e < 200 ? e : e > 3400 ? 0 : e > 3200 ? 3400 - e : 200; ph += (k & 1 ? 660u : 990u) * 65536 / 16000;
		int v = (int)(ph & 65535); v = v < 32768 ? v - 16384 : 49152 - v; p[i] = (short)(v * (int)g / 200);
	}
	for (u32 d = 0, t = 0; d < 17600 && t < 100; t++) { d += a->escribir(p + d, 17600 - d, 16000, 1); if (d < 17600) K->dormir(20); }
	raya("[bateria: pitidos]\n");
}
static void habla(u32 pc) {
	struct Voz *v = (struct Voz *)K->find("voz"); const struct Idioma *i = idioma_de(K);
	if (!v || v->magic != VOZ_MAGIC || v->version < 4 || v->hablando() || (i && i->actual)) return;
	char s[80]; u32 n = 0; for (const char *t = "Bater\303\255a baja. Queda el "; *t;) s[n++] = *t++;
	if (pc >= 100) s[n++] = '1'; if (pc >= 10) s[n++] = (char)('0' + pc / 10 % 10); s[n++] = (char)('0' + pc % 10);
	for (const char *t = " por ciento. Enchufa el cargador."; *t;) s[n++] = *t++; s[n] = 0; v->decir_con(s, 0);
}
/* The notice: a red box at the top. Pages draw under it without knowing: what they put there is kept (deb) and given back. */
static u32 *car, *deb, cw, ch, cx, cy, cpag;
static void letras(u32 x, u32 y, const char *t, u32 k) {
	while (*t) { u16 r[16]; u32 w1 = idioma_letra16(K, &t, r);
		for (u32 j = 0; j < 16 * k; j++) for (u32 i = 0; i < w1 * k; i++) if ((r[j / k] & (0x8000u >> i / k)) && x + i < cw && y + j < ch) car[(y + j) * cw + x + i] = 0xffffff;
		x += w1 * k; }
}
static int cartel(u32 pc) {
	const struct BootInfo *b = K->boot_info(); if (!b->framebuffer || b->bpp != 32 || b->width < 640) return 0;
	char s[48]; u32 n = 0; for (const char *t = "Bater\241a baja: queda el "; *t;) s[n++] = *t++;
	if (pc >= 100) s[n++] = '1'; if (pc >= 10) s[n++] = (char)('0' + pc / 10 % 10); s[n++] = (char)('0' + pc % 10); s[n++] = ' '; s[n++] = '%'; s[n] = 0;
	/* the translation of a text with a number lives in a buffer of the service: a copy, before asking for the next */
	static char l1[160]; const char *t = idioma_tr(K, s); for (n = 0; t[n] && n < 159; n++) l1[n] = t[n]; l1[n] = 0;
	const char *l2 = idioma_tr(K, "Enchufa el cargador"); u32 k = b->width >= 1600 ? 3 : 2, a1 = idioma_ancho16(K, l1) * k, a2 = idioma_ancho16(K, l2) * k;
	cw = (a1 > a2 ? a1 : a2) + 32 * k; if (cw > b->width) cw = b->width; ch = 52 * k; cx = (b->width - cw) / 2; cy = 24 * k;
	cpag = (cw * ch * 8 + 4095) / 4096; car = (u32 *)K->alloc(cpag); if (!car) return 0; deb = car + cw * ch;
	for (u32 y = 0; y < ch; y++) for (u32 x = 0; x < cw; x++) car[y * cw + x] = x < k || y < k || x >= cw - k || y >= ch - k ? 0xffffff : 0xb01818;
	letras(a1 < cw ? (cw - a1) / 2 : 0, 8 * k, l1, k); letras(a2 < cw ? (cw - a2) / 2 : 0, 28 * k, l2, k);
	return 1;
}
static void pega(int first, int off) {
	const struct BootInfo *b = K->boot_info();
	for (u32 y = 0; y < ch; y++) { volatile u32 *f = (volatile u32 *)(b->framebuffer + (u64)(cy + y) * b->pitch) + cx; u32 *c = car + y * cw, *d = deb + y * cw;
		if (!first && !off) { u32 x = 0; while (x < cw && !((f[x] ^ c[x]) & 0xffffff)) x += 8; if (x >= cw) continue; }   /* reading the screen is slow: one point in eight tells */
		for (u32 x = 0; x < cw; x++) { u32 v = f[x]; if (first || ((v ^ c[x]) & 0xffffff)) d[x] = v; else if (!off) continue; f[x] = off ? d[x] : c[x]; } }
}
static void alarma(int test) {
	u32 pc = A.porcentaje; pitidos(); habla(pc);
	K->dormir(700);                                         /* the sound takes the screen saver away first */
	if (!cartel(pc)) return;
	pega(1, 0); raya("[bateria: cartel puesto]\n");
	for (u32 i = 0; i < 60; i++) { K->dormir(200); pega(0, 0); if (i % 5 == 4 && !test && leer() && A.enchufado) break; }   /* 12 s */
	pega(0, 1); K->free(car, cpag); car = 0; raya("[bateria: cartel quitado]\n");
}
static void vigila(void) {
#ifdef SIMULA
	{ static u32 once; const struct BootInfo *b = K->boot_info(); if (!once && K->ticks() > 9000) { once = 1; for (u32 y = b->height - 48; y < b->height; y++) for (u32 x = b->width / 2 - 100; x < b->width / 2 + 100; x++) ((volatile u32 *)(b->framebuffer + (u64)y * b->pitch))[x] = 0; raya("[prueba: volumen borrado]\n"); } }
#endif
	static u32 dada; static u64 last;                       /* dada: 1 = the 20 % one was given; 2 = the 10 % ones go on */
	if (A.probar) { A.probar = 0; alarma(1); return; }
	if (!A.lista || !A.puesta) return;
	if (A.enchufado) { dada = 0; return; }
	if (A.porcentaje <= MUY_BAJA) { if (dada < 2 || K->ticks() - last >= 120000) { dada = 2; last = K->ticks(); alarma(0); } }
	else if (A.porcentaje <= BAJA && !dada) { dada = 1; alarma(0); }
}
static void task(void *a) { (void)a; u32 bad = 0; for (;;) { if (leer()) { A.lista = 1; bad = 0; } else if (++bad >= 3) A.lista = 0; vigila(); for (u32 i = 0; i < 20 && !A.probar; i++) K->dormir(500); } }
static void n(const char *t, u32 v, const char *u) { K->print(t); K->print_dec(v); K->print(u); }
u64 mod_main(const struct Kapi *k, const char *args) {
	K = k; int quiet = args && args[0] == 'a';
	struct Bateria *b = (struct Bateria *)k->find("bateria");
	if (!b) {
		if (!KAPI_HAS(k, tarea_fin) || !board()) { if (!quiet) k->print("Este PC no tiene una bater\241a que sepa leer.\n"); return 1; }
		A.magic = BATERIA_MAGIC; A.version = 2; if (!quiet && leer()) A.lista = 1;
		if (k->tarea(task, 0, 8) < 0) return 1;
		k->publish("bateria", (u64)&A); k->keep(); b = &A; if (quiet) return 0;
	}
	if (args && args[0] == 'p') {
		if (b->version < 2 || !b->lista) { k->print("Bater\241a: el controlador no contesta\n"); return 1; }
		b->probar = 1; k->print("Prueba de la alarma de bater\241a\n"); return 0;
	}
	if (!b->lista) { k->print("Bater\241a: el controlador no contesta\n"); return 1; }
	if (!b->puesta) { k->print("Bater\241a: no est\240 puesta\n"); return 0; }
	n("Bater\241a: ", b->porcentaje, " %"); k->print(b->cargando ? ", cargando" : b->enchufado ? ", enchufado" : ", sin enchufar"); k->print("\n");
	n("  Queda ", b->queda, " de "); n("", b->maxima, " mAh"); n(" (de f\240brica ", b->diseno, ")\n");
	n("  ", b->voltios, " mV, "); n("", b->corriente, " mA");
	if (b->minutos) { n(", quedan unos ", b->minutos / 60, " h "); n("", b->minutos % 60, " min"); } k->print("\n");
	return 0;
}
