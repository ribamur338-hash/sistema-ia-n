/* Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
 * Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
 * Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
 * Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE. */
/* BAJAR.MOD: a big file from the Lenovo (or any plain HTTP server) straight to the data disk, as WEB13's "red bajar"
 * did (2026-11-19: the AI's programming model, 4.7 GB). Console: bajar http://IP[:PUERTO]/RUTA NOMBRE [SHA256]
 * The file is written a piece at a time into a free extent (DISCO.MOD reservar / escribir_lba) and gets its name
 * only at the end, and only if its SHA-256 is the one given or the one the server sends (X-SHA256, as
 * web5/red/servidor.py does): a cut or a wrong byte never leaves a broken file under that name.
 * Over the "red" service's TCP. Esc stops it. What arrives is data: nothing here runs it. */
#include "../../include/kapi.h"
#include "../../include/disco.h"
#include "../../include/red.h"
__attribute__((used)) const char mod_ayuda[] = "Bajar un archivo grande al disco de datos: bajar http://IP[:PUERTO]/RUTA NOMBRE [SHA256]";
void *memset(void *d, int c, unsigned long n) { u8 *p = d; while (n--) *p++ = (u8)c; return d; }
void *memcpy(void *d, const void *s, unsigned long n) { u8 *p = d; const u8 *q = s; while (n--) *p++ = *q++; return d; }
static const struct Kapi *K;
static void move(void *d, const void *s, u64 n) { u8 *p = d; const u8 *q = s; while (n--) *p++ = *q++; }
static void zero(void *d, u64 n) { u8 *p = d; while (n--) *p++ = 0; }

/* ---- SHA-256 (as web5/disco/hmac.h) ---- */
struct Sha { u32 h[8]; u8 block[64]; u32 used; u64 total; };
static const u32 KK[64] = {0x428a2f98,0x71374491,0xb5c0fbcf,0xe9b5dba5,0x3956c25b,0x59f111f1,0x923f82a4,0xab1c5ed5,0xd807aa98,0x12835b01,0x243185be,0x550c7dc3,0x72be5d74,0x80deb1fe,0x9bdc06a7,0xc19bf174,
	0xe49b69c1,0xefbe4786,0x0fc19dc6,0x240ca1cc,0x2de92c6f,0x4a7484aa,0x5cb0a9dc,0x76f988da,0x983e5152,0xa831c66d,0xb00327c8,0xbf597fc7,0xc6e00bf3,0xd5a79147,0x06ca6351,0x14292967,
	0x27b70a85,0x2e1b2138,0x4d2c6dfc,0x53380d13,0x650a7354,0x766a0abb,0x81c2c92e,0x92722c85,0xa2bfe8a1,0xa81a664b,0xc24b8b70,0xc76c51a3,0xd192e819,0xd6990624,0xf40e3585,0x106aa070,
	0x19a4c116,0x1e376c08,0x2748774c,0x34b0bcb5,0x391c0cb3,0x4ed8aa4a,0x5b9cca4f,0x682e6ff3,0x748f82ee,0x78a5636f,0x84c87814,0x8cc70208,0x90befffa,0xa4506ceb,0xbef9a3f7,0xc67178f2};
