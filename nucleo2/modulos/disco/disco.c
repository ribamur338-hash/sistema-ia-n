/* Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
 * Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
 * Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
 * Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE. */
/* DISCO.MOD: the disk as a module, published as "disco" (include/disco.h). It is the old system's AHCI driver
 * and file system (web5/disco/core.h), with the same rules: only a disk installed by Sistema IA Ñ (partition 2,
 * type 0xDB, at LBA 65536), no write below the data partition, the directory sector written last and the
 * disk cache flushed after each write. What changed: registers through map_uncached and its own pages from
 * the link table (identity mapped, so the address is the DMA address), messages kept in error[] instead of
 * written on the screen, and the HP's lesson: a buffer at an odd address goes through an aligned one
 * (2026-11-13: the HP's AHCI failed with JS.BIN at an odd offset; QEMU does not mind).
 * Started by whoever needs it first (the editor, the explorer...); it stays resident. */
#include "../../include/kapi.h"
#include "../../include/disco.h"
#include "../../include/pci.h"
__attribute__((used)) const char mod_ayuda[] = "Disco de datos (lo arranca quien lo necesita, por ejemplo el editor)";
typedef unsigned short u16;

void *memset(void *d, int c, unsigned long n) { u8 *p = d; while (n--) *p++ = (u8)c; return d; }
void *memcpy(void *d, const void *s, unsigned long n) { u8 *p = d; const u8 *q = s; while (n--) *p++ = *q++; return d; }

#define DIR_LBA (DATA_LBA + 8)
#define DIR_SECTORS 1024u
#define FILES_LBA (DATA_LBA + 2048)
#define MAGIC 0x31304446494153ull
#define BUF_BYTES 0x7e000u
#define KEY_LBA 65535ull
struct Super {u64 magic, sectors, generation; u8 pad[488];};
_Static_assert(sizeof(struct Super) == 512 && sizeof(struct Entry) == 128, "disk format");

static const struct Kapi *K;
static struct Disco S;
static u64 abar;
static u8 *CMD, *BUF;
static struct Entry *DIR;
static u32 bdf, old_cmd, port, opened, sys_write;

