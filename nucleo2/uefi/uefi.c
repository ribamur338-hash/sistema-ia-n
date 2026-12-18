/* Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
 * Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
 * Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
 * Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE. */
/* Sistema IA Ñ: UEFI start (BOOTX64.EFI), 2026-12-18 (user: "empieza a preparar el asalto a otros pcs").
 * The same work as boot/stage2.S for a PC without a classic BIOS, and the same hand-over, so the kernel and the
 * modules do not change: memory map (E820 format) at 0x5000, boot info at 0x6000, 8x16 font at 0xB000, kernel at
 * 1 MiB, module pack at 16 MiB, long mode, RDI = 0x6000. Kernel and pack are read from the raw sectors of the disk
 * this file started from (LBA 2048 and 0x9000), so the update by parts keeps working.
 * What the BIOS left in low memory and modules look for is put there too: the ACPI pointer (BDA 0x40E -> 0x90000).
 * Everything is loaded high first; low memory is written only after ExitBootServices. Failures say why and stop. */
typedef unsigned char u8; typedef unsigned short u16; typedef unsigned int u32; typedef unsigned long long u64;
typedef u64 Status;
#define API __attribute__((ms_abi))
#define ERR(s) ((s) >> 63)
#define BUFFER_TOO_SMALL 0x8000000000000005ull
typedef struct { u32 a; u16 b, c; u8 d[8]; } Guid;
struct Hdr { u64 sig; u32 rev, size, crc, res; };
struct TextOut { void *reset; Status (API *print)(struct TextOut *, const u16 *); };
struct MemDesc { u32 type, pad; u64 phys, virt, pages, attr; };
struct Boot { struct Hdr h; void *raise, *restore;
	Status (API *alloc_pages)(u32 how, u32 type, u64 pages, u64 *addr); void *free_pages;
	Status (API *memory_map)(u64 *size, void *map, u64 *key, u64 *dsize, u32 *dver);
	Status (API *alloc_pool)(u32 type, u64 size, void **p); void *free_pool;
	void *ev[6]; void *inst[3];
	Status (API *handle_protocol)(void *handle, const Guid *, void **iface); void *res, *regnotify;
	Status (API *locate_handle)(u32 how, const Guid *, void *key, u64 *size, void **handles);
	void *locdev, *instcfg, *load, *start, *exit, *unload;
	Status (API *exit_boot)(void *image, u64 key);
	void *count; Status (API *stall)(u64 us); void *watchdog; };
struct Config { Guid id; void *table; };
struct System { struct Hdr h; u16 *vendor; u32 vrev; void *cinh, *cin, *couth; struct TextOut *out; void *eh; struct TextOut *err;
	void *rt; struct Boot *bs; u64 ncfg; struct Config *cfg; };
struct Loaded { u32 rev; void *parent; struct System *st; void *device, *path, *res; u32 osize; void *opt; void *base; u64 size; };
struct Media { u32 id; u8 removable, present, logical, ro, wc; u32 bsize, align; u64 last; };
struct Block { u64 rev; struct Media *m; void *reset; Status (API *read)(struct Block *, u32 id, u64 lba, u64 bytes, void *to); };
struct ModeInfo { u32 ver, w, h, fmt, rm, gm, bm, xm, scan; };
struct GopMode { u32 max, mode; struct ModeInfo *info; u64 isize, fb, fbsize; };
struct Gop { Status (API *query)(struct Gop *, u32, u64 *, struct ModeInfo **); Status (API *set)(struct Gop *, u32); void *blt; struct GopMode *m; };
struct Edid { u32 size; u8 *data; };

