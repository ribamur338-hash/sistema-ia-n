/* Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
 * Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
 * Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
 * Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE. */
/* SERVICIO.MOD on nucleo2: the maintenance link of WEB13 (web5/servicio/servicio.c), the same protocol, so the
 * Lenovo's web5/servicio/lenovo.py works as it did. Off unless the user types "servicio" at the console.
 * The HP calls the Lenovo (192.168.1.41:8765 unless another address is given); nothing listens on this machine.
 * Every order carries an HMAC-SHA-256 with the key of the last sector of the system area, bound to a nonce drawn
 * for this session (RDRAND), so a recorded order cannot be replayed and an impostor gets no answer. The key never
 * travels. Orders are a closed list: hola, ls, poner NOMBRE BYTES + TROZO..., fin, leer NOMBRE DESDE CUANTOS, salir.
 * Files go only to the data partition, and only under a new name. A key press ends it, and so do 30 minutes
 * without orders. Over the "red" service's TCP and DISCO.MOD. */
#include "../../include/kapi.h"
#include "../../include/cpu.h"
#include "../../include/disco.h"
#include "../../include/red.h"
__attribute__((used)) const char mod_ayuda[] = "Enlace de mantenimiento con el Lenovo: servicio [A.B.C.D [PUERTO]]; una tecla lo termina";
void *memset(void *d, int c, unsigned long n) { u8 *p = d; while (n--) *p++ = (u8)c; return d; }
void *memcpy(void *d, const void *s, unsigned long n) { u8 *p = d; const u8 *q = s; while (n--) *p++ = *q++; return d; }
static const struct Kapi *K;
static void move(void *d, const void *s, u64 n) { u8 *p = d; const u8 *q = s; while (n--) *p++ = *q++; }
static void zero(void *d, u64 n) { volatile u8 *p = d; while (n--) *p++ = 0; }
static int same(const char *a, const char *b) { while (*a && *a == *b) { a++; b++; } return *a == *b; }
static int word(const char **p, const char *w) { const char *s = *p; while (*w) if (*s++ != *w++) return 0; if (*s && *s != ' ') return 0; while (*s == ' ') s++; *p = s; return 1; }

/* ---- SHA-256 and HMAC (web5/disco/hmac.h) ---- */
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
struct Hmac { struct Sha s; u8 key[32]; };
static void hmac_pad(struct Sha *s, const u8 *key, u8 x) { u8 b[64]; for (u32 i = 0; i < 64; i++) b[i] = (u8)((i < 32 ? key[i] : 0) ^ x); sha_init(s); sha_add(s, b, 64); zero(b, 64); }
static void hmac_init(struct Hmac *h, const u8 *key) { move(h->key, key, 32); hmac_pad(&h->s, key, 0x36); }
static void hmac_add(struct Hmac *h, const void *p, u64 n) { sha_add(&h->s, p, n); }
static void hmac_end(struct Hmac *h, u8 *out) { u8 inner[32]; sha_end(&h->s, inner); hmac_pad(&h->s, h->key, 0x5c); sha_add(&h->s, inner, 32); sha_end(&h->s, out); zero(h, sizeof(*h)); zero(inner, 32); }
static int tag_same(const u8 *a, const u8 *b) { u8 d = 0; for (u32 i = 0; i < 32; i++) d |= a[i] ^ b[i]; return !d; }

/* ---- State ---- */
#define KEY_LBA 65535ull
#define KEY_MAGIC 0x59454b4941535953ull /* "SYSAIKEY" */
#define OUT_MAX 0x40000u
#define FRAME_MAX 0x40008u
#define CHUNK_HEAD 8u
#define IDLE_MS (30ull * 60 * 1000)
#define ESPERA "modulos.espera"
enum {IN_OK, IN_STOP, IN_LOST};
static struct { u8 key[32], nonce[16]; u32 seq, got, out, capturing, stop, upload; u64 active, up_lba, up_bytes, up_done; char up_name[96]; int sock; } X;
static u8 *BUF, *OUT;             /* below 4 GiB: DISCO.MOD reads and writes there */
static struct Disco *D;
static struct Red *R;
/* In the background (2026-11-27, Herramientas > Servicio, "servicio fondo"): its own task, published as
 * "servicio"; nothing on the console (it would show over the screen), no keys taken: parar() ends it. What it
 * would say goes to a log the window shows. */
