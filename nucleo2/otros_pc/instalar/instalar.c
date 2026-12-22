/* Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
 * Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
 * Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
 * Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE. */
/* INSTALAR.MOD (2026-12-18): puts Sistema IA N on another PC's disk, SATA or NVMe, from the running system. It is only
 * in the image for other PCs (SystemAI_UEFI.img), never in the HP's.
 *   instalar        the disks of this PC, what they hold, and which one to install on
 *   instalar N      installs on disk N; asks to write BORRAR (everything on the disk is lost) or, on a disk that
 *                   already has this system, ACTUALIZAR (the data partition is kept)
 * The disk ends as the USB image is: MBR, stage2, kernel (LBA 2048), UEFI partition (entry 3, in the gap before the
 * pack), pack (LBA 0x9000), data partition (entry 2, type 0xDB, LBA 65536). The first part comes from the pack entry
 * INSTALAR.DAT, the pack from memory. The MBR goes first as zeros and last as it must be: a power cut in between
 * leaves a disk that does not start, never one that starts half done.
 * A disk with a service key in sector 65535 is looked after from another PC by parts: it is refused, unless the USB
 * stick carries that same key (2026-12-22, the laptop: SystemAI_PORTATIL.img, made by portatil.py). A key on the stick
 * goes to the disk; it is only read from the stick, never from the pack, so it does not travel in an update. */
#include "../../include/kapi.h"
#include "../../include/disco.h"
#include "../../include/pci.h"
#include "../../include/usbdisco.h"
__attribute__((used)) const char mod_ayuda[] = "Instalar Sistema IA \245 en un disco de este PC: instalar | instalar N";
void *memset(void *d, int c, unsigned long n) { u8 *p = d; while (n--) *p++ = (u8)c; return d; }
void *memcpy(void *d, const void *s, unsigned long n) { u8 *p = d; const u8 *q = s; while (n--) *p++ = *q++; return d; }
static const struct Kapi *K;
static u64 abar; static u8 *CMD, *BUF;
static void zero(void *p, u64 n) { u8 *d = p; while (n--) *d++ = 0; }
#include "../../include/ahci.h"
#include "../../include/nvme.h"
#define PACK_LBA 0x9000u
#define KEY_LBA 65535u
#define CHUNK 128u
struct Unit { u32 nvme, bdf, at; u64 sectors; char model[41]; };
static struct Unit U[16]; static u32 units;
static struct Disco *D; static int taken;
#define KEY_MAGIC 0x59454b4941535953ull /* "SYSAIKEY" */
static u8 UKEY[512]; static int has_key;
static void key_usb(void) {
	has_key = 0; struct UsbDisco *d = (struct UsbDisco *)K->find("usb.disco");
	if (!d || d->magic != USBDISCO_MAGIC || !d->conectadas || !d->abrir() || d->sectores <= KEY_LBA) return;
	if (!d->leer(0, UKEY, 1) || *(u32 *)(UKEY + 0x1B8) != 0x324e4153u /* "SAN2": this system's stick */) return;
	if (d->leer(KEY_LBA, UKEY, 1) && *(u64 *)UKEY == KEY_MAGIC) has_key = 1;
}
static int key_same(const u8 *p) { u8 x = 0; for (u32 i = 0; i < 40; i++) x |= p[i] ^ UKEY[i]; return has_key && !x; }

static void s_(const char *s) { K->print(s); }
static int start(struct Unit *u) {
	if (u->nvme) return nv_start(K, u->bdf);
	abar = pci_lee(u->bdf, 0x24) & ~0xfu;
	return port_start(u->at);
}
static int rw(struct Unit *u, void *data, u64 lba, u32 n, u32 write) {
	if (lba + n > u->sectors) return 0;
	return u->nvme ? nv_io(u->at, data, lba, n, write) : io(u->at, data, write ? 0x35 : 0x25, lba, n, n * 512, write);
}
static int flush(struct Unit *u) { return u->nvme ? nv_flush(u->at) : io(u->at, 0, 0xea, 0, 0, 0, 0); }
static void stop_all(void) { for (u32 i = 0; i < units; i++) if (!U[i].nvme) { abar = pci_lee(U[i].bdf, 0x24) & ~0xfu; port_stop(U[i].at); } }
/* DISCO.MOD lets go of its disk while this module works, and takes it back afterwards. */
static void take(void) { D = (struct Disco *)K->find("disco"); if (D && D->version >= 3) { D->soltar(1); taken = 1; } }
static void give(void) { stop_all(); if (NV.on) { nv_w(0x14, nv_r(0x14) & ~1u); nv_ready(0, 20); NV.on = 0; } if (taken) { D->soltar(0); taken = 0; } }