static const Guid G_LOADED = {0x5b1b31a1, 0x9562, 0x11d2, {0x8e,0x3f,0,0xa0,0xc9,0x69,0x72,0x3b}};
static const Guid G_BLOCK = {0x964e5b21, 0x6459, 0x11d2, {0x8e,0x39,0,0xa0,0xc9,0x69,0x72,0x3b}};
static const Guid G_PATH = {0x09576e91, 0x6d3f, 0x11d2, {0x8e,0x39,0,0xa0,0xc9,0x69,0x72,0x3b}};
static const Guid G_GOP = {0x9042a9de, 0x23dc, 0x4a38, {0x96,0xfb,0x7a,0xde,0xd0,0x80,0x51,0x6a}};
static const Guid G_EDID = {0xbd8c1056, 0x9f36, 0x44ec, {0x92,0xa8,0xa6,0x33,0x7f,0x81,0x79,0x86}};
static const Guid G_ACPI2 = {0x8868e871, 0xe4f1, 0x11d3, {0xbc,0x22,0,0x80,0xc7,0x3c,0x88,0x81}};
static const Guid G_ACPI1 = {0xeb9d2d30, 0x2d88, 0x11d3, {0x9a,0x16,0,0x90,0x27,0x3f,0xc1,0x4d}};

#define KERNEL_AT (2048ull * 512)
#define PACK_AT (0x9000ull * 512)
#define PACK_MAX (28671ull * 512)
#define KERNEL_PA 0x100000ull
#define PACK_PA 0x1000000ull
#define LOW_TOP 0x2000000ull      /* 0..32 MiB are the kernel's */
#define GIB (1ull << 30)
#define ACPI_PA 0x90000ull          /* where a BIOS leaves its EBDA: SALIR.MOD looks from 0x80000 to 0x9FFFF */

extern const u8 font8x16[4096];
static struct System *ST; static struct Boot *BS;
struct System **volatile uefi_reloc = &ST;   /* one address to relocate: some firmware refuses a file without any */

void *memcpy(void *d, const void *s, u64 n) { void *r = d; __asm__ volatile("rep movsb" : "+D"(d), "+S"(s), "+c"(n) :: "memory"); return r; }
void *memset(void *d, int v, u64 n) { void *r = d; __asm__ volatile("rep stosb" : "+D"(d), "+c"(n) : "a"(v) : "memory"); return r; }
static int same(const void *a, const void *b, u64 n) { const u8 *x = a, *y = b; while (n--) if (*x++ != *y++) return 0; return 1; }
static void say(const char *s) { u16 b[200]; u32 k = 0; for (; *s && k < 197; s++) { if (*s == '\n') b[k++] = '\r'; b[k++] = (u8)*s; } b[k] = 0; ST->out->print(ST->out, b); }
static void hex(u64 v) { char b[19]; int k = 18; b[k] = 0; do { b[--k] = "0123456789abcdef"[v & 15]; v >>= 4; } while (v); b[--k] = 'x'; b[--k] = '0'; say(b + k); }
static void dec(u64 v) { char b[21]; int k = 20; b[k] = 0; do { b[--k] = (char)('0' + v % 10); v /= 10; } while (v); say(b + k); }
__attribute__((noreturn)) static void die(const char *s) { say("\nERROR: "); say(s); say("\n"); for (;;) BS->stall(1000000); }
static void *pages(u64 bytes) {
	u64 a = 0, n = (bytes + 4095) >> 12;
	if (ERR(BS->alloc_pages(0, 2, n, &a))) die("no hay memoria para cargar el sistema");
	if (a < LOW_TOP) {       /* in the kernel's place: ask for it just above */
		for (a = LOW_TOP; a < 4 * GIB && ERR(BS->alloc_pages(2, 2, n, &a)); a += 0x200000) ;
		if (a >= 4 * GIB) die("no hay memoria libre por encima de 32 MiB");
	}
	return (void *)a;
}

