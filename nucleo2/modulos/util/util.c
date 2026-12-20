/* Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
 * Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
 * Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
 * Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE. */
/* UTIL.MOD: the tools of lama Herramientas (user, 2026-11-27: "hazlas todas"), each in the same window:
 *   util servicio   the link with the Lenovo in the background (SERVICIO.MOD "servicio fondo")
 *   util captura    screenshots: Impr Pant anywhere, or in 5 s, to Capturas/cap_AAMMDD_HHMMSS.png
 *   util registros  the logs the modules leave, opened in the editor
 *   util tareas     what runs in the background, stopped where it can be
 *   util disco      room on the data disk and its biggest files, deleted after asking
 *   util copias     backups of the user's files to Copias/AAMMDD_HHMMSS/, the last 5; one a day by itself
 *   util red        cards, addresses, and a test: router, names, Internet, speed
 *   util inicio     (the interface, once per boot) the screenshot key, and the link and the daily backup if asked */
#pragma clang diagnostic ignored "-Wunused-function"
#include "../../include/ventana.h"
#include "../../include/idioma.h"
#include "../../include/disco.h"
#include "../../include/red.h"
#include "../../include/tarjeta.h"
#include "../../include/servicio.h"
#include "../../include/ia.h"
#include "../../include/video.h"
#include "../../include/audio.h"
#include "../grabar/grabar.h"
__attribute__((used)) const char mod_ayuda[] = "util servicio|captura|registros|tareas|disco|copias|red  Herramientas del sistema (lama Herramientas)";
const struct Kapi *UK;
int png_rgb(const unsigned char *rgb, int w, int h, void (*out)(void *ctx, void *data, int n), void *ctx);
#define FONT ((const volatile u8 *)0xb000)

/* ---- Text ---- */
static u32 slen(const char *t) { u32 n = 0; while (t[n]) n++; return n; }
static u32 cat0(char *o, u32 k, const char *s, u32 max) { while (*s && k + 1 < max) o[k++] = *s++; o[k] = 0; return k; }
static u32 cat(char *o, u32 k, const char *s, u32 max) { s = idioma_tr(K, s); while (*s && k + 1 < max) { if (*s >= 1 && *s <= 8 && k + 2 >= max) break; o[k++] = *s++; } o[k] = 0; return k; }   /* each piece translated (include/idioma.h) */
static u32 catn(char *o, u32 k, u64 v, u32 max) { char t[24]; u32 n = 0; do { t[n++] = (char)('0' + v % 10); v /= 10; } while (v); while (n && k + 1 < max) o[k++] = t[--n]; o[k] = 0; return k; }
static u32 cat2(char *o, u32 k, u32 v, u32 max) { if (k + 2 < max) { o[k++] = (char)('0' + v / 10 % 10); o[k++] = (char)('0' + v % 10); } o[k] = 0; return k; }
static u32 catsize(char *o, u32 k, u64 b, u32 max) {
	if (b >= (1ull << 30)) { k = catn(o, k, b >> 30, max); k = cat(o, k, ",", max); k = catn(o, k, (b % (1ull << 30)) * 10 >> 30, max); return cat(o, k, " GB", max); }
	if (b >= (1ull << 20)) { k = catn(o, k, b >> 20, max); k = cat(o, k, ",", max); k = catn(o, k, (b % (1ull << 20)) * 10 >> 20, max); return cat(o, k, " MB", max); }
	if (b >= 1024) { k = catn(o, k, b >> 10, max); return cat(o, k, " KB", max); }
	k = catn(o, k, b, max); return cat(o, k, " B", max);
}
static char lowc(char c) { return c >= 'A' && c <= 'Z' ? (char)(c + 32) : c; }
static int has_ci(const char *s, const char *w) { for (; *s; s++) { u32 i = 0; while (w[i] && lowc(s[i]) == lowc(w[i])) i++; if (!w[i]) return 1; } return 0; }
static int ends_ci(const char *s, const char *e) { u32 a = slen(s), b = slen(e); if (a < b) return 0; for (u32 i = 0; i < b; i++) if (lowc(s[a - b + i]) != lowc(e[i])) return 0; return 1; }
static int starts(const char *s, const char *w) { while (*w) if (*s++ != *w++) return 0; return 1; }
static void stamp(char *o, u32 max) { u8 t[6] = {0}; if (KAPI_HAS(K, rtc)) K->rtc(t); u32 k = 0; k = cat2(o, k, t[2], max); k = cat2(o, k, t[1], max); k = cat2(o, k, t[0], max); k = cat0(o, k, "_", max); k = cat2(o, k, t[3], max); k = cat2(o, k, t[4], max); cat2(o, k, t[5], max); }

/* ---- The data disk ---- */
static struct Disco *D;
static struct Disco *disk(void) {
	D = (struct Disco *)K->find("disco"); if (!D) { K->run("disco", ""); D = (struct Disco *)K->find("disco"); }
	if (!D || D->magic != DISCO_MAGIC || !D->abrir()) return 0;
	return D;
}
struct Ent { char name[96]; u64 bytes, lba; };
static struct Ent *E; static u32 *LI, NE, e_cap; static u64 e_pages;   /* room for every file of the disk (2026-12-20) */
static void snap_free(void) { if (E) K->free(E, e_pages); E = 0; LI = 0; NE = e_cap = 0; }
static void dir_snap(void) {
	NE = 0; if (!disk()) return;
	u32 total = D->total;
	if (total > e_cap) { snap_free(); e_pages = ((u64)total * (sizeof(struct Ent) + 4) + 4095) / 4096; E = K->alloc(e_pages); if (!E) { D->cerrar(); return; } e_cap = total; LI = (u32 *)(E + total); }
	for (u32 i = 0; i < total; i++) if (D->dir[i].used) { struct Ent *e = &E[NE++]; for (u32 j = 0; j < 96; j++) e->name[j] = D->dir[i].name[j]; e->name[95] = 0; e->bytes = D->dir[i].bytes; e->lba = D->dir[i].lba; } D->cerrar(); }
/* A small text file of the disk into buf (0-ended); 0 if not there. */
static u32 read_small(const char *name, char *buf, u32 max) {
	if (!disk()) return 0; u32 got = 0;
	for (u32 i = 0; i < D->total; i++) if (D->dir[i].used && same(D->dir[i].name, name)) {
		u64 b = D->dir[i].bytes; if (b > max - 1) b = max - 1; static u8 sec[4096];
		if (b <= 4096 && D->leer(D->dir[i].lba, sec, (u32)((b + 511) / 512 ? (b + 511) / 512 : 1))) { for (u32 j = 0; j < b; j++) buf[j] = (char)sec[j]; got = (u32)b; }
		break;
	}
	buf[got] = 0; D->cerrar(); return got;
}
static int write_small(const char *name, const char *text) {
	if (!disk()) return 0; static u8 sec[4096 + 512]; u32 n = slen(text); if (n > 4096) n = 4096;
	for (u32 i = 0; i < n; i++) sec[i] = (u8)text[i]; for (u32 i = n; i < ((n + 511) & ~511u); i++) sec[i] = 0;
	int ok = D->escribir(name, sec, n); D->cerrar(); return ok;
}