#include "../../include/servicio.h"
static struct Servicio SV; static u32 fondo;
static void wait_bit(void) { if (fondo) K->dormir(2); else __asm__ volatile("hlt"); }
static void log_put(u32 c) { SV.registro[SV.reg_n % SERV_LOG] = (char)c; SV.reg_n++; }
/* What is said goes to the console (or the log) and, while an order runs, into its reply. */
static void put(u32 c) { if (fondo) log_put(c); else K->putc((int)c); if (X.capturing && X.out < OUT_MAX) OUT[X.out++] = (u8)c; }
static void text(const char *s) { while (*s) put((u8)*s++); }
static void num(u64 v) { char b[24]; u32 n = 0; do b[n++] = (char)('0' + v % 10); while (v /= 10); while (n) put((u8)b[--n]); }
static void size(u64 b) { if (b >= 1ull << 30) { num(b >> 30); text(" GiB"); } else if (b >= 1ull << 20) { num(b >> 20); text(" MiB"); } else { num(b); text(" B"); } }

/* ---- Waiting: a key ends it ---- */
static int want_stop(void) {
	if (fondo) { if (SV.quiere_parar) { text("Servicio: parado desde la ventana\n"); return 1; } return 0; }
	if (K->ticks() - X.active > IDLE_MS) { text("Servicio: 30 minutos sin ordenes\n"); return 1; }
	if (K->trykey() >= 0) { text("Servicio: tecla pulsada\n"); return 1; }
	return 0;
}
/* ---- Frames: length, sequence, payload, tag ---- */
static void frame_tag(const char *kind, u32 seq, const u8 *p, u32 n, u8 *out) { struct Hmac h; u8 head[8]; for (u32 i = 0; i < 4; i++) { head[i] = (u8)(n >> (i * 8)); head[4 + i] = (u8)(seq >> (i * 8)); } hmac_init(&h, X.key); hmac_add(&h, kind, 3); hmac_add(&h, X.nonce, 16); hmac_add(&h, head, 8); hmac_add(&h, p, n); hmac_end(&h, out); }
static int send_all(const u8 *p, u32 n) {
	while (n) { if (want_stop()) { X.stop = 1; return 0; } int s = R->enviar(X.sock, p, n); if (s < 0) return 0; if (s) { p += s; n -= (u32)s; X.active = K->ticks(); } else wait_bit(); }
	return 1;
}
static int reply(const u8 *p, u32 n) { u8 head[8], tag[32]; for (u32 i = 0; i < 4; i++) { head[i] = (u8)(n >> (i * 8)); head[4 + i] = (u8)(X.seq >> (i * 8)); } frame_tag("RES", X.seq, p, n, tag); return send_all(head, 8) && send_all(p, n) && send_all(tag, 32); }
static int frame_in(u32 *size) {
	u32 need = 8; X.got = 0;
	for (;;) {
		if (want_stop()) return IN_STOP;
		if (X.got >= 8) { u32 n = *(u32 *)BUF; if (n > FRAME_MAX) return IN_LOST; need = 8 + n + 32; if (X.got >= need) { *size = n; return IN_OK; } }
		int r = R->recibir(X.sock, BUF + X.got, need - X.got);
		if (r < 0) return IN_LOST;
		if (r > 0) { X.got += (u32)r; X.active = K->ticks(); continue; }
		wait_bit();
	}
}
/* ---- The closed list of orders ---- */
static u64 decimal(const char **p) { u64 v = 0; const char *s = *p; while (*s >= '0' && *s <= '9') v = v * 10 + (u64)(*s++ - '0'); while (*s == ' ') s++; *p = s; return v; }
static u32 token(const char **p, char *out, u32 max) { u32 n = 0; const char *s = *p; while (*s && *s != ' ') { if (n + 1 >= max || (u8)*s < 33 || (u8)*s > 126) return 0; out[n++] = *s++; } out[n] = 0; while (*s == ' ') s++; *p = s; return n; }
/* A file of Sistema/Idiomas itself (no further folder, no "..": the name is compared as it is written). */
static int es_idioma(const char *n) {
	static const char P[] = "Sistema/Idiomas/";
	for (u32 i = 0; P[i]; i++) if (n[i] != P[i]) return 0;
	n += sizeof P - 1;
	if (!*n) return 0;
	for (; *n; n++) if (*n == '/' || *n == '\\' || (n[0] == '.' && n[1] == '.')) return 0;
	return 1;
}
static u32 dir_find(const char *n) { return D->buscar(n); }
/* "procesos" (2026-11-28): what PROCESOS.MOD shows, as text for the Lenovo: each module's CPU over one second,
 * its memory and tasks (kernel with k->procesos). */