/* ---------------------------------------------------------------- disk */
static u64 path_len(const u8 *p) { u64 n = 0; while (p[n] != 0x7f) { u32 l = p[n + 2] | p[n + 3] << 8; if (l < 4 || n > 4096) break; n += l; } return n; }
static int read_at(struct Block *b, u64 at, u64 bytes, void *to) {
	u64 bs = b->m->bsize; if (!bs || at % bs) return 0;
	bytes = (bytes + bs - 1) / bs * bs;
	for (u64 done = 0; done < bytes;) {
		u64 n = bytes - done; if (n > 0x100000) n = 0x100000;
		if (ERR(b->read(b, b->m->id, (at + done) / bs, n, (u8 *)to + done))) return 0;
		done += n;
	}
	return 1;
}
/* The whole disk that has the kernel: the one this file was started from first, then any other. */
static struct Block *find_disk(void *from, u8 *buf) {
	static void *h[512]; u64 size = sizeof(h); u8 *mine = 0; u64 ml = 0;
	if (ERR(BS->locate_handle(2, &G_BLOCK, 0, &size, h))) return 0;
	if (!ERR(BS->handle_protocol(from, &G_PATH, (void **)&mine)) && mine) ml = path_len(mine);
	for (int pass = 0; pass < 2; pass++) for (u64 i = 0; i < size / 8; i++) {
		struct Block *b; u8 *p = 0;
		if (ERR(BS->handle_protocol(h[i], &G_BLOCK, (void **)&b)) || !b->m->present || b->m->logical) continue;
		int boot = 0;
		if (ml && !ERR(BS->handle_protocol(h[i], &G_PATH, (void **)&p)) && p) { u64 l = path_len(p); boot = l <= ml && same(p, mine, l); }
		if (boot == pass) continue;
		if (read_at(b, KERNEL_AT, 4096, buf) && same(buf, "SAIKRN2", 8)) return b;
	}
	return 0;
}

/* ---------------------------------------------------------------- screen */
static struct { u64 fb; u32 pitch, w, h; } SCR;
static int good(const struct ModeInfo *m) { return m->w <= 1920 && m->w >= 800 && m->h >= 600 && (m->fmt == 1 || (m->fmt == 2 && m->rm == 0xff0000 && m->gm == 0xff00 && m->bm == 0xff)); }
static void screen(void) {
	void *h[32]; u64 size = sizeof(h); struct Gop *g = 0;
	if (ERR(BS->locate_handle(2, &G_GOP, 0, &size, h))) die("el equipo no da una pantalla grafica (GOP)");
	for (u64 i = 0; i < size / 8 && !g; i++) if (ERR(BS->handle_protocol(h[i], &G_GOP, (void **)&g)) || !g->m || !g->m->fb) g = 0;
	if (!g) die("la pantalla no tiene memoria lineal");
	u32 ew = 0, eh = 0; struct Edid *e;
	for (u64 i = 0; i < size / 8; i++) if (!ERR(BS->handle_protocol(h[i], &G_EDID, (void **)&e)) && e->size >= 128 && e->data) {
		ew = e->data[56] | (u32)(e->data[58] >> 4) << 8; eh = e->data[59] | (u32)(e->data[61] >> 4) << 8; break; }
	/* The monitor's own resolution, the one the firmware chose, then the list of the second stage. */
	static const u16 list[][2] = {{1920,1080},{1280,800},{1280,1024},{1366,768},{1280,720},{1024,768},{800,600}};
	u32 best = ~0u, rank = 99, now = g->m->mode;
	for (u32 i = 0; i < g->m->max; i++) {
		struct ModeInfo *m; u64 ms; if (ERR(g->query(g, i, &ms, &m)) || !good(m)) continue;
		u32 r = 50; if (ew && m->w == ew && m->h == eh) r = 0; else if (i == now && m->w >= 1024) r = 1;
		else for (u32 k = 0; k < 7; k++) if (m->w == list[k][0] && m->h == list[k][1]) { r = 2 + k; break; }
		if (r < rank) { rank = r; best = i; }
	}
	if (best == ~0u) die("ningun modo de pantalla de 32 bits de 800 a 1920 puntos de ancho");
	if (best != now && ERR(g->set(g, best)) && !good(g->m->info)) die("la pantalla no acepta el modo elegido");
	SCR.fb = g->m->fb; SCR.w = g->m->info->w; SCR.h = g->m->info->h; SCR.pitch = g->m->info->scan * 4;
}