/* ---- Settings: Util/config.txt, "clave=valor" lines ---- */
#define CFG "Util/config.txt"
static struct { u32 serv_auto, copia_auto; char copia_dia[8]; } C;
static void cfg_load(void) {
	char b[512]; C.serv_auto = 0; C.copia_auto = 0; C.copia_dia[0] = 0; read_small(CFG, b, sizeof b);
	for (char *p = b; *p;) {
		if (starts(p, "servicio_auto=")) C.serv_auto = p[14] == '1';
		else if (starts(p, "copia_auto=")) C.copia_auto = p[11] == '1';
		else if (starts(p, "copia_dia=")) { u32 i = 0; while (p[10 + i] >= '0' && p[10 + i] <= '9' && i < 6) { C.copia_dia[i] = p[10 + i]; i++; } C.copia_dia[i] = 0; }
		while (*p && *p != '\n') p++; if (*p) p++;
	}
}
static void cfg_save(void) {
	char b[256]; u32 k = cat0(b, 0, "servicio_auto=", 256); k = cat0(b, k, C.serv_auto ? "1\n" : "0\n", 256); k = cat0(b, k, "copia_auto=", 256); k = cat0(b, k, C.copia_auto ? "1\n" : "0\n", 256);
	k = cat0(b, k, "copia_dia=", 256); k = cat0(b, k, C.copia_dia, 256); cat0(b, k, "\n", 256); write_small(CFG, b);
}

/* ---- What stays in memory (from "util inicio"): the screenshot key, the daily backup ---- */
#define CAP_MAGIC 0x31504143u /* "CAP1" */
struct Cap { u32 magic; volatile u32 hechas, copiando, copia_n, copia_total; volatile u64 pedir_at; char ultima[96], error[96], copia_msg[96]; void (*copiar)(void); };
static struct Cap CAPS, *CP;
static volatile struct Teclas *SCN;
static u8 *png_buf; static u64 png_n, png_cap;
static void png_out(void *ctx, void *data, int n) { (void)ctx; const u8 *s = data; for (int i = 0; i < n && png_n < png_cap; i++) png_buf[png_n++] = s[i]; }
static void put_s(char *d, const char *s) { u32 i = 0; while (s[i] && i < 95) { d[i] = s[i]; i++; } d[i] = 0; }
/* The whole screen as it is now. */
static void capture(void) {
	const struct BootInfo *b = K->boot_info(); u32 W = b->width, H = b->height, S = b->pitch / 4; const volatile u32 *fb = (const volatile u32 *)b->framebuffer;
	u64 rp = ((u64)W * H * 3 + 4095) / 4096; png_cap = (u64)W * H * 3 + (1u << 20); u64 op = (png_cap + 4095) / 4096;
	u8 *rgb = K->alloc(rp); png_buf = K->alloc(op); png_n = 0;
	if (!rgb || !png_buf) { put_s(CP->error, "Sin memoria para la captura"); goto out; }
	for (u32 y = 0; y < H; y++) for (u32 x = 0; x < W; x++) { u32 c = fb[(u64)y * S + x]; u8 *d = rgb + ((u64)y * W + x) * 3; d[0] = (u8)(c >> 16); d[1] = (u8)(c >> 8); d[2] = (u8)c; }
	if (!png_rgb(rgb, (int)W, (int)H, png_out, 0) || png_n >= png_cap - 512) { put_s(CP->error, "No se ha podido hacer el PNG"); goto out; }
	{ char n[96], t[16]; stamp(t, sizeof t); u32 k = cat0(n, 0, "Capturas/cap_", 96); k = cat0(n, k, t, 96); cat0(n, k, ".png", 96);
	  if (!disk()) { put_s(CP->error, "No se abre el disco de datos"); goto out; }
	  for (u64 i = png_n; i < ((png_n + 511) & ~511ull); i++) png_buf[i] = 0;
	  if (D->escribir(n, png_buf, png_n)) { put_s(CP->ultima, n); CP->hechas++; CP->error[0] = 0; } else put_s(CP->error, "No se ha podido guardar");
	  D->cerrar(); }
out:
	if (rgb) K->free(rgb, rp); if (png_buf) K->free(png_buf, op); png_buf = 0;
}
static void backup(int automatic);
static void cap_task(void *arg) {
	(void)arg; u32 tail = SCN ? SCN->head : 0, e0 = 0;
	for (;;) {
		K->dormir(20);
		while (SCN && tail != SCN->head) { u8 c = SCN->ring[tail & 63]; tail++; if (c == 0xe0) { e0 = 1; continue; } if (e0 && c == 0x37) capture(); e0 = 0; }
		if (CP->pedir_at && K->ticks() >= CP->pedir_at) { CP->pedir_at = 0; capture(); }
	}
}
static void copy_task(void *arg) { (void)arg; backup(1); }
/* The backup runs in the copy that stays in memory (the window's copy goes when it closes). */
static void start_copy(void) { if (!CAPS.copiando) K->tarea(copy_task, 0, 32); }
/* ---- Minimising (include/minimo.h), in the copy that stays in memory ---- */
static struct Minimo MN;
static int mn_mine(void) { int t = K->tarea_actual(); for (u32 i = 0; i < MINIMO_MAX; i++) if (MN.v[i].estado && MN.v[i].tarea == t) return (int)i; return -1; }
static int mn_puede(void) { return mn_mine() >= 0; }
static void mn_espera(u32 i) { while (MN.v[i].estado == 1) K->dormir(15); }
static void mn_task(void *a) {
	struct MinimoVentana *v = &MN.v[(u64)a];
	v->tarea = K->tarea_actual();
	K->run(v->palabra, v->args);
	v->tarea = -1; v->estado = 0;
}
static void mn_volver(u32 i) { if (i < MINIMO_MAX && MN.v[i].estado == 2) { MN.v[i].estado = 1; mn_espera(i); } }
static void mn_lanzar(const char *palabra, const char *args, const char *titulo) {
	u32 i;
	for (i = 0; i < MINIMO_MAX; i++) if (MN.v[i].estado == 2 && same(MN.v[i].palabra, palabra) && same(MN.v[i].args, args)) { mn_volver(i); return; }
	for (i = 0; i < MINIMO_MAX && MN.v[i].estado; i++) {}
	if (i == MINIMO_MAX) { K->run(palabra, args); return; }
	struct MinimoVentana *v = &MN.v[i];
	cat0(v->palabra, 0, palabra, sizeof v->palabra); cat0(v->args, 0, args, sizeof v->args); cat0(v->titulo, 0, titulo, sizeof v->titulo);
	v->tarea = -1; v->estado = 1;
	if (K->tarea((void *)mn_task, (void *)(u64)i, 64) < 0) { v->estado = 0; K->run(palabra, args); return; }
	mn_espera(i);
}
static int mn_minimizar(void) {
	int i = mn_mine(); if (i < 0) return 0;
	u64 n = (u64)P.stride * P.height, pages = (n * 4 + 4095) / 4096; u32 *c = K->alloc(pages); if (!c) return 0;
	for (u64 j = 0; j < n; j++) c[j] = P.fb[j];
	MN.v[i].estado = 2;
	while (MN.v[i].estado == 2) K->dormir(30);
	for (u64 j = 0; j < n; j++) P.fb[j] = c[j];
	K->free(c, pages); return 1;
}
static void start_resident(int boot) {
	CP = (struct Cap *)K->find("util.captura");
	if (CP && CP->magic == CAP_MAGIC) return;
	CP = &CAPS; CAPS.magic = CAP_MAGIC; CAPS.copiar = start_copy; SCN = (volatile struct Teclas *)K->find("teclas.scan");
	K->publish("util.captura", (u64)&CAPS); K->keep();
	MN.magic = MINIMO_MAGIC; MN.version = 1; MN.lanzar = mn_lanzar; MN.volver = mn_volver; MN.puede = mn_puede; MN.minimizar = mn_minimizar;
	K->publish("ventana.min", (u64)&MN);
	K->tarea(cap_task, 0, 32);
	if (boot) {
		cfg_load();
		if (C.serv_auto) K->run("servicio", "fondo");
		if (C.copia_auto) { char t[16]; stamp(t, sizeof t); t[6] = 0; if (!same(t, C.copia_dia)) K->tarea(copy_task, 0, 32); }
	}
}

