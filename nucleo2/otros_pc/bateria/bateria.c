/* Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
 * Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
 * Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
 * Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE. */
/* BATERIA.MOD (2026-12-22, user: "un modulo de control de la bateria para saber la carga que tiene"): reads the laptop's
 * battery from its embedded controller (ports 62h/66h) at the places its firmware uses (HP 15-fc1xxx, board 8EDB:
 * _BST, _BIF and _PSR of its DSDT). Only reads. Run by INTERFAZ.MOD, which draws it beside the clock; only in the
 * image for other PCs and only if the sound device says it is that board.
 *   bateria   everything it knows */
#include "../../include/kapi.h"
#include "../../include/bateria.h"
__attribute__((used)) const char mod_ayuda[] = "bateria  Carga de la bater\241a del port\240til";
void *memset(void *d, int c, unsigned long n) { u8 *p = d; while (n--) *p++ = (u8)c; return d; }
typedef unsigned short u16;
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
static void task(void *a) { (void)a; u32 bad = 0; for (;;) { if (leer()) { A.lista = 1; bad = 0; } else if (++bad >= 3) A.lista = 0; K->dormir(10000); } }
static void n(const char *t, u32 v, const char *u) { K->print(t); K->print_dec(v); K->print(u); }
u64 mod_main(const struct Kapi *k, const char *args) {
	K = k; int quiet = args && args[0] == 'a';
	struct Bateria *b = (struct Bateria *)k->find("bateria");
	if (!b) {
		if (!KAPI_HAS(k, tarea_fin) || !board()) { if (!quiet) k->print("Este PC no tiene una bater\241a que sepa leer.\n"); return 1; }
		A.magic = BATERIA_MAGIC; A.version = 1; if (!quiet && leer()) A.lista = 1;
		if (k->tarea(task, 0, 8) < 0) return 1;
		k->publish("bateria", (u64)&A); k->keep(); b = &A; if (quiet) return 0;
	}
	if (!b->lista) { k->print("Bater\241a: el controlador no contesta\n"); return 1; }
	if (!b->puesta) { k->print("Bater\241a: no est\240 puesta\n"); return 0; }
	n("Bater\241a: ", b->porcentaje, " %"); k->print(b->cargando ? ", cargando" : b->enchufado ? ", enchufado" : ", sin enchufar"); k->print("\n");
	n("  Queda ", b->queda, " de "); n("", b->maxima, " mAh"); n(" (de f\240brica ", b->diseno, ")\n");
	n("  ", b->voltios, " mV, "); n("", b->corriente, " mA");
	if (b->minutos) { n(", quedan unos ", b->minutos / 60, " h "); n("", b->minutos % 60, " min"); } k->print("\n");
	return 0;
}