/* ---------------------------------------------------------------- ACPI: an RSDP and a 32-bit RSDT in low memory */
static u8 acpi[0x1000]; static u32 acpi_len;
static u8 sum(const u8 *p, u32 n) { u8 s = 0; while (n--) s = (u8)(s + *p++); return s; }
static void acpi_tables(void) {
	u8 *r = 0;
	for (u64 i = 0; i < ST->ncfg; i++) if (same(&ST->cfg[i].id, &G_ACPI2, 16)) r = ST->cfg[i].table;
	for (u64 i = 0; i < ST->ncfg && !r; i++) if (same(&ST->cfg[i].id, &G_ACPI1, 16)) r = ST->cfg[i].table;
	if (!r || !same(r, "RSD PTR ", 8)) return;
	memcpy(acpi, r, r[15] >= 2 ? 36 : 20); acpi_len = 36;
	if (!*(u32 *)(r + 16) && r[15] >= 2 && *(u64 *)(r + 24)) {     /* only the 64-bit table: a 32-bit one is made */
		u8 *x = (u8 *)*(u64 *)(r + 24), *t = acpi + 64; u32 n = (*(u32 *)(x + 4) - 36) / 8, k = 0;
		memcpy(t, x, 36); memcpy(t, "RSDT", 4);
		for (u32 i = 0; i < n && k < 900; i++) { u64 a; memcpy(&a, x + 36 + 8 * i, 8); if (a < 4 * GIB) { u32 a32 = (u32)a; memcpy(t + 36 + 4 * k++, &a32, 4); } }
		*(u32 *)(t + 4) = 36 + 4 * k; t[9] = 0; t[9] = (u8)-sum(t, 36 + 4 * k);
		*(u32 *)(acpi + 16) = (u32)ACPI_PA + 64; acpi_len = 64 + 36 + 4 * k;
	}
	acpi[8] = 0; acpi[8] = (u8)-sum(acpi, 20);
	if (acpi[15] >= 2) { acpi[32] = 0; acpi[32] = (u8)-sum(acpi, 36); }
}

/* ---------------------------------------------------------------- memory map */
struct E820 { u64 base, len; u32 type, attr; };
static struct { u32 magic; u16 n, ver; u64 pad; struct E820 e[128]; } MAP;
static u32 kind(u32 t) { return (t >= 1 && t <= 4) || t == 7 ? 1 : t == 9 ? 3 : t == 10 ? 4 : t == 8 ? 5 : 2; }
static void map_add(u64 b, u64 l, u32 t) {
	for (u32 i = 0; i < MAP.n; i++) { struct E820 *e = &MAP.e[i]; if (e->type != t) continue;
		if (e->base + e->len == b) { e->len += l; for (u32 j = 0; j < MAP.n; j++) if (j != i && MAP.e[j].type == t && MAP.e[j].base == e->base + e->len) { e->len += MAP.e[j].len; MAP.e[j] = MAP.e[--MAP.n]; break; } return; }
		if (b + l == e->base) { e->base = b; e->len += l; return; } }
	if (MAP.n < 128) MAP.e[MAP.n++] = (struct E820){b, l, t, 1};
}
static void map_make(const u8 *m, u64 size, u64 ds) {
	MAP.magic = 0x30323845; MAP.ver = 1; MAP.n = 0;
	for (int pass = 0; pass < 2; pass++) for (u64 o = 0; o + ds <= size; o += ds) {   /* the usable RAM first */
		const struct MemDesc *d = (const void *)(m + o); u32 k = kind(d->type); if ((k == 1) != !pass) continue;
		u64 b = d->phys, e = b + (d->pages << 12);
		if (k == 1 && e > ACPI_PA && b < 0xA0000) { if (b >= ACPI_PA) continue; e = ACPI_PA; }   /* the ACPI copy is not free RAM */
		map_add(b, e - b, k); }
	for (u32 i = 1; i < MAP.n; i++) for (u32 j = i; j && MAP.e[j].base < MAP.e[j - 1].base; j--) { struct E820 t = MAP.e[j]; MAP.e[j] = MAP.e[j - 1]; MAP.e[j - 1] = t; }
}
/* Is this stretch RAM the firmware no longer needs once it has left? NVS only serves sleep and the firmware's AML. */
static u64 taken(const u8 *m, u64 size, u64 ds, u64 from, u64 to, u32 *type) {
	for (u64 o = 0; o + ds <= size; o += ds) { const struct MemDesc *d = (const void *)(m + o); u32 k = kind(d->type);
		if (k != 1 && d->type != 10 && d->type != 5 && d->type != 6 && d->phys < to && d->phys + (d->pages << 12) > from) { *type = d->type; return d->phys ? d->phys : 1; } }
	return 0;
}