/* ---- Backups ---- */
static int keep_out(const char *n) {
	return starts(n, "Copias/") || starts(n, "Grabaciones/") || starts(n, "Capturas/") || starts(n, "Fuentes/") || ends_ci(n, ".gguf") || ends_ci(n, ".kv") || same(n, "modulos.espera");
}
/* The copies on the disk (their folder names, Copias/AAMMDD_HHMMSS/), and the oldest one deleted. */
static char seen[64][16]; static u32 ns;
static void copies_list(void) {
	ns = 0;
	for (u32 i = 0; i < D->total; i++) if (D->dir[i].used && starts(D->dir[i].name, "Copias/")) { const char *s = D->dir[i].name + 7; char f[16]; u32 j = 0; while (s[j] && s[j] != '/' && j < 15) { f[j] = s[j]; j++; } f[j] = 0; u32 q = 0; while (q < ns && !same(seen[q], f)) q++; if (q == ns && ns < 64) { for (u32 z = 0; z <= j; z++) seen[ns][z] = f[z]; ns++; } }
}
static void delete_oldest(void) {
	if (!ns) return;
	u32 old = 0; for (u32 q = 1; q < ns; q++) { const char *a = seen[q], *b = seen[old]; while (*a && *a == *b) { a++; b++; } if ((u8)*a < (u8)*b) old = q; }
	char pre[32]; u32 pk = cat0(pre, 0, "Copias/", 32); pk = cat0(pre, pk, seen[old], 32); cat0(pre, pk, "/", 32);
	for (u32 i = 0; i < D->total; i++) if (D->dir[i].used && starts(D->dir[i].name, pre)) { char nm[96]; for (u32 z = 0; z < 96; z++) nm[z] = D->dir[i].name[z]; D->borrar(nm); }
	for (u32 z = 0; z < 16; z++) seen[old][z] = seen[ns - 1][z]; ns--;
}
static void backup(int automatic) {
	if (CP && CP->copiando) return;
	if (CP) { CP->copiando = 1; CP->copia_n = 0; CP->copia_total = 0; }
	char msg[96] = ""; dir_snap();
	char t[16]; stamp(t, sizeof t); char base[40]; u32 bk = cat0(base, 0, "Copias/", 40); bk = cat0(base, bk, t, 40); cat0(base, bk, "/", 40);
	u32 total = 0; u64 need = 0; for (u32 i = 0; i < NE; i++) if (!keep_out(E[i].name) && E[i].bytes <= (64ull << 20)) { total++; need += (E[i].bytes + 511) / 512; }
	if (CP) CP->copia_total = total;
	/* A piece of 1 MiB at a time (2026-11-27: one read of a whole 60 MB file never came back on the HP). */
	u64 bp = (1ull << 20) / 4096; u8 *buf = K->alloc(bp); u32 done = 0, failed = 0; u64 bytes = 0;
	if (!buf || (u64)buf + bp * 4096 > 0x100000000ull) { cat(msg, 0, "Sin memoria para la copia", 96); if (buf) K->free(buf, bp); goto out; }
	if (!disk()) { cat(msg, 0, "No se abre el disco de datos", 96); K->free(buf, bp); goto out; }
	/* The oldest copies go first until there is room for the new one (2026-11-28: they went after copying, when the
	 * disk was already full, and the copy failed at each boot). 2026-12-20: what counts is the space, not how many
	 * files: five copies at most, and a twentieth of the disk always left free. */
	const u32 maxc = 5; u64 spare = D->sectors / 20;
	copies_list();
	while (ns && (ns >= maxc || D->libre() < need + spare)) delete_oldest();
	if (!NE || D->libre() < need + spare) {
		u32 k = cat(msg, 0, NE ? "Copia no hecha: queda poco sitio en el disco (" : "Copia no hecha: no se puede leer la lista de archivos (", 96); k = catsize(msg, k, D->libre() * 512, 96); cat(msg, k, " libres)", 96);
		D->cerrar(); K->free(buf, bp);
		cfg_load(); for (u32 z = 0; z < 6; z++) C.copia_dia[z] = t[z]; C.copia_dia[6] = 0; cfg_save();   /* not again at every boot */
		goto out;
	}
	for (u32 i = 0; i < NE; i++) {
		struct Ent *e = &E[i]; if (keep_out(e->name) || e->bytes > (64ull << 20)) continue;
		char n[160]; u32 k = cat0(n, 0, base, 160); k = cat0(n, k, e->name, 160); if (k > 95) { failed++; continue; }
		u32 sec = (u32)((e->bytes + 511) / 512); int ok;
		if (!sec) ok = D->escribir(n, buf, 0);
		else {
			u64 to = D->reservar(e->bytes); ok = to != 0;
			for (u32 s = 0; s < sec && ok; s += 2048) { u32 c = sec - s > 2048 ? 2048 : sec - s; ok = D->leer(e->lba + s, buf, c) && D->escribir_lba(to + s, buf, c); }
			if (ok) ok = D->anotar(n, to, e->bytes);
		}
		if (ok) { done++; bytes += e->bytes; } else failed++;
		if (CP) CP->copia_n = done + failed;
		K->ceder();
	}
	/* The last ones only. */
	copies_list();
	while (ns > maxc) delete_oldest();
	D->cerrar(); K->free(buf, bp);
	{ u32 k = cat(msg, 0, "Copia ", 96); k = cat(msg, k, t, 96); k = cat(msg, k, ": ", 96); k = catn(msg, k, done, 96); k = cat(msg, k, " archivos, ", 96); k = catsize(msg, k, bytes, 96); if (failed) { k = cat(msg, k, ", fallos ", 96); catn(msg, k, failed, 96); } }
	if (!failed || done) { cfg_load(); for (u32 z = 0; z < 6; z++) C.copia_dia[z] = t[z]; C.copia_dia[6] = 0; cfg_save(); }
out:
	(void)automatic;
	if (CP) { put_s(CP->copia_msg, msg); CP->copiando = 0; }
}

