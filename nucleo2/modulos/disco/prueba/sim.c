/* Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
 * Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
 * Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
 * Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE. */
#include <stdio.h>
#include <stdlib.h>
u64 NSEC = 65536 + 2048 + 1500000;
static u8 *DK; static long cut = -1, writes;       /* cut: writes left before the power goes */
static int sim(void *d, u64 l, u32 c, u32 w) {
	if (l + c > NSEC) { printf("fuera del disco\n"); exit(1); }
	if (w) { writes++; if (cut >= 0) { if (!cut) return 0; cut--; } memcpy(DK + l * 512, d, c * 512ull); } else memcpy(d, DK + l * 512, c * 512ull);
	return 1;
}
static void *al(u64 p) { void *b = _aligned_malloc(p * 4096, 4096); memset(b, 0, p * 4096); return b; }
static void fr(void *p, u64 n) { memset(p, 0xEE, n * 4096); _aligned_free(p); }
static void pr(const char *s) { printf("%s", s); }
static u64 fnd(const char *n) { return 0; }
static void pub(const char *n, u64 v) {}
static void nop(void) {}
#define NM 60000
static struct { int on; u32 tag, sec; } m[NM]; static int live;
static void nm(char *o, int i) { sprintf(o, "Carpeta %d/archivo_%d.txt", i % 37, i); }
static u8 big[64 * 512 + 512], rb[64 * 512 + 512];
static void fill_(u32 tag, u32 bytes) { for (u32 i = 0; i < bytes; i++) big[i] = (u8)(tag * 31 + i * 7 + (i >> 8)); }
static int fail(const char *t, int i) { printf("MAL: %s (%d) %s\n", t, i, S.error); exit(1); }
static void put(int i) {
	char n[96]; nm(n, i); u32 tag = rand(), by = 1 + rand() % (i % 50 ? 900 : 30000); fill_(tag, by);
	if (!S.escribir(n, big, by)) fail("escribir", i); if (!m[i].on) live++; m[i].on = 1; m[i].tag = tag; m[i].sec = by;
}
static void check_one(int i) {
	char n[96]; nm(n, i); u32 k = S.buscar(n);
	if (!m[i].on) { if (k != DISCO_NADA) fail("existe y no debe", i); return; }
	if (k == DISCO_NADA) fail("falta", i); if (S.dir[k].bytes != m[i].sec) fail("tamano", i);
	if (!S.leer(S.dir[k].lba, rb, (m[i].sec + 511) / 512)) fail("leer", i); fill_(m[i].tag, m[i].sec); if (memcmp(rb, big, m[i].sec)) fail("contenido", i);
}
static int cmpx(const void *a, const void *b) { u64 x = ((struct Ext *)a)->a, y = ((struct Ext *)b)->a; return x < y ? -1 : x > y; }
static void check_all(const char *t) {
	for (int i = 0; i < NM; i++) check_one(i);
	struct Ext *v = malloc((S.total + 8) * 16); u64 n = 0; int used = 0; u64 sum = 0;
	for (u32 i = 0; i < S.total; i++) if (S.dir[i].used) { used++; v[n].a = S.dir[i].lba; v[n++].e = end_of(&S.dir[i]); }
	if (used != live) fail("numero de archivos", used);
	if (dir_lba != DIR_LBA) { v[n].a = dir_lba; v[n++].e = dir_lba + S.total / 4; }
	qsort(v, n, 16, cmpx); for (u64 i = 0; i < n; i++) { sum += v[i].e - v[i].a; if (v[i].a < FILES_LBA || (i && v[i].a < v[i - 1].e)) fail("se pisan", (int)i); }
	u64 want = NSEC - FILES_LBA - sum; for (u32 i = 0; i < npend; i++) want -= pend[i].e - pend[i].a;
	if (S.libre() != want) fail("libre", (int)(S.libre() - want)); free(v);
	printf("bien: %-38s %6d archivos, indice de %u\n", t, live, S.total);
}
/* As after turning the PC on: nothing in memory. */
static void restart(void) { opened = 0; DIR = 0; HEAD = NEXT = 0; EXT = 0; cap = 0; nold = 0; npend = 0; next_ext = 0; dir_lba = dir_gen = 0; S.total = 0; S.dir = 0; cut = -1; if (!S.abrir()) fail("abrir", 0); }
int main(void) {
	DK = calloc(NSEC, 512); u64 sup[3] = {MAGIC, NSEC, 1}; memcpy(DK + DATA_LBA * 512, sup, 24);
	static struct Kapi k; memset(&k, 0, sizeof k); k.version = 1; k.count = 200; k.alloc = al; k.free = fr; k.print = pr; k.find = fnd; k.publish = (void *)pub; k.keep = (void *)nop; k.ceder = (void *)nop;
	if (mod_main(&k, "")) return 1; srand(7);
	if (!S.abrir()) fail("abrir", 0);
	if (S.total != 4096) fail("indice de siempre", 0);
	for (int i = 0; i < 4096; i++) put(i); check_all("lleno el indice de siempre");
	if (*(u64 *)(DK + DATA_LBA * 512) != MAGIC) fail("no deberia haber cambiado de formato", 0);
	restart(); check_all("formato antiguo, tras apagar");
	/* The power goes at every single write of the enlargement. */
	u8 *was = malloc(NSEC * 512); memcpy(was, DK, NSEC * 512); writes = 0; put(5000); long need = writes; m[5000].on = 0; live--;
	int old_ok = 0, new_ok = 0;
	for (long c = 0; c < need; c++) {
		memcpy(DK, was, NSEC * 512); restart(); cut = c; char n[96]; nm(n, 5000); fill_(1, 700); if (S.escribir(n, big, 700)) fail("escribio sin luz", (int)c);
		restart(); for (int i = 0; i < 4096; i += 13) check_one(i); if (S.buscar(n) != DISCO_NADA) fail("a medias", (int)c); if (S.total == 4096) old_ok++; else new_ok++;
	}
	printf("bien: %ld cortes de luz al ampliar (%d con el indice viejo, %d con el nuevo)\n", need, old_ok, new_ok);
	memcpy(DK, was, NSEC * 512); restart(); free(was);
	put(5000); check_all("ampliado una vez"); if (*(u64 *)(DK + DATA_LBA * 512) != MAGIC2) fail("formato nuevo", 0);
	/* Two users at once: a download half done while others write, and the directory grows. */
	u64 lba = S.reservar(3000 * 512); if (!lba) fail("reservar", 0); S.abrir(); fill_(99, 64 * 512);
	for (u32 s = 0; s < 3000; s += 60) { if (!S.escribir_lba(lba + s, big, 60)) fail("trozo", s); for (int q = 0; q < 200; q++) put(rand() % NM); fill_(99, 64 * 512); }
	for (u32 s = 0; s < 3000; s += 60) { S.leer(lba + s, rb, 60); if (memcmp(rb, big, 60 * 512)) fail("la descarga se ha pisado", s); }
	check_all("descarga a medias, el indice crece"); if (!S.anotar("descarga.bin", lba, 3000 * 512)) fail("anotar", 0); if (npend) fail("reserva sin soltar", npend);
	if (!S.borrar("descarga.bin")) fail("borrar", 0); S.cerrar();
	for (int q = 0; q < 60000; q++) { int i = rand() % NM; if (m[i].on && rand() % 3 == 0) { char n[96]; nm(n, i); if (!S.borrar(n)) fail("borrar", i); m[i].on = 0; live--; } else put(i); }
	check_all("60.000 operaciones al azar"); restart(); check_all("tras apagar"); S.cerrar(); if (!S.abrir()) fail("abrir", 1); check_all("cerrado y abierto");
	/* The end: the disk full is said, and nothing breaks. */
	int x = 0; static u8 mb[2048 * 512]; char n[96]; while (sprintf(n, "grande %d", x), S.escribir(n, mb, sizeof mb)) x++;
	printf("disco lleno tras %d MiB mas: \"%s\"\n", x, S.error); while (x--) { sprintf(n, "grande %d", x); if (!S.borrar(n)) fail("borrar grande", x); }
	check_all("tras llenar el disco"); printf("TODO BIEN\n"); return 0;
}