static void scan(void) {
	units = 0;
	for (u32 i = 0; i < 8; i++) {
		u32 b = pci_clase(0x010601, 0xffffff, i); if (b >= PCI_END) break;
		u32 bar = pci_lee(b, 0x24); if (!(bar & ~15u) || (bar & 1) || !K->map_uncached(bar & ~15u, 0x2000)) continue;
		abar = bar & ~15u;
		u32 c = pci_lee(b, 4); __asm__ volatile("outl %0,%w1" :: "a"(0x80000004u | b << 8), "d"(0xcf8)); __asm__ volatile("outw %w0,%w1" :: "a"((c & 0xffff) | 6), "d"(0xcfc));
		if (rd(0x24) & 1) { wr(0x28, rd(0x28) | 2); wait(0x28, 1, 0); }
		wr(4, rd(4) | (1u << 31));
		for (u32 p = 0; p < 32 && units < 16; p++) {
			u32 q = 0x100 + p * 0x80; if (!(rd(0xc) & (1u << p))) continue;
			u32 st = rd(q + 0x28); if ((st & 15) != 3 || ((st >> 8) & 15) != 1 || rd(q + 0x24) != 0x101 || !port_start(p)) continue;
			u16 *w = (void *)BUF;
			if (io(p, BUF, 0xec, 0, 0, 512, 0)) {
				struct Unit *u = &U[units++]; u->nvme = 0; u->bdf = b; u->at = p; u->sectors = (u64)w[100] | (u64)w[101] << 16 | (u64)w[102] << 32;
				if ((w[106] & 0xd000) == 0x5000 && (w[117] | w[118] << 16) != 256) u->sectors = 0;   /* 4096-byte sectors */
				for (u32 k = 0; k < 20; k++) { u->model[k * 2] = (char)(w[27 + k] >> 8); u->model[k * 2 + 1] = (char)w[27 + k]; }
				u32 n = 40; while (n && (u8)u->model[n - 1] <= ' ') n--;
				u->model[n] = 0;
			}
			port_stop(p);
		}
	}
	for (u32 i = 0; i < 8; i++) {
		u32 b = pci_clase(0x010802, 0xffffff, i); if (b >= PCI_END) break;
		if (!nv_start(K, b)) { s_("  (un disco NVMe no contesta)\n"); continue; }
		for (u32 n = 1; n <= NV.count && n <= 16 && units < 16; n++) { u64 s = nv_sectors(n, BUF); if (!s) continue; struct Unit *u = &U[units++]; u->nvme = 1; u->bdf = b; u->at = n; u->sectors = s; memcpy(u->model, NV.model, 41); }
	}
}
enum { EMPTY, GPT, MBR, OURS, KEYED, BAD };
static u32 look(struct Unit *u, u32 *parts, u32 *win) {
	*parts = *win = 0;
	if (!u->sectors || !start(u) || !rw(u, BUF, 0, 64, 0)) return BAD;
	int sig = BUF[510] == 0x55 && BUF[511] == 0xAA;
	if (sig && BUF[0x1D2] == 0xDB && *(u32 *)(BUF + 0x1D6) == DATA_LBA) { if (!rw(u, BUF, KEY_LBA, 1, 0)) return BAD; return *(u64 *)BUF == KEY_MAGIC && !key_same(BUF) ? KEYED : OURS; }
	if (*(u64 *)(BUF + 512) == 0x5452415020494645ull) {
		for (u32 i = 0; i < 128 && 1024 + i * 128 < 64 * 512; i++) { u32 t = *(u32 *)(BUF + 1024 + i * 128); if (t) (*parts)++; if (t == 0xe3c9e316u) *win = 1; }
		return GPT;
	}
	if (sig) { for (u32 i = 0; i < 4; i++) { u8 t = BUF[0x1BE + i * 16 + 4]; if (t) (*parts)++; if (t == 7) *win = 1; } return *parts ? MBR : EMPTY; }
	return EMPTY;
}
static u32 show(u32 i) {
	struct Unit *u = &U[i]; u32 parts, win, w = look(u, &parts, &win);
	s_("  "); K->print_dec(i + 1); s_(u->nvme ? "  NVMe  " : "  SATA  "); s_(u->model); s_("  ");
	if (u->sectors) { K->print_dec(u->sectors / 1953125); s_(" GB"); }
	s_("\n       ");
	if (w == BAD) s_(u->sectors ? "no se puede leer" : "con sectores de 4096 bytes: no se admite");
	else if (w == EMPTY) s_("vac\241o");
	else if (w == OURS) s_("tiene Sistema IA \245");
	else if (w == KEYED) s_("tiene Sistema IA \245 con clave de servicio (no se toca)");
	else { s_("tiene "); K->print_dec(parts); s_(" particiones"); if (win) s_(", parece Windows"); }
	s_("\n"); return w;
}
static int typed(const char *want) {
	char l[24]; u32 n = 0;
	while (K->trykey() >= 0) {}
	for (;;) {
		int c = K->getkey();
		if (c == '\r' || c == '\n') break;
		if (c == 8 || c == 127) { if (n) { n--; s_("\b \b"); } continue; }
		if (c == 27) { s_("\n"); return 0; }
		if (c >= ' ' && c < 127 && n < 23) { l[n++] = (char)c; K->putc(c); }
	}
	s_("\n"); l[n] = 0;
	for (u32 i = 0;; i++) { if (l[i] != want[i]) return 0; if (!l[i]) return 1; }
}
static const u8 *entry(const char *name, u32 *bytes) {
	const struct BootInfo *b = K->boot_info(); const u8 *p = (const u8 *)b->pack; if (!p) return 0;
	for (u32 i = 0; i < *(const u32 *)(p + 16); i++) { const u8 *e = p + 64 + i * 20; u32 k = 0; while (k < 12 && name[k] && e[k] == name[k]) k++; if (k == 12 || (!name[k] && !e[k])) { *bytes = *(const u32 *)(e + 16); return p + *(const u32 *)(e + 12); } }
	return 0;
}
/* One stretch to the disk through BUF (data 0 = zeros), read back and compared. */
static int put(struct Unit *u, u64 lba, const u8 *data, u64 bytes, u64 sectors) {
	u8 *back = BUF + CHUNK * 512;
	for (u64 s = 0; s < sectors; s += CHUNK) {
		u32 n = sectors - s > CHUNK ? CHUNK : (u32)(sectors - s); zero(BUF, n * 512);
		if (data && s * 512 < bytes) { u64 k = bytes - s * 512; if (k > n * 512) k = n * 512; memcpy(BUF, data + s * 512, k); }
		if (!rw(u, BUF, lba + s, n, 1) || !rw(u, back, lba + s, n, 0)) return 0;
		for (u32 i = 0; i < n * 64; i++) if (((u64 *)BUF)[i] != ((u64 *)back)[i]) return 0;
	}
	return 1;
}
static u32 fnv(const u8 *p, u64 n) { u32 h = 2166136261u; while (n--) { h ^= *p++; h *= 16777619u; } return h; }
static int install(struct Unit *u, int keep) {
	const struct BootInfo *b = K->boot_info(); const u8 *pack = (const u8 *)b->pack; u32 total = pack ? *(const u32 *)(pack + 8) : 0, n;
	const u8 *d = entry("INSTALAR.DAT", &n);
	if (!d || n < 16 || *(const u32 *)d != 0x54534e49 || total < 64 || fnv(pack + 64, total - 64) != *(const u32 *)(pack + 12)) { s_("Los archivos de este USB est\240n da\244ados: no se ha cambiado nada\n"); return 0; }
	u32 end = *(const u32 *)(d + 4), runs = *(const u32 *)(d + 8);
	u8 *head = K->alloc((end * 512ull + 4095) / 4096); if (!head) { s_("Sin memoria: no se ha cambiado nada\n"); return 0; }
	const u8 *r = d + 16;
	for (u32 i = 0; i < runs; i++) { u32 at = *(const u32 *)r, c = *(const u32 *)(r + 4); if (at + c > end || (u64)(r - d) + 8 + c * 512ull > n) { K->free(head, (end * 512ull + 4095) / 4096); s_("Los archivos de este USB est\240n da\244ados: no se ha cambiado nada\n"); return 0; } memcpy(head + at * 512ull, r + 8, c * 512ull); r += 8 + c * 512; }
	/* Partition 2: the rest of the disk. Each disk its own signature. */
	u64 size = u->sectors - DATA_LBA; u32 *e = (u32 *)(head + 0x1CE);
	e[0] = 0xffffff00u; e[1] = 0xffffffdbu; *(u32 *)(head + 0x1CE + 8) = (u32)DATA_LBA; *(u32 *)(head + 0x1CE + 12) = size > 0xffffffffull ? 0xffffffffu : (u32)size;
	u32 lo, hi; __asm__ volatile("rdtsc" : "=a"(lo), "=d"(hi)); *(u32 *)(head + 0x1B8) = lo ^ hi ^ 0x5a17c3e1u;
	const char *what = "el arranque"; int ok = 0;
	s_("Escribiendo "); s_(what);
	if (!put(u, 0, 0, 0, 1) || !put(u, 1, head + 512, (end - 1) * 512ull, PACK_LBA - 1)) goto out;
	what = "el sistema"; s_(", "); s_(what);
	/* To the key's sector, with zeros after the pack: an update by parts must find there what it expects (2026-12-22). */
	if (!put(u, PACK_LBA, pack, total, KEY_LBA - PACK_LBA)) goto out;
	if (!keep) {
		what = "el disco de datos"; s_(", "); s_(what);
		if (!put(u, KEY_LBA, 0, 0, 1) || !put(u, DATA_LBA, 0, 0, 2048) || !put(u, u->sectors - 33, 0, 0, 33)) goto out;
		u64 sup[3] = {0x31304446494153ull, u->sectors, 1}; if (!put(u, DATA_LBA, (u8 *)sup, sizeof sup, 1)) goto out;
	}
	if (has_key) { what = "la clave de servicio"; s_(", "); s_(what); if (!put(u, KEY_LBA, UKEY, 512, 1)) goto out; }
	what = "la tabla de particiones";
	if (!flush(u) || !put(u, 0, head, 512, 1) || !flush(u)) goto out;
	ok = 1;
out:
	K->free(head, (end * 512ull + 4095) / 4096);
	if (!ok) { s_("\nERROR al escribir "); s_(what); s_(". El disco ha quedado a medias: repite la instalaci\242n.\n"); return 0; }
	s_("\nInstalado y comprobado. Saca el USB y reinicia el PC.\n"); return 1;
}
u64 mod_main(const struct Kapi *k, const char *args) {
	K = k;
	if (!KAPI_HAS(k, mapear)) { k->print("INSTALAR necesita un n\243cleo mas nuevo.\n"); return 1; }
	if (!CMD) { CMD = k->alloc(1); BUF = k->alloc(CHUNK * 512 * 2 / 4096); }
	if (!CMD || !BUF || (u64)CMD >= 0x100000000ull || (u64)BUF + CHUNK * 1024 > 0x100000000ull) { s_("Sin memoria\n"); return 1; }
	u32 want = 0; while (*args == ' ') args++; while (*args >= '0' && *args <= '9') want = want * 10 + (u32)(*args++ - '0');
	u64 res = 1; key_usb(); take(); scan();
	if (!units) { s_(pci_clase(0x010400, 0xffff00, 0) < PCI_END ? "No se ve ning\243n disco: el PC los tiene en modo RAID. Pon AHCI en la BIOS.\n" : "No se ve ning\243n disco SATA ni NVMe en este PC.\n"); goto end; }
	if (!want || want > units) {
		s_("Discos de este PC:\n"); for (u32 i = 0; i < units; i++) show(i);
		s_("Para instalar en uno: instalar N (N es su n\243mero; pregunta antes de borrar)\n"); res = 0; goto end;
	}
	struct Unit *u = &U[want - 1]; u32 w = show(want - 1);
	if (w == BAD) goto end;
	if (w == KEYED) { s_("Este equipo se actualiza por servicio: aqu\241 no se instala.\n"); goto end; }
	if (u->sectors < 2097152) { s_("El disco es demasiado peque\244o: hace falta 1 GB.\n"); goto end; }
	if (w == OURS) {
		give(); s_("Escribe ACTUALIZAR y pulsa Intro para poner esta versi\242n y conservar tus archivos: ");
		if (!typed("ACTUALIZAR")) { zero(UKEY, 512); zero(BUF, CHUNK * 1024); s_("No se ha cambiado nada.\n"); return 1; }
	} else {
		give(); s_("\nSE BORRA TODO LO QUE HAY EN ESE DISCO, y no se puede recuperar.\nEscribe BORRAR y pulsa Intro para instalar, o Esc para dejarlo: ");
		if (!typed("BORRAR")) { zero(UKEY, 512); zero(BUF, CHUNK * 1024); s_("No se ha cambiado nada.\n"); return 1; }
	}
	take(); if (start(u)) res = !install(u, w == OURS); else s_("El disco no contesta: no se ha cambiado nada\n");
end:
	give(); zero(UKEY, 512); has_key = 0; zero(BUF, CHUNK * 1024); k->free(CMD, 1); k->free(BUF, CHUNK * 512 * 2 / 4096); CMD = BUF = 0; return res;
}