/* ---- The window ---- */
static u32 k_, wx, wy, ww, wh; static u32 *wsave; static u64 wsave_pages;
#define PW 12u
#define PH 18u
static u32 pxx, pyy, pon, pund[PW * PH], pbut;
struct Hit { u32 id, x, y, w, h; };
static struct Hit HT[64]; static u32 NH;
static void rect(u32 x0, u32 y0, u32 w, u32 h, u32 c) { for (u32 j = 0; j < h; j++) for (u32 i = 0; i < w; i++) px_set(x0 + i, y0 + j, c); }
static void txt(u32 x, u32 y, const char *t, u32 c) {
	t = idioma_tr(K, t);   /* include/idioma.h */
	while (*t) { u16 rows[16]; u32 w = idioma_letra16(K, &t, rows);
		for (u32 r = 0; r < 16; r++) { u32 b = rows[r]; if (!b) continue; for (u32 i = 0; i < w; i++) if (b & (0x8000u >> i)) for (u32 a = 0; a < k_; a++) for (u32 e = 0; e < k_; e++) px_set(x + i * k_ + e, y + r * k_ + a, c); }
		x += w * k_; }
}
/* At most n letters (the rest as ".."). */
static void txtn(u32 x, u32 y, const char *t, u32 n, u32 c) { char b[128]; t = idioma_tr(K, t); u32 l = slen(t); if (n < l && n > 3 && t[n - 3] >= 1 && t[n - 3] <= 8) n--; if (n > 127) n = 127; u32 i = 0; for (; i < l && i < n; i++) b[i] = t[i]; b[i] = 0; if (l > n && n > 2) { b[n - 1] = '.'; b[n - 2] = '.'; } txt(x, y, b, c); }
static u32 shape(u32 x, u32 y) { if (y < 12) return x > y ? 0 : (x == 0 || x == y || y == 11) ? 1 : 2; if (y < PH && x >= 3 && x <= 6) return (x == 3 || x == 6 || y == PH - 1) ? 1 : 2; return 0; }
static void ptr_hide(void) { if (!pon) return; for (u32 j = 0; j < PH; j++) for (u32 i = 0; i < PW; i++) if (shape(i, j)) px_set(pxx + i, pyy + j, pund[j * PW + i]); pon = 0; }
static void draw_end(void);
static void ptr_show(void) { draw_end(); if (pon) return; for (u32 j = 0; j < PH; j++) for (u32 i = 0; i < PW; i++) { u32 s = shape(i, j); if (s) { pund[j * PW + i] = px_get(pxx + i, pyy + j); px_set(pxx + i, pyy + j, s == 1 ? 0 : 0xffffff); } } pon = 1; }
static void hit(u32 id, u32 x, u32 y, u32 w, u32 h) { if (NH < 64) { HT[NH].id = id; HT[NH].x = x; HT[NH].y = y; HT[NH].w = w; HT[NH].h = h; NH++; } }
/* Kinds: 0 light, 1 dark (the main one), 2 red, 3 marked. */
static void button(u32 id, u32 x, u32 y, u32 w, const char *label, u32 kind) {
	u32 k = k_, h = 28 * k; static const u32 bg[4] = {0xe2e8f0, 0x1e293b, 0xdc2626, 0x0f766e}, fg[4] = {0x1b2333, 0xffffff, 0xffffff, 0xffffff};
	rect(x, y, w, h, bg[kind]); rect(x, y + h - k, w, k, kind ? 0x22d3ee : 0x94a3b8);
	u32 tw = idioma_celdas(K, label) * 8 * k; txt(x + (w > tw ? (w - tw) / 2 : 0), y + (h - 16 * k) / 2, label, fg[kind]); hit(id, x, y, w, h);
}
/* Everything is drawn off the screen and copied in one go (user, 2026-11-27: "redibuja la pantalla
 * constantemente"): frame() starts a drawing, ptr_show() of the tool ends it. */
static u32 *back; static u64 back_pages; static volatile u32 *real_fb; static u32 drawing;
static void draw_begin(void) { if (drawing || !back) return; ptr_hide(); real_fb = P.fb; P.fb = (volatile u32 *)(back - (u64)wy * P.stride); drawing = 1; }
static void draw_end(void) {
	if (!drawing) return; P.fb = real_fb; drawing = 0;
	u32 w = ww + 8 * k_, h = wh + 8 * k_;
	for (u32 j = 0; j < h && wy + j < P.height; j++) { u32 *d = (u32 *)(P.fb + (u64)(wy + j) * P.stride + wx); const u32 *s = back + (u64)j * P.stride + wx; u64 n = w; __asm__ volatile("rep movsl" : "+D"(d), "+S"(s), "+c"(n) :: "memory"); }
}
enum {W_CLOSE = 990, W_MIN = 991};
static void frame(const char *title) {
	u32 k = k_; NH = 0; ptr_hide(); draw_begin();
	rect(wx + 4 * k, wy + 4 * k, ww, wh, 0x334155); rect(wx, wy, ww, wh, 0xf8fafc);
	rect(wx, wy, ww, 34 * k, 0x0f172a); rect(wx, wy + 34 * k, ww, k, 0x22d3ee);
	txt(wx + 14 * k, wy + 9 * k, title, 0xffffff); 
	/* 2026-12-18: "-" and X, as in the other programs. */
	u32 bx = wx + ww - 44 * k; rect(bx, wy, 44 * k, 34 * k, 0xc42b1c); txt(bx + 18 * k, wy + 9 * k, "X", 0xffffff); hit(W_CLOSE, bx, wy, 44 * k, 34 * k);
	if (ventana_puede()) { bx -= 44 * k; rect(bx, wy, 44 * k, 34 * k, 0x334155); rect(bx + 15 * k, wy + 17 * k, 14 * k, 2 * k, 0xffffff); hit(W_MIN, bx, wy, 44 * k, 34 * k); }
}
static void line(u32 row, const char *t, u32 c) { txtn(wx + 20 * k_, wy + 48 * k_ + row * 20 * k_, t, (ww - 40 * k_) / (8 * k_), c); }
static void win_open(void) {
	k_ = P.width >= 1600 ? 2 : 1; ww = 760 * k_; wh = 540 * k_; if (ww > P.width - 16) ww = P.width - 16; if (wh > P.height - 16) wh = P.height - 16;
	wx = (P.width - ww) / 2; wy = (P.height - wh) / 2;
	wsave_pages = ((u64)(ww + 8 * k_) * (wh + 8 * k_) * 4 + 4095) / 4096; wsave = K->alloc(wsave_pages);
	if (wsave) for (u32 j = 0; j < wh + 8 * k_; j++) for (u32 i = 0; i < ww + 8 * k_; i++) wsave[j * (ww + 8 * k_) + i] = px_get(wx + i, wy + j);
	/* The drawing area: the window's rows, whole, starting as the screen under it. */
	back_pages = ((u64)(wh + 8 * k_) * P.stride * 4 + 4095) / 4096; back = K->alloc(back_pages);
	if (back && wsave) for (u32 j = 0; j < wh + 8 * k_; j++) for (u32 i = 0; i < ww + 8 * k_; i++) back[(u64)j * P.stride + wx + i] = wsave[j * (ww + 8 * k_) + i];
	else if (back) { K->free(back, back_pages); back = 0; }
	pxx = (u32)raton->x; pyy = (u32)raton->y; pbut = raton->buttons; teclas_vaciar();
}
static void win_close(void) {
	draw_end(); ptr_hide();
	if (back) { K->free(back, back_pages); back = 0; }
	if (wsave) { for (u32 j = 0; j < wh + 8 * k_; j++) for (u32 i = 0; i < ww + 8 * k_; i++) px_set(wx + i, wy + j, wsave[j * (ww + 8 * k_) + i]); K->free(wsave, wsave_pages); wsave = 0; }
	teclas_vaciar();
}
/* The next thing that happens: a key (its set-1 code), a click (0x1000 + id; 0x2000 + id when it is the second
 * on the same thing in a short time), or 0 every quarter of a second. */
