/* Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
 * Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
 * Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
 * Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE. */
/* PONHORA.MOD (2026-12-22, the laptop's clock was wrong and web certificates were refused): sets the PC's clock from the
 * Internet. Only in the image for other PCs, never in the HP's.
 *   ponhora       asks the time and sets the clock
 *   ponhora auto  the same without a word, run by RED.MOD once the network has an address; only if the data disk has
 *                 Sistema/hora.txt ("zona MINUTES" from UTC, "verano 1" = European summer time): a PC elsewhere is left alone
 * The time is the Date line of two web servers that must agree within 10 seconds; otherwise nothing is changed. */
#include "../../include/kapi.h"
#include "../../include/red.h"
#include "../../include/disco.h"
__attribute__((used)) const char mod_ayuda[] = "ponhora  Pone el reloj del PC en hora por Internet";
void *memset(void *d, int c, unsigned long n) { u8 *p = d; while (n--) *p++ = (u8)c; return d; }
void *memcpy(void *d, const void *s, unsigned long n) { u8 *p = d; const u8 *q = s; while (n--) *p++ = *q++; return d; }
static const struct Kapi *K;
static u8 rd(u8 r) { u8 v; __asm__ volatile("outb %0,$0x70" :: "a"(r)); __asm__ volatile("inb $0x71,%0" : "=a"(v)); return v; }
static void wr(u8 r, u8 v) { __asm__ volatile("outb %0,$0x70" :: "a"(r)); __asm__ volatile("outb %0,$0x71" :: "a"(v)); }
static long long days(int y, u32 m, u32 d) { y -= m <= 2; int e = y / 400; u32 yo = (u32)(y - e * 400), dy = (153 * (m > 2 ? m - 3 : m + 9) + 2) / 5 + d - 1; return e * 146097ll + (long long)(yo * 365 + yo / 4 - yo / 100 + dy) - 719468; }
static void civil(long long z, u32 *y, u32 *m, u32 *d) { z += 719468; u32 e = (u32)(z / 146097), o = (u32)(z - e * 146097ll), yo = (o - o / 1460 + o / 36524 - o / 146096) / 365, dy = o - (365 * yo + yo / 4 - yo / 100), mp = (5 * dy + 2) / 153; *d = dy - (153 * mp + 2) / 5 + 1; *m = mp < 10 ? mp + 3 : mp - 9; *y = yo + e * 400 + (*m <= 2); }
static long long last_sunday(u32 y, u32 m) { long long d = days((int)y, m, 31); return d - (d + 4) % 7; }   /* March and October */
static int num(const u8 *p, u32 n) { int v = 0; while (n--) { if (*p < '0' || *p > '9') return -1; v = v * 10 + *p++ - '0'; } return v; }
/* "Date: Tue, 22 Dec 2026 17:54:44 GMT" -> seconds since 1970, 0 if it is not there. */
static u64 parse(const u8 *b, u32 n) {
	static const char mon[] = "JanFebMarAprMayJunJulAugSepOctNovDec", key[] = "\ndate: ";
	for (u32 i = 0; i + 36 <= n; i++) {
		u32 k = 0; while (key[k] && (b[i + k] | (b[i + k] >= 'A' && b[i + k] <= 'Z' ? 32 : 0)) == key[k]) k++;
		if (key[k]) continue;
		const u8 *p = b + i + 7 + 5; int d = num(p, 2), y = num(p + 7, 4), h = num(p + 12, 2), mi = num(p + 15, 2), s = num(p + 18, 2); u32 m = 0;
		while (m < 12 && !(p[3] == mon[m * 3] && p[4] == mon[m * 3 + 1] && p[5] == mon[m * 3 + 2])) m++;
		if (m == 12 || d < 1 || d > 31 || y < 2026 || y > 2099 || h < 0 || h > 23 || mi < 0 || mi > 59 || s < 0 || s > 60) return 0;
		return (u64)days(y, m + 1, (u32)d) * 86400 + (u64)(h * 3600 + mi * 60 + s);
	}
	return 0;
}
static u64 ask(struct Red *R, const char *host, u8 *b) {
	int c = R->conectar(host, 80); if (c < 0) return 0;
	u32 n = 0; const char *a = "HEAD / HTTP/1.0\r\nHost: ", *z = "\r\nConnection: close\r\n\r\n";
	while (*a) b[n++] = (u8)*a++;
	for (const char *h = host; *h;) b[n++] = (u8)*h++;
	while (*z) b[n++] = (u8)*z++;
	u64 t = K->ticks(), r = 0; u32 at = 0;
	while (at < n && K->ticks() - t < 5000) { int s = R->enviar(c, b + at, n - at); if (s < 0) break; at += (u32)s; if (!s) K->dormir(5); }
	n = 0; while (!r && n < 4000 && K->ticks() - t < 8000) { int s = R->recibir(c, b + n, 4000 - n); if (s < 0) break; if (!s) { K->dormir(5); continue; } n += (u32)s; r = parse(b, n); }
	R->cerrar(c); return r;
}
static const char *find(const char *s, const char *w) { for (; *s; s++) { u32 i = 0; while (w[i] && s[i] == w[i]) i++; if (!w[i]) return s + i; } return 0; }
/* Sistema/hora.txt: 1 if it is there. */
static int config(u8 *b, int *zone, int *summer) {
	struct Disco *D = (struct Disco *)K->find("disco"); if (!D) { K->run("disco", ""); D = (struct Disco *)K->find("disco"); }
	if (!D || D->magic != DISCO_MAGIC || !D->abrir()) return 0;
	u32 e = D->buscar("Sistema/hora.txt"); int ok = 0;
	if (e != DISCO_NADA && D->dir[e].bytes && D->dir[e].bytes < 512 && D->leer(D->dir[e].lba, b, 1)) {
		b[D->dir[e].bytes] = 0; const char *p = find((char *)b, "zona "); int neg = 0, v = 0;
		if (p) { if (*p == '-') { neg = 1; p++; } while (*p >= '0' && *p <= '9' && v < 10000) v = v * 10 + *p++ - '0'; if (v <= 14 * 60) { *zone = neg ? -v : v; *summer = find((char *)b, "verano 1") != 0; ok = 1; } }
	}
	D->cerrar(); return ok;
}
static void set(u64 unix, int zone, int summer) {
	u32 y, m, d; civil((long long)(unix / 86400), &y, &m, &d);
	if (summer && unix >= (u64)last_sunday(y, 3) * 86400 + 3600 && unix < (u64)last_sunday(y, 10) * 86400 + 3600) zone += 60;
	unix += (u64)((long long)zone * 60); civil((long long)(unix / 86400), &y, &m, &d); u32 s = (u32)(unix % 86400);
	u8 v[6] = {(u8)(s % 60), (u8)(s / 60 % 60), (u8)(s / 3600), (u8)d, (u8)m, (u8)(y % 100)}; static const u8 reg[6] = {0, 2, 4, 7, 8, 9};
	u64 f; __asm__ volatile("pushfq;popq %0;cli" : "=r"(f) :: "memory");
	u8 b = rd(0x0b); wr(0x0b, (u8)(b | 0x82));                    /* stopped, 24 hours */
	for (u32 i = 0; i < 6; i++) wr(reg[i], b & 4 ? v[i] : (u8)(v[i] / 10 << 4 | v[i] % 10));
	wr(6, (u8)((unix / 86400 + 4) % 7 + 1)); wr(0x0b, (u8)((b | 2) & 0x7f));
	if (f & 0x200) __asm__ volatile("sti" ::: "memory");
}
static void two(u32 v) { K->putc((int)('0' + v / 10)); K->putc((int)('0' + v % 10)); }
u64 mod_main(const struct Kapi *k, const char *args) {
	K = k; while (*args == ' ') args++;
	int quiet = args[0] == 'a' && args[1] == 'u', zone = 60, summer = 1; u8 *b = k->alloc(2); if (!b) return 1;   /* Spain, if nothing is said */
	int have = config(b, &zone, &summer); u64 res = 1;
	if (quiet && !have) goto out;
	struct Red *R = (struct Red *)k->find("red"); if (!R && !quiet) { k->run("red", ""); R = (struct Red *)k->find("red"); }
	if (!R || R->magic != RED_MAGIC) { if (!quiet) k->print("Hora: no hay red\n"); goto out; }
	static const char *const hosts[] = {"www.google.com", "www.cloudflare.com", "www.wikipedia.org", "www.debian.org"};
	u64 first = 0, at = 0;
	for (u32 i = 0; i < 4 && res; i++) {
		u64 t = ask(R, hosts[i], b), now = k->ticks(); if (!t) continue;
		if (first) { u64 e = first + (now - at) / 1000, x = e > t ? e - t : t - e; if (x <= 10) { set(t, zone, summer); res = 0; break; } }
		first = t; at = now;
	}
	if (!quiet) {
		if (res) k->print("Hora: no se ha podido saber la hora por Internet; el reloj no se ha tocado\n");
		else { u8 c[6]; k->rtc(c); k->print("Reloj en hora: "); two(c[0]); k->putc('/'); two(c[1]); k->print("/20"); two(c[2]); k->putc(' '); two(c[3]); k->putc(':'); two(c[4]); k->putc(':'); two(c[5]); k->putc('\n'); }
	}
out:
	k->free(b, 2); return quiet ? 0 : res;   /* a result other than 0 is written on the screen */
}