#include "../../include/procesos.h"
static u64 sv_tsc(void) { u32 lo, hi; __asm__ volatile("rdtsc" : "=a"(lo), "=d"(hi)); return (u64)hi << 32 | lo; }
static void tenths(u64 v) { num(v / 10); put(','); num(v % 10); }
static void order_procs(void) {
	if (!KAPI_HAS(K, parar)) { text("ERROR: nucleo sin administrador de procesos\n"); return; }
	const struct ProcInfo *pi = (const struct ProcInfo *)K->procesos();
	static u64 c0[34]; u64 t0 = sv_tsc();
	for (u32 i = 0; i < 32; i++) c0[i] = pi->mods[i].cycles;
	c0[32] = *pi->kernel; c0[33] = *pi->idle;
	K->dormir(1000);
	u64 d = sv_tsc() - t0; if (!d) d = 1;
	u64 tot = *pi->pages_total, fr = *pi->pages_free;
	text("CPU en uso "); tenths(1000 - ((*pi->idle - c0[33]) * 1000 / d > 1000 ? 1000 : (*pi->idle - c0[33]) * 1000 / d));
	text(" %  RAM usada "); num((tot - fr) * 4 / 1024); text(" de "); num(tot * 4 / 1024); text(" MiB\n");
	for (u32 i = 0; i < 32; i++) {
		const struct ProcMod *m = &pi->mods[i]; if (!m->state) continue;
		char n[17]; move(n, m->name, 16); n[16] = 0; text(n[0] ? n : "?"); text("  ");
		text(m->state == 1 ? "en marcha" : m->state == 2 ? "residente" : "detenido"); text("  CPU ");
		tenths((m->cycles - c0[i]) * 1000 / d); text(" %  mem ");
		long long pg = m->pages; if (pg < 0) pg = 0; u64 kib = ((u64)m->image_pages + (u64)pg) * 4; u32 tk = 0;
		for (u32 t = 1; t < 16; t++) if (pi->task_owner[t] == i + 1 && (pi->task_state[t] == 1 || pi->task_state[t] == 2)) { tk++; kib += (pi->task_pages[t] + 1) * 4; }
		tenths(kib * 10 / 1024); text(" MiB  tareas "); num(tk); put('\n');
	}
	text("Nucleo  CPU "); tenths((*pi->kernel - c0[32]) * 1000 / d); text(" %\n");
}
static void show_info(void) {
	u64 used = 0; for (u32 i = 0; i < D->total; i++) if (D->dir[i].used) used += D->dir[i].bytes;
	text("Sistema IA N servicio 1 (nucleo2)\nDisco: "); size(D->sectors * 512); text("\nDatos: "); size(used); text(" usados, "); size(D->libre() * 512); text(" libres\nModulos:");
	const struct BootInfo *b = K->boot_info(); const u8 *p = (const u8 *)b->pack; u32 count = p ? *(const u32 *)(p + 16) : 0;
	for (u32 i = 0; i < count && i < 64; i++) { char n[13]; for (u32 k = 0; k < 12; k++) n[k] = (char)p[64 + i * 20 + k]; n[12] = 0; put(' '); text(n); put('='); num(*(const u32 *)(p + 64 + i * 20 + 16)); }
	text("\nReloj: "); num(K->ticks() / 1000); text(" s\n");
}
/* How a file coming from the Lenovo goes (2026-12-21, user: neither machine showed a load's progress): on the
 * bottom bar every 2 s and in the log every tenth; never in the order's reply. */