#define CLICK 0x1000
#define TWICE 0x2000
static u64 last_click; static u32 last_id = ~0u;
static u32 event(void) {
	u64 t0 = K->ticks();
	for (;;) {
		int c = tecla_cruda();
		if (c == 0xe0) continue;
		if (c >= 0 && c < 0x80) return (u32)c;
		u32 nx = (u32)raton->x, ny = (u32)raton->y, b = raton->buttons, pressed = b & ~pbut & 1; pbut = b;
		if (nx != pxx || ny != pyy) { ptr_hide(); pxx = nx; pyy = ny; ptr_show(); }
		if (pressed) for (u32 i = NH; i-- > 0;) if (pxx >= HT[i].x && pxx < HT[i].x + HT[i].w && pyy >= HT[i].y && pyy < HT[i].y + HT[i].h) {
			u64 now = K->ticks(); u32 id = HT[i].id, twice = id == last_id && now - last_click < 450; last_id = twice ? ~0u : id; last_click = now;
			if (id == W_CLOSE) return 0x01;
			if (id == W_MIN) { ptr_hide(); ventana_minimizar(); ptr_show(); last_id = ~0u; return 0; }
			return (twice ? TWICE : CLICK) + id;
		}
		if (K->ticks() - t0 >= 250) return 0;
		__asm__ volatile("hlt");
	}
}
static int closing(u32 e) { if (e == 0x3b) K->publish("lamas.f1", 1); return e == 0x01 || e == 0x3b; }
/* A list of rows from row r0 of the window: the visible part, the marked one, a bar when it does not fit. */
#define ROWS 16u
static void list(u32 r0, u32 n, u32 sel, u32 top, void (*row)(u32 i, char *out, u32 *color)) {
	u32 k = k_, x = wx + 16 * k, w = ww - 32 * k;
	rect(x, wy + 44 * k + r0 * 20 * k, w, ROWS * 20 * k + 4 * k, 0xffffff);
	for (u32 i = 0; i < ROWS && top + i < n; i++) {
		u32 y = wy + 46 * k + (r0 + i) * 20 * k, c = 0x1b2333; char t[160]; row(top + i, t, &c);
		if (top + i == sel) rect(x, y - 2 * k, w, 20 * k, 0xbfdbfe);
		txtn(x + 6 * k, y, t, (w - 20 * k) / (8 * k), c); hit(100 + top + i, x, y - 2 * k, w, 20 * k);
	}
	if (n > ROWS) { u32 hh = ROWS * 20 * k, th = hh * ROWS / n, ty = wy + 44 * k + r0 * 20 * k + (u32)((u64)(hh - th) * top / (n - ROWS)); rect(x + w - 4 * k, ty, 3 * k, th, 0x94a3b8); }
}
/* Arrows, page keys and clicks on a list: 1 when the mark moved. */
static int list_keys(u32 e, u32 n, u32 *sel, u32 *top) {
	u32 s = *sel;
	if (e == 0x48 && s) s--; else if (e == 0x50 && s + 1 < n) s++;
	else if (e == 0x49) s = s > ROWS ? s - ROWS : 0; else if (e == 0x51) s = s + ROWS < n ? s + ROWS : (n ? n - 1 : 0);
	else if (e == 0x47) s = 0; else if (e == 0x4f) s = n ? n - 1 : 0;
	else if ((e & 0xf000) && (e & 0xfff) >= 100 && (e & 0xfff) - 100 < n) s = (e & 0xfff) - 100;
	else return 0;
	*sel = s; if (s < *top) *top = s; else if (s >= *top + ROWS) *top = s - ROWS + 1; return 1;
}
static int yes_no(const char *question) {
	u32 k = k_, x = wx + 60 * k, y = wy + wh / 2 - 50 * k, w = ww - 120 * k;
	ptr_hide(); rect(x + 3 * k, y + 3 * k, w, 100 * k, 0x334155); rect(x, y, w, 100 * k, 0xfef3c7); txtn(x + 14 * k, y + 16 * k, question, (w - 28 * k) / (8 * k), 0x1b2333);
	u32 keep = NH; button(900, x + 14 * k, y + 58 * k, 120 * k, "S\241 (Intro)", 2); button(901, x + 144 * k, y + 58 * k, 120 * k, "No (Esc)", 0); ptr_show();
	for (;;) { u32 e = event(); if (e == 0x1c || e == CLICK + 900 || e == 0x1f) { NH = keep; return 1; } if (e == 0x01 || e == CLICK + 901 || e == 0x31) { NH = keep; return 0; } }
}

/* ---- 1. Servicio ---- */
static struct Servicio *serv(void) { struct Servicio *s = (struct Servicio *)K->find("servicio"); return s && s->magic == SERVICIO_MAGIC ? s : 0; }
static void t_servicio(void) {
	cfg_load();
	for (;;) {
		struct Servicio *s = serv(); char t[128]; u32 k;
		frame("Servicio: conexi\242n con el Lenovo");
		const char *st = !s || !s->estado ? "Apagado" : s->estado == 1 ? "Llamando al Lenovo..." : "Conectado con el Lenovo";
		k = cat(t, 0, "Estado: ", 128); k = cat(t, k, st, 128); if (s && s->estado) { k = cat(t, k, "  (", 128); k = cat(t, k, s->equipo, 128); k = cat(t, k, ", \242rdenes ", 128); k = catn(t, k, s->ordenes, 128); cat(t, k, ")", 128); }
		line(0, t, s && s->estado == 2 ? 0x15803d : s && s->estado ? 0xb45309 : 0x334155);
		line(1, "Funciona en segundo plano: Minimizar (o Esc) cierra la ventana y sigue conectado.", 0x64748b);
		/* The last lines of its log. */
		if (s) { u32 n = s->reg_n, from = n > SERV_LOG ? n - SERV_LOG : 0, lines = 0; static char L[12][100]; u32 nl = 0, c = 0; char cur[100];
		  for (u32 i = from; i < n; i++) { char ch = s->registro[i % SERV_LOG]; if (ch == '\n' || c == 98) { cur[c] = 0; for (u32 z = 0; z <= c; z++) L[nl % 12][z] = cur[z]; nl++; c = 0; if (ch == '\n') continue; } cur[c++] = ch; }
		  lines = nl > 12 ? 12 : nl; for (u32 i = 0; i < lines; i++) line(3 + i, L[(nl - lines + i) % 12], 0x334155); }
		u32 by = wy + wh - 44 * k_;
		if (s && s->estado) button(1, wx + 20 * k_, by, 200 * k_, "Desconectar", 2); else button(1, wx + 20 * k_, by, 200 * k_, "Conectar", 1);
		button(2, wx + 236 * k_, by, 330 * k_, C.serv_auto ? "Conectar al arrancar: S\241" : "Conectar al arrancar: No", C.serv_auto ? 3 : 0);
		/* 2026-11-28 (user: "ha de tener la posibilidad de minimizarse para que realmente trabaje en segundo plano"). */
		button(3, wx + 582 * k_, by, 160 * k_, "Minimizar", 1);
		ptr_show();
		/* Drawn again only when its state or its log changes. */
		u32 e, est0 = s ? s->estado : 0, n0 = s ? s->reg_n : 0; while (!(e = event())) { struct Servicio *s2 = serv(); if ((s2 ? s2->estado : 0) != est0 || (s2 ? s2->reg_n : 0) != n0) break; }
		if (closing(e) || e == CLICK + 3) return;   /* the link stays: it is SERVICIO.MOD's own task */
		if (e == CLICK + 1 || e == 0x1c) { if (s && s->estado) s->quiere_parar = 1; else K->run("servicio", "fondo"); }
		if (e == CLICK + 2) { C.serv_auto = !C.serv_auto; cfg_save(); }
	}
}

