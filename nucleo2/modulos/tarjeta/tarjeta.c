/* Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
 * Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
 * Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
 * Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE. */
/* TARJETA.MOD: the network card as a module, published as "tarjeta" (include/tarjeta.h). It is the driver that
 * works on the HP (web5/frame/src/e1000_packets.c: I217-LM with TCTL kept from the factory, TXDCTL 0141011F,
 * queue-1 arbitration, coherent DMA; also QEMU's e1000) with its PHY code (i217_packet.h, used as it is),
 * and the automatic repair (web5/tarjeta/tarjeta.c "reiniciar": PHY power cycle from the chip, LANPHYPC, as a
 * plug pull does, SMBus mode off, then start again), which also runs by itself when the card breaks
 * (state 4) or when it starts with an error 7.
 * What changed: the card is found on the PCI bus here, registers through map_uncached, rings in pages from
 * the link table (below 4 GiB), the TSC rate measured against the kernel's clock, frames delivered to the
 * receiver set with recibir(), polling from the clock. Nothing of the kernel's.
 * Console: tarjeta | tarjeta reiniciar | tarjeta prueba (asks the router's address by ARP). */
#include "../../include/kapi.h"
#include "../../include/tarjeta.h"
__attribute__((used)) const char mod_ayuda[] = "Tarjeta de red: tarjeta | tarjeta reiniciar | tarjeta prueba";
typedef unsigned short u16;

void *memset(void *d, int c, unsigned long n) { u8 *p = d; while (n--) *p++ = (u8)c; return d; }
void *memcpy(void *d, const void *s, unsigned long n) { u8 *p = d; const u8 *q = s; while (n--) *p++ = *q++; return d; }

static const struct Kapi *K;
static struct Tarjeta T;
static Receptor receptor;
static u64 VA;                   /* registers (identity mapped, uncached) */
static u32 bdf, pci_id, saved_command, rx_head, tx_head;
static u64 pa[4];                /* RX descriptors, TX descriptors, RX buffers, TX buffer */


static void zero(volatile void *p, u32 n) { volatile u8 *b = p; while (n--) *b++ = 0; }
static void fence(void) { __asm__ volatile("mfence" ::: "memory"); }
static u32 in32(u16 p) { u32 v; __asm__ volatile("inl %1,%0" : "=a"(v) : "d"(p)); return v; }
static void out32(u16 p, u32 v) { __asm__ volatile("outl %0,%1" :: "a"(v), "d"(p)); }
static u32 cfg_at(u32 b, u32 off) { u32 old = in32(0xcf8); out32(0xcf8, 0x80000000 | (b << 8) | off); u32 v = in32(0xcfc); out32(0xcf8, old); return v; }
static u32 cfg(u32 off) { return cfg_at(bdf, off); }
static void command(u16 v) { u32 old = in32(0xcf8); out32(0xcf8, 0x80000004 | (bdf << 8)); __asm__ volatile("outw %0,%1" :: "a"(v), "d"((u16)0xcfc)); out32(0xcf8, old); }
static u32 rd(u32 r) { return *(volatile u32 *)(VA + r); }
static void wr(u32 r, u32 v) { *(volatile u32 *)(VA + r) = v; }
#define PCH_RD(r) rd(r)
#define PCH_WR(r, v) wr(r, v)
static void pch_delay(u32 us);
#define PCH_DELAY(us) pch_delay(us)
#include "../../../web5/frame/src/i217_packet.h"
static struct PchState pch_state;
static volatile struct PchState *pch(void) { return &pch_state; }
static int is_pch(void) { return pci_id == 0x153a8086u; }
static u64 tsc(void) { u32 a, d; __asm__ volatile("lfence;rdtsc" : "=a"(a), "=d"(d) :: "memory"); return ((u64)d << 32) | a; }
static void pch_delay(u32 us) { u64 ticks = pch()->rate / 1000000 * us, start = tsc(); u32 limit = 8000000; while (tsc() - start < ticks && --limit) __asm__ volatile("pause"); if (!limit) pch()->error = 24; }
static int pch_quiet(void) { wr(0, rd(0) | 4); for (u32 i = 0; i < 20000; i++) { if (!(rd(8) & (1u << 19))) return 1; pch_delay(5); if (pch()->error == 24) return 0; } return 0; }
static int error(u32 e) { T.error = e; return 0; }