static u64 up_t0, up_shown; static u32 up_tenth;
static void bar(const char *s) { void (*f)(const char *) = (void (*)(const char *))K->find("interfaz.estado"); if (f) f(s); }
static u32 put_s(char *o, u32 k, const char *s) { while (*s && k < 190) o[k++] = *s++; return k; }
static u32 put_n(char *o, u32 k, u64 v) { char b[24]; u32 n = 0; do b[n++] = (char)('0' + v % 10); while (v /= 10); while (n && k < 190) o[k++] = b[--n]; return k; }
static void up_note(const char *state) {
	char m[200]; u32 k = put_s(m, 0, "Servicio: recibiendo "); k = put_s(m, k, X.up_name); k = put_s(m, k, " ");
	k = put_n(m, k, X.up_done >> 20); k = put_s(m, k, " de "); k = put_n(m, k, X.up_bytes >> 20); k = put_s(m, k, " MiB (");
	k = put_n(m, k, X.up_bytes ? X.up_done * 100 / X.up_bytes : 0); k = put_s(m, k, " %)");
	u64 ms = K->ticks() - up_t0; if (ms > 2000 && X.up_done) { u64 left = (X.up_bytes - X.up_done) / (X.up_done * 1000 / ms + 1); k = put_s(m, k, ", quedan "); k = put_n(m, k, left / 60); k = put_s(m, k, " min"); }
	if (state) { k = put_s(m, k, " "); k = put_s(m, k, state); } m[k] = 0; bar(m);
	u32 tenth = X.up_bytes ? (u32)(X.up_done * 10 / X.up_bytes) : 0;
	if (state || tenth != up_tenth) { up_tenth = tenth; X.capturing = 0; text(m); put('\n'); X.capturing = 1; }
}
static void order_put(const char *a) {
	char name[96]; u32 n = token(&a, name, sizeof(name)); u64 bytes = decimal(&a);
	if (!n || !bytes || *a) { text("ERROR: uso poner NOMBRE BYTES\n"); return; }
	/* Only the waiting room and the translations may be replaced: nothing else the user keeps is overwritten from
	 * here (user, 2026-12-08: "Service replaces only Idiomas", to update the texts of the screens). */
	if (dir_find(name) != DISCO_NADA && !same(name, ESPERA) && !es_idioma(name)) { text("ERROR: ya existe\n"); return; }
	u64 lba = D->reservar(bytes); if (!lba) { text("ERROR: disco lleno\n"); return; }
	move(X.up_name, name, n + 1); X.up_lba = lba; X.up_bytes = bytes; X.up_done = 0; X.upload = 1; up_t0 = up_shown = K->ticks(); up_tenth = 0; up_note(0); text("OK\n");
}
static void order_chunk(u32 size) {
	u32 n = size - CHUNK_HEAD; u8 *data = BUF + 8 + CHUNK_HEAD;
	if (!X.upload || !n || n > X.up_bytes - X.up_done || (n % 512 && n != X.up_bytes - X.up_done)) { X.upload = 0; text("ERROR: trozo no valido\n"); return; }
	u32 sectors = (n + 511) / 512; zero(data + n, sectors * 512 - n);
	/* The data sit 16 bytes into BUF: copied to the start of OUT's second half, sector aligned. */
	u8 *al = OUT + OUT_MAX; move(al, data, sectors * 512ull);
	if (!D->escribir_lba(X.up_lba + X.up_done / 512, al, sectors)) { X.upload = 0; text("ERROR: escritura\n"); return; }
	X.up_done += n; if (K->ticks() - up_shown >= 2000) { up_shown = K->ticks(); up_note(0); } text("OK\n");
}
static void order_end(void) {
	if (!X.upload || X.up_done != X.up_bytes) { X.upload = 0; text("ERROR: incompleto\n"); return; }
	X.upload = 0;
	up_note("terminado");
	if (D->anotar(X.up_name, X.up_lba, X.up_bytes)) { text("OK guardado "); text(X.up_name); put('\n'); } else text("ERROR: directorio\n");
}
/* Returns 0 when the reply already went out as raw bytes. */
static int order_read(const char *a) {
	char name[96]; u32 n = token(&a, name, sizeof(name)); u64 off = decimal(&a), len = decimal(&a); u32 k = n ? dir_find(name) : DISCO_NADA;
	if (k == DISCO_NADA) { text("ERROR: no existe\n"); return 1; }
	if (off >= D->dir[k].bytes || !len || len > OUT_MAX - 512) { text("ERROR: rango\n"); return 1; }
	if (len > D->dir[k].bytes - off) len = D->dir[k].bytes - off;
	u32 skip = (u32)(off % 512), sectors = (u32)((skip + len + 511) / 512); X.capturing = 0;
	if (!D->leer(D->dir[k].lba + off / 512, OUT, sectors)) { X.capturing = 1; X.out = 0; text("ERROR: lectura\n"); return 1; }
	X.capturing = 1; reply(OUT + skip, (u32)len); return 0;
}
/* "aplicar": the signed update by parts waiting in modulos.espera goes into the system area (DISCO.MOD checks
 * signature and version); "reiniciar" restarts after the reply has gone out. */