/* ---------------------------------------------------------------- leaving */
static inline u64 msr(u32 r) { u32 a, d; __asm__ volatile("rdmsr" : "=a"(a), "=d"(d) : "c"(r)); return a | (u64)d << 32; }
static inline void wmsr(u32 r, u64 v) { __asm__ volatile("wrmsr" :: "c"(r), "a"((u32)v), "d"((u32)(v >> 32))); }
static inline void outb(u16 p, u8 v) { __asm__ volatile("outb %0,%1" :: "a"(v), "Nd"(p)); }
static void lapic(u32 reg, u32 v) { u64 b = msr(0x1b); if (b & 0x400) wmsr(0x800 + (reg >> 4), v); else *(volatile u32 *)((b & 0xffffff000ull) + reg) = v; }
static struct { u64 kernel, klen, pack, plen, tables; } GO;
static u8 stack[16384] __attribute__((aligned(16)));

__attribute__((noreturn, used)) static void leave(void) {
	outb(0x21, 0xff); outb(0xa1, 0xff);
	memset((void *)0x6000, 0, 512);
	memcpy((void *)0x5000, &MAP, 16 + 24ull * MAP.n);
	memcpy((void *)0xB000, font8x16, 4096);
	if (acpi_len) { memset((void *)ACPI_PA, 0, 0x1000); memcpy((void *)ACPI_PA, acpi, acpi_len); *(volatile u16 *)0x40e = ACPI_PA >> 4; }
	memcpy((void *)KERNEL_PA, (void *)GO.kernel, GO.klen);
	if (GO.plen) memcpy((void *)PACK_PA, (void *)GO.pack, GO.plen);
	volatile u8 *b = (void *)0x6000;
	*(volatile u32 *)b = 0x32494153; *(volatile u32 *)(b + 4) = 0x80;
	*(volatile u64 *)(b + 8) = SCR.fb; *(volatile u32 *)(b + 16) = SCR.pitch; *(volatile u32 *)(b + 20) = SCR.w; *(volatile u32 *)(b + 24) = SCR.h; *(volatile u32 *)(b + 28) = 32;
	*(volatile u64 *)(b + 56) = GO.plen ? PACK_PA : 0; *(volatile u64 *)(b + 64) = GO.plen;
	/* The firmware ran its clock on the local APIC; the kernel uses the classic 8259 through LINT0. */
	lapic(0x320, 0x10000); lapic(0xf0, 0x1ff); lapic(0x350, 0x700); for (int i = 0; i < 8; i++) lapic(0xb0, 0);
	((void (__attribute__((sysv_abi, noreturn)) *)(u64))(KERNEL_PA + *(u32 *)(KERNEL_PA + 12)))(0x6000);
}

