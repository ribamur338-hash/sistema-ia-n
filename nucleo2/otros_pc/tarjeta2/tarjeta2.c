/* Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
 * Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
 * Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
 * Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE. */
/* TARJETA2.MOD (2026-12-18): the network cards of other PCs, published as "tarjeta" like TARJETA.MOD (include/tarjeta.h),
 * which calls this one when it finds neither the HP's I217-LM nor a plain e1000. Only in the image for other PCs.
 *  - Intel PCI Express (e1000e family): 82574L (tried in QEMU), 82579, I217-V, I218, I219 (NOT tried: no such card here)
 *  - Realtek: 8139C+ (tried in QEMU), RTL8168/8111/8101 and RTL8125 (NOT tried)
 * One descriptor sent at a time, 32 to receive, polled from the clock: as TARJETA.MOD works. */
#include "../../include/kapi.h"
#include "../../include/tarjeta.h"
#include "../../include/pci.h"
__attribute__((used)) const char mod_ayuda[] = "Tarjetas de red de otros PC (la arranca tarjeta)";
void *memset(void *d, int c, unsigned long n) { u8 *p = d; while (n--) *p++ = (u8)c; return d; }
void *memcpy(void *d, const void *s, unsigned long n) { u8 *p = d; const u8 *q = s; while (n--) *p++ = *q++; return d; }
static const struct Kapi *K;
static struct Tarjeta T;
static Receptor receptor;
static u64 VA, rate; static u32 bdf, pci_id, kind, rxi, txi;
static u8 *rings, *rxb, *txb;        /* RX ring, TX ring (a page each), 32 x 2 KiB, 2 KiB */
enum { NONE, INTEL, INTEL_PCH, INTEL_SPT, R8139, R8168, R8125 };
#define NRX 32u
#define NTX 8u
static u64 tsc(void) { u32 a, d; __asm__ volatile("lfence;rdtsc" : "=a"(a), "=d"(d) :: "memory"); return (u64)d << 32 | a; }
static void us(u32 n) { u64 t = tsc(), w = rate / 1000000 * n; while (tsc() - t < w) __asm__ volatile("pause"); }
static void fence(void) { __asm__ volatile("mfence" ::: "memory"); }
static u32 rd(u32 r) { return *(volatile u32 *)(VA + r); }
static void wr(u32 r, u32 v) { *(volatile u32 *)(VA + r) = v; }
static u16 rd16(u32 r) { return *(volatile u16 *)(VA + r); }
static void wr16(u32 r, u16 v) { *(volatile u16 *)(VA + r) = v; }
static u8 rd8(u32 r) { return *(volatile u8 *)(VA + r); }
static void wr8(u32 r, u8 v) { *(volatile u8 *)(VA + r) = v; }
static void command(u16 v) { __asm__ volatile("outl %0,%w1" :: "a"(0x80000004u | bdf << 8), "d"(0xcf8)); __asm__ volatile("outw %w0,%w1" :: "a"(v), "d"(0xcfc)); }
static int error(u32 e) { T.error = e; return 0; }
static u32 intel(u32 d) {
	static const u16 pch[] = {0x1502, 0x1503, 0x153a, 0x153b, 0x155a, 0x1559, 0x15a0, 0x15a1, 0x15a2, 0x15a3};
	static const u16 spt[] = {0x156f, 0x1570, 0x15b7, 0x15b8, 0x15b9, 0x15bb, 0x15bc, 0x15bd, 0x15be, 0x15d6, 0x15d7, 0x15d8, 0x15df, 0x15e0, 0x15e1, 0x15e2, 0x15e3,
		0x0d4c, 0x0d4d, 0x0d4e, 0x0d4f, 0x0d53, 0x0d55, 0x15fb, 0x15fc, 0x15f9, 0x15fa, 0x15f4, 0x15f5, 0x1a1c, 0x1a1d, 0x1a1e, 0x1a1f, 0x550a, 0x550b, 0x550c, 0x550d, 0x57a0, 0x57a1};
	if (d == 0x10d3 || d == 0x10f6 || d == 0x150c) return INTEL;
	for (u32 i = 0; i < sizeof pch / 2; i++) if (pch[i] == d) return INTEL_PCH;
	for (u32 i = 0; i < sizeof spt / 2; i++) if (spt[i] == d) return INTEL_SPT;
	return NONE;
}
static int find_card(void) {
	for (u32 b = pci_sigue(0); b < PCI_END; b = pci_sigue(b + 1)) {
		u32 id = pci_lee(b, 0), d = id >> 16, v = id & 0xffff; kind = NONE;
		if (v == 0x8086) kind = intel(d);
		else if (v == 0x10ec && d == 0x8139 && (pci_lee(b, 8) & 255) >= 0x20) kind = R8139;
		else if (v == 0x10ec && (d == 0x8168 || d == 0x8161 || d == 0x8136 || d == 0x8167 || d == 0x8162)) kind = R8168;
		else if (v == 0x10ec && (d == 0x8125 || d == 0x3000)) kind = R8125;
		if (kind) { bdf = b; pci_id = id; return 1; }
	}
	return 0;
}
static int is_intel(void) { return kind <= INTEL_SPT; }
static void link(void) {
	if (is_intel()) { u32 s = rd(8); T.link = s >> 1 & 1; T.speed = !T.link ? 0 : (s & 0xc0) >= 0x80 ? 1000 : (s & 0xc0) ? 100 : 10; }
	else if (kind == R8139) { T.link = !(rd8(0x58) & 4); T.speed = !T.link ? 0 : rd8(0x58) & 8 ? 10 : 100; }
	else { u32 s = kind == R8125 ? rd(0x6c) : rd8(0x6c); T.link = s >> 1 & 1; T.speed = !T.link ? 0 : s & 0x400 ? 2500 : s & 0x10 ? 1000 : s & 8 ? 100 : 10; }
}
static int stop(void) {
	if (VA && is_intel()) {
		wr(0xd8, ~0u); wr(0x100, 0); wr(0x400, 8); (void)rd(8); us(10000); wr(0, rd(0) | 4);
		for (u32 i = 0; i < 2000 && rd(8) & (1u << 19); i++) us(5);
	} else if (VA) { if (kind == R8125) wr(0x38, 0); else wr16(0x3c, 0); wr8(0x37, 0); us(2000); wr8(0x37, 0x10); for (u32 i = 0; i < 1000 && rd8(0x37) & 0x10; i++) us(20); }
	command((u16)(pci_lee(bdf, 4) & ~4u)); T.state = 3; T.link = 0; return 1;
}
static int init_intel(void) {
	stop(); command((u16)((pci_lee(bdf, 4) & 0xffff) | 2));
	u32 mlo = rd(0x5400), mhi = rd(0x5404);
	wr(0, (rd(0) & ~(1u << 31)) | 1u << 26); us(20000);          /* the MAC only: the PHY keeps its link */
	u32 n = 1000; while ((rd(0) & (1u << 26)) && --n) us(50);
	if (!n) return error(7);
	us(kind == INTEL ? 10000 : 50000); wr(0xd8, ~0u); (void)rd(0xc0);
	wr(0x18, rd(0x18) | 1u << 28 | 1u << 17);                     /* driver here; no relaxed ordering */
	if (!(rd(0x5404) >> 31) && mhi >> 31) { wr(0x5400, mlo); wr(0x5404, mhi); }
	u32 lo = rd(0x5400), hi = rd(0x5404);
	for (u32 i = 0; i < 6; i++) T.mac[i] = (u8)(i < 4 ? lo >> 8 * i : hi >> 8 * (i - 4));
	wr(0x5b00, rd(0x5b00) & ~0x3fu);                              /* DMA through the cache */
	if (kind != INTEL) { wr(0x3004, rd(0x3004) | 0x50000); wr(0x3828, (rd(0x3828) & ~0x003f3f3fu) | 0x0141011fu); wr(0x5008, rd(0x5008) & ~0x8000u); }
	if (kind == INTEL_SPT) { wr(0x5bbc, rd(0x5bbc) | 0x2000); wr(0xf28, rd(0xf28) | 0x10000); wr(0x3840, (rd(0x3840) & ~0x30000000u) | 0x20000000u); }
	for (u32 i = 0; i < (kind == INTEL ? 128u : 32u); i++) wr(0x5200 + i * 4, 0);
	for (u32 i = 0; i < NRX; i++) *(u64 *)(rings + i * 16) = (u64)rxb + i * 2048;
	for (u32 i = 0; i < NTX; i++) rings[4096 + i * 16 + 12] = 1;
	command((u16)(pci_lee(bdf, 4) | 6));
	wr(0x5000, 0); wr(0x2820, 0);
	wr(0x2800, (u32)(u64)rings); wr(0x2804, 0); wr(0x2808, NRX * 16); wr(0x2810, 0);
	wr(0x3800, (u32)(u64)rings + 4096); wr(0x3804, 0); wr(0x3808, NTX * 16); wr(0x3810, 0); wr(0x3818, 0);
	wr(0x410, 8 | 8 << 10 | 6 << 20);
	wr(0, (rd(0) & ~(1u << 2 | 1u << 11 | 1u << 12 | 1u << 27 | 1u << 28)) | 1u << 6);   /* link up, speed by itself */
	fence(); wr(0x400, (rd(0x400) & ~0x3ffff0u) | 2 | 8 | 15 << 4 | 63 << 12); wr(0x100, 2 | 1 << 15 | 1 << 26); fence(); wr(0x2818, NRX - 1);
	return 1;
}
static void rx_give(u32 i) { volatile u32 *d = (void *)(rings + i * 16); d[1] = 0; fence(); d[0] = 1u << 31 | (i == NRX - 1 ? 1u << 30 : 0) | 1536; }
static int init_realtek(void) {
	command((u16)((pci_lee(bdf, 4) & 0xffff) | 6));
	if (kind == R8139) wr8(0x52, 0); else wr8(0x6f, rd8(0x6f) | 0xc0);   /* awake */
	if (kind == R8125) wr(0x38, 0); else wr16(0x3c, 0);
	wr8(0x37, 0x10); u32 n = 5000; while ((rd8(0x37) & 0x10) && --n) us(20);
	if (!n) return error(7);
	for (u32 i = 0; i < 6; i++) T.mac[i] = rd8(i);
	u32 xid = rd(0x40) >> 20 & 0xfcf; int g = kind == R8125 || (kind == R8168 && xid >= 0x4c0);   /* 8168G and later */
	if (kind == R8168 && !g) {                                    /* their PHY by PHYAR: power on, negotiate */
		wr(0x60, 0x80000000u | 0x1f << 16); us(1000); wr(0x60, 0x80000000u | 0x1200); us(1000);
	}
	for (u32 i = 0; i < NRX; i++) { *(u64 *)(rings + i * 16 + 8) = (u64)rxb + i * 2048; rx_give(i); }
	for (u32 i = 0; i < NTX; i++) *(u32 *)(rings + 4096 + i * 16) = i == NTX - 1 ? 1u << 30 : 0;
	wr8(0x50, 0xc0);
	if (kind == R8139) { wr16(0xe0, 3); wr8(0x37, 12); }          /* C+ mode, both ways */
	else { wr16(0xda, 1536); if (kind == R8168) wr16(0xe0, rd16(0xe0) & ~0x9f93u); wr8(0xec, 0x3b); }
	wr(0x20, (u32)(u64)rings + 4096); wr(0x24, 0); wr(0xe4, (u32)(u64)rings); wr(0xe8, 0);
	wr(8, 0); wr(12, 0);
	if (g) wr(0xf0, rd(0xf0) & ~(1u << 19));                      /* the receive gate open */
	fence(); wr8(0x37, 12);
	wr(0x44, (kind == R8139 ? 0xf700u : g ? 0xcf00u : 0xe700u) | 8 | 2);   /* broadcasts and ours */
	wr(0x40, (rd(0x40) & ~0x700u) | 3u << 24 | 7 << 8 | (g ? 1u << 7 : 0));
	wr8(0x50, 0); wr8(0x37, 12);
	return 1;
}
static int init(void) {
	T.error = 0; T.state = 1; rxi = txi = 0; memset(rings, 0, 8192);
	if (pci_lee(bdf, 0) != pci_id) return error(3);
	u32 pm = pci_lee(bdf, 0x34) & 0xfc;                           /* awake from D3, if the firmware left it asleep */
	for (u32 i = 0; pm && i < 16 && pci_lee(bdf, 4) >> 20 & 1; i++) {
		u32 c = pci_lee(bdf, pm); if ((c & 255) == 1) { u32 s = pci_lee(bdf, pm + 4); if (s & 3) { __asm__ volatile("outl %0,%w1" :: "a"(0x80000000u | bdf << 8 | (pm + 4)), "d"(0xcf8)); __asm__ volatile("outl %0,%w1" :: "a"(s & ~3u), "d"(0xcfc)); us(20000); } break; }
		pm = c >> 8 & 0xfc;
	}
	if (!VA) {
		u64 bar = 0; for (u32 o = 0x10; o < 0x24 && !bar; o += 4) { bar = pci_bar(bdf, o); }
		if (!bar) return error(5);
		VA = K->mapear(bar, is_intel() ? 0x20000 : 0x100); if (!VA) return error(6);
	}
	if (!(is_intel() ? init_intel() : init_realtek())) { T.state = 4; return 0; }
	u32 any = 0; for (u32 i = 0; i < 6; i++) any |= T.mac[i];
	if (!any || (T.mac[0] & 1)) { stop(); return error(13); }
	T.mac[6] = 1; T.state = 2; link(); return 1;
}
static void poll(void) {
	if (T.state != 2) return;
	link();
	for (u32 k = 0; k < 16; k++) {
		u32 i = rxi, len, ok; volatile u8 *d = rings + i * 16;
		if (is_intel()) { if (!(d[12] & 1)) break; fence(); len = *(volatile u16 *)(d + 8); ok = (d[12] & 2) && !d[13]; }
		else { u32 o = *(volatile u32 *)d; if (o >> 31) break; fence(); len = o & (kind == R8139 ? 0x1fff : 0x3fff); ok = (o >> 28 & 3) == 3 && !(o & (kind == R8139 ? 1u << 20 : 1u << 21)) && len > 4; len -= 4; }
		if (ok && len >= 14 && len <= 1514) { T.rx++; if (receptor) receptor(rxb + i * 2048, len); } else T.drops++;
		if (is_intel()) { d[12] = d[13] = 0; fence(); wr(0x2818, i); } else rx_give(i);
		rxi = (i + 1) % NRX;
	}
}
static int send(const u8 *f, u64 len) {
	if (T.state != 2 || len < 14 || len > 1514) return error(14);
	link(); if (!T.link) return error(15);
	memcpy(txb, f, len); while (len < 60) txb[len++] = 0;
	u32 i = txi; volatile u8 *d = rings + 4096 + i * 16; txi = (i + 1) % NTX; u64 t = tsc();
	if (is_intel()) {
		*(volatile u64 *)d = (u64)txb; *(volatile u32 *)(d + 12) = 0; *(volatile u32 *)(d + 8) = (u32)len | 11u << 24; fence(); wr(0x3818, txi);
		while (!(d[12] & 1)) { __asm__ volatile("pause"); if (tsc() - t > rate * 2) { T.timeouts++; T.state = 4; return error(16); } }
	} else {
		*(volatile u64 *)(d + 8) = (u64)txb; *(volatile u32 *)(d + 4) = 0; fence();
		*(volatile u32 *)d = 1u << 31 | (i == NTX - 1 ? 1u << 30 : 0) | 3u << 28 | (u32)len; fence();
		if (kind == R8139) wr8(0xd9, 0x40); else if (kind == R8125) wr16(0x90, 1); else wr8(0x38, 0x40);
		while (*(volatile u32 *)d >> 31) { __asm__ volatile("pause"); if (tsc() - t > rate * 2) { T.timeouts++; T.state = 4; return error(16); } }
	}
	T.error = 0; T.tx++; return 1;
}
static u64 lock(void) { u64 f; __asm__ volatile("pushfq;popq %0;cli" : "=r"(f) :: "memory"); return f; }
static void unlock(u64 f) { __asm__ volatile("pushq %0;popfq" :: "r"(f) : "memory", "cc"); }
static int api_send(const u8 *p, u64 n) {
	u64 fl; __asm__ volatile("pushfq;popq %0" : "=r"(fl));
	if ((fl & 0x200) && T.state == 2 && !T.link) { u64 t = K->ticks(); while (T.state == 2 && !T.link && K->ticks() - t < 8000) __asm__ volatile("hlt"); }
	u64 f = lock(); int r = send(p, n); unlock(f); return r;
}
static int api_parar(void) { u64 f = lock(); int r = stop(); receptor = 0; unlock(f); return r; }
static int api_recibir(Receptor r) { u64 f = lock(); receptor = r; unlock(f); return 1; }
static int api_reiniciar(void) { u64 f = lock(); int r = init(); unlock(f); return r; }
u64 mod_main(const struct Kapi *k, const char *args) {
	(void)args; K = k;
	if (!KAPI_HAS(k, mapear) || k->find("tarjeta") || !find_card()) return 1;
	rings = k->alloc(2); rxb = k->alloc(NRX / 2); txb = k->alloc(1);
	if (!rings || !rxb || !txb || (u64)rings >= 0xffff0000ull || (u64)rxb >= 0xffff0000ull || (u64)txb >= 0xffff0000ull) return 1;
	u64 t = k->ticks(); while (k->ticks() == t) {}
	u64 a = tsc(); t = k->ticks(); while (k->ticks() - t < 50) {}
	rate = (tsc() - a) * 20;
	T.magic = TARJETA_MAGIC; T.version = 1; T.enviar = api_send; T.recibir = api_recibir; T.reiniciar = api_reiniciar; T.parar = api_parar;
	if (!api_reiniciar()) { k->print("Tarjeta de red de otro PC: no arranca\n"); }
	k->publish("tarjeta", (u64)&T); k->timer_add(poll, 2); k->keep();
	u64 t0 = k->ticks(); while (T.state == 2 && !T.link && k->ticks() - t0 < 10000) __asm__ volatile("hlt");
	return 0;
}