/* The TSC's rate, against the kernel's millisecond clock (interrupts on). */
static u64 measure_rate(void) {
	u64 t = K->ticks(); while (K->ticks() == t) {}
	u64 a = tsc(), t0 = K->ticks(); while (K->ticks() - t0 < 50) {}
	return (tsc() - a) * 20;
}
static int find_card(void) {
	for (u32 b = 0; b < 256 * 8; b++) {
		u32 id = cfg_at(b, 0);
		if (id == 0x153a8086u || id == 0x100e8086u) { bdf = b; pci_id = id; if (id == 0x153a8086u) return 1; }
	}
	return pci_id != 0;
}
static int stop(void) {
	if (!VA) { T.state = 3; return 1; }
	wr(0xd8, ~0u); wr(0x100, 0); wr(0x400, 0); (void)rd(8);
	if (is_pch()) { pch_release(pch()); wr(0x18, (rd(0x18) & ~(1u << 28)) | (pch()->saved_ext & (1u << 28))); pch_delay(10000); if (!pch_quiet()) { command((u16)cfg(4) & ~4u); T.state = 4; return error(25); } }
	(void)rd(8); command((u16)cfg(4) & ~4u);
	if (cfg(4) & 4) { T.state = 4; return error(10); }
	fence(); wr(0x2808, 0); wr(0x3808, 0); wr(0x2800, 0); wr(0x3800, 0); (void)rd(8);
	command((u16)saved_command); T.state = 3; T.link = 0; return 1;
}
static int init(void) {
	if (T.state == 2) return 1;
	T.error = 0; T.state = 1;
	u64 rate = pch()->rate; zero(pch(), sizeof(*pch())); pch()->magic = 0x31484350; pch()->pci = pci_id; pch()->rate = rate;
	if (cfg(0) != pci_id) return error(3);
	u32 bar = cfg(0x10); saved_command = cfg(4) & 65535;
	if ((saved_command & 4) && !is_pch()) return error(4);
	if ((bar & 15) || bar < 0x200000 || (bar & 0x1ffff)) return error(5);
	/* Reject an MMIO aperture overlapping any usable E820 range. */
	u32 ec = *(volatile u16 *)0x5004;
	if (!ec || ec > 128) return error(5);
	for (u32 i = 0; i < ec; i++) { volatile u8 *e = (void *)(0x5010ull + i * 24); u64 b = *(volatile u64 *)e, l = *(volatile u64 *)(e + 8); if (*(volatile u32 *)(e + 16) == 1 && l && b < bar + 0x20000ull && (b + l < b || b + l > bar)) return error(5); }
	if (!K->map_uncached(bar, 0x20000)) return error(6);
	VA = bar;
	if (is_pch()) {
		if (pch()->rate < 1000000 || pch()->rate > 10000000000ull) return error(24);
		/* Stop firmware DMA before changing any rings; never re-enable old bus mastering. */
		command((u16)saved_command | 2); wr(0xd8, ~0u); wr(0x100, 0); wr(0x400, 8); (void)rd(8); pch_delay(10000);
		if (!pch_quiet()) { command((u16)cfg(4) & ~4u); T.state = 4; return error(25); }
		command((u16)(saved_command | 2) & ~4u); saved_command &= ~4u;
		if (cfg(4) & 4) { T.state = 4; return error(10); }
		pch()->step = 1; pch()->saved_ext = rd(0x18); wr(0xd8, ~0u); wr(0x100, 0); wr(0x400, 8); (void)rd(8); pch_delay(10000);
		if (!pch_acquire(pch())) { stop(); return error(pch()->error); }
		pch()->mac_lo = rd(0x5400); pch()->mac_hi = rd(0x5404);
		/* MAC reset only: a PHY reset without the post-reset setup left the link at 10 Mb/s. */
		wr(0, (rd(0) & ~(1u << 31)) | (1u << 26)); pch_delay(20000);
		u64 reset_start = tsc(); u32 wait = 1000000, ctrl;
		do { ctrl = rd(0); if (!(ctrl & (1u << 26))) break; __asm__ volatile("pause"); } while (--wait && tsc() - reset_start < pch()->rate / 20);
		if (ctrl & (1u << 26)) { pch_release(pch()); T.state = 4; return error(7); }
		for (u32 k = 0; k < 5 && pch()->error != 24; k++) pch_delay(20000);
		if (pch()->error == 24) { pch_release(pch()); T.state = 4; return error(24); }
		pch_release(pch()); pch()->step = 2; wr(0x3004, rd(0x3004) | 0x50000); wr(0x100c, rd(0x100c) | 0x10000); wr(0, rd(0) | (1u << 19));
		wr(0xd8, ~0u); (void)rd(0xc0);
		wr(0x18, rd(0x18) | (1u << 28));
		if (!(rd(0x5404) & 0x80000000u) && (pch()->mac_hi & 0x80000000u)) { wr(0x5400, pch()->mac_lo); wr(0x5404, pch()->mac_hi); }
		if (!pch_phy(pch()) || pch()->error == 24) { u32 e = pch()->error; stop(); return error(e); }
		wr(0x2828, 0); wr(0x3820, 1);
		/* Coherent DMA, no relaxed ordering, before bus mastering. */
		pch()->gcr_before = rd(0x5b00);
		wr(0x5b00, pch()->gcr_before & ~0x3fu); wr(0x18, rd(0x18) | 0x20000u);
		u32 txdctl = (rd(0x3828) & ~0x003f3f3fu) | 0x0141011fu;
		wr(0x3828, txdctl); wr(0x3840, rd(0x3840) | 0x0d800000u);
		wr(0x3928, rd(0x3828));
		u32 tarc1 = rd(0x3940) | 0x45000000u;
		if (rd(0x400) & (1u << 28)) tarc1 &= ~(1u << 28); else tarc1 |= 1u << 28;
		wr(0x3940, tarc1);
		u32 phy_status = rd(8); if (phy_status & (1u << 10)) wr(8, phy_status & ~(1u << 10));
		if ((rd(0x3828) & 0x017f3f3fu) != (txdctl & 0x017f3f3fu) || (rd(0x3840) & 0x0d800000u) != 0x0d800000u) { stop(); return error(26); }
		wr(0x5008, rd(0x5008) & ~0x8000u); wr(0x5000, 0); wr(0x5818, 0);
	} else {
		command(saved_command | 2); wr(0xd8, ~0u); wr(0, rd(0) | (1u << 26));
		u32 wait = 1000000; while ((rd(0) & (1u << 26)) && --wait) __asm__ volatile("pause");
		if (!wait) { stop(); return error(7); }
		wr(0xd8, ~0u); (void)rd(0xc0);
	}
	u32 lo = rd(0x5400), hi = rd(0x5404);
	for (u32 i = 0; i < 6; i++) T.mac[i] = (u8)((i < 4 ? lo >> (8 * i) : hi >> (8 * (i - 4))) & 255);
	if (!(hi >> 31) || (T.mac[0] & 1) || !(lo | (hi & 65535))) { stop(); return error(13); }
	zero((void *)pa[0], 128); zero((void *)pa[1], 1024); T.mac[6] = 1;
	for (u32 i = 0; i < (is_pch() ? 32u : 128u); i++) wr(0x5200 + i * 4, 0);
	for (u32 i = 0; i < 8; i++) *(volatile u64 *)(pa[0] + i * 16) = pa[2] + i * 2048;
	for (u32 i = 0; i < 64; i++) *(volatile u8 *)(pa[1] + i * 16 + 12) = 1;
	wr(0x2800, (u32)pa[0]); wr(0x2804, 0); wr(0x2808, 128); wr(0x2810, 0); wr(0x2818, 7);
	wr(0x3800, (u32)pa[1]); wr(0x3804, 0); wr(0x3808, 1024); wr(0x3810, 0); wr(0x3818, 0); rx_head = tx_head = 0;
	wr(0x410, 10 | (8 << 10) | (6 << 20)); wr(0, (rd(0) & ~((1u << 27) | (1u << 28) | (1u << 11) | (1u << 12) | (1u << 2))) | (1 << 6));
	command((u16)(saved_command | 6));
	if ((cfg(4) & 6) != 6) { stop(); return error(10); }
	fence();
	if (is_pch()) wr(0x400, (rd(0x400) & ~0x3ffff0u) | 8 | (1u << 24) | (15 << 4) | (63 << 12)); else wr(0x400, 2 | 8 | (16 << 4) | (64 << 12));
	wr(0x100, 2 | (1 << 15) | (1 << 26));
	if (is_pch()) pch()->step = 6;
	T.state = 2; T.link = (rd(8) >> 1) & 1; return 1;
}
static void link_cfg(void) { if (!is_pch()) return; if (!T.link) pch()->linked = 0; else if (!pch()->linked) pch_link_up(pch(), (rd(8) & 0xc0) == 0x80); }
static int poll(void) {
	if (T.state != 2) return 0;
	if (cfg(0) != pci_id) { T.state = 4; return error(9); }
	u32 st = rd(8); T.link = (st >> 1) & 1; T.speed = T.link ? ((st & 0xc0) == 0x80 ? 1000 : (st & 0xc0) == 0x40 ? 100 : 10) : 0; link_cfg();
	u32 done = 0;
	while (done < 8) {
		u32 i = rx_head; volatile u8 *d = (void *)(pa[0] + i * 16); u8 st = d[12];
		if (!(st & 1)) break;
		fence();
		u32 len = *(volatile u16 *)(d + 8);
		if ((st & 2) && !d[13] && len >= 14 && len <= 1514) { T.rx++; if (receptor) receptor((const u8 *)(pa[2] + i * 2048), len); }
		else T.drops++;
		d[12] = 0; d[13] = 0; fence(); wr(0x2818, i); rx_head = (i + 1) & 7; done++;
	}
	return (int)done;
}
static int send(const u8 *frame, u64 len) {
	if (T.state != 2 || len < 14 || len > 1514) return error(14);
	if (cfg(0) != pci_id) { T.state = 4; return error(9); }
	T.link = (rd(8) >> 1) & 1; link_cfg();
	if (!T.link) return error(15);
	u32 i = tx_head; volatile u8 *d = (void *)(pa[1] + i * 16), *b = (void *)pa[3];
	for (u32 j = 0; j < len; j++) b[j] = frame[j];
	while (len < 60) b[len++] = 0;
	zero(d, 16); *(volatile u64 *)d = pa[3]; *(volatile u16 *)(d + 8) = (u16)len; d[11] = 11; fence(); wr(0x3818, (i + 1) & 63);
	u64 start = tsc(); u32 wait = 160000000;
	while (!(d[12] & 1) && --wait) { __asm__ volatile("pause"); if (tsc() - start >= pch()->rate * 2) break; }
	fence();
	if (!(d[12] & 1)) { T.timeouts++; T.state = 4; return error(16); }
	if (d[12] & 14) return error(17);
	T.error = 0; T.tx++; tx_head = (i + 1) & 63; return 1;
}
static u64 lock(void) { u64 f; __asm__ volatile("pushfq;popq %0;cli" : "=r"(f) :: "memory"); return f; }
static void unlock(u64 f) { __asm__ volatile("pushq %0;popfq" :: "r"(f) : "memory", "cc"); }
/* The I217 takes several seconds to bring the link up after the PHY setup (on the HP, more than 3 s): a send
 * without link waits for it up to 8 s, when the caller can wait (interrupts on; never inside a receiver). */