static void error(const char *s) { u32 i = 0; while (s[i] && i < 95) { S.error[i] = s[i]; i++; } S.error[i] = 0; }
static void zero(void *p, u64 n) { u8 *d = p; while (n--) *d++ = 0; }
static void move(void *p, const void *q, u64 n) { u8 *d = p; const u8 *s = q; while (n--) *d++ = *s++; }
static int same(const char *a, const char *b) { while (*a && *a == *b) { a++; b++; } return *a == *b; }
static u32 cfg(u32 b, u32 off) { __asm__ volatile("outl %0,%1" :: "a"(0x80000000u | (b << 8) | off), "d"((u16)0xcf8)); u32 v; __asm__ volatile("inl %1,%0" : "=a"(v) : "d"((u16)0xcfc)); return v; }
static void cmdreg(u32 b, u16 v) { __asm__ volatile("outl %0,%1" :: "a"(0x80000000u | (b << 8) | 4), "d"((u16)0xcf8)); __asm__ volatile("outw %0,%1" :: "a"(v), "d"((u16)0xcfc)); }
#include "../../include/ahci.h"
#include "../../include/nvme.h"
static u32 is_nvme, nsid;
/* One transfer, on the kind of disk that is open. */
static int xfer(void *data, u64 lba, u32 count, u32 write) { return is_nvme ? nv_io(nsid, data, lba, count, write) : io(port, data, write ? 0x35 : 0x25, lba, count, count * 512, write); }
static int flush(void) { return is_nvme ? nv_flush(nsid) : io(port, 0, 0xea, 0, 0, 0, 0); }
/* The padlock: every disk access goes through here. */
static int blk(void *data, u64 lba, u32 count, u32 write) {
	if (!count || lba + count > S.sectors) return 0;
	/* Below the data partition only from d_aplicar, after its checks, and never the key's sector. */
	if (write && lba < DATA_LBA && (!sys_write || lba + count > KEY_LBA)) return 0;
	if (((u64)data & (is_nvme ? 3 : 1)) || (u64)data + count * 512ull > 0x100000000ull) {   /* odd or above 4 GiB: through BUF */
		if (data == BUF) return 0;
		if (count * 512ull > BUF_BYTES) {     /* 2026-12-18: bigger than BUF failed; now in pieces */
			for (u32 i = 0; i < count; i += 960) { u32 c = count - i > 960 ? 960 : count - i; if (!blk((u8 *)data + i * 512ull, lba + i, c, write)) return 0; }
			return 1;
		}
		if (write) move(BUF, data, count * 512ull);
		if (!xfer(BUF, lba, count, write)) return 0;
		if (!write) move(data, BUF, count * 512ull);
		return !write || flush();
	}
	if (count > 128) {                    /* one PRD entry holds 4 MiB at most: big transfers in 64 KiB pieces */
		for (u32 i = 0; i < count; i += 128) { u32 c = count - i > 128 ? 128 : count - i; if (!blk((u8 *)data + i * 512ull, lba + i, c, write)) return 0; }
		return 1;
	}
	if (!xfer(data, lba, count, write)) return 0;
	return !write || flush();
}
/* Only a disk installed by Sistema IA Ñ: partition 2, type 0xDB, right after the system. */
static int ours(void) { return blk(BUF, 0, 1, 0) && BUF[0x1FE] == 0x55 && BUF[0x1FF] == 0xAA && BUF[0x1D2] == 0xDB && *(u32 *)(BUF + 0x1D6) == DATA_LBA; }
static int ahci_open(u32 id) {
	bdf = id; is_nvme = 0;
	u32 bar = cfg(bdf, 0x24); old_cmd = cfg(bdf, 4) & 0xffff;
	if (!(bar & ~0xfu) || (bar & 1)) { error("Registros del disco no disponibles"); return 0; }
	abar = bar & ~0xfu;
	if (!K->map_uncached(abar, 0x2000)) { error("Registros del disco no disponibles"); return 0; }
	cmdreg(bdf, (u16)(old_cmd | 6));
	if (rd(0x24) & 1) { wr(0x28, rd(0x28) | 2); wait(0x28, 1, 0); }
	wr(4, rd(4) | (1u << 31));
	u32 pi = rd(0xc);
	for (u32 p = 0; p < 32; p++) {
		if (!(pi & (1u << p))) continue;
		u32 b = 0x100 + p * 0x80, st = rd(b + 0x28);
		if ((st & 15) != 3 || ((st >> 8) & 15) != 1 || rd(b + 0x24) != 0x101) continue;
		if (!port_start(p)) continue;
		volatile u16 *w = (void *)BUF;
		if (io(p, BUF, 0xec, 0, 0, 512, 0)) {
			port = p; S.sectors = (u64)w[100] | (u64)w[101] << 16 | (u64)w[102] << 32;
			if (ours()) return 1;
		}
		port_stop(p);
	}
	cmdreg(bdf, (u16)old_cmd); return 0;
}
static int nvme_open(u32 id) {
	if (!nv_start(K, id)) return 0;
	is_nvme = 1;
	for (u32 n = 1; n <= NV.count && n <= 16; n++) { S.sectors = nv_sectors(n, BUF); if (!S.sectors) continue; nsid = n; if (ours()) return 1; }
	is_nvme = 0; return 0;
}
/* 2026-12-18 (other PCs): every SATA controller, then every NVMe one, on any bus. The HP's is the first it looks at. */
static int disk_open(void) {
	u32 n = 0;
	for (u32 i = 0; i < 8; i++) { u32 b = pci_clase(0x010601, 0xffffff, i); if (b >= PCI_END) break; n++; if (ahci_open(b)) return 1; }
	for (u32 i = 0; i < 8; i++) { u32 b = pci_clase(0x010802, 0xffffff, i); if (b >= PCI_END) break; n++; if (nvme_open(b)) return 1; }
	error(n ? "No hay particion de datos de Sistema IA \245" : pci_clase(0x010400, 0xffff00, 0) < PCI_END ? "El disco esta en modo RAID: pon AHCI en la BIOS" : "No hay controladora de disco AHCI ni NVMe");
	return 0;
}
static void disk_close(void) { if (is_nvme) return; port_stop(port); cmdreg(bdf, (u16)old_cmd); }
/* ---- The directory (2026-12-20, user: no limit of files, only the space of the disk) ----
 * It starts as the old one: 4096 entries at DIR_LBA, superblock MAGIC. When it is full a new one with twice the
 * entries is written in a free extent of the files area, read back, and only then the superblock (one sector)
 * points to it, with MAGIC2: a power cut leaves the old one in force, and an old DISCO.MOD, which would not see
 * the new files and write over them, finds no file system it knows and touches nothing.
 * In memory, with DIR: a hash of the names (HEAD, NEXT) and the used extents in order (EXT). */
#define MAGIC2 0x32304446494153ull
#define FIRST 4096u
struct Super2 {u64 magic, sectors, generation, dir_lba, entries, check; u8 pad[464];};
_Static_assert(sizeof(struct Super2) == 512, "disk format");
struct Ext {u64 a, e;};
#define MAX_PEND 64u
static struct Ext *EXT, pend[MAX_PEND];      /* pend: reserved, no name yet: nobody else may get them */
static u32 *HEAD, *NEXT, npend, next_free;
static u32 cap;                              /* entries DIR has room for */
static u64 next_ext, dir_lba, dir_gen, aux_pages;
static struct {void *p; u64 pages;} old_dir[32]; static u32 nold;   /* someone may still be reading them */