static u32 ror(u32 x, u32 n) { return x >> n | x << (32 - n); }
static void sha_block(struct Sha *s, const u8 *p) {
	u32 w[64]; for (u32 i = 0; i < 16; i++) w[i] = (u32)p[i * 4] << 24 | (u32)p[i * 4 + 1] << 16 | (u32)p[i * 4 + 2] << 8 | p[i * 4 + 3];
	for (u32 i = 16; i < 64; i++) { u32 s0 = ror(w[i - 15], 7) ^ ror(w[i - 15], 18) ^ (w[i - 15] >> 3), s1 = ror(w[i - 2], 17) ^ ror(w[i - 2], 19) ^ (w[i - 2] >> 10); w[i] = w[i - 16] + s0 + w[i - 7] + s1; }
	u32 a = s->h[0], b = s->h[1], c = s->h[2], d = s->h[3], e = s->h[4], f = s->h[5], g = s->h[6], h = s->h[7];
	for (u32 i = 0; i < 64; i++) { u32 t1 = h + (ror(e, 6) ^ ror(e, 11) ^ ror(e, 25)) + ((e & f) ^ (~e & g)) + KK[i] + w[i], t2 = (ror(a, 2) ^ ror(a, 13) ^ ror(a, 22)) + ((a & b) ^ (a & c) ^ (b & c)); h = g; g = f; f = e; e = d + t1; d = c; c = b; b = a; a = t1 + t2; }
	s->h[0] += a; s->h[1] += b; s->h[2] += c; s->h[3] += d; s->h[4] += e; s->h[5] += f; s->h[6] += g; s->h[7] += h;
}
static void sha_init(struct Sha *s) { static const u32 I[8] = {0x6a09e667,0xbb67ae85,0x3c6ef372,0xa54ff53a,0x510e527f,0x9b05688c,0x1f83d9ab,0x5be0cd19}; for (u32 i = 0; i < 8; i++) s->h[i] = I[i]; s->used = 0; s->total = 0; }
static void sha_add(struct Sha *s, const u8 *p, u64 n) { s->total += n; while (n) { if (!s->used && n >= 64) { sha_block(s, p); p += 64; n -= 64; continue; } u32 k = 64 - s->used; if (k > n) k = (u32)n; move(s->block + s->used, p, k); s->used += k; p += k; n -= k; if (s->used == 64) { sha_block(s, s->block); s->used = 0; } } }
static void sha_end(struct Sha *s, u8 *out) { u64 bits = s->total * 8; u8 pad = 0x80, z = 0; sha_add(s, &pad, 1); while (s->used != 56) sha_add(s, &z, 1); u8 l[8]; for (u32 i = 0; i < 8; i++) l[i] = (u8)(bits >> (56 - i * 8)); sha_add(s, l, 8); for (u32 i = 0; i < 8; i++) { out[i * 4] = (u8)(s->h[i] >> 24); out[i * 4 + 1] = (u8)(s->h[i] >> 16); out[i * 4 + 2] = (u8)(s->h[i] >> 8); out[i * 4 + 3] = (u8)s->h[i]; } }
static int unhex(const char *t, u8 *o) { for (u32 i = 0; i < 32; i++) { u32 v = 0; for (u32 j = 0; j < 2; j++) { char c = t[i * 2 + j]; v <<= 4; if (c >= '0' && c <= '9') v |= (u32)(c - '0'); else if (c >= 'a' && c <= 'f') v |= (u32)(c - 'a' + 10); else if (c >= 'A' && c <= 'F') v |= (u32)(c - 'A' + 10); else return 0; } o[i] = (u8)v; } return 1; }
static void hex(const u8 *h) { for (u32 i = 0; i < 32; i++) { K->putc("0123456789abcdef"[h[i] >> 4]); K->putc("0123456789abcdef"[h[i] & 15]); } }

/* ---- Text ---- */
static void mib(u64 b) { K->print_dec(b >> 20); K->print(" MiB"); }
static int lower_is(const char *a, const char *w, u32 n) { for (u32 i = 0; i < n; i++) { char c = a[i]; if (c >= 'A' && c <= 'Z') c += 32; if (c != w[i]) return 0; } return 1; }

