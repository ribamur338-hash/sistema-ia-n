/* Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
 * Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
 * Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
 * Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE. */
/* PEN.MOD: files between the HP's data disk and a USB memory stick in FAT32 or exFAT (user, 2026-11-19: "habilitar
 * el usb para que Sistema IA Ñ pueda copiar desde el HP al USB"; it is seen and used in the explorer as "USB (D:)").
 * The stick through "usb.disco" (USB.MOD), the data disk through "disco" (DISCO.MOD). Only the stick's main folder.
 * Resident: publishes "pen" (include/pen.h) for the explorer. From the console:
 *   pen                    what the stick holds
 *   pen copiar NOMBRE      a file of the data disk to the stick ("IA/Registro/" copies every file under that)
 *   pen traer NOMBRE [HP]  a file of the stick to the data disk
 * Order of writing: data, then the FAT or bitmap, then the folder; at the end the stick's cache to flash. */
#include "../../include/kapi.h"
#include "../../include/disco.h"
#include "../../include/usbdisco.h"
#include "../../include/pen.h"
__attribute__((used)) const char mod_ayuda[] = "Memoria USB: pen | pen copiar NOMBRE | pen traer NOMBRE (en el explorador: USB (D:))";

void *memset(void *d, int c, unsigned long n) { u8 *p = d; while (n--) *p++ = (u8)c; return d; }
void *memcpy(void *d, const void *s, unsigned long n) { u8 *p = d; const u8 *q = s; while (n--) *p++ = *q++; return d; }

static const struct Kapi *K;
static struct Disco *D;
static struct UsbDisco *U;
static struct Pen P;
/* Messages: on the console only when typed there (the explorer draws the screen); the last "PEN: " one stays in
 * P.error for the explorer. */
static int LOUD;
static void say(const char *s) {
	if (LOUD) K->print(s);
	if (s[0] == 'P' && s[1] == 'E' && s[2] == 'N' && s[3] == ':' && s[4] == ' ') { P.error[0] = 0; s += 5; }
	u32 n = 0; while (P.error[n]) n++;
	for (; *s && n < sizeof(P.error) - 1; s++) if (*s != '\n') P.error[n++] = *s;
	P.error[n] = 0;
}
static void mib(u64 b) { if (!LOUD) return; K->print_dec(b >> 20); if (b < (10ull << 20)) { K->putc(','); K->print_dec((b * 10 >> 20) % 10); } K->print(" MiB"); }
static u32 rd16(const u8 *p) { return p[0] | (p[1] << 8); }
static u32 rd32(const u8 *p) { return p[0] | (p[1] << 8) | (p[2] << 16) | ((u32)p[3] << 24); }
static void wr16(u8 *p, u32 v) { p[0] = (u8)v; p[1] = (u8)(v >> 8); }
static void wr32(u8 *p, u32 v) { for (u32 i = 0; i < 4; i++) p[i] = (u8)(v >> (i * 8)); }
static u32 slen(const char *s) { u32 n = 0; while (s[n]) n++; return n; }
static int up(int c) { return c >= 'a' && c <= 'z' ? c - 32 : c; }
static int same_ci(const char *a, const char *b) { while (*a && *b) if (up((u8)*a++) != up((u8)*b++)) return 0; return !*a && !*b; }

/* ---- The FAT32 volume ---- */
static struct { u64 part, fat, data; u32 spc, nfats, fatsz, root, maxc, fsinfo, cursor; } V;
static u8 *SEC;        /* one sector (the FAT's cache), first page */
static u32 SEC_AT = ~0u, SEC_DIRTY;
static u8 *CL;         /* one cluster, up to 64 KiB */
static u8 *DIR;        /* the main folder, whole */
static u32 DIR_MAX = 1u << 20, DIRN;   /* bytes room; clusters in it */
static u32 DIRC[256];  /* its clusters, in order */