static int ext_add(u64 a, u64 e) {
	if (a == e) return 1;
	u64 lo = 0, hi = next_ext; while (lo < hi) { u64 m = (lo + hi) / 2; if (EXT[m].a < a) lo = m + 1; else hi = m; }
	for (u64 i = next_ext; i > lo; i--) EXT[i] = EXT[i - 1];
	EXT[lo].a = a; EXT[lo].e = e; next_ext++; return 1;
}
static void ext_del(u64 a, u64 e) {
	if (a == e) return;
	u64 lo = 0, hi = next_ext; while (lo < hi) { u64 m = (lo + hi) / 2; if (EXT[m].a < a) lo = m + 1; else hi = m; }
	for (; lo < next_ext && EXT[lo].a == a; lo++) if (EXT[lo].e == e) { next_ext--; for (u64 i = lo; i < next_ext; i++) EXT[i] = EXT[i + 1]; return; }
}
static u64 end_of(const struct Entry *e) { return e->lba + (e->bytes + 511) / 512; }
static u32 hash(const char *n) { u32 h = 2166136261u; while (*n) h = (h ^ (u8)*n++) * 16777619u; return (h ^ (h >> 15)) & (cap - 1); }
static void hash_add(u32 i) { u32 h = hash(DIR[i].name); NEXT[i] = HEAD[h]; HEAD[h] = i; }
static void hash_del(u32 i) { u32 *p = &HEAD[hash(DIR[i].name)]; while (*p != DISCO_NADA) { if (*p == i) { *p = NEXT[i]; return; } p = &NEXT[*p]; } }
static u32 dir_find(const char *n) { for (u32 i = HEAD[hash(n)]; i != DISCO_NADA; i = NEXT[i]) if (DIR[i].used && same(DIR[i].name, n)) return i; return DISCO_NADA; }
/* HEAD, NEXT and EXT from DIR. From the last entry to the first: of two with the same name the first is found. */
static void index_make(void) {
	for (u32 i = 0; i < cap; i++) HEAD[i] = DISCO_NADA;
	next_ext = 0; next_free = 0;
	for (u32 i = cap; i-- > 0;) {
		if (!DIR[i].used) continue;
		DIR[i].name[95] = 0; hash_add(i);
		if (DIR[i].bytes) { EXT[next_ext].a = DIR[i].lba; EXT[next_ext++].e = end_of(&DIR[i]); }
	}
	for (u32 i = 0; i < npend; i++) EXT[next_ext++] = pend[i];
	if (dir_lba != DIR_LBA) { EXT[next_ext].a = dir_lba; EXT[next_ext++].e = dir_lba + cap / 4; }
	u64 gap = 1; while (gap < next_ext / 3) gap = gap * 3 + 1;
	for (; gap; gap /= 3) for (u64 i = gap; i < next_ext; i++) { struct Ext v = EXT[i]; u64 j = i; while (j >= gap && EXT[j - gap].a > v.a) { EXT[j] = EXT[j - gap]; j -= gap; } EXT[j] = v; }
}
static void old_free(void) { for (u32 i = 0; i < nold; i++) K->free(old_dir[i].p, old_dir[i].pages); nold = 0; }
/* Memory for n entries and their index; the old directory is kept until nobody has the disk open. */
static int room_for(u32 n, struct Entry **dir) {
	u64 dp = (u64)n * sizeof(struct Entry) / 4096, ap = ((u64)n * 8 + (u64)(n + MAX_PEND + 8) * sizeof(struct Ext) + 4095) / 4096;
	struct Entry *d = K->alloc(dp); u32 *a = K->alloc(ap);
	if (!d || !a || nold >= 32) { if (d) K->free(d, dp); if (a) K->free(a, ap); error("Sin memoria para el indice del disco"); return 0; }
	if (HEAD) K->free(HEAD, aux_pages);
	HEAD = a; NEXT = a + n; EXT = (struct Ext *)(a + 2ull * n); aux_pages = ap;
	*dir = d; return 1;
}
static void dir_use(struct Entry *d, u32 n) {
	if (DIR) { old_dir[nold].p = DIR; old_dir[nold++].pages = (u64)cap * sizeof(struct Entry) / 4096; }
	DIR = d; cap = n; S.dir = d; __asm__ volatile("" ::: "memory"); S.total = n;   /* dir first: whoever counts to the new total finds the new one */
}
static u64 super_check(const struct Super2 *s) { return (s->magic ^ s->sectors * 3 ^ s->generation * 5 ^ s->dir_lba * 7 ^ s->entries * 11) * 0x9E3779B97F4A7C15ull; }
/* The superblock: where the directory is and how big. */
static int super_read(u64 *lba, u32 *n, u64 *gen) {
	const struct Super2 *s = (void *)BUF;
	if (!blk(BUF, DATA_LBA, 1, 0) || s->sectors != S.sectors) return 0;
	*gen = s->generation;
	if (s->magic == MAGIC) { *lba = DIR_LBA; *n = FIRST; return 1; }
	if (s->magic != MAGIC2 || s->check != super_check(s) || s->dir_lba < FILES_LBA || s->entries < FIRST || s->entries > (1u << 30) || (s->entries & (s->entries - 1)) || s->dir_lba + s->entries / 4 > S.sectors) return 0;
	*lba = s->dir_lba; *n = (u32)s->entries; return 1;
}
static int dir_load(void) {
	u64 lba, gen; u32 n;
	if (!super_read(&lba, &n, &gen)) { error("Disco de datos sin formato"); return 0; }
	/* A big one that is already in memory is not read again: only this module writes it. */
	if (DIR && n == cap && n > FIRST && lba == dir_lba && gen == dir_gen && next_ext) return 1;
	if (n != cap) { struct Entry *d; if (!room_for(n, &d)) return 0; dir_use(d, n); }
	dir_lba = lba; dir_gen = gen; next_ext = 0;
	for (u32 i = 0; i < n / 4; i += 64) if (!blk((u8 *)DIR + i * 512ull, lba + i, 64, 0)) { error("Error leyendo el directorio"); return 0; }
	index_make(); return 1;
}
/* One entry's sector goes out last: a power cut leaves the previous version of the file. */
static int dir_put(u32 i) { u32 s = i / 4; return blk((u8 *)DIR + s * 512ull, dir_lba + s, 1, 1); }
/* The first free extent of n sectors. */
static u64 alloc_extent(u64 n) {
	u64 at = FILES_LBA;
	for (u64 i = 0; i < next_ext; i++) { if (EXT[i].a >= at + n) break; if (EXT[i].e > at) at = EXT[i].e; }
	return at + n <= S.sectors ? at : 0;
}
static u64 free_sectors(void) {
	u64 at = FILES_LBA, f = 0;
	for (u64 i = 0; i < next_ext; i++) { if (EXT[i].a > at) f += EXT[i].a - at; if (EXT[i].e > at) at = EXT[i].e; }
	return at < S.sectors ? f + S.sectors - at : f;
}
/* Twice the entries, in a new place. */
static int dir_grow(void) {
	if (cap >= (1u << 30)) { error("Directorio lleno"); return 0; }
	u32 n = cap * 2, secs = n / 4, was = cap; u64 to = alloc_extent(secs), from = dir_lba;
	if (!to) { error("Disco lleno"); return 0; }
	struct Entry *d = 0; if (!room_for(n, &d)) return 0;
	move(d, DIR, (u64)was * sizeof(struct Entry));      /* alloc gives it zeroed: the second half is free */
	int ok = 1; u64 *w = (u64 *)BUF;
	for (u32 i = 0; i < secs && ok; i += 64) ok = blk((u8 *)d + i * 512ull, to + i, 64, 1);
	for (u32 i = 0; i < secs && ok; i += 64) { ok = blk(BUF, to + i, 64, 0); const u64 *q = (const u64 *)((u8 *)d + i * 512ull); for (u32 k = 0; k < 64 * 64 && ok; k++) ok = w[k] == q[k]; }
	if (ok) {
		struct Super2 *s = (void *)BUF; zero(BUF, 512);
		s->magic = MAGIC2; s->sectors = S.sectors; s->generation = dir_gen + 1; s->dir_lba = to; s->entries = n; s->check = super_check(s);
		ok = blk(BUF, DATA_LBA, 1, 1);
		/* A failed write may have got there or not: what the disk says is what counts. */
		if (!ok) { u64 l, g; u32 c; ok = super_read(&l, &c, &g) && l == to && c == n; }
	}
	if (!ok) { K->free(d, (u64)n * sizeof(struct Entry) / 4096); dir_lba = from; index_make(); error("Error ampliando el indice del disco"); return 0; }
	dir_use(d, n); dir_lba = to; dir_gen++; index_make(); next_free = was; return 1;
}
/* The entry for that name: its own, or a free one. */
static u32 slot_for(const char *name) {
	u32 i = dir_find(name); if (i != DISCO_NADA) return i;
	for (;;) {
		while (next_free < cap && DIR[next_free].used) next_free++;
		if (next_free < cap) return next_free;
		if (!dir_grow()) return DISCO_NADA;
	}
}
static int entry_set(u32 slot, const char *name, u32 n, u64 lba, u64 bytes) {
	struct Entry was = DIR[slot], *e = &DIR[slot];
	zero(e, sizeof(*e)); move(e->name, name, n); e->lba = lba; e->bytes = bytes; e->used = 1;
	if (!dir_put(slot)) { *e = was; error("Error escribiendo el directorio"); return 0; }
	if (was.used) ext_del(was.lba, end_of(&was)); else hash_add(slot);
	for (u32 i = 0; i < npend; i++) if (pend[i].a == lba) { ext_del(pend[i].a, pend[i].e); pend[i] = pend[--npend]; break; }
	return ext_add(lba, end_of(e));
}
static void pend_drop(void) { while (npend) { npend--; ext_del(pend[npend].a, pend[npend].e); } }