#define CHUNK (4u << 20)
u64 mod_main(const struct Kapi *k, const char *args) {
	K = k;
	const char *a = args; while (*a == ' ') a++;
	char url[256], name[96], want_hex[65]; u32 n = 0;
	for (; a[n] && a[n] != ' ' && n < 255; n++) url[n] = a[n]; url[n] = 0; a += n; while (*a == ' ') a++;
	for (n = 0; a[n] && a[n] != ' ' && n < 95; n++) name[n] = a[n]; name[n] = 0; a += n; while (*a == ' ') a++;
	for (n = 0; a[n] && a[n] != ' ' && n < 64; n++) want_hex[n] = a[n]; want_hex[n] = 0;
	if (!url[0] || !name[0] || !lower_is(url, "http://", 7)) { k->print("Uso: bajar http://IP[:PUERTO]/RUTA NOMBRE [SHA256]\n"); return 0; }
	u8 want[32]; int has_want = 0;
	if (want_hex[0]) { if (n != 64 || !unhex(want_hex, want)) { k->print("BAJAR: la huella SHA256 ha de tener 64 cifras hexadecimales\n"); return 0; } has_want = 1; }
	/* host, port, path */
	char host[128], path[256]; u32 port = 80; const char *p = url + 7; n = 0;
	while (*p && *p != '/' && *p != ':' && n < 127) host[n++] = *p++; host[n] = 0;
	if (*p == ':') { p++; port = 0; while (*p >= '0' && *p <= '9') port = port * 10 + (u32)(*p++ - '0'); }
	n = 0; if (*p != '/') path[n++] = '/'; while (*p && n < 255) path[n++] = *p++; path[n] = 0;
	struct Red *r = (struct Red *)k->find("red");
	if (!r) { k->run("red", ""); r = (struct Red *)k->find("red"); }
	struct Disco *d = (struct Disco *)k->find("disco");
	if (!d) { k->run("disco", ""); d = (struct Disco *)k->find("disco"); }
	if (!r || r->magic != RED_MAGIC) { k->print("BAJAR: no hay red\n"); return 0; }
	if (!d || d->magic != DISCO_MAGIC || !d->reservar) { k->print("BAJAR: no hay disco de datos (o DISCO.MOD es antiguo)\n"); return 0; }
	u8 *buf = k->alloc(CHUNK / 4096 + 1);
	if (!buf || (u64)buf + CHUNK + 4096 > 0x100000000ull) { k->print("BAJAR: sin memoria baja\n"); return 0; }
	k->print("Conectando con "); k->print(host); k->print("...\n");
	/* 2026-12-08 (security review): plain HTTP can be changed on the way; outside the local network the server's
	 * own X-SHA256 proves nothing, so there the fingerprint must be given. One lookup, then the address itself. */
	u32 ip = r->resolver(host);
	if (!ip) { k->print("BAJAR: "); k->print(r->error); k->putc('\n'); k->free(buf, CHUNK / 4096 + 1); return 0; }
	if (!has_want && (ip & r->mask) != (r->ip & r->mask)) { k->print("BAJAR: fuera de la red local hace falta la huella SHA256 (tercer dato)\n"); k->free(buf, CHUNK / 4096 + 1); return 0; }
	char dotted[16]; { u32 m = 0; for (u32 i = 0; i < 4; i++) { u32 v = (ip >> (24 - 8 * i)) & 255; if (i) dotted[m++] = '.'; if (v >= 100) dotted[m++] = (char)('0' + v / 100); if (v >= 10) dotted[m++] = (char)('0' + v / 10 % 10); dotted[m++] = (char)('0' + v % 10); } dotted[m] = 0; }
	int s = r->conectar(dotted, port);
	if (s < 0) { k->print("BAJAR: "); k->print(r->error); k->putc('\n'); k->free(buf, CHUNK / 4096 + 1); return 0; }
	char req[512]; u32 q = 0; const char *t = "GET "; while (*t) req[q++] = *t++; for (u32 i = 0; path[i]; i++) req[q++] = path[i];
	t = " HTTP/1.1\r\nHost: "; while (*t) req[q++] = *t++; for (u32 i = 0; host[i]; i++) req[q++] = host[i];
	t = "\r\nConnection: close\r\nUser-Agent: SistemaIA\r\n\r\n"; while (*t) req[q++] = *t++;
	for (u32 sent = 0; sent < q;) { int w = r->enviar(s, (const u8 *)req + sent, q - sent); if (w < 0) { k->print("BAJAR: la conexion se cerro\n"); r->cerrar(s); return 0; } sent += (u32)w; if (!w) __asm__ volatile("hlt"); }
	/* Headers, then the body a chunk at a time. */
	u64 length = 0, got = 0, lba = 0, written = 0, t0 = k->ticks(), shown = 0; u32 head = 0, in = 0, status = 0, stopped = 0, failed = 0; int headers = 1;
	struct Sha sha; sha_init(&sha); u8 server[32]; int has_server = 0; char line[256]; u32 ll = 0;
	if (!d->abrir()) { k->print("BAJAR: "); k->print(d->error); k->putc('\n'); r->cerrar(s); return 0; }
	for (;;) {
		if (k->trykey() == 27) { stopped = 1; break; }
		u8 tmp[16384]; int m = r->recibir(s, tmp, sizeof tmp);
		if (m < 0) break;
		if (!m) { __asm__ volatile("hlt"); if (k->ticks() - t0 > 30000 && !got && headers) { k->print("BAJAR: el servidor no contesta\n"); failed = 1; break; } continue; }
		u32 i = 0;
		while (headers && i < (u32)m) {
			char c = (char)tmp[i++]; head++;
			if (c == '\n') {
				line[ll] = 0; while (ll && (line[ll - 1] == '\r')) line[--ll] = 0;
				if (!status && ll > 12 && lower_is(line, "http/1.", 7)) { status = (u32)(line[9] - '0') * 100 + (u32)(line[10] - '0') * 10 + (u32)(line[11] - '0'); }
				else if (ll > 15 && lower_is(line, "content-length:", 15)) { u32 j = 15; while (line[j] == ' ') j++; while (line[j] >= '0' && line[j] <= '9') length = length * 10 + (u64)(line[j++] - '0'); }
				else if (ll > 9 && lower_is(line, "x-sha256:", 9)) { u32 j = 9; while (line[j] == ' ') j++; if (unhex(line + j, server)) has_server = 1; }
				else if (!ll) {
					headers = 0;
					if (status != 200) { k->print("BAJAR: el servidor contesta "); k->print_dec(status); k->putc('\n'); failed = 1; break; }
					if (!length) { k->print("BAJAR: el servidor no dice el tamano (Content-Length)\n"); failed = 1; break; }
					lba = d->reservar(length);
					if (!lba) { k->print("BAJAR: "); k->print(d->error); k->putc('\n'); failed = 1; break; }
					k->print("Bajando "); mib(length); k->print(" a "); k->print(name); k->print(" (Esc lo detiene)\n");
				}
				ll = 0; if (head > 16384) { k->print("BAJAR: cabeceras demasiado largas\n"); failed = 1; break; }
			} else if (ll < 255) line[ll++] = c;
		}
		if (failed) break;
		while (!headers && i < (u32)m && got < length) {
			u32 c = (u32)m - i; if (c > CHUNK - in) c = CHUNK - in; if (c > length - got) c = (u32)(length - got);
			move(buf + in, tmp + i, c); sha_add(&sha, tmp + i, c); in += c; i += c; got += c;
			if (in == CHUNK || got == length) {
				u32 secs = (in + 511) / 512; if (in % 512) zero(buf + in, secs * 512 - in);
				if (!d->escribir_lba(lba + written / 512, buf, secs)) { k->print("BAJAR: "); k->print(d->error); k->putc('\n'); failed = 1; break; }
				written += in; in = 0;
			}
		}
		if (failed) break;
		if (!headers && got - shown >= (32ull << 20)) { shown = got; mib(got); k->print(" de "); mib(length); u64 ms = k->ticks() - t0; if (ms) { k->print(", "); k->print_dec((got >> 20) * 1000 / ms); k->print(" MiB/s"); } k->putc('\n'); }
		if (!headers && got == length) break;
	}
	r->cerrar(s);
	if (stopped) { k->print("BAJAR: detenido; no se guarda nada\n"); d->cerrar(); return 0; }
	if (failed || headers || got != length) { if (!failed) { k->print("BAJAR: llegaron "); mib(got); k->print(" de "); mib(length); k->print("; no se guarda nada\n"); } d->cerrar(); return 0; }
	u8 h[32]; sha_end(&sha, h);
	k->print("SHA-256: "); hex(h); k->putc('\n');
	const u8 *ref = has_want ? want : has_server ? server : 0;
	if (ref) { for (u32 i = 0; i < 32; i++) if (h[i] != ref[i]) { k->print("BAJAR: la huella no coincide; no se guarda nada\n"); d->cerrar(); return 0; } }
	else k->print("Aviso: sin huella con que comparar (ni en la orden ni del servidor)\n");
	if (!d->anotar(name, lba, length)) { k->print("BAJAR: "); k->print(d->error); k->putc('\n'); d->cerrar(); return 0; }
	d->cerrar();
	u64 ms = k->ticks() - t0;
	k->print("Guardado "); k->print(name); k->print(" ("); mib(length); k->print(" en "); k->print_dec(ms / 1000); k->print(" s"); if (ms) { k->print(", "); k->print_dec((length >> 20) * 1000 / ms); k->print(" MiB/s"); } k->print(")\n");
	k->free(buf, CHUNK / 4096 + 1);
	return 0;
}