static int api_send(const u8 *p, u64 n) {
	u64 fl; __asm__ volatile("pushfq;popq %0" : "=r"(fl));
	if ((fl & 0x200) && T.state == 2 && !T.link) { u64 t = K->ticks(); while (T.state == 2 && !T.link && K->ticks() - t < 8000) __asm__ volatile("hlt"); }
	u64 f = lock(); int r = send(p, n); unlock(f); return r;
}
static int api_parar(void) { u64 f = lock(); int r = stop(); receptor = 0; unlock(f); return r; }
static int api_recibir(Receptor r) { u64 f = lock(); receptor = r; unlock(f); return 1; }
static void tick(void) { if (T.state == 2) poll(); }

/* The automatic repair, as web5/tarjeta/tarjeta.c restart_card: stop, PHY power cycle from the chip
 * (LANPHYPC) when the ME allows it, SMBus mode off, start again. */
static void ms(u32 n) { u64 t = K->ticks(); while (K->ticks() - t < n) __asm__ volatile("pause"); }
static int phy_ok(void) { pch()->error = 0; if (!pch_acquire(pch())) return 0; int ok = pch_read_id(pch()); pch_release(pch()); return ok; }
static int api_reiniciar(void) {
	u64 f = lock(); stop(); unlock(f);
	if (is_pch() && VA) {
		command((u16)((cfg(4) | 2) & ~4u));
		wr(0xd8, ~0u); wr(0x100, 0); wr(0x400, 8); (void)rd(8); ms(10);
		if (rd(0x5b54) & 0x40) {
			wr(0x3c, (rd(0x3c) & ~0x0c000000u) | 0x08000000u);
			u32 c = rd(0); c |= 0x10000u; c &= ~0x20000u; wr(0, c); (void)rd(8); pch_delay(20); c &= ~0x10000u; wr(0, c); (void)rd(8);
			u32 k = 20; while (!(rd(0x18) & 4) && k--) ms(5);
			ms(30);
		}
		wr(0x18, rd(0x18) & ~0x800u);
		if (phy_ok() && !(rd(0x5b54) & 0x8000) && pch_acquire(pch())) { pch_rmw(pch(), 769, 23, 1, 0); pch_release(pch()); }
	}
	f = lock(); int ok = init(); unlock(f);
	return ok;
}
static void hex8(u8 v) { const char *h = "0123456789abcdef"; K->putc(h[v >> 4]); K->putc(h[v & 15]); }
/* Always through the published service: a second "tarjeta" is a new copy of this module with empty data. */
static void show(struct Tarjeta *t) {
	K->print("Tarjeta estado="); K->print_dec(t->state); K->print(" error="); K->print_dec(t->error); K->print(" enlace="); K->print_dec(t->link); if (t->link) { K->print(" ("); K->print_dec(t->speed); K->print(" Mb/s)"); }
	K->print(" TX="); K->print_dec(t->tx); K->print(" RX="); K->print_dec(t->rx); K->print(" perdidos="); K->print_dec(t->drops);
	K->print("\nMAC "); for (u32 i = 0; i < 6; i++) { hex8(t->mac[i]); if (i < 5) K->putc(':'); } K->putc('\n');
}
/* "tarjeta prueba": who has 192.168.1.1? (from 192.168.1.200, the HP's fixed address) */
static volatile int arp_seen; static u8 arp_mac[6];
/* Every frame that arrives during the test is noted (first 42 bytes) to be shown afterwards. */
static u8 seen_frames[8][42]; static u32 seen_len[8]; static volatile u32 seen_count;
static void arp_rx(const u8 *f, u32 len) {
	if (seen_count < 8) { u32 n = len < 42 ? len : 42; for (u32 i = 0; i < n; i++) seen_frames[seen_count][i] = f[i]; seen_len[seen_count] = len; seen_count++; }
	if (len >= 42 && f[12] == 0x08 && f[13] == 0x06 && f[21] == 2 && f[28] == 192 && f[29] == 168 && f[30] == 1 && f[31] == 1) { for (u32 i = 0; i < 6; i++) arp_mac[i] = f[22 + i]; arp_seen = 1; }
}
static void ip4(const u8 *p) { for (u32 i = 0; i < 4; i++) { K->print_dec(p[i]); if (i < 3) K->putc('.'); } }
static void show_frames(void) {
	for (u32 k = 0; k < seen_count; k++) {
		const u8 *f = seen_frames[k];
		K->print("  "); for (u32 i = 0; i < 6; i++) { hex8(f[6 + i]); if (i < 5) K->putc(':'); }
		K->print(f[0] == 0xff ? " a todos" : " a mi"); K->print(" tipo "); hex8(f[12]); hex8(f[13]);
		if (f[12] == 8 && f[13] == 6 && seen_len[k] >= 42) {
			K->print(f[21] == 1 ? " ARP pregunta " : " ARP responde "); ip4(f + 28); K->print(" -> "); ip4(f + 38);
		}
		K->putc('\n');
	}
}
static void probe(struct Tarjeta *tj) {
	/* With RED.MOD running the card's receiver is RED's: taking it would leave the network deaf. */
	if (K->find("red")) { K->print("La red (RED.MOD) esta funcionando: usa red prueba\n"); return; }
	u8 f[42]; zero(f, 42);
	for (u32 i = 0; i < 6; i++) { f[i] = 255; f[6 + i] = tj->mac[i]; f[22 + i] = tj->mac[i]; }
	f[12] = 8; f[13] = 6; f[14] = 0; f[15] = 1; f[16] = 8; f[17] = 0; f[18] = 6; f[19] = 4; f[20] = 0; f[21] = 1;
	f[28] = 192; f[29] = 168; f[30] = 1; f[31] = 200; f[38] = 192; f[39] = 168; f[40] = 1; f[41] = 1;
	/* Up to 4 questions, one a second: right after the link comes up the router may not answer the first. */
	arp_seen = 0; seen_count = 0; tj->recibir(arp_rx);
	u64 rx0 = tj->rx; int sent = 0;
	for (u32 n = 0; n < 4 && !arp_seen; n++) {
		sent = tj->enviar(f, 42);
		if (!sent) break;
		u64 t = K->ticks(); while (!arp_seen && K->ticks() - t < 1000) __asm__ volatile("hlt");
	}
	tj->recibir(0);
	K->print("Tramas recibidas durante la prueba: "); K->print_dec(tj->rx - rx0); K->print(tj->rx - rx0 ? " (la tarjeta recibe)\n" : " (no llega nada: prueba tarjeta reiniciar)\n");
	show_frames();
	if (!sent) { K->print("No se pudo enviar (error "); K->print_dec(tj->error); K->print(")\n"); return; }
	if (!arp_seen) { K->print("El router (192.168.1.1) no contesta\n"); return; }
	K->print("El router 192.168.1.1 contesta: MAC "); for (u32 i = 0; i < 6; i++) { hex8(arp_mac[i]); if (i < 5) K->putc(':'); } K->putc('\n');
}
static int word(const char **p, const char *w) { const char *s = *p; while (*w) if (*s++ != *w++) return 0; if (*s && *s != ' ') return 0; while (*s == ' ') s++; *p = s; return 1; }