/* ---- 2. Captura de pantalla ---- */
static void t_captura(void) {
	start_resident(0);
	for (;;) {
		char t[128]; u32 k;
		frame("Captura de pantalla");
		line(0, "Pulsa la tecla Impr Pant en cualquier pantalla: se guarda una foto", 0x334155);
		line(1, "de toda la pantalla en Capturas/ (PNG).", 0x334155);
		k = cat(t, 0, "Capturas hechas desde que se encendi\242: ", 128); catn(t, k, CP->hechas, 128); line(3, t, 0x334155);
		if (CP->ultima[0]) { k = cat(t, 0, "Ultima: ", 128); cat(t, k, CP->ultima, 128); line(4, t, 0x15803d); }
		if (CP->error[0]) line(5, CP->error, 0xb91c1c);
		u32 by = wy + wh - 44 * k_;
		button(1, wx + 20 * k_, by, 260 * k_, "Capturar dentro de 5 s", 1);
		if (CP->ultima[0]) button(2, wx + 296 * k_, by, 160 * k_, "Ver la \243ltima", 0);
		ptr_show();
		u32 e, h = CP->hechas; while (!(e = event())) if (CP->hechas != h) break;
		if (closing(e)) return;
		if (e == CLICK + 1 || e == 0x1c) { CP->pedir_at = K->ticks() + 5000; return; }
		if (e == CLICK + 2 && CP->ultima[0]) { win_close(); K->run("imagenes", CP->ultima); win_open(); }
	}
}

/* ---- 3. Registros ---- */
static u32 NL;
static void reg_row(u32 i, char *o, u32 *c) { struct Ent *e = &E[LI[i]]; u32 k = cat0(o, 0, e->name, 160); while (k < 60) o[k++] = ' '; o[k] = 0; catsize(o, k, e->bytes, 160); (void)c; }
static void t_registros(void) {
	u32 sel = 0, top = 0;
	dir_snap(); NL = 0;
	for (u32 i = 0; i < NE; i++) if (has_ci(E[i].name, "registro") || ends_ci(E[i].name, ".log")) LI[NL++] = i;
	for (u32 i = 1; i < NL; i++) { u32 v = LI[i], j = i; while (j && (({ const char *a = E[v].name, *b = E[LI[j - 1]].name; while (*a && *a == *b) { a++; b++; } (u8)*a < (u8)*b; }))) { LI[j] = LI[j - 1]; j--; } LI[j] = v; }
	for (;;) {
		frame("Registros");
		line(0, NL ? "Los registros que dejan los m\242dulos. Intro o doble clic lo abre." : "No hay registros en el disco de datos.", 0x334155);
		list(1, NL, sel, top, reg_row);
		u32 by = wy + wh - 44 * k_; if (NL) button(1, wx + 20 * k_, by, 160 * k_, "Abrir", 1);
		ptr_show();
		u32 e; while (!(e = event())) {} if (closing(e)) return;
		if (list_keys(e, NL, &sel, &top) && !(e & TWICE)) continue;
		if (NL && (e == 0x1c || e == CLICK + 1 || (e & TWICE))) { char a[128]; u32 k = cat0(a, 0, "archivos ", 128); cat0(a, k, E[LI[sel]].name, 128); win_close(); K->run("editor", a); win_open(); }
	}
}

/* ---- 4. Tareas en marcha ---- */
#define NT 8u
static u32 task_state(u32 i, char *o) {
	u32 k = 0, can = 0; o[0] = 0;
	if (i == 0) { const struct Ia *a = (const struct Ia *)K->find("ia"); k = cat(o, 0, "IA: ", 128); if (!a || a->magic != IA_SRV_MAGIC) cat(o, k, "no arrancada", 128); else { k = cat(o, k, a->ocupada ? "trabajando" : a->cargada ? "lista" : "sin modelo", 128); if (a->modelo[0]) { k = cat(o, k, " (", 128); k = cat(o, k, a->modelo, 128); cat(o, k, ")", 128); } } }
	if (i == 1) { struct Servicio *s = serv(); k = cat(o, 0, "Servicio (Lenovo): ", 128); cat(o, k, !s || !s->estado ? "apagado" : s->estado == 1 ? "llamando" : "conectado", 128); can = s && s->estado; }
	if (i == 2) { struct Grab *g = (struct Grab *)K->find("grabar"); k = cat(o, 0, "Grabaci\242n de pantalla: ", 128); cat(o, k, !g || g->magic != GRAB_MAGIC || !g->estado ? "parada" : g->estado == 1 ? "grabando" : "guardando", 128); can = g && g->magic == GRAB_MAGIC && g->estado == 1; }
	if (i == 3) { struct Video *v = (struct Video *)K->find("video"); k = cat(o, 0, "V\241deo: ", 128); can = v && v->magic == VIDEO_MAGIC && v->sonando(); cat(o, k, can ? "reproduciendo" : "parado", 128); }
	if (i == 4) { struct Audio *a = (struct Audio *)K->find("audio"); k = cat(o, 0, "M\243sica y sonido: ", 128); can = a && a->magic == AUDIO_MAGIC && a->sonando && a->sonando(); cat(o, k, can ? "sonando" : a && a->magic == AUDIO_MAGIC ? "en silencio" : "sin tarjeta de sonido", 128); }
	if (i == 5) { struct Tarjeta *w = (struct Tarjeta *)K->find("wifi.tarjeta"); k = cat(o, 0, "Wi-Fi: ", 128); if (!w || w->magic != TARJETA_MAGIC) cat(o, k, "sin adaptador", 128); else { k = cat(o, k, w->state == 2 ? "conectado" : "sin conectar", 128); k = cat(o, k, ", enviados ", 128); k = catn(o, k, w->tx, 128); k = cat(o, k, ", recibidos ", 128); catn(o, k, w->rx, 128); } }
	if (i == 6) { struct Red *r = (struct Red *)K->find("red"); k = cat(o, 0, "Red: ", 128); if (!r || r->magic != RED_MAGIC) cat(o, k, "no arrancada", 128); else { k = catn(o, k, r->abiertas ? (u64)r->abiertas() : 0, 128); cat(o, k, " conexiones abiertas", 128); } }
	if (i == 7) { struct Cap *c = (struct Cap *)K->find("util.captura"); k = cat(o, 0, "Capturas y copias: ", 128); if (!c || c->magic != CAP_MAGIC) cat(o, k, "tecla Impr Pant apagada", 128); else { k = cat(o, k, "Impr Pant activa", 128); if (c->copiando) { k = cat(o, k, ", copiando ", 128); k = catn(o, k, c->copia_n, 128); k = cat(o, k, "/", 128); catn(o, k, c->copia_total, 128); } } }
	return can;
}
static void task_row(u32 i, char *o, u32 *c) { if (task_state(i, o)) *c = 0x15803d; }
static u32 tasks_hash(void) { u32 h = 2166136261u; char t[128]; for (u32 i = 0; i < NT; i++) { task_state(i, t); for (u32 j = 0; t[j]; j++) h = (h ^ (u8)t[j]) * 16777619u; } return h; }
static void t_tareas(void) {
	u32 sel = 0, top = 0;
	for (;;) {
		frame("Tareas en marcha");
		line(0, "Lo que funciona en segundo plano. Supr o \"Parar\" para lo que se puede parar.", 0x334155);
		list(1, NT, sel, top, task_row);
		char t[128]; u32 can = task_state(sel, t), by = wy + wh - 44 * k_;
		if (can) button(1, wx + 20 * k_, by, 160 * k_, "Parar", 2);
		ptr_show();
		/* Drawn again only when what a row says changes. */
		u32 e, h0 = tasks_hash(); while (!(e = event())) if (tasks_hash() != h0) break; if (closing(e)) return;
		if (list_keys(e, NT, &sel, &top)) continue;
		if ((e == CLICK + 1 || e == 0x53) && can) {
			if (sel == 1) { struct Servicio *s = serv(); if (s) s->quiere_parar = 1; }
			if (sel == 2) { struct Grab *g = (struct Grab *)K->find("grabar"); if (g) g->parar(); }
			if (sel == 3) { struct Video *v = (struct Video *)K->find("video"); if (v) v->parar(); }
			if (sel == 4) { struct Audio *a = (struct Audio *)K->find("audio"); if (a && a->parar) a->parar(); }
		}
	}
}