static u64 clba(u32 c) { return V.data + (u64)(c - 2) * V.spc; }
static int fat_flush(void) {
	if (!SEC_DIRTY) return 1;
	for (u32 i = 0; i < V.nfats; i++) if (!U->escribir(V.fat + (u64)i * V.fatsz + SEC_AT, SEC, 1)) return 0;
	SEC_DIRTY = 0; return 1;
}
static int fat_load(u32 s) { if (s == SEC_AT) return 1; if (!fat_flush()) return 0; if (!U->leer(V.fat + s, SEC, 1)) { SEC_AT = ~0u; return 0; } SEC_AT = s; return 1; }
static u32 fat_get(u32 c) { if (!fat_load(c / 128)) return 0x0fffffff; return rd32(SEC + (c % 128) * 4) & 0x0fffffff; }
static int fat_set(u32 c, u32 v) { if (!fat_load(c / 128)) return 0; u8 *p = SEC + (c % 128) * 4; wr32(p, (rd32(p) & 0xf0000000u) | (v & 0x0fffffff)); SEC_DIRTY = 1; return 1; }
/* A free cluster, marked as the end of a chain and linked after prev. 0: the stick is full or failed. */
static u32 fat_alloc(u32 prev) {
	for (u32 n = 0; n < V.maxc - 1; n++) {
		u32 c = V.cursor++; if (V.cursor > V.maxc) V.cursor = 2;
		if (fat_get(c) == 0) { if (!fat_set(c, 0x0fffffff) || (prev && !fat_set(prev, c))) return 0; return c; }
	}
	return 0;
}
static void fat_free(u32 c) { for (u32 n = 0; c >= 2 && c <= V.maxc && n < V.maxc; n++) { u32 next = fat_get(c); fat_set(c, 0); c = next; } }
/* Finds the volume: a FAT32 boot sector at sector 0, or the first FAT32 partition of the MBR. */
static int vol_open(void) {
	u8 *b = SEC; SEC_AT = ~0u; SEC_DIRTY = 0;
	if (!U->leer(0, b, 1)) { say("PEN: "); say(U->error); say("\n"); return 0; }
	u64 part = 0;
	if (b[510] != 0x55 || b[511] != 0xaa) { say("PEN: la memoria USB no tiene formato FAT32 ni exFAT (un USB de Sistema IA \245 no lo tiene)\n"); return 0; }
	int vbr = b[82] == 'F' && b[83] == 'A' && b[84] == 'T' && b[85] == '3' && b[86] == '2';
	if (!vbr) {
		u32 found = 0, other = 0;
		for (u32 i = 0; i < 4 && !found; i++) { const u8 *e = b + 0x1be + i * 16; u32 t = e[4];
			if (t == 0x0b || t == 0x0c) { part = rd32(e + 8); found = 1; } else if (t) other = t; }
		if (!found) {
			if (other == 0x07) say("PEN: la memoria USB est\240 en exFAT o NTFS. Formateala en FAT32 para usarla aqu\241.\n");
			else if (other == 0xee) say("PEN: la memoria USB usa tabla GPT; formateala en FAT32 con tabla MBR.\n");
			else say("PEN: la memoria USB no tiene formato FAT32 ni exFAT (un USB de Sistema IA \245 no lo tiene)\n");
			return 0;
		}
		if (!U->leer(part, b, 1)) { say("PEN: "); say(U->error); say("\n"); return 0; }
	}
	u32 bps = rd16(b + 11), spc = b[13], rsvd = rd16(b + 14), nfats = b[16], fatsz = rd32(b + 36), root = rd32(b + 44), tot = rd32(b + 32);
	if (b[3] == 'E' && b[4] == 'X' && b[5] == 'F') { say("PEN: la memoria USB est\240 en exFAT. Formateala en FAT32 para usarla aqu\241.\n"); return 0; }
	if (bps != 512 || !spc || spc > 128 || (spc & (spc - 1)) || !rsvd || !nfats || nfats > 2 || !fatsz || root < 2 || rd16(b + 22) != 0) { say("PEN: la memoria USB no tiene formato FAT32 ni exFAT (un USB de Sistema IA \245 no lo tiene)\n"); return 0; }
	V.part = part; V.fat = part + rsvd; V.data = V.fat + (u64)nfats * fatsz; V.spc = spc; V.nfats = nfats; V.fatsz = fatsz; V.root = root;
	V.fsinfo = rd16(b + 48); V.cursor = 2;
	u64 clusters = (tot - (rsvd + (u64)nfats * fatsz)) / spc, fit = (u64)fatsz * 128 - 2;
	V.maxc = (u32)((clusters < fit ? clusters : fit) + 1);
	if (V.data + (u64)(V.maxc - 1) * spc > U->sectores + spc) { say("PEN: el formato no cabe en la memoria USB.\n"); return 0; }
	return 1;
}
/* The free count in FSInfo is set to "unknown": Windows counts again. Done before the first change. */
static void fsinfo_unknown(void) {
	if (!V.fsinfo || V.fsinfo == 0xffff || !fat_flush()) return;
	u8 *b = CL;
	if (!U->leer(V.part + V.fsinfo, b, 1) || rd32(b) != 0x41615252u) return;
	wr32(b + 488, 0xffffffffu); wr32(b + 492, 0xffffffffu);
	U->escribir(V.part + V.fsinfo, b, 1);
}
static int dir_load(void) {
	DIRN = 0; u32 c = V.root, per = V.spc * 512;
	while (c >= 2 && c <= V.maxc) {
		if (DIRN == 256 || (DIRN + 1) * per > DIR_MAX) { say("PEN: la carpeta principal de la memoria es demasiado grande.\n"); return 0; }
		if (!U->leer(clba(c), DIR + DIRN * per, V.spc)) { say("PEN: "); say(U->error); say("\n"); return 0; }
		DIRC[DIRN++] = c; c = fat_get(c);
	}
	return DIRN > 0;
}
static int dir_save(void) {
	u32 per = V.spc * 512;
	for (u32 i = 0; i < DIRN; i++) if (!U->escribir(clba(DIRC[i]), DIR + i * per, V.spc)) { say("PEN: "); say(U->error); say("\n"); return 0; }
	return 1;
}
static u32 dir_entries(void) { return DIRN * V.spc * 16; }
static u8 lfn_sum(const u8 *n) { u8 s = 0; for (u32 i = 0; i < 11; i++) s = (u8)(((s & 1) << 7) + (s >> 1) + n[i]); return s; }
/* Walks the folder: for each file or folder, its name (long if it has one), first entry and short entry. */
struct Found { char name[256]; u32 first, at; };
static int dir_next(u32 *i, struct Found *f) {
	u32 n = dir_entries(); u8 sum = 0; int have = 0; u32 first = *i;
	for (; *i < n; (*i)++) {
		u8 *e = DIR + *i * 32;
		if (e[0] == 0) { *i = n; return 0; }
		if (e[0] == 0xe5) { have = 0; continue; }
		if (e[11] == 0x0f) {
			u32 ord = e[0] & 0x1f;
			if (e[0] & 0x40) { memset(f->name, 0, sizeof(f->name)); have = 1; sum = e[13]; first = *i; }
			if (!have || !ord || ord > 19 || e[13] != sum) { have = 0; continue; }
			static const u8 at[13] = {1, 3, 5, 7, 9, 14, 16, 18, 20, 22, 24, 28, 30};
			for (u32 j = 0; j < 13; j++) { u32 ch = rd16(e + at[j]), k = (ord - 1) * 13 + j; if (k < 255 && ch && ch != 0xffff) f->name[k] = ch < 128 ? (char)ch : '_'; }
			continue;
		}
		if (e[11] & 0x08) { have = 0; continue; }   /* the volume label */
		if (!have || lfn_sum(e) != sum) {
			u32 k = 0; first = *i;
			for (u32 j = 0; j < 8 && e[j] != ' '; j++) f->name[k++] = (char)e[j];
			if (e[8] != ' ') { f->name[k++] = '.'; for (u32 j = 8; j < 11 && e[j] != ' '; j++) f->name[k++] = (char)e[j]; }
			f->name[k] = 0;
		}
		f->first = first; f->at = *i; (*i)++; return 1;
	}
	return 0;
}
static int dir_find(const char *name, struct Found *f) { u32 i = 0; while (dir_next(&i, f)) if (same_ci(f->name, name)) return 1; return 0; }
static u32 ent_cluster(const u8 *e) { return rd16(e + 26) | (rd16(e + 20) << 16); }
static void list(void) {
	u32 i = 0, files = 0; struct Found f;
	while (dir_next(&i, &f)) {
		const u8 *e = DIR + f.at * 32;
		say("  "); say(f.name);
		if (e[11] & 0x10) say("  <carpeta>\n"); else { say("  "); K->print_dec(rd32(e + 28)); say(" bytes\n"); }
		files++;
	}
	if (!files) say("  (vac\241a)\n");
}
/* The short 8.3 name that goes with a long one: NOMBRE~N.EXT, not used yet in the folder. */
static void short_name(const char *name, u8 out[11]) {
	static const char ok[] = "$%'-_@~`!(){}^#&";
	u32 dot = slen(name); for (u32 i = 0; name[i]; i++) if (name[i] == '.') dot = i;
	u8 base[8], ext[3]; u32 nb = 0, ne = 0;
	for (u32 i = 0; i < dot && nb < 6; i++) { int c = up((u8)name[i]); if (c == ' ' || c == '.') continue; int good = (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9'); for (u32 j = 0; ok[j]; j++) if (c == ok[j]) good = 1; base[nb++] = good ? (u8)c : '_'; }
	if (!nb) base[nb++] = '_';
	for (u32 i = dot + 1; i < slen(name) && ne < 3 && dot < slen(name); i++) { int c = up((u8)name[i]); if (c == ' ') continue; int good = (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9'); ext[ne++] = good ? (u8)c : '_'; }
	for (u32 n = 1; n < 1000; n++) {
		char tail[5]; u32 t = 0; tail[t++] = '~'; if (n >= 100) tail[t++] = (char)('0' + n / 100); if (n >= 10) tail[t++] = (char)('0' + n / 10 % 10); tail[t++] = (char)('0' + n % 10);
		u32 keep = nb + t > 8 ? 8 - t : nb;
		memset(out, ' ', 11);
		for (u32 i = 0; i < keep; i++) out[i] = base[i];
		for (u32 i = 0; i < t; i++) out[keep + i] = (u8)tail[i];
		for (u32 i = 0; i < ne; i++) out[8 + i] = ext[i];
		int used = 0; u32 n2 = dir_entries();
		for (u32 i = 0; i < n2 && !used; i++) { const u8 *e = DIR + i * 32; if (e[0] == 0) break; if (e[0] != 0xe5 && e[11] != 0x0f) { used = 1; for (u32 j = 0; j < 11; j++) if (e[j] != out[j]) { used = 0; break; } } }
		if (!used) return;
	}
}
/* Room for count entries in a row; the folder grows by a cluster when full. Index, or ~0. */
static u32 dir_room(u32 count) {
	for (;;) {
		u32 n = dir_entries(), run = 0;
		for (u32 i = 0; i < n; i++) { u8 c = DIR[i * 32]; if (c == 0 || c == 0xe5) { if (++run == count) return i + 1 - count; } else run = 0; }
		u32 per = V.spc * 512;
		if (DIRN == 256 || (DIRN + 1) * per > DIR_MAX) return ~0u;
		u32 c = fat_alloc(DIRC[DIRN - 1]); if (!c) return ~0u;
		memset(DIR + DIRN * per, 0, per); DIRC[DIRN++] = c;
	}
}
static void stamp(u8 *e) {
	u8 t[6]; K->rtc(t);
	u32 date = ((u32)(t[2] + 20) << 9) | ((u32)t[1] << 5) | t[0], time = ((u32)t[3] << 11) | ((u32)t[4] << 5) | (t[5] / 2);
	wr16(e + 14, time); wr16(e + 16, date); wr16(e + 18, date); wr16(e + 22, time); wr16(e + 24, date);
}
/* The folder entries for a file: its long name pieces, then the short entry. */
static int dir_add(const char *name, u32 first, u32 bytes) {
	u32 len = slen(name), pieces = (len + 12) / 13;
	if (!len || len > 255) { say("PEN: nombre no v\240lido\n"); return 0; }
	u8 sn[11]; short_name(name, sn);
	u32 at = dir_room(pieces + 1); if (at == ~0u) { say("PEN: no cabe en la carpeta de la memoria\n"); return 0; }
	u8 sum = lfn_sum(sn);
	static const u8 pos[13] = {1, 3, 5, 7, 9, 14, 16, 18, 20, 22, 24, 28, 30};
	for (u32 p = 0; p < pieces; p++) {
		u32 ord = pieces - p; u8 *e = DIR + (at + p) * 32; memset(e, 0, 32);
		e[0] = (u8)(ord | (p == 0 ? 0x40 : 0)); e[11] = 0x0f; e[13] = sum;
		for (u32 j = 0; j < 13; j++) { u32 k = (ord - 1) * 13 + j, ch = k < len ? (u8)name[k] : k == len ? 0 : 0xffff; if (ch >= 128 && ch != 0xffff) ch = '_'; wr16(e + pos[j], ch); }
	}
	u8 *e = DIR + (at + pieces) * 32; memset(e, 0, 32);
	memcpy(e, sn, 11); e[11] = 0x20; stamp(e);
	wr16(e + 20, first >> 16); wr16(e + 26, first & 0xffff); wr32(e + 28, bytes);
	return 1;
}
static void dir_remove(const struct Found *f) {
	u8 *e = DIR + f->at * 32; u32 c = ent_cluster(e);
	for (u32 i = f->first; i <= f->at; i++) DIR[i * 32] = 0xe5;
	if (c) fat_free(c);
}

/* ---- The data disk ---- */
#define CHUNK (1u << 20)
static u32 hp_find(const char *n) { for (u32 i = 0; i < D->total; i++) if (D->dir[i].used && same_ci(D->dir[i].name, n)) return i; return DISCO_NADA; }
static const char *last_part(const char *n) { const char *b = n; for (; *n; n++) if (*n == '/') b = n + 1; return b; }
static int stop_asked(void) { long k = K->trykey(); return k == 27; }

/* ---- exFAT (2026-11-19: the user's stick came in exFAT, as Windows formats sticks over 32 GB) ----
 * Files are written in one run of free clusters, marked in the allocation bitmap with "no FAT chain", as Windows
 * does for files written at once: the FAT itself is not touched. Names: ASCII, upper case by the plain rule. */
static struct { u64 vol, fat, heap; u32 shift, count, root, bm_clu; u64 bm_len; u8 *bm; u32 bm_pages; } E;
static u64 ex_lba(u32 c) { return E.heap + ((u64)(c - 2) << E.shift); }
static u32 ex_per(void) { return 512u << E.shift; }
static u32 ex_fat(u32 c) { u32 s = c / 128; if (!fat_load(s)) return 0xffffffff; return rd32(SEC + (c % 128) * 4); }
/* The next cluster of a chain: with no chain (or none written), the next one. */
static u32 ex_next(u32 c, int nochain) { if (nochain) return c + 1; u32 n = ex_fat(c); return n ? n : c + 1; }
static int ex_open(const u8 *b, u64 part) {
	E.vol = part; E.fat = part + rd32(b + 80); E.heap = part + rd32(b + 88); E.count = rd32(b + 92); E.root = rd32(b + 96); E.shift = b[109];
	if (b[108] != 9) { say("PEN: la memoria USB no usa sectores de 512 bytes\n"); return 0; }
	if (E.shift > 11 || E.root < 2 || E.count < 1) { say("PEN: el formato exFAT de la memoria no es v\240lido\n"); return 0; }
	V.fat = E.fat; V.nfats = 1; SEC_AT = ~0u; SEC_DIRTY = 0;   /* the FAT cache reads E's FAT (never written) */
	if (ex_per() > DIR_MAX) { say("PEN: los bloques de la memoria son demasiado grandes (m\240s de 1 MiB)\n"); return 0; }
	return 1;
}
static int ex_dir_load(void) {
	DIRN = 0; u32 c = E.root, per = ex_per();
	while (c >= 2 && c < E.count + 2) {
		if (DIRN == 256 || (DIRN + 1) * per > DIR_MAX) break;
		if (!U->leer(ex_lba(c), DIR + DIRN * per, 1u << E.shift)) { say("PEN: "); say(U->error); say("\n"); return 0; }
		DIRC[DIRN++] = c; c = ex_fat(c);
	}
	return DIRN > 0;
}
static int ex_dir_save(void) {
	for (u32 i = 0; i < DIRN; i++) if (!U->escribir(ex_lba(DIRC[i]), DIR + i * ex_per(), 1u << E.shift)) { say("PEN: "); say(U->error); say("\n"); return 0; }
	return 1;
}
static u32 ex_entries(void) { return DIRN * ex_per() / 32; }
/* The allocation bitmap, whole, from its entry (type 0x81) in the main folder. */
static int ex_bitmap(void) {
	u32 n = ex_entries();
	for (u32 i = 0; i < n; i++) { u8 *e = DIR + i * 32; if (!e[0]) break; if (e[0] == 0x81) { E.bm_clu = rd32(e + 20); E.bm_len = rd32(e + 24) | ((u64)rd32(e + 28) << 32); break; } }
	if (!E.bm_clu || E.bm_len < (E.count + 7) / 8 || E.bm_len > (64u << 20)) { say("PEN: no encuentro el mapa de espacio libre de la memoria\n"); return 0; }
	u32 per = ex_per(); E.bm_pages = (u32)((E.bm_len + per + 4095) / 4096);
	E.bm = K->alloc(E.bm_pages);
	if (!E.bm) { say("PEN: sin memoria para el mapa\n"); return 0; }
	u64 got = 0; u32 c = E.bm_clu;
	while (got < E.bm_len) { if (c < 2 || c >= E.count + 2 || !U->leer(ex_lba(c), E.bm + got, 1u << E.shift)) { say("PEN: no se pudo leer el mapa de espacio libre\n"); return 0; } got += per; c = ex_next(c, 0); }
	return 1;
}
static int ex_bm_save(void) {
	u64 done = 0; u32 c = E.bm_clu, per = ex_per();
	while (done < E.bm_len) { if (!U->escribir(ex_lba(c), E.bm + done, 1u << E.shift)) { say("PEN: "); say(U->error); say("\n"); return 0; } done += per; c = ex_next(c, 0); }
	return 1;
}
static int ex_used(u32 c) { u32 i = c - 2; return (E.bm[i >> 3] >> (i & 7)) & 1; }
static void ex_mark(u32 c, u32 n, int on) { for (u32 k = 0; k < n; k++) { u32 i = c + k - 2; if (on) E.bm[i >> 3] |= (u8)(1u << (i & 7)); else E.bm[i >> 3] &= (u8)~(1u << (i & 7)); } }
/* The first run of n free clusters; 0 if there is none. */
static u32 ex_run(u32 n) {
	u32 run = 0;
	for (u32 c = 2; c < E.count + 2; c++) { if (ex_used(c)) run = 0; else if (++run == n) return c + 1 - n; }
	return 0;
}
struct ExFound { char name[256]; u32 at, count; u64 bytes; u32 first, nochain, dir; };
/* Walks the folder's file entry sets (0x85, then 0xC0 stream and 0xC1 name pieces). */
static int ex_next_file(u32 *i, struct ExFound *f) {
	u32 n = ex_entries();
	for (; *i < n; (*i)++) {
		u8 *e = DIR + *i * 32;
		if (!e[0]) { *i = n; return 0; }
		if (e[0] != 0x85) continue;
		u32 sc = e[1]; if (sc < 2 || *i + sc >= n) continue;
		u8 *s = e + 32; if (s[0] != 0xc0) continue;
		f->at = *i; f->count = sc + 1; f->dir = (rd16(e + 4) & 0x10) != 0;
		f->nochain = (s[1] & 2) != 0; f->first = rd32(s + 20); f->bytes = rd32(s + 24) | ((u64)rd32(s + 28) << 32);
		u32 len = s[3], k = 0;
		for (u32 p = 2; p <= sc && k < len && k < 255; p++) { u8 *m = e + p * 32; if (m[0] != 0xc1) break; for (u32 j = 0; j < 15 && k < len && k < 255; j++) { u32 ch = rd16(m + 2 + j * 2); f->name[k++] = ch < 128 ? (char)ch : '_'; } }
		f->name[k] = 0; *i += sc + 1; return 1;
	}
	return 0;
}
static int ex_find(const char *name, struct ExFound *f) { u32 i = 0; while (ex_next_file(&i, f)) if (same_ci(f->name, name)) return 1; return 0; }
static void ex_list(void) {
	u32 i = 0, files = 0; struct ExFound f;
	while (ex_next_file(&i, &f)) { say("  "); say(f.name); if (f.dir) say("  <carpeta>\n"); else { say("  "); K->print_dec(f.bytes); say(" bytes\n"); } files++; }
	if (!files) say("  (vac\241a)\n");
}
static void ex_remove(const struct ExFound *f) {
	for (u32 k = 0; k < f->count; k++) DIR[(f->at + k) * 32] &= 0x7f;
	if (!f->first || !f->bytes) return;
	u64 n = (f->bytes + ex_per() - 1) / ex_per(); u32 c = f->first;
	for (u64 k = 0; k < n && c >= 2 && c < E.count + 2; k++) { ex_mark(c, 1, 0); c = ex_next(c, f->nochain); }
}
static u32 ex_stamp(void) { u8 t[6]; K->rtc(t); return ((u32)(t[2] + 20) << 25) | ((u32)t[1] << 21) | ((u32)t[0] << 16) | ((u32)t[3] << 11) | ((u32)t[4] << 5) | (t[5] / 2); }
static int ex_add(const char *name, u32 first, u64 bytes) {
	u32 len = slen(name), pieces = (len + 14) / 15, count = 2 + pieces, n = ex_entries(), run = 0, at = ~0u;
	if (!len || len > 255) { say("PEN: nombre no v\240lido\n"); return 0; }
	for (u32 i = 0; i < n; i++) { u8 t = DIR[i * 32]; if (!(t & 0x80)) { if (++run == count) { at = i + 1 - count; break; } } else run = 0; }
	if (at == ~0u) { say("PEN: la carpeta principal de la memoria est\240 llena\n"); return 0; }
	u8 *e = DIR + at * 32; memset(e, 0, count * 32);
	e[0] = 0x85; e[1] = (u8)(count - 1); wr16(e + 4, 0x20); u32 ts = ex_stamp(); wr32(e + 8, ts); wr32(e + 12, ts); wr32(e + 16, ts);
	u8 *s = e + 32; s[0] = 0xc0; s[1] = bytes ? 3 : 1; s[3] = (u8)len;
	u32 hash = 0;
	for (u32 i = 0; i < len; i++) { u32 c = (u32)up((u8)name[i]); if (c >= 128) c = '_'; hash = ((hash & 1) ? 0x8000 : 0) + (hash >> 1) + (c & 0xff); hash &= 0xffff; hash = ((hash & 1) ? 0x8000 : 0) + (hash >> 1) + (c >> 8); hash &= 0xffff; }
	wr16(s + 4, hash);
	wr32(s + 8, (u32)bytes); wr32(s + 12, (u32)(bytes >> 32)); wr32(s + 20, bytes ? first : 0); wr32(s + 24, (u32)bytes); wr32(s + 28, (u32)(bytes >> 32));
	for (u32 p = 0; p < pieces; p++) { u8 *m = e + (2 + p) * 32; m[0] = 0xc1; for (u32 j = 0; j < 15; j++) { u32 k = p * 15 + j; wr16(m + 2 + j * 2, k < len ? ((u8)name[k] < 128 ? (u8)name[k] : '_') : 0); } }
	u32 sum = 0;
	for (u32 b = 0; b < count * 32; b++) { if (b == 2 || b == 3) continue; sum = ((sum & 1) ? 0x8000 : 0) + (sum >> 1) + e[b]; sum &= 0xffff; }
	wr16(e + 2, sum);
	return 1;
}
static int ex_copy_out(u32 k, u8 *big) {
	const struct Entry *x = &D->dir[k]; const char *name = last_part(x->name);
	if (!*name) return 1;
	say("Copiando "); say(x->name); say(" ("); mib(x->bytes); say(")...\n");
	struct ExFound f; if (ex_find(name, &f)) { if (f.dir) { say("PEN: en la memoria hay una carpeta con ese nombre\n"); return 0; } ex_remove(&f); }
	u32 per = ex_per(); u64 n = (x->bytes + per - 1) / per; u32 first = 0;
	if (n) {
		if (n > E.count || !(first = ex_run((u32)n))) { say("PEN: no hay sitio seguido en la memoria USB para ese archivo\n"); return 0; }
		u64 done = 0, shown = 0, lba = ex_lba(first);
		while (done < x->bytes) {
			u32 b = x->bytes - done > CHUNK ? CHUNK : (u32)(x->bytes - done), secs = (b + 511) / 512;
			if (!D->leer(x->lba + done / 512, big, secs)) { say("PEN: no se pudo leer el disco de datos\n"); return 0; }
			if (b % 512) memset(big + b, 0, 512 - b % 512);
			if (!U->escribir(lba + done / 512, big, secs)) { say("PEN: "); say(U->error); say("\n"); return 0; }
			done += b;
			if (done - shown >= (32ull << 20)) { shown = done; say("  "); mib(done); say("\n"); }
			if (stop_asked()) { say("PEN: detenido; ese archivo no se guarda\n"); return 0; }
		}
		ex_mark(first, (u32)n, 1);
	}
	return ex_add(name, first, x->bytes);
}
static int ex_copy_in(const char *name, const char *as, u8 *big) {
	struct ExFound f;
	if (!ex_find(name, &f)) { say("PEN: no est\240 en la memoria: "); say(name); say("\n"); return 0; }
	if (f.dir) { say("PEN: es una carpeta\n"); return 0; }
	say("Trayendo "); say(f.name); say(" ("); mib(f.bytes); say(")...\n");
	if (!f.bytes) { if (!D->escribir(as, big, 0)) { say("PEN: "); say(D->error); say("\n"); return 0; } return 1; }
	u64 lba = D->reservar(f.bytes);
	if (!lba) { say("PEN: no cabe en el disco de datos\n"); return 0; }
	u32 per = ex_per(), c = f.first, fill = 0; u64 done = 0, shown = 0;
	while (done < f.bytes) {
		if (c < 2 || c >= E.count + 2) { say("PEN: el archivo de la memoria est\240 roto\n"); return 0; }
		u32 n = f.bytes - done > per ? per : (u32)(f.bytes - done);
		if (!U->leer(ex_lba(c), big + fill, 1u << E.shift)) { say("PEN: "); say(U->error); say("\n"); return 0; }
		fill += n; done += n; c = ex_next(c, f.nochain);
		if (fill + per > CHUNK || done == f.bytes) {
			if (!D->escribir_lba(lba + (done - fill) / 512, big, (fill + 511) / 512)) { say("PEN: "); say(D->error); say("\n"); return 0; }
			fill = 0;
		}
		if (done - shown >= (32ull << 20)) { shown = done; say("  "); mib(done); say("\n"); }
		if (stop_asked()) { say("PEN: detenido; no se guarda nada\n"); return 0; }
	}
	if (!D->anotar(as, lba, f.bytes)) { say("PEN: "); say(D->error); say("\n"); return 0; }
	return 1;
}

/* ---- FAT32 copies ---- */
/* One file of the data disk onto the stick, under the last part of its name. */
static int copy_out(u32 k) {
	const struct Entry *x = &D->dir[k]; const char *name = last_part(x->name);
	if (!*name) return 1;
	if (x->bytes > 0xffffffffull) { say("PEN: "); say(x->name); say(" mide 4 GiB o m\240s: FAT32 no lo admite\n"); return 0; }
	say("Copiando "); say(x->name); say(" ("); mib(x->bytes); say(")...\n");
	struct Found f; if (dir_find(name, &f)) { const u8 *e = DIR + f.at * 32; if (e[11] & 0x10) { say("PEN: en la memoria hay una carpeta con ese nombre\n"); return 0; } dir_remove(&f); }
	u32 per = V.spc * 512, first = 0, prev = 0; u64 done = 0, shown = 0;
	while (done < x->bytes) {
		u32 n = x->bytes - done > per ? per : (u32)(x->bytes - done), secs = (n + 511) / 512;
		if (!D->leer(x->lba + done / 512, CL, secs)) { say("PEN: no se pudo leer el disco de datos\n"); if (first) fat_free(first); return 0; }
		if (n < per) memset(CL + n, 0, per - n);
		u32 c = fat_alloc(prev);
		if (!c) { say("PEN: la memoria USB est\240 llena\n"); if (first) fat_free(first); return 0; }
		if (!first) first = c;
		if (!U->escribir(clba(c), CL, V.spc)) { say("PEN: "); say(U->error); say("\n"); fat_free(first); return 0; }
		prev = c; done += n;
		if (done - shown >= (32ull << 20)) { shown = done; say("  "); mib(done); say("\n"); }
		if (stop_asked()) { say("PEN: detenido; ese archivo no se guarda\n"); fat_free(first); return 0; }
	}
	if (!dir_add(name, first, (u32)x->bytes)) { if (first) fat_free(first); return 0; }
	return 1;
}
/* One file of the stick onto the data disk: a free extent filled 1 MiB at a time, then named. */
static int copy_in(const char *name, const char *as, u8 *big) {
	struct Found f;
	if (!dir_find(name, &f)) { say("PEN: no est\240 en la memoria: "); say(name); say("\n"); return 0; }
	const u8 *e = DIR + f.at * 32;
	if (e[11] & 0x10) { say("PEN: es una carpeta\n"); return 0; }
	u32 bytes = rd32(e + 28), c = ent_cluster(e), per = V.spc * 512;
	say("Trayendo "); say(f.name); say(" ("); mib(bytes); say(")...\n");
	if (!bytes) { if (!D->escribir(as, big, 0)) { say("PEN: "); say(D->error); say("\n"); return 0; } return 1; }
	u64 lba = D->reservar(bytes);
	if (!lba) { say("PEN: no cabe en el disco de datos\n"); return 0; }
	u64 done = 0, shown = 0; u32 fill = 0;
	while (done < bytes) {
		if (c < 2 || c > V.maxc) { say("PEN: el archivo de la memoria est\240 roto\n"); return 0; }
		u32 n = bytes - done > per ? per : (u32)(bytes - done);
		if (!U->leer(clba(c), big + fill, V.spc)) { say("PEN: "); say(U->error); say("\n"); return 0; }
		fill += n; done += n; c = fat_get(c);
		if (fill + per > CHUNK || done == bytes) {
			if (!D->escribir_lba(lba + (done - fill) / 512, big, (fill + 511) / 512)) { say("PEN: "); say(D->error); say("\n"); return 0; }
			fill = 0;
		}
		if (done - shown >= (32ull << 20)) { shown = done; say("  "); mib(done); say("\n"); }
		if (stop_asked()) { say("PEN: detenido; no se guarda nada\n"); return 0; }
	}
	if (!D->anotar(as, lba, bytes)) { say("PEN: "); say(D->error); say("\n"); return 0; }
	return 1;
}


/* ---- Mounting: the stick, its format, its main folder ---- */
#define MEM_PAGES (2 + 17 + (DIR_MAX >> 12) + (CHUNK >> 12))
static u8 *MEM, *BIG;
static u32 FS;   /* 1 FAT32, 2 exFAT */
static struct PenItem ITEMS[256];
static u32 NITEMS;
static int ex_detect(const u8 *b) { return b[3] == 'E' && b[4] == 'X' && b[5] == 'F' && b[6] == 'A' && b[7] == 'T'; }
static void unmount(void) {
	if (E.bm) { K->free(E.bm, E.bm_pages); E.bm = 0; }
	if (MEM) { K->free(MEM, MEM_PAGES); MEM = 0; }
	FS = 0;
}
static int mount(void) {
	P.error[0] = 0; FS = 0; E.bm = 0;
	U = (struct UsbDisco *)K->find("usb.disco");
	if (!U || U->magic != USBDISCO_MAGIC) { say("PEN: el controlador USB no admite memorias\n"); return 0; }
	if (!U->abrir()) { say("PEN: "); say(U->error); say("\n"); return 0; }
	for (u32 i = 0; i < sizeof(P.nombre); i++) P.nombre[i] = U->nombre[i];
	P.bytes = U->sectores * 512;
	MEM = K->alloc(MEM_PAGES);
	if (!MEM || (u64)MEM + ((u64)MEM_PAGES << 12) > 0x100000000ull) { say("PEN: sin memoria baja\n"); if (MEM) K->free(MEM, MEM_PAGES); MEM = 0; return 0; }
	SEC = MEM; CL = MEM + 2 * 4096; DIR = CL + 17 * 4096; BIG = DIR + DIR_MAX;
	/* exFAT: at sector 0, or in the partition the MBR marks 0x07. Otherwise FAT32. */
	if (!U->leer(0, SEC, 1)) { say("PEN: "); say(U->error); say("\n"); unmount(); return 0; }
	u64 part = ~0ull;
	if (ex_detect(SEC)) part = 0;
	else if (SEC[510] == 0x55 && SEC[511] == 0xaa && !(SEC[82] == 'F' && SEC[83] == 'A' && SEC[84] == 'T'))
		for (u32 i = 0; i < 4; i++) { const u8 *e = SEC + 0x1be + i * 16; if (e[4] == 0x07) { part = rd32(e + 8); break; } }
	if (part != ~0ull) {
		if (part && !U->leer(part, SEC, 1)) { say("PEN: "); say(U->error); say("\n"); unmount(); return 0; }
		if (!ex_detect(SEC)) { say("PEN: la memoria USB est\240 en NTFS. Formateala en exFAT o FAT32.\n"); unmount(); return 0; }
		if (!ex_open(SEC, part) || !ex_dir_load() || !ex_bitmap()) { unmount(); return 0; }
		FS = 2; P.formato = 2;
	} else {
		if (!vol_open() || !dir_load()) { unmount(); return 0; }
		FS = 1; P.formato = 1;
	}
	return 1;
}
static void read_items(void) {
	NITEMS = 0;
	if (FS == 1) { u32 i = 0; struct Found f; while (NITEMS < 256 && dir_next(&i, &f)) { struct PenItem *t = &ITEMS[NITEMS++]; const u8 *e = DIR + f.at * 32; u32 k = 0; for (; f.name[k] && k < 63; k++) t->nombre[k] = f.name[k]; t->nombre[k] = 0; t->carpeta = (e[11] & 0x10) != 0; t->bytes = t->carpeta ? 0 : rd32(e + 28); } }
	else if (FS == 2) { u32 i = 0; struct ExFound f; while (NITEMS < 256 && ex_next_file(&i, &f)) { struct PenItem *t = &ITEMS[NITEMS++]; u32 k = 0; for (; f.name[k] && k < 63; k++) t->nombre[k] = f.name[k]; t->nombre[k] = 0; t->carpeta = f.dir; t->bytes = f.dir ? 0 : f.bytes; } }
}
static int disk_up(void) {
	D = (struct Disco *)K->find("disco");
	if (!D) { K->run("disco", ""); D = (struct Disco *)K->find("disco"); }
	if (!D || D->magic != DISCO_MAGIC || !D->reservar) { say("PEN: no hay disco de datos\n"); return 0; }
	if (!D->abrir()) { say("PEN: "); say(D->error); say("\n"); return 0; }
	return 1;
}
/* After copies to the stick: the FAT (or the bitmap), then the folder, then the stick's cache. */
static int save_all(void) {
	int ok = FS == 1 ? fat_flush() && dir_save() : ex_bm_save() && ex_dir_save();
	U->vaciar();
	return ok;
}
static int out_one(u32 k) { return FS == 1 ? copy_out(k) : ex_copy_out(k, BIG); }
static int in_one(const char *name, const char *as) { return FS == 1 ? copy_in(name, as, BIG) : ex_copy_in(name, as, BIG); }

/* ---- "pen": the explorer's calls ---- */
static int pen_abrir(void) { NITEMS = 0; if (!mount()) return 0; read_items(); unmount(); return 1; }
static u32 pen_listar(struct PenItem *o, u32 max) { u32 n = NITEMS < max ? NITEMS : max; for (u32 i = 0; i < n; i++) o[i] = ITEMS[i]; return n; }
static int pen_a_usb(const char *name) {
	if (!mount()) return 0;
	int ok = 0;
	if (disk_up()) {
		u32 k = hp_find(name);
		if (k == DISCO_NADA) say("PEN: no est\240 en el disco de datos\n");
		else { if (FS == 1) fsinfo_unknown(); ok = out_one(k); if (!save_all()) ok = 0; }
		D->cerrar();
	}
	read_items(); unmount(); return ok;
}
static int pen_al_hp(const char *name, const char *as) {
	if (!mount()) return 0;
	int ok = 0;
	if (disk_up()) { ok = in_one(name, as && as[0] ? as : name); D->cerrar(); }
	unmount(); return ok;
}

/* ---- The console ---- */
static const char *word(const char *a, char *out, u32 max) {
	while (*a == ' ') a++;
	u32 n = 0; while (*a && *a != ' ' && n + 1 < max) out[n++] = *a++;
	out[n] = 0; while (*a == ' ') a++; return a;
}
u64 mod_main(const struct Kapi *k, const char *args) {
	K = k;
	/* The first copy stays and serves the explorer; a copy started from the console works by itself. */
	if (!k->find("pen") && KAPI_HAS(k, keep)) {
		P.magic = PEN_MAGIC; P.version = 1; P.abrir = pen_abrir; P.listar = pen_listar; P.a_usb = pen_a_usb; P.al_hp = pen_al_hp;
		k->publish("pen", (u64)&P); k->keep();
	}
	char op[16], a1[96], a2[96];
	const char *a = word(args ? args : "", op, sizeof(op)); a = word(a, a1, sizeof(a1)); word(a, a2, sizeof(a2));
	if (same_ci(op, "servicio")) return 0;
	LOUD = 1;
	int copy = same_ci(op, "copiar"), bring = same_ci(op, "traer");
	if (op[0] && !copy && !bring) { say("Uso: pen | pen copiar NOMBRE | pen traer NOMBRE [NOMBRE_EN_EL_HP]\n"); LOUD = 0; return 0; }
	if ((copy || bring) && !a1[0]) { say("PEN: falta el nombre del archivo\n"); LOUD = 0; return 0; }
	if (!mount()) { LOUD = 0; return 0; }
	say("Memoria USB: "); say(P.nombre[0] ? P.nombre : "sin nombre"); say(", "); mib(P.bytes); say(FS == 1 ? ", FAT32\n" : ", exFAT\n");
	if (!op[0]) { if (FS == 1) list(); else ex_list(); }
	else if (disk_up()) {
		u32 count = 0, bad = 0;
		if (copy) {
			if (FS == 1) fsinfo_unknown();
			u32 n = slen(a1);
			if (a1[n - 1] == '/') { for (u32 i = 0; i < D->total; i++) if (D->dir[i].used && n <= slen(D->dir[i].name)) { u32 j = 0; while (j < n && up((u8)D->dir[i].name[j]) == up((u8)a1[j])) j++; if (j == n) { if (out_one(i)) count++; else bad++; } } }
			else { u32 x = hp_find(a1); if (x == DISCO_NADA) say("PEN: no est\240 en el disco de datos\n"); else if (out_one(x)) count++; else bad++; }
			if ((count || bad) && !save_all()) say("PEN: no se pudo guardar la carpeta de la memoria\n");
			if (count) { K->print_dec(count); say(count == 1 ? " archivo copiado a la memoria USB.\n" : " archivos copiados a la memoria USB.\n"); }
		} else {
			const char *as = a2[0] ? a2 : a1;
			if (in_one(a1, as)) { say("Guardado en el disco de datos como "); say(as); say("\n"); }
		}
		D->cerrar();
	}
	unmount(); LOUD = 0;
	return 0;
}
