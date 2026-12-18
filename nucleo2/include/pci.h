/* Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
 * Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
 * Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
 * Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE. */
/* The PCI bus for the drivers, 2026-12-18 (other PCs): on the HP the devices are on bus 0; elsewhere (NVMe, network
 * cards, USB of AMD processors) they hang from bridges, on other buses. The order is bus 0 first, as before. */
#ifndef NUCLEO2_PCI_H
#define NUCLEO2_PCI_H
#define PCI_END 0x10000u
static inline u32 pci_lee(u32 b, u32 off) { u32 v; __asm__ volatile("outl %0,%w1" :: "a"(0x80000000u | (b << 8) | (off & 252)), "d"(0xcf8)); __asm__ volatile("inl %w1,%0" : "=a"(v) : "d"(0xcfc)); return v; }
/* The next function from b on (bus<<8 | device<<3 | function) that exists, PCI_END at the end. */
static inline u32 pci_sigue(u32 b) {
	for (; b < PCI_END; b++) {
		if ((b & 7) && !(pci_lee(b & ~7u, 12) & 0x800000u)) { b |= 7; continue; }   /* a single-function device */
		u32 id = pci_lee(b, 0) & 0xffff;
		if (id != 0xffff && id) return b;
		if (!(b & 7)) b |= 7;
	}
	return PCI_END;
}
/* The nth function (0 first) of a class: class<<16 | subclass<<8 | interface under mask. */
static inline u32 pci_clase(u32 cl, u32 mask, u32 nth) {
	for (u32 b = pci_sigue(0); b < PCI_END; b = pci_sigue(b + 1)) if (((pci_lee(b, 8) >> 8) & mask) == cl && !nth--) return b;
	return PCI_END;
}
/* The address of a memory BAR (32 or 64 bits), 0 without one. */
static inline u64 pci_bar(u32 b, u32 off) { u32 lo = pci_lee(b, off); if (lo & 1) return 0; u64 a = lo & ~15u; if ((lo & 6) == 4) a |= (u64)pci_lee(b, off + 4) << 32; return a; }
#endif