/* opened counts the users: the service and the IA (on other cores) have it open at once, and one closing
 * stopped the port under the other (2026-11-21: the coder read garbage, the IA's state got file text). */
static int d_abrir(void) {
	S.error[0] = 0;
	if (opened) { opened++; return 1; }
	if (!disk_open()) return 0;
	old_free();
	if (!dir_load()) { disk_close(); return 0; }
	opened = 1; return 1;
}
static void d_cerrar(void) { if (!opened) return; if (--opened == 0) { pend_drop(); disk_close(); } }
static int d_leer(u64 lba, void *data, u32 count) { if (!opened) { error("Disco cerrado"); return 0; } if (!blk(data, lba, count, 0)) { error("Error de lectura"); return 0; } return 1; }
static int d_escribir(const char *name, const u8 *data, u64 bytes) {
	if (!opened) { error("Disco cerrado"); return 0; }
	u32 n = 0; while (name[n]) n++;
	if (!n || n > 95) { error("Nombre no valido"); return 0; }
	u64 sectors = (bytes + 511) / 512; if (!sectors) sectors = 1;
	u32 slot = slot_for(name);
	if (slot == DISCO_NADA) return 0;
	u64 lba = alloc_extent(sectors);
	if (!lba) { error("Disco lleno"); return 0; }
	/* The last sector may hold less than 512 bytes of the file: written whole from a padded copy. */
	u64 whole = bytes / 512;
	for (u64 i = 0; i < whole; i += 2048) { u32 c = whole - i > 2048 ? 2048 : (u32)(whole - i); if (!blk((void *)(data + i * 512), lba + i, c, 1)) { error("Error de escritura"); return 0; } }
	if (whole < sectors) { zero(BUF, 512); move(BUF, data + whole * 512, bytes - whole * 512); if (!blk(BUF, lba + whole, 1, 1)) { error("Error de escritura"); return 0; } }
	return entry_set(slot, name, n, lba, bytes);
}
static u64 d_reservar(u64 bytes) { if (!opened) { error("Disco cerrado"); return 0; } u64 s = (bytes + 511) / 512; if (!s) s = 1; u64 lba = alloc_extent(s); if (!lba) { error("Disco lleno"); return 0; }
	/* Kept for who asked (2026-12-20): until anotar nothing said it was taken, and a file written meanwhile by
	 * another module (the IA, during a download) got the same sectors. */
	if (npend == MAX_PEND) { ext_del(pend[0].a, pend[0].e); for (u32 i = 1; i < npend; i++) pend[i - 1] = pend[i]; npend--; }
	pend[npend].a = lba; pend[npend++].e = lba + s; ext_add(lba, lba + s); return lba; }
