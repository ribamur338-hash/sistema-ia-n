/* Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
 * Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
 * Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
 * Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE. */
/* MICAMD.MOD (2026-12-22): the microphone of laptops with AMD's ACP6x sound block (PCI 1022:15e2, revisions 60h and 6fh):
 * two digital microphones whose sound a DMA leaves in memory. Registers and order as in Linux, sound/soc/amd/yc
 * (GPL-2.0+). Run by AUDIO.MOD ("micamd auto"); only in the image for other PCs. */
#include "../../include/kapi.h"
#include "../../include/micint.h"
__attribute__((used)) const char mod_ayuda[] = "micamd  Micr\242fono interno de los port\240tiles AMD";
typedef unsigned short u16;
static const struct Kapi *K; static struct MicInt I; static u64 B; static u32 c0, on_;
#define RING 32768u
#define R(o) (*(volatile u32 *)(B + (o)))
static void sel(u32 bdf, u32 o) { __asm__ volatile("outl %0,%1" :: "a"(0x80000000u | bdf << 8 | (o & 252)), "Nd"((u16)0xcf8)); }
static u64 cli(void) { u64 f; __asm__ volatile("pushfq; popq %0; cli" : "=r"(f)); return f; }
static void sti(u64 f) { if (f & 512) __asm__ volatile("sti"); }
static u32 rd(u32 bdf, u32 o) { u32 v; u64 f = cli(); sel(bdf, o); __asm__ volatile("inl %1,%0" : "=a"(v) : "Nd"((u16)0xcfc)); sti(f); return v; }
static void wr(u32 bdf, u32 o, u32 v) { u64 f = cli(); sel(bdf, o); __asm__ volatile("outl %0,%1" :: "a"(v), "Nd"((u16)0xcfc)); sti(f); }
static int until(u32 o, u32 m, u32 v) { u64 a = K->ticks(); while ((R(o) & m) != v) if (K->ticks() - a > 100) return 0; return 1; }
static int reset(void) { R(0x1000) = 1; until(0x1000, 0x00010001, 0x00010001); R(0x1000) = 0; return until(0x1000, ~0u, 0); }
static int encender(u32 on) {
	if (!on) {
		if (!on_) return 1; on_ = 0;
		R(0x2c08) = 2; until(0x2c08, 2, 0); R(0x2c04) = 0; R(0x2c24) = 1; reset(); R(0x102c) = 0; R(0x1004) = 0;
		return 1;
	}
	if (on_) return 1;
	if (R(0x1028)) { if ((R(0x1028) & 3) != 1) R(0x1024) = 1; if (!until(0x1028, ~0u, 0)) return 0; }
	R(0x1004) = 1; if (!reset()) return 0; R(0x102c) = 3;
	u64 pa = (u64)I.anillo;
	R(0xc04) = 0x03800000u | 1u << 31; R(0xc00) = 2;                 /* its page table, in the block's own memory */
	for (u32 i = 0; i < RING / 4096; i++) { R(0x10000 + i * 8) = (u32)(pa + i * 4096); R(0x10004 + i * 8) = 1u << 31; }
	R(0x2c0c) = 0x4000000; R(0x2c10) = RING; R(0x2c20) = RING / 4; R(0xc40) = 1;
	R(0x2c28) = 0; R(0x2c2c) = 2; R(0x2c60) = 7; R(0x2c5c) = (R(0x2c5c) & ~0x18u) | 3u << 3;   /* stereo, 48 kHz, full gain */
	c0 = R(0x2c1c); R(0x2c04) = 1; R(0x2c08) = 1; on_ = 1;
	if (!until(0x2c08, 2, 2)) { encender(0); return 0; }
	return 1;
}
static u32 pos(void) { return R(0x2c1c) - c0; }
u64 mod_main(const struct Kapi *k, const char *args) {
	K = k; int quiet = args && args[0] == 'a'; const char *why = "Este PC no tiene el micr\242fono interno de AMD (ACP6x).\n";
	if (k->find("micro.interno")) { if (!quiet) k->print("Micr\242fono interno: listo (audio oir lo prueba)\n"); return 0; }
	if (!KAPI_HAS(k, mapear)) return 1;
	u32 dev = ~0u;
	for (u32 b = 0; b < 32 && dev == ~0u; b++) for (u32 d = 0; d < 32 && dev == ~0u; d++) for (u32 n = 0; n < 8; n++) {
		u32 bdf = b << 8 | d << 3 | n, v = rd(bdf, 0); if (v == ~0u) { if (!n) break; continue; }
		if (v == 0x15e21022) { u32 r = rd(bdf, 8) & 255; if (r == 0x60 || r == 0x6f) { dev = bdf; break; } } }
	if (dev == ~0u) goto no;
	u32 bar = rd(dev, 0x10); u64 pa = bar & ~15u; if ((bar & 6) == 4) pa |= (u64)rd(dev, 0x14) << 32; if (!pa || (bar & 1)) goto no;
	for (u32 p = rd(dev, 0x34) & 252, n = 0; p && n < 20; n++) { u32 v = rd(dev, p); if ((v & 255) == 1) { u32 s = rd(dev, p + 4); if (s & 3) { wr(dev, p + 4, s & ~3u); k->dormir(20); } } p = v >> 8 & 252; }
	wr(dev, 4, (rd(dev, 4) & 0xffff) | 6);
	if (!(B = k->mapear(pa, 0x11000))) goto no;
	u32 pin = R(0x1440); if (pin <= 3 || pin == 9 || pin == 15) goto no;    /* wired for another kind of sound chip */
	why = "Micr\242fono interno: sin memoria baja\n";
	u8 *r = k->alloc(RING / 4096); if (!r || (u64)r + RING > 0x100000000ull) goto no;
	I.magic = MICINT_MAGIC; I.bytes = RING; I.anillo = (const volatile int *)r; I.encender = encender; I.pos = pos;
	k->publish("micro.interno", (u64)&I); k->keep();
	if (!quiet) k->print("Micr\242fono interno: listo (audio oir lo prueba)\n");
	return 0;
no:	if (!quiet) k->print(why);
	return 1;
}
