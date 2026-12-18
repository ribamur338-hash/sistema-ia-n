/* Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
 * Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
 * Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
 * Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE. */
/* NVMe disks, 2026-12-18 (other PCs; the HP has none). One controller at a time, one admin and one I/O queue, one
 * command at a time, no interrupts: as the AHCI driver works. Disks with 512-byte sectors only. */
#ifndef NUCLEO2_NVME_H
#define NUCLEO2_NVME_H
#define NV_Q 16u
static struct { u64 regs; u32 bdf, on, stride, count, max, tail[2], head[2], phase[2]; u8 *mem; char model[41]; } NV;
/* mem: admin commands, admin answers, I/O commands, I/O answers, PRP list, identify: 6 pages */
static u32 nv_r(u32 r) { return *(volatile u32 *)(NV.regs + r); }
static void nv_w(u32 r, u32 v) { *(volatile u32 *)(NV.regs + r) = v; }
static void nv_w64(u32 r, u64 v) { nv_w(r, (u32)v); nv_w(r + 4, (u32)(v >> 32)); }
static int nv_ready(u32 want, u32 half_s) {
	for (u64 i = 0; i < (u64)(half_s + 2) * 5000000; i++) { u32 s = nv_r(0x1c); if (s == ~0u || (want && (s & 2))) return 0; if ((s & 1) == want) return 1; __asm__ volatile("pause"); }
	return 0;
}
static int nv_cmd(u32 q, u32 op, u32 ns, u64 prp1, u64 prp2, u32 c10, u32 c11, u32 c12) {
	volatile u32 *c = (void *)(NV.mem + q * 8192 + NV.tail[q] * 64), *a = (void *)(NV.mem + 4096 + q * 8192 + NV.head[q] * 16);
	for (u32 i = 0; i < 16; i++) c[i] = 0;
	c[0] = op | NV.tail[q] << 16; c[1] = ns; c[6] = (u32)prp1; c[7] = (u32)(prp1 >> 32); c[8] = (u32)prp2; c[9] = (u32)(prp2 >> 32); c[10] = c10; c[11] = c11; c[12] = c12;
	NV.tail[q] = (NV.tail[q] + 1) % NV_Q;
	__asm__ volatile("mfence" ::: "memory"); nv_w(0x1000 + 2 * q * NV.stride, NV.tail[q]);
	for (u32 i = 0; i < 400000000; i++) {
		u32 s = a[3];
		if ((s >> 16 & 1) == NV.phase[q]) {
			NV.head[q] = (NV.head[q] + 1) % NV_Q; if (!NV.head[q]) NV.phase[q] ^= 1;
			nv_w(0x1000 + (2 * q + 1) * NV.stride, NV.head[q]); return !(s >> 17 & 0x7ff);
		}
		if (!(i & 0xfffff) && (nv_r(0x1c) & 2)) break;
		__asm__ volatile("pause");
	}
	NV.on = 0; return 0;                       /* no answer: started again at the next opening */
}
static int nv_start(const struct Kapi *k, u32 bdf) {
	if (NV.on && NV.bdf == bdf) return 1;
	if (NV.on) { nv_w(0x14, nv_r(0x14) & ~1u); nv_ready(0, 20); }   /* the other controller lets go of the queues */
	NV.on = 0; NV.bdf = bdf;
	if (!NV.mem) { NV.mem = k->alloc(6); if (!NV.mem) return 0; }
	u64 bar = pci_bar(bdf, 0x10); if (!bar) return 0;
	NV.regs = KAPI_HAS(k, mapear) ? k->mapear(bar, 0x4000) : k->map_uncached(bar, 0x4000) ? bar : 0;
	if (!NV.regs) return 0;
	u32 c = pci_lee(bdf, 4); __asm__ volatile("outl %0,%w1" :: "a"(0x80000004u | bdf << 8), "d"(0xcf8)); __asm__ volatile("outw %w0,%w1" :: "a"((c & 0xffff) | 6), "d"(0xcfc));
	u32 lo = nv_r(0), hi = nv_r(4); if (lo == ~0u || (lo & 0xffff) + 1 < NV_Q || (hi >> 16 & 15)) return 0;
	NV.stride = 4u << (hi & 15); if (NV.stride > 0x200) return 0;
	u32 to = lo >> 24;
	nv_w(0x14, nv_r(0x14) & ~1u); if (!nv_ready(0, to)) return 0;
	for (u32 i = 0; i < 6 * 4096; i++) NV.mem[i] = 0;
	for (u32 i = 0; i < 2; i++) { NV.tail[i] = NV.head[i] = 0; NV.phase[i] = 1; }
	nv_w(0x0c, ~0u); nv_w(0x24, (NV_Q - 1) << 16 | (NV_Q - 1)); nv_w64(0x28, (u64)NV.mem); nv_w64(0x30, (u64)NV.mem + 4096);
	__asm__ volatile("mfence" ::: "memory"); nv_w(0x14, 1 | 6 << 16 | 4 << 20);
	if (!nv_ready(1, to)) return 0;
	u8 *id = NV.mem + 5 * 4096;
	if (!nv_cmd(0, 6, 0, (u64)id, 0, 1, 0, 0)) return 0;
	for (u32 i = 0; i < 40; i++) NV.model[i] = (char)id[24 + i];
	u32 n = 40; while (n && (u8)NV.model[n - 1] <= ' ') n--;
	NV.model[n] = 0;
	NV.count = *(u32 *)(id + 516);
	NV.max = !id[77] || id[77] > 4 ? 128 : 8u << id[77];   /* sectors a command */
	nv_cmd(0, 9, 0, 0, 0, 7, 0, 0);                        /* one queue pair */
	if (!nv_cmd(0, 5, 0, (u64)NV.mem + 3 * 4096, 0, 1 | (NV_Q - 1) << 16, 1, 0)) return 0;
	if (!nv_cmd(0, 1, 0, (u64)NV.mem + 2 * 4096, 0, 1 | (NV_Q - 1) << 16, 1 | 1 << 16, 0)) return 0;
	NV.on = 1; return 1;
}
/* Sectors of a disk of the controller, 0 when it has none or they are not of 512 bytes. */
static u64 nv_sectors(u32 ns, u8 *page) {
	if (!nv_cmd(0, 6, ns, (u64)page, 0, 0, 0, 0)) return 0;
	u32 f = *(u32 *)(page + 128 + 4 * (page[26] & 15));
	return (f >> 16 & 255) == 9 && !(f & 0xffff) ? *(u64 *)page : 0;
}
static int nv_io(u32 ns, void *data, u64 lba, u32 count, u32 write) {
	if (!NV.on) return 0;
	u8 *d = data;
	while (count) {
		u32 n = count > NV.max ? NV.max : count; u64 a = (u64)d, next = (a & ~4095ull) + 4096, end = a + n * 512ull, p2 = 0;
		if (next < end) {
			p2 = next;
			if (next + 4096 < end) { u64 *l = (u64 *)(NV.mem + 4 * 4096); u32 i = 0; for (; next < end; next += 4096) l[i++] = next; p2 = (u64)l; }
		}
		if (!nv_cmd(1, write ? 1 : 2, ns, a, p2, (u32)lba, (u32)(lba >> 32), n - 1)) return 0;
		d += n * 512; lba += n; count -= n;
	}
	return 1;
}
static int nv_flush(u32 ns) { return NV.on && nv_cmd(1, 0, ns, 0, 0, 0, 0, 0); }
#endif
