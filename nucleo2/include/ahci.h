/* Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
 * Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
 * Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
 * Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE. */
/* The AHCI (SATA) driver of DISCO.MOD, as it has always worked on the HP: moved here unchanged on 2026-12-18 so that
 * INSTALAR.MOD (other PCs) uses the same one. Whoever includes it has abar, CMD and zero(). */
static u32 rd(u32 r) { return *(volatile u32 *)(abar + r); }
static void wr(u32 r, u32 v) { *(volatile u32 *)(abar + r) = v; }
static int wait(u32 r, u32 mask, u32 want) { for (u32 i = 0; i < 4000000; i++) { if ((rd(r) & mask) == want) return 1; __asm__ volatile("pause"); } return 0; }
static void port_stop(u32 p) { u32 b = 0x100 + p * 0x80; wr(b + 0x18, rd(b + 0x18) & ~1u); wait(b + 0x18, 1u << 15, 0); wr(b + 0x18, rd(b + 0x18) & ~16u); wait(b + 0x18, 1u << 14, 0); }
static int port_start(u32 p) {
	u32 b = 0x100 + p * 0x80; port_stop(p);
	if (rd(b + 0x18) & (1u << 15 | 1u << 14)) return 0;
	wr(b, (u32)(u64)CMD); wr(b + 4, 0); wr(b + 8, (u32)(u64)(CMD + 0x400)); wr(b + 12, 0); wr(b + 0x14, 0); wr(b + 0x30, ~0u); wr(b + 0x10, ~0u);
	wr(b + 0x18, rd(b + 0x18) | 16u);
	if (!wait(b + 0x20, 0x88, 0)) return 0;
	wr(b + 0x18, rd(b + 0x18) | 1u); return 1;
}
static int io(u32 p, void *data, u8 cmd, u64 lba, u32 count, u32 bytes, u32 write) {
	u32 b = 0x100 + p * 0x80; volatile u32 *h = (void *)CMD; volatile u8 *f = (void *)(CMD + 0x500); volatile u32 *prd = (void *)(CMD + 0x580);
	zero(CMD, 1024 + 256 + 256);
	h[0] = 5 | (write ? 1u << 6 : 0) | (bytes ? 1u << 16 : 0); h[2] = (u32)(u64)(CMD + 0x500);
	f[0] = 0x27; f[1] = 0x80; f[2] = cmd; f[4] = (u8)lba; f[5] = (u8)(lba >> 8); f[6] = (u8)(lba >> 16); f[7] = 0x40; f[8] = (u8)(lba >> 24); f[9] = (u8)(lba >> 32); f[10] = (u8)(lba >> 40); f[12] = (u8)count; f[13] = (u8)(count >> 8);
	if (bytes) { u64 a = (u64)data; prd[0] = (u32)a; prd[1] = (u32)(a >> 32); prd[3] = bytes - 1; }
	__asm__ volatile("mfence" ::: "memory"); wr(b + 0x10, ~0u); wr(b + 0x38, 1);
	for (u32 i = 0; i < 40000000; i++) { if (rd(b + 0x10) & (1u << 30)) return 0; if (!(rd(b + 0x38) & 1)) return !(rd(b + 0x20) & 1); __asm__ volatile("pause"); }
	return 0;
}