u64 mod_main(const struct Kapi *k, const char *args) {
	K = k;
	if (!KAPI_HAS(k, keep)) { k->print("TARJETA necesita una tabla de enlaces mas nueva.\n"); return 1; }
	struct Tarjeta *t = (struct Tarjeta *)k->find("tarjeta");
	if (t) {                                       /* already running: the console commands */
		const char *a = args;
		if (word(&a, "reiniciar")) { K->print(t->reiniciar() ? "Tarjeta reiniciada\n" : "No arranco: apaga, quita el enchufe 15 s y enciende\n"); }
		else if (word(&a, "prueba")) probe(t);
		show(t); return 0;
	}
	if (!find_card()) {
		k->run("tarjeta2", "");                   /* 2026-12-18: the cards of other PCs, when that module is there */
		t = (struct Tarjeta *)k->find("tarjeta"); if (t) { show(t); return 0; }
		k->print("No hay tarjeta de red conocida (I217-LM o e1000)\n"); return 1; }
	static const u32 sizes[4] = {128, 1024, 16384, 2048};
	for (u32 i = 0; i < 4; i++) { pa[i] = (u64)k->alloc((sizes[i] + 4095) / 4096); if (!pa[i] || pa[i] + sizes[i] > 0x100000000ull) { k->print("TARJETA: sin memoria por debajo de 4 GiB\n"); return 1; } }
	pch()->rate = measure_rate();
	T.magic = TARJETA_MAGIC; T.version = 1; T.enviar = api_send; T.recibir = api_recibir; T.reiniciar = api_reiniciar; T.parar = api_parar;
	u64 f = lock(); int ok = init(); unlock(f);
	/* The automatic repair (2026-11-13): an error 7 or a broken card gets the PHY power cycle once. */
	if (!ok && (T.error == 7 || T.state == 4)) { k->print("Tarjeta con error: la reinicio sola\n"); ok = api_reiniciar(); }
	k->publish("tarjeta", (u64)&T);
	k->timer_add(tick, 2);
	k->keep();
	u64 t0 = k->ticks(); while (ok && !T.link && k->ticks() - t0 < 10000) __asm__ volatile("hlt");
	show(&T);
	const char *a = args;
	if (word(&a, "prueba")) probe(&T);
	return 0;
}