/* ---- 5. Disco ---- */
static void disk_row(u32 i, char *o, u32 *c) { struct Ent *e = &E[LI[i]]; u32 k = catsize(o, 0, e->bytes, 160); while (k < 12) o[k++] = ' '; o[k] = 0; cat0(o, k, e->name, 160); if (ends_ci(e->name, ".gguf")) *c = 0x7c3aed; }
static void t_disco(void) {
	u32 sel = 0, top = 0, again = 1; u64 used = 0, whole = 0;
	for (;;) {
		if (again) {
			again = 0; dir_snap(); NL = 0; used = 0; for (u32 i = 0; i < NE; i++) { LI[NL++] = i; used += E[i].bytes; }
			u32 gap = 1; while (gap < NL / 3) gap = gap * 3 + 1;
			for (; gap; gap /= 3) for (u32 i = gap; i < NL; i++) { u32 v = LI[i], j = i; while (j >= gap && E[LI[j - gap]].bytes < E[v].bytes) { LI[j] = LI[j - gap]; j -= gap; } LI[j] = v; }
			whole = D ? D->sectors * 512 : 0; if (sel >= NL) sel = NL ? NL - 1 : 0; if (top > sel) top = sel;
		}
		frame("Disco");
		char t[128]; u32 k = cat(t, 0, "Disco ", 128); k = catsize(t, k, whole, 128); k = cat(t, k, ";  datos: ", 128); k = catn(t, k, NE, 128); k = cat(t, k, " archivos, ", 128); k = catsize(t, k, used, 128);
		k = cat(t, k, " usados, libres unos ", 128); catsize(t, k, whole > used + (32ull << 20) ? whole - used - (32ull << 20) : 0, 128); line(0, t, 0x334155);
		list(1, NL, sel, top, disk_row);
		u32 by = wy + wh - 44 * k_; if (NL) button(1, wx + 20 * k_, by, 160 * k_, "Borrar", 2);
		txt(wx + 196 * k_, by + 6 * k_, "Los modelos de la IA (.gguf) van en morado.", 0x64748b);
		ptr_show();
		u32 e; while (!(e = event())) {} if (closing(e)) return;
		if (list_keys(e, NL, &sel, &top)) continue;
		if (NL && (e == CLICK + 1 || e == 0x53)) {
			struct Ent *en = &E[LI[sel]]; char q[200]; u32 qk = cat(q, 0, "\250Borrar ", 200); qk = cat0(q, qk, en->name, 200); qk = cat(q, qk, " (", 200); qk = catsize(q, qk, en->bytes, 200); cat(q, qk, ")? No se puede deshacer.", 200);
			if (yes_no(q) && disk()) { D->borrar(en->name); D->cerrar(); again = 1; }
		}
	}
}

/* ---- 6. Copias de seguridad ---- */
static void t_copias(void) {
	start_resident(0); cfg_load();
	for (;;) {
		frame("Copias de seguridad");
		line(0, "Copia los archivos del disco de datos en Copias/FECHA/ (sin los modelos de", 0x334155);
		line(1, "la IA, las fuentes, las grabaciones, las capturas ni las otras copias).", 0x334155);
		line(2, "Se guardan las 5 \243ltimas.", 0x334155);
		char t[128]; u32 k;
		if (C.copia_dia[0]) { k = cat(t, 0, "Ultima copia: d\241a ", 128); cat(t, k, C.copia_dia, 128); line(4, t, 0x334155); } else line(4, "Todav\241a no hay ninguna copia.", 0x334155);
		if (CP->copiando) { k = cat(t, 0, "Copiando: ", 128); k = catn(t, k, CP->copia_n, 128); k = cat(t, k, " de ", 128); catn(t, k, CP->copia_total, 128); line(5, t, 0xb45309); }
		else if (CP->copia_msg[0]) line(5, CP->copia_msg, 0x15803d);
		u32 by = wy + wh - 44 * k_;
		button(1, wx + 20 * k_, by, 220 * k_, CP->copiando ? "Copiando..." : "Hacer una copia ahora", 1);
		button(2, wx + 256 * k_, by, 380 * k_, C.copia_auto ? "Una al d\241a al arrancar: S\241" : "Una al d\241a al arrancar: No", C.copia_auto ? 3 : 0);
		ptr_show();
		u32 e, c0 = CP->copiando, n0 = CP->copia_n; while (!(e = event())) if (CP->copiando != c0 || CP->copia_n != n0) break;
		if (closing(e)) return;
		if ((e == CLICK + 1 || e == 0x1c) && !CP->copiando) CP->copiar();
		if (e == CLICK + 2) { cfg_load(); C.copia_auto = !C.copia_auto; cfg_save(); }
		if (!CP->copiando) cfg_load();
	}
}