Status API efi_main(void *image, struct System *st) {
	ST = st; BS = st->bs; struct Loaded *li;
	say("Sistema IA N: arranque UEFI\n");
	if (ERR(BS->handle_protocol(image, &G_LOADED, (void **)&li))) die("el firmware no dice de que disco arranca");
	u64 cr4; __asm__("mov %%cr4,%0" : "=r"(cr4)); if (cr4 & 0x1000) die("el firmware usa tablas de 5 niveles; aun no se admite");

	u8 *head = pages(4096 * 16); struct Block *d = find_disk(li->device, head);
	if (!d) die("no encuentro el nucleo en ningun disco");
	GO.klen = *(u32 *)(head + 8); if (GO.klen > 0x100000 || GO.klen < 4096) die("nucleo no valido en el disco");
	GO.kernel = (u64)pages(GO.klen + 4096); if (!read_at(d, KERNEL_AT, GO.klen, (void *)GO.kernel)) die("error al leer el nucleo");
	if (!read_at(d, PACK_AT, 4096, head)) die("error al leer el paquete");
	if (same(head, "SYSAIPK1", 8) && *(u32 *)(head + 8) <= PACK_MAX) {
		GO.plen = *(u32 *)(head + 8); GO.pack = (u64)pages(GO.plen + 4096); if (!read_at(d, PACK_AT, GO.plen, (void *)GO.pack)) die("error al leer los modulos"); }
	say("Nucleo "); dec(GO.klen); say(" bytes, modulos "); dec(GO.plen); say(" bytes\n");
	acpi_tables(); screen();
	say("Pantalla "); dec(SCR.w); say("x"); dec(SCR.h); say(" en "); hex(SCR.fb); say("\n");

	static u8 mm[131072] __attribute__((aligned(16))); u64 size = sizeof(mm), key, ds; u32 dv, type = 0;
	if (ERR(BS->memory_map(&size, mm, &key, &ds, &dv))) die("no puedo leer el mapa de memoria");
	u64 ram = 0; for (u64 o = 0; o + ds <= size; o += ds) { struct MemDesc *m = (void *)(mm + o); u64 e = m->phys + (m->pages << 12); if (kind(m->type) == 1 && e > ram) ram = e; }
	u64 bad = taken(mm, size, ds, 0x5000, 0xC000, &type); if (!bad) bad = taken(mm, size, ds, KERNEL_PA, PACK_PA + GO.plen, &type);
	if (bad) { say("Zona ocupada en "); hex(bad); say(" tipo "); dec(type); die("el firmware se queda memoria que necesita el nucleo"); }
	if (taken(mm, size, ds, ACPI_PA, ACPI_PA + 4096, &type)) acpi_len = 0;
	/* The kernel maps 4 GiB, or up to the end of the RAM, 64 GiB at most; a screen above that, it moves by itself. */
	u64 reach = (ram + GIB - 1) / GIB * GIB; if (reach < 4 * GIB) reach = 4 * GIB; if (reach > 64 * GIB) reach = 64 * GIB;
	/* Own tables, all writable and executable, for everything touched from here on. */
	u64 top = (u64)li->base + li->size; if ((u64)li->base < LOW_TOP) die("el firmware ha puesto el arranque en el sitio del nucleo");
	if (GO.kernel + GO.klen > top) top = GO.kernel + GO.klen;
	if (GO.pack + GO.plen > top) top = GO.pack + GO.plen;
	if (top < reach) top = reach;
	u64 gib = (top + GIB - 1) / GIB; if (gib > 512) die("demasiada memoria para el arranque");
	u64 *t = pages((gib + 2) * 4096); memset(t, 0, (gib + 2) * 4096); GO.tables = (u64)t;
	t[0] = (u64)(t + 512) | 3; for (u64 g = 0; g < gib; g++) { t[512 + g] = (u64)(t + 1024 + 512 * g) | 3; for (u64 i = 0; i < 512; i++) t[1024 + 512 * g + i] = (g * 512 + i) << 21 | 0x83; }

	if (SCR.fb + (u64)SCR.pitch * SCR.h > gib * GIB) {          /* until then, the screen's own tables here */
		u64 *x = pages(3 * 4096), g = SCR.fb >> 30; memset(x, 0, 3 * 4096);
		if (SCR.fb >> 47 || (SCR.fb + (u64)SCR.pitch * SCR.h - 1) >> 30 != g) die("la pantalla esta en una direccion que no se admite");
		u64 *pdpt = (g >> 9) ? x : t + 512; if (g >> 9) t[g >> 9] = (u64)x | 3;
		pdpt[g & 511] = (u64)(x + 512) | 3; for (u64 i = 0; i < 512; i++) x[512 + i] = (g << 30) | i << 21 | 0x9b;
	}
	for (int i = 0;; i++) { size = sizeof(mm); if (ERR(BS->memory_map(&size, mm, &key, &ds, &dv))) die("mapa de memoria");
		if (!ERR(BS->exit_boot(image, key))) break; if (i == 8) die("el firmware no suelta el equipo"); }
	__asm__ volatile("cli"); map_make(mm, size, ds);
	cr4 &= ~(0x800000ull | 0x20000ull | 0x80ull);       /* CET, PCID, global pages */
	__asm__ volatile("mov %0,%%cr4\n mov %1,%%cr3\n mov %2,%%rsp\n xor %%ebp,%%ebp\n call leave" :: "r"(cr4), "r"(GO.tables), "r"(stack + sizeof(stack)) : "memory");
	__builtin_unreachable();
}