static int d_escribir_lba(u64 lba, const void *data, u32 count) {
	if (!opened) { error("Disco cerrado"); return 0; }
	if (lba < FILES_LBA || !count) { error("Fuera de la zona de archivos"); return 0; }
	for (u32 i = 0; i < count; i += 2048) { u32 c = count - i > 2048 ? 2048 : count - i; if (!blk((u8 *)data + i * 512ull, lba + i, c, 1)) { error("Error de escritura"); return 0; } }
	return 1;
}
static int d_anotar(const char *name, u64 lba, u64 bytes) {
	if (!opened) { error("Disco cerrado"); return 0; }
	u32 n = 0; while (name[n]) n++;
	if (!n || n > 95 || lba < FILES_LBA) { error("Nombre no valido"); return 0; }
	u32 slot = slot_for(name);
	if (slot == DISCO_NADA) return 0;
	return entry_set(slot, name, n, lba, bytes);
}
static int d_borrar(const char *name) {
	if (!opened) { error("Disco cerrado"); return 0; }
	u32 i = dir_find(name);
	if (i == DISCO_NADA) { error("No existe"); return 0; }
	struct Entry was = DIR[i]; hash_del(i); zero(&DIR[i], sizeof(DIR[i]));
	if (!dir_put(i)) { DIR[i] = was; hash_add(i); error("Error escribiendo el directorio"); return 0; }
	ext_del(was.lba, end_of(&was)); if (i < next_free) next_free = i;
	return 1;
}