/* ---- 7. Prueba de red ---- */
static char RL[8][100]; static u32 NRL;
static void rline(const char *s) { if (NRL < 8) { u32 i = 0; for (; s[i] && i < 99; i++) RL[NRL][i] = s[i]; RL[NRL][i] = 0; NRL++; } }
static void ip_txt(char *o, u32 *k, u32 v) { for (int i = 3; i >= 0; i--) { *k = catn(o, *k, (v >> (i * 8)) & 255, 128); if (i) *k = cat(o, *k, ".", 128); } }
static void red_draw(const char *doing) {
	frame("Prueba de red"); char t[128]; u32 k;
	struct Red *r = (struct Red *)K->find("red"); struct Tarjeta *c = (struct Tarjeta *)K->find("tarjeta"), *w = (struct Tarjeta *)K->find("wifi.tarjeta");
	k = cat(t, 0, "Cable: ", 128); if (!c || c->magic != TARJETA_MAGIC) cat(t, k, "sin tarjeta", 128); else { k = cat(t, k, c->state == 2 && c->link ? "con enlace" : c->state == 2 ? "sin cable" : "parada", 128); if (c->link) { k = cat(t, k, ", ", 128); k = catn(t, k, c->speed, 128); cat(t, k, " Mb/s", 128); } } line(0, t, 0x334155);
	k = cat(t, 0, "Wi-Fi: ", 128); if (!w || w->magic != TARJETA_MAGIC) cat(t, k, "sin adaptador", 128); else cat(t, k, w->state == 2 ? "conectado" : "sin conectar", 128); line(1, t, 0x334155);
	if (r && r->magic == RED_MAGIC) { k = cat(t, 0, "IP ", 128); ip_txt(t, &k, r->ip); k = cat(t, k, "   puerta ", 128); ip_txt(t, &k, r->gateway); k = cat(t, k, "   DNS ", 128); ip_txt(t, &k, r->dns); line(2, t, 0x334155); }
	else line(2, "La red no est\240 arrancada.", 0xb91c1c);
	for (u32 i = 0; i < NRL; i++) line(4 + i, RL[i], RL[i][0] == '!' ? 0xb91c1c : 0x15803d);
	if (doing) line(4 + NRL, doing, 0xb45309);
	u32 by = wy + wh - 44 * k_; button(1, wx + 20 * k_, by, 220 * k_, doing ? "Probando..." : "Probar la conexi\242n", 1);
	ptr_show();
}
static void red_test(void) {
	NRL = 0; char t[100]; u32 k; u64 t0;
	struct Red *r = (struct Red *)K->find("red"); if (!r) { K->run("red", ""); r = (struct Red *)K->find("red"); }
	if (!r || r->magic != RED_MAGIC) { rline("! La red no est\240 lista"); return; }
	char gw[20], msg[60]; k = 0; for (int i = 24; i >= 0; i -= 8) { k = catn(gw, k, (r->gateway >> i) & 255, 20); if (i) k = cat(gw, k, ".", 20); }
	k = cat(msg, 0, "Probando el router (", 60); k = cat(msg, k, gw, 60); cat(msg, k, ")...", 60);
	red_draw(r->gateway == 0xC0A80101u ? "Probando el router (192.168.1.1)..." : msg); t0 = K->ticks(); int s = r->conectar(gw, 80);
	/* A router without a web page still answers (it refuses the connection): it is there. */
	int alive = s >= 0 || has_ci(r->error, "rechaza");
	k = cat(t, 0, alive ? "Router: contesta en " : "! Router: no contesta (", 100); if (alive) { k = catn(t, k, K->ticks() - t0, 100); cat(t, k, " ms", 100); if (s >= 0) r->cerrar(s); } else { k = cat(t, k, r->error, 100); cat(t, k, ")", 100); } rline(t);
	red_draw("Probando los nombres (DNS)..."); t0 = K->ticks(); u32 ip = r->resolver("www.google.com");
	k = cat(t, 0, ip ? "Nombres (DNS): www.google.com en " : "! Nombres (DNS): no se resuelven", 100); if (ip) { k = catn(t, k, K->ticks() - t0, 100); cat(t, k, " ms", 100); } rline(t);
	red_draw("Probando Internet (example.com)..."); t0 = K->ticks(); s = r->conectar("example.com", 80);
	k = cat(t, 0, s >= 0 ? "Internet: example.com contesta en " : "! Internet: sin conexi\242n", 100); if (s >= 0) { k = catn(t, k, K->ticks() - t0, 100); cat(t, k, " ms", 100); r->cerrar(s); } rline(t);
	if (s < 0) return;
	red_draw("Midiendo la velocidad de descarga (10 s como mucho)...");
	s = r->conectar("ipv4.download.thinkbroadband.com", 80);
	if (s < 0) { rline("! Velocidad: no se llega al servidor de prueba"); return; }
	static const char req[] = "GET /10MB.zip HTTP/1.0\r\nHost: ipv4.download.thinkbroadband.com\r\nUser-Agent: SYSTEM-AI\r\n\r\n";
	u32 sent = 0, n = slen(req); while (sent < n) { int q = r->enviar(s, (const u8 *)req + sent, n - sent); if (q < 0) break; sent += (u32)q; if (!q) K->dormir(5); }
	static u8 buf[65536]; u64 got = 0, start = K->ticks(), first = 0;
	while (K->ticks() - start < 10000) { int q = r->recibir(s, buf, sizeof buf); if (q < 0) break; if (q > 0) { if (!first) first = K->ticks(); got += (u64)q; } else K->dormir(2); }
	r->cerrar(s);
	u64 ms = first ? K->ticks() - first : 0;
	k = cat(t, 0, "Velocidad: ", 100); k = catsize(t, k, got, 100); k = cat(t, k, " en ", 100); k = catn(t, k, ms, 100); k = cat(t, k, " ms = ", 100);
	u64 kbs = ms ? got * 1000 / ms / 1024 : 0; if (kbs >= 1024) { k = catn(t, k, kbs / 1024, 100); k = cat(t, k, ",", 100); k = catn(t, k, kbs % 1024 * 10 / 1024, 100); cat(t, k, " MB/s", 100); } else { k = catn(t, k, kbs, 100); cat(t, k, " KB/s", 100); }
	rline(t);
}
static void t_red(void) {
	NRL = 0;
	for (;;) {
		red_draw(0);
		u32 e; while (!(e = event())) {} if (closing(e)) return;
		if (e == CLICK + 1 || e == 0x1c) red_test();
	}
}

u64 mod_main(const struct Kapi *k, const char *args) {
	if (!ventana_abrir(k)) return 1;
	UK = k;
	const char *a = args ? args : ""; while (*a == ' ') a++;
	if (word(&a, "inicio")) { if (!k->find("util.captura")) start_resident(1); return 0; }
	CP = (struct Cap *)k->find("util.captura"); if (CP && CP->magic != CAP_MAGIC) CP = 0;
	void (*tool)(void) = 0;
	if (word(&a, "servicio")) tool = t_servicio; else if (word(&a, "captura")) tool = t_captura; else if (word(&a, "registros")) tool = t_registros;
	else if (word(&a, "tareas")) tool = t_tareas; else if (word(&a, "disco")) tool = t_disco; else if (word(&a, "copias")) tool = t_copias; else if (word(&a, "red")) tool = t_red;
	if (!tool) { k->print("Uso: util servicio|captura|registros|tareas|disco|copias|red\n"); return 0; }
	win_open(); tool(); win_close(); snap_free();
	return 0;
}