static void order_apply(void) {
	u32 k = dir_find(ESPERA); if (k == DISCO_NADA) { text("ERROR: no hay nada en espera\n"); return; }
	u64 bytes = D->dir[k].bytes, pages = (bytes + 511 + 4095) / 4096;
	if (D->version < 2 || !D->aplicar) { text("ERROR: DISCO.MOD antiguo\n"); return; }
	if (bytes > (40ull << 20)) { text("ERROR: demasiado grande\n"); return; }
	u8 *p = K->alloc(pages); if (!p || (u64)p + pages * 4096 > 0x100000000ull) { text("ERROR: sin memoria\n"); return; }
	if (!D->leer(D->dir[k].lba, p, (u32)((bytes + 511) / 512))) text("ERROR: lectura\n");
	else if (D->aplicar(p, bytes)) text("OK instalado y verificado; se usa al reiniciar\n");
	else { text("ERROR: "); text(D->error); put('\n'); }
	K->free(p, pages);
}
/* A full reset (0xCF9 = 0x0E: the board goes off and on), not the warm one (6): after the warm one the HP read
 * the disk wrong and the AI's memory got pieces of other files; with the board switched off and on it worked
 * (user, 2026-11-20: "Hecho, practica"). */
static void reboot(void) {
	__asm__ volatile("outb %0,%1" :: "a"((u8)2), "d"((u16)0xcf9));
	for (volatile u32 i = 0; i < 1000000; i++) {}
	__asm__ volatile("outb %0,%1" :: "a"((u8)0x0e), "d"((u16)0xcf9));
	u64 t = K->ticks(); while (K->ticks() - t < 1000) __asm__ volatile("hlt");
	for (u32 i = 0; i < 100000 && (({ u8 v; __asm__ volatile("inb %1,%0" : "=a"(v) : "d"((u16)0x64)); v; }) & 2); i++) {}
	__asm__ volatile("outb %0,%1" :: "a"((u8)0xfe), "d"((u16)0x64));
	for (;;) __asm__ volatile("hlt");
}
static int rdrand(u64 *v) { if (cpu_rdrand()) for (u32 i = 0; i < 64; i++) { u8 ok; __asm__ volatile("rdrand %0; setc %1" : "=r"(*v), "=qm"(ok) :: "cc"); if (ok) return 1; } return 0; }
static void session(void) {
	X.seq = 0; X.upload = 0;
	if (!rdrand((u64 *)X.nonce) || !rdrand((u64 *)(X.nonce + 8))) { text("Servicio: RDRAND no responde\n"); return; }
	u8 hello[20] = {'S', 'A', 'I', '1'}; move(hello + 4, X.nonce, 16); if (!send_all(hello, 20)) return;
	for (;;) {
		u32 sz = 0; int got = frame_in(&sz); if (got == IN_STOP) X.stop = 1; if (got != IN_OK) { if (X.upload) { X.upload = 0; up_note("CORTADO: se perdio la conexion"); } return; }
		u32 seq = *(u32 *)(BUF + 4); u8 tag[32]; frame_tag("ORD", seq, BUF + 8, sz, tag);
		if (!tag_same(tag, BUF + 8 + sz) || seq != X.seq + 1) { text("Servicio: orden sin firma valida, rechazada\n"); return; }
		X.seq = seq; X.out = 0; X.capturing = 1; SV.ordenes++;
		if (sz >= CHUNK_HEAD && same((char *)BUF + 8, "TROZO")) order_chunk(sz);
		else if (sz > 512) text("ERROR: orden larga\n");
		else {
			char line[513]; move(line, BUF + 8, sz); line[sz] = 0; const char *a = line;
			if (word(&a, "hola")) show_info();
			else if (word(&a, "ls")) { u32 n = 0; for (u32 i = 0; i < D->total; i++) if (D->dir[i].used) { text(D->dir[i].name); put(' '); num(D->dir[i].bytes); put('\n'); n++; } if (!n) text("Sin archivos\n"); }
			else if (word(&a, "poner")) order_put(a);
			else if (word(&a, "fin")) order_end();
			else if (word(&a, "leer")) { if (!order_read(a)) continue; }
			else if (word(&a, "salir")) { X.stop = 1; text("Adios\n"); }
			else if (word(&a, "aplicar")) order_apply();
			else if (word(&a, "procesos")) order_procs();
			else if (word(&a, "contar")) {   /* 2026-11-28: how many files begin with that exact name, and their size; no list */
				u32 n = 0, pl = 0; u64 b = 0; while (a[pl]) pl++;
				for (u32 i = 0; i < D->total; i++) if (D->dir[i].used) { u32 j = 0; while (j < pl && D->dir[i].name[j] == a[j]) j++; if (j == pl) { n++; b += D->dir[i].bytes; } }
				text(a); text(": "); num(n); text(" archivos, "); size(b); put('\n');
			}
			else if (word(&a, "reiniciar")) { text("Reiniciando\n"); X.capturing = 0; reply(OUT, X.out); R->cerrar(X.sock); u64 t = K->ticks(); while (K->ticks() - t < 500) __asm__ volatile("hlt"); D->cerrar(); reboot(); }
			else text("ERROR: orden desconocida\n");
		}
		X.capturing = 0; if (!reply(OUT, X.out) || X.stop) return;
	}
}
static char host[20] = "192.168.1.41"; static u32 port = 8765;
static u64 run_link(const struct Kapi *k);
/* The background task: the same link, without console or keys; it ends when parar is asked. */
static void bg_task(void *arg) { (void)arg; zero(&X, sizeof X); run_link(K); SV.estado = 0; }
static int sv_conectar(void) {
	if (SV.estado) return 1;
	SV.quiere_parar = 0; SV.estado = 1; SV.ordenes = 0; fondo = 1;
	if (K->tarea(bg_task, 0, 64) < 0) { SV.estado = 0; return 0; }
	return 1;
}
u64 mod_main(const struct Kapi *k, const char *args) {
	const char *a = args; while (*a == ' ') a++;
	/* 2026-11-28: "servicio" alone also goes to the background (user: it must really work in the background);
	 * "servicio A.B.C.D [PUERTO]" still holds the console. */
	int bare = !*a || word(&a, "lama");
	struct Servicio *s = (struct Servicio *)k->find("servicio");
	if (s && s->magic == SERVICIO_MAGIC) {
		/* The one in memory has the link: this copy only passes the word on. */
		if (s->estado && (bare || word(&a, "fondo"))) { k->print("Servicio: ya esta conectado en segundo plano (Herramientas > Servicio)\n"); return 0; }
		if (bare || word(&a, "fondo")) { s->conectar(); if (bare) k->print("Servicio en segundo plano (Herramientas > Servicio lo muestra; servicio parar lo apaga)\n"); return 0; }
		if (word(&a, "parar")) { s->quiere_parar = 1; return 0; }
	}
	if (bare || word(&a, "fondo")) {
		if (bare) k->print("Servicio en segundo plano (Herramientas > Servicio lo muestra; servicio parar lo apaga)\n");
		K = k; u32 c; __asm__ volatile("cpuid" : "=c"(c) : "a"(1) : "rbx", "rdx", "cc"); if (!(c & (1u << 30))) return 0;
		SV.magic = SERVICIO_MAGIC; SV.version = 1; SV.conectar = sv_conectar; for (u32 i = 0; host[i]; i++) SV.equipo[i] = host[i];
		k->publish("servicio", (u64)&SV); k->keep();
		sv_conectar(); return 0;
	}
	if (word(&a, "parar")) return 0;
	K = k; zero(&X, sizeof X); fondo = 0;
	if (*a) { u32 n = 0; while (*a && *a != ' ' && n < 19) host[n++] = *a++; host[n] = 0; while (*a == ' ') a++; if (*a) { u64 p = decimal(&a); if (!p || p > 65535) { text("Uso: servicio [A.B.C.D [PUERTO]] | servicio fondo | servicio parar\n"); return 0; } port = (u32)p; } }
	return run_link(k);
}
static u64 run_link(const struct Kapi *k) {
	u32 c; __asm__ volatile("cpuid" : "=c"(c) : "a"(1) : "rbx", "rdx", "cc"); if (!(c & (1u << 30))) { text("Servicio: el procesador no tiene RDRAND\n"); return 0; }
	R = (struct Red *)k->find("red"); if (!R) { k->run("red", ""); R = (struct Red *)k->find("red"); }
	D = (struct Disco *)k->find("disco"); if (!D) { k->run("disco", ""); D = (struct Disco *)k->find("disco"); }
	if (!R || R->magic != RED_MAGIC) { text("Servicio: la red no esta lista\n"); return 0; }
	if (!D || D->magic != DISCO_MAGIC || !D->reservar) { text("Servicio: no hay disco de datos\n"); return 0; }
	u64 pages = (FRAME_MAX + 4096 + 4095) / 4096 + (OUT_MAX * 2 + 4095) / 4096;
	BUF = k->alloc(pages); OUT = BUF ? BUF + ((FRAME_MAX + 4096 + 4095) / 4096) * 4096 : 0;
	if (!BUF || (u64)BUF + pages * 4096 > 0x100000000ull) { text("Servicio: sin memoria\n"); return 0; }
	if (!D->abrir()) { text("Servicio: "); text(D->error); put('\n'); k->free(BUF, pages); return 0; }
	if (!D->leer(KEY_LBA, BUF, 1) || *(u64 *)BUF != KEY_MAGIC) { text("Servicio: este sistema no tiene clave de servicio\n"); }
	else {
		move(X.key, BUF + 8, 32); zero(BUF, 512);
		if (fondo) text("Servicio en segundo plano.\n"); else { text("MODO SERVICIO. Pulsa una tecla para salir.\n"); while (k->trykey() >= 0) {} }
		X.active = k->ticks();
		while (!X.stop) {
			SV.estado = 1;
			text("Servicio: llamando al equipo de mantenimiento ("); text(host); text(")\n");
			X.sock = R->conectar(host, port);
			if (X.sock >= 0) { SV.estado = 2; text("Servicio: conectado\n"); session(); R->cerrar(X.sock); SV.estado = 1; text("Servicio: conexion cerrada\n"); }
			else { text("Servicio: sin respuesta: "); text(R->error); text("; reintento en 5 s\n"); }
			u64 t = k->ticks(); while (!X.stop && k->ticks() - t < 5000) { if (want_stop()) X.stop = 1; else wait_bit(); }
		}
		text("Servicio apagado\n");
	}
	zero(X.key, 32); zero(X.nonce, 16); zero(BUF, 512); D->cerrar(); k->free(BUF, pages);
	if (!fondo) while (k->trykey() >= 0) {}
	return 0;
}