/* ---- Update by parts from the service (2026-11-20) ---- */
#define KEY_MAGIC 0x59454b4941535953ull /* "SYSAIKEY" */
#define PART_SECTORS 32u
#define PART_BYTES (PART_SECTORS * 512u)
struct Sha { u32 h[8], used; u64 total; u8 block[64]; };
static u32 ror(u32 x, u32 n) { return (x >> n) | (x << (32 - n)); }
static void sha_block(struct Sha *s, const u8 *p) {
	static const u32 KK[64] = {0x428a2f98,0x71374491,0xb5c0fbcf,0xe9b5dba5,0x3956c25b,0x59f111f1,0x923f82a4,0xab1c5ed5,0xd807aa98,0x12835b01,0x243185be,0x550c7dc3,0x72be5d74,0x80deb1fe,0x9bdc06a7,0xc19bf174,0xe49b69c1,0xefbe4786,0x0fc19dc6,0x240ca1cc,0x2de92c6f,0x4a7484aa,0x5cb0a9dc,0x76f988da,0x983e5152,0xa831c66d,0xb00327c8,0xbf597fc7,0xc6e00bf3,0xd5a79147,0x06ca6351,0x14292967,0x27b70a85,0x2e1b2138,0x4d2c6dfc,0x53380d13,0x650a7354,0x766a0abb,0x81c2c92e,0x92722c85,0xa2bfe8a1,0xa81a664b,0xc24b8b70,0xc76c51a3,0xd192e819,0xd6990624,0xf40e3585,0x106aa070,0x19a4c116,0x1e376c08,0x2748774c,0x34b0bcb5,0x391c0cb3,0x4ed8aa4a,0x5b9cca4f,0x682e6ff3,0x748f82ee,0x78a5636f,0x84c87814,0x8cc70208,0x90befffa,0xa4506ceb,0xbef9a3f7,0xc67178f2};
	u32 w[64]; for (u32 i = 0; i < 16; i++) w[i] = (u32)p[i * 4] << 24 | (u32)p[i * 4 + 1] << 16 | (u32)p[i * 4 + 2] << 8 | p[i * 4 + 3];
	for (u32 i = 16; i < 64; i++) w[i] = w[i - 16] + (ror(w[i - 15], 7) ^ ror(w[i - 15], 18) ^ (w[i - 15] >> 3)) + w[i - 7] + (ror(w[i - 2], 17) ^ ror(w[i - 2], 19) ^ (w[i - 2] >> 10));
	u32 a = s->h[0], b = s->h[1], c = s->h[2], d = s->h[3], e = s->h[4], f = s->h[5], g = s->h[6], h = s->h[7];
	for (u32 i = 0; i < 64; i++) { u32 t1 = h + (ror(e, 6) ^ ror(e, 11) ^ ror(e, 25)) + ((e & f) ^ (~e & g)) + KK[i] + w[i], t2 = (ror(a, 2) ^ ror(a, 13) ^ ror(a, 22)) + ((a & b) ^ (a & c) ^ (b & c)); h = g; g = f; f = e; e = d + t1; d = c; c = b; b = a; a = t1 + t2; }
	s->h[0] += a; s->h[1] += b; s->h[2] += c; s->h[3] += d; s->h[4] += e; s->h[5] += f; s->h[6] += g; s->h[7] += h;
}
static void sha_init(struct Sha *s) { static const u32 I[8] = {0x6a09e667,0xbb67ae85,0x3c6ef372,0xa54ff53a,0x510e527f,0x9b05688c,0x1f83d9ab,0x5be0cd19}; for (u32 i = 0; i < 8; i++) s->h[i] = I[i]; s->used = 0; s->total = 0; }
static void sha_add(struct Sha *s, const void *data, u64 n) { const u8 *p = data; s->total += n; while (n) { if (!s->used && n >= 64) { sha_block(s, p); p += 64; n -= 64; continue; } u32 k = 64 - s->used; if (k > n) k = (u32)n; move(s->block + s->used, p, k); s->used += k; p += k; n -= k; if (s->used == 64) { sha_block(s, s->block); s->used = 0; } } }
static void sha_end(struct Sha *s, u8 *out) { u64 bits = s->total * 8; u8 pad = 0x80, z = 0; sha_add(s, &pad, 1); while (s->used != 56) sha_add(s, &z, 1); u8 l[8]; for (u32 i = 0; i < 8; i++) l[i] = (u8)(bits >> (56 - i * 8)); sha_add(s, l, 8); for (u32 i = 0; i < 8; i++) { out[i * 4] = (u8)(s->h[i] >> 24); out[i * 4 + 1] = (u8)(s->h[i] >> 16); out[i * 4 + 2] = (u8)(s->h[i] >> 8); out[i * 4 + 3] = (u8)s->h[i]; } }
static void hmac_pad(struct Sha *s, const u8 *key, u8 x) { u8 b[64]; for (u32 i = 0; i < 64; i++) b[i] = (u8)((i < 32 ? key[i] : 0) ^ x); sha_init(s); sha_add(s, b, 64); zero(b, 64); }
static u32 csum(const u8 *p) { u32 h = 0; for (u32 i = 0; i < PART_BYTES; i += 4) { h = (h << 5) | (h >> 27); h += *(const u32 *)(p + i); } return h; }
static int d_aplicar(const u8 *pkg, u64 bytes) {
	if (!opened) { error("Disco cerrado"); return 0; }
	if (bytes < 64 * 512 + 32 || *(const u64 *)pkg != 0x4554524150494153ull /* "SAIPARTE" */) { error("No es una actualizacion por partes"); return 0; }
	u32 count = *(const u32 *)(pkg + 8); const u32 *tab = (const u32 *)(pkg + 512); const u8 *data = pkg + 64 * 512;
	if (!count || count > 63 * 512 / 12 || bytes != 64 * 512 + (u64)count * PART_BYTES + 32) { error("Actualizacion danada"); return 0; }
	/* The signature, with the key that never leaves this machine. */
	if (!blk(BUF, KEY_LBA, 1, 0) || *(u64 *)BUF != KEY_MAGIC) { error("Este sistema no tiene clave de servicio"); return 0; }
	u8 key[32], tag[32]; move(key, BUF + 8, 32); zero(BUF, 512);
	struct Sha s; hmac_pad(&s, key, 0x36); sha_add(&s, "PTE", 3); sha_add(&s, pkg, bytes - 32); sha_end(&s, tag);
	hmac_pad(&s, key, 0x5c); sha_add(&s, tag, 32); sha_end(&s, tag); zero(key, 32);
	u8 d = 0; for (u32 i = 0; i < 32; i++) d |= tag[i] ^ pkg[bytes - 32 + i];
	if (d) { error("FIRMA NO VALIDA: no se ha cambiado nada"); return 0; }
	/* Past the end of the pack the disk may keep what it had before the system was installed (INSTALAR.MOD did not clean
	 * it, 2026-12-22: the laptop refused a bigger pack): nothing of ours is there, it counts as zeros. */
	if (!blk(BUF, 0x9000, 1, 0)) { error("Error de lectura: no se ha cambiado nada"); return 0; }
	u32 tail = KEY_LBA; { u32 t = *(const u32 *)(BUF + 8); if (*(const u64 *)BUF == *(const u64 *)"SYSAIPK1" && t && t <= (KEY_LBA - 0x9000) * 512u) tail = 0x9000 + (t + 511) / 512; }
	/* Every block must be the old one or already the new one: otherwise this HP has another version. */
	for (u32 i = 0; i < count; i++) {
		u32 b = tab[i * 3]; if ((u64)(b + 1) * PART_SECTORS > KEY_LBA) { error("Bloque fuera del sistema: no se ha cambiado nada"); return 0; }
		if (!blk(BUF, (u64)b * PART_SECTORS, PART_SECTORS, 0)) { error("Error de lectura: no se ha cambiado nada"); return 0; }
		for (u32 k = 0; k < PART_SECTORS; k++) if (b * PART_SECTORS + k >= tail) zero(BUF + k * 512, 512);
		u32 c = csum(BUF); if (c != tab[i * 3 + 1] && c != tab[i * 3 + 2]) { error("El HP no tiene la version esperada: no se ha cambiado nada"); return 0; }
		if (csum(data + (u64)i * PART_BYTES) != tab[i * 3 + 2]) { error("Actualizacion danada"); return 0; }
	}
	sys_write = 1; int ok = 1;
	for (u32 i = 0; i < count && ok; i++) {
		u64 lba = (u64)tab[i * 3] * PART_SECTORS; const u8 *p = data + (u64)i * PART_BYTES;
		move(BUF, p, PART_BYTES);
		if (!blk(BUF, lba, PART_SECTORS, 1) || !blk(BUF, lba, PART_SECTORS, 0)) ok = 0;
		else for (u32 k = 0; k < PART_BYTES; k++) if (BUF[k] != p[k]) { ok = 0; break; }
	}
	sys_write = 0;
	if (!ok) { error("ERROR grabando el sistema: hace falta el USB"); return 0; }
	return 1;
}

/* One user at a time: CMD, BUF and the port are shared, and two cores issuing commands at once sent
 * transfers to the other's memory. */
/* The holder may be under us on this same core: the console (F1) runs over whatever was interrupted, and waiting
 * for it froze the HP (2026-11-21). Then nothing waits: the call fails with "Disco ocupado". Other cores wait. */
static volatile u32 lk;   /* 0 free, else the holding core's APIC id + 1 */
static u32 core_id(void) { u32 a, b, c, d; __asm__ volatile("cpuid" : "=a"(a), "=b"(b), "=c"(c), "=d"(d) : "a"(1), "c"(0)); return (b >> 24) + 1; }
static int lock(void) {
	u32 me = core_id(), waits = 0;
	for (;;) {
		u32 free_ = 0;
		if (__atomic_compare_exchange_n(&lk, &free_, me, 0, __ATOMIC_ACQUIRE, __ATOMIC_RELAXED)) return 1;
		if (free_ == me) {               /* another task on this core: let it finish (2 s at most) */
			if (!KAPI_HAS(K, ceder) || ++waits > 2000) { error("Disco ocupado"); return 0; }
			K->ceder(); continue;
		}
		__asm__ volatile("pause");
	}
}
static u32 ceded;
static void unlock(void) { __atomic_store_n(&lk, 0u, __ATOMIC_RELEASE); }
static int lock_(void) { if (!lock()) return 0; if (ceded) { unlock(); error("Disco en uso por el instalador"); return 0; } return 1; }
static int l_abrir(void) { if (!lock_()) return 0; int r = d_abrir(); unlock(); return r; }
static void l_cerrar(void) { if (!lock()) return; if (!ceded) d_cerrar(); else if (opened) opened--; unlock(); }
static void l_soltar(int on) {
	if (!lock()) return;
	if (on && !ceded) { ceded = 1; if (opened) disk_close(); NV.on = 0; }
	else if (!on && ceded) { ceded = 0; next_ext = 0; if (opened && (!disk_open() || !dir_load())) opened = 0; }
	unlock();
}
/* If the disk is busy under us on this core (the console over a task), the names are read without the index. */
static u32 l_buscar(const char *name) {
	if (lock()) { u32 r = cap && !ceded ? dir_find(name) : DISCO_NADA; unlock(); return r; }
	for (u32 i = 0; i < S.total; i++) if (S.dir[i].used && same(S.dir[i].name, name)) return i;
	return DISCO_NADA;
}
static u64 l_libre(void) { if (!lock_()) return 0; u64 r = cap ? free_sectors() : 0; unlock(); return r; }
static int l_leer(u64 lba, void *data, u32 count) { if (!lock_()) return 0; int r = d_leer(lba, data, count); unlock(); return r; }
static int l_escribir(const char *name, const u8 *data, u64 bytes) { if (!lock_()) return 0; int r = d_escribir(name, data, bytes); unlock(); return r; }
static u64 l_reservar(u64 bytes) { if (!lock_()) return 0; u64 r = d_reservar(bytes); unlock(); return r; }
static int l_escribir_lba(u64 lba, const void *data, u32 count) { if (!lock_()) return 0; int r = d_escribir_lba(lba, data, count); unlock(); return r; }
static int l_anotar(const char *name, u64 lba, u64 bytes) { if (!lock_()) return 0; int r = d_anotar(name, lba, bytes); unlock(); return r; }
static int l_borrar(const char *name) { if (!lock_()) return 0; int r = d_borrar(name); unlock(); return r; }
static int l_aplicar(const u8 *pkg, u64 bytes) { if (!lock_()) return 0; int r = d_aplicar(pkg, bytes); unlock(); return r; }

u64 mod_main(const struct Kapi *k, const char *args) {
	(void)args;
	K = k;
	if (!KAPI_HAS(k, keep)) { k->print("DISCO necesita una tabla de enlaces mas nueva.\n"); return 1; }
	if (k->find("disco")) return 0;
	CMD = k->alloc(1); BUF = k->alloc(BUF_BYTES / 4096); 
	if (!CMD || !BUF || (u64)CMD >= 0x100000000ull || (u64)BUF + BUF_BYTES > 0x100000000ull) {
		k->print("DISCO: sin memoria por debajo de 4 GiB.\n"); return 1;
	}
	S.magic = DISCO_MAGIC; S.version = 4; S.buscar = l_buscar; S.libre = l_libre; S.soltar = l_soltar; S.aplicar = l_aplicar; S.abrir = l_abrir; S.cerrar = l_cerrar; S.leer = l_leer; S.escribir = l_escribir; S.borrar = l_borrar; S.reservar = l_reservar; S.escribir_lba = l_escribir_lba; S.anotar = l_anotar;
	k->publish("disco", (u64)&S);
	k->keep();
	return 0;
}
