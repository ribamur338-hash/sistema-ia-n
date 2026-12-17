/* Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
 * Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
 * Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
 * Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE. */
/* CLAUDE.MOD (2026-12-14, usuario: «instalar la api o app de claude en system ai para que funciones alli»).
 * Claude, la IA de Anthropic, desde la consola de Sistema IA Ñ: cada pregunta va por HTTPS a la API de mensajes
 * (api.anthropic.com/v1/messages) con el motor de red del navegador (entrada MOTOR del paquete, js/red: TLS 1.2/1.3,
 * op 5 = POST), como lo carga IA.MOD. La conversación se queda en memoria (el módulo se queda, publica "claude")
 * y se copia en Claude/conversacion.txt.
 * Paso 2: Claude actúa en el HP con herramientas: leer y escribir archivos del disco de datos, ver los nombres de una
 * carpeta y ejecutar órdenes de consola. Escribir y ejecutar piden un sí en la consola salvo con "claude permisos todo".
 * Nada del núcleo ni de los módulos: el disco de datos y las órdenes, como cualquier usuario.
 *   claude PREGUNTA            habla con Claude (sigue la conversación)
 *   claude nueva               empieza otra conversación
 *   claude clave CLAVE         guarda la clave de la API en Claude/clave.txt (solo en este disco)
 *   claude modelo NOMBRE       opus (por defecto), sonnet o haiku
 *   claude permisos pedir|todo|nada
 *   claude estado              modelo, clave, mensajes y gasto de la sesión */
#include "../../include/kapi.h"
#include "../../include/disco.h"
#include "../../include/red.h"

const char mod_ayuda[] = "claude PREGUNTA: habla con Claude por Internet (claude nueva, clave, modelo, permisos, estado)";

void *memset(void *d, int c, unsigned long n) { u8 *p = d; while (n--) *p++ = (u8)c; return d; }
void *memcpy(void *d, const void *s, unsigned long n) { u8 *p = d; const u8 *q = s; while (n--) *p++ = *q++; return d; }

static const struct Kapi *K;
static u32 slen(const char *s) { u32 n = 0; while (s[n]) n++; return n; }
static int same(const char *a, const char *b) { while (*a && *a == *b) { a++; b++; } return *a == *b; }
static int word(const char **p, const char *w) { const char *s = *p; while (*w) if (*s++ != *w++) return 0; if (*s && *s != ' ') return 0; while (*s == ' ') s++; *p = s; return 1; }
static u64 tsc(void) { u32 lo, hi; __asm__ volatile("rdtsc" : "=a"(lo), "=d"(hi)); return (u64)hi << 32 | lo; }

/* ---- Texto: la consola y el teclado van en la página 437; los archivos en Latin-1; la API en UTF-8 ---- */
static const u8 C437[] = {0xa0,0x82,0xa1,0xa2,0xa3,0xa4,0xa5,0x81,0x9a,0x87,0x80,0x90,0xa8,0xad,0xa6,0xa7,0x85,0x8a,0x83,0x88,0x93,0x8b};
static const u16 CUNI[] = {0xe1,0xe9,0xed,0xf3,0xfa,0xf1,0xd1,0xfc,0xdc,0xe7,0xc7,0xc9,0xbf,0xa1,0xaa,0xba,0xe0,0xe8,0xe2,0xea,0xf4,0xef};
static u32 put_utf8(char *o, u32 k, u32 cp) {
	if (cp < 0x80) o[k++] = (char)cp;
	else if (cp < 0x800) { o[k++] = (char)(0xc0 | cp >> 6); o[k++] = (char)(0x80 | (cp & 63)); }
	else { o[k++] = (char)(0xe0 | cp >> 12); o[k++] = (char)(0x80 | ((cp >> 6) & 63)); o[k++] = (char)(0x80 | (cp & 63)); }
	return k;
}
static u32 cp437_uni(u8 c) { if (c < 0x80) return c; for (u32 j = 0; j < sizeof(C437); j++) if (C437[j] == c) return CUNI[j]; return '?'; }
static char uni_437(u32 cp) {
	if (cp < 0x80) return (char)cp;
	for (u32 j = 0; j < sizeof(C437); j++) if (CUNI[j] == cp) return (char)C437[j];
	static const char plain[] = "AAAAAAACEEEEIIIIDNOOOOOxOUUUUYPsaaaaaaaceeeeiiiidnooooo/ouuuuypy";
	if (cp >= 0xc0 && cp <= 0xff) return plain[cp - 0xc0];
	if (cp == 0x2018 || cp == 0x2019 || cp == 0xb4) return '\'';
	if (cp == 0x201c || cp == 0x201d || cp == 0xab || cp == 0xbb) return '"';
	if (cp == 0x2013 || cp == 0x2014 || cp == 0x2212) return '-';
	if (cp == 0x2022 || cp == 0xb7) return '*';
	if (cp == 0x2192) return '>';
	if (cp == 0xa0) return ' ';
	return '?';
}
/* Next code point of UTF-8 text (bad bytes taken as Latin-1). */
static u32 utf8_next(const u8 *t, u32 n, u32 *i) {
	u8 c = t[*i]; u32 cp = c, len = 1;
	if (c >= 0xc0 && c < 0xe0 && *i + 1 < n && (t[*i + 1] & 0xc0) == 0x80) { cp = ((c & 31u) << 6) | (t[*i + 1] & 63u); len = 2; }
	else if (c >= 0xe0 && c < 0xf0 && *i + 2 < n && (t[*i + 1] & 0xc0) == 0x80) { cp = ((c & 15u) << 12) | ((t[*i + 1] & 63u) << 6) | (t[*i + 2] & 63u); len = 3; }
	else if (c >= 0xf0 && *i + 3 < n && (t[*i + 1] & 0xc0) == 0x80) { cp = 0x2753; len = 4; }
	*i += len; return cp;
}
static void say_utf8(const u8 *t, u32 n) {
	for (u32 i = 0; i < n;) {
		u32 cp = utf8_next(t, n, &i);
		if (cp == 0x2026) { K->print("..."); continue; }
		K->putc(uni_437(cp));
	}
}

/* ---- Memoria y disco ---- */
static void *h_alloc(u64 n) { u64 p = (n + 4095) / 4096; return K->alloc(p ? p : 1); }
static void h_free(void *p, u64 n) { u64 g = (n + 4095) / 4096; if (p) K->free(p, g ? g : 1); }
static struct Disco *dsk;
static int disk_open(void) {
	dsk = (struct Disco *)K->find("disco");
	if (!dsk) { K->run("disco", ""); dsk = (struct Disco *)K->find("disco"); }
	return dsk && dsk->magic == DISCO_MAGIC && dsk->abrir();
}
/* The file whole, ended by a 0; free with h_free(*data, *bytes + 513). */
static int h_load(const char *name, u8 **data, u64 *bytes) {
	if (!disk_open()) return 0;
	int ok = 0;
	for (u32 i = 0; i < MAX_FILES; i++) if (dsk->dir[i].used && same(dsk->dir[i].name, name)) {
		u64 n = dsk->dir[i].bytes, sec = (n + 511) / 512;
		u8 *b = h_alloc(n + 513);
		if (!b) break;
		ok = 1; for (u64 s = 0; s < sec && ok; s += 256) { u32 c = (u32)(sec - s > 256 ? 256 : sec - s); ok = dsk->leer(dsk->dir[i].lba + s, b + s * 512, c); }
		if (ok) { b[n] = 0; *data = b; *bytes = n; } else h_free(b, n + 513);
		break;
	}
	dsk->cerrar();
	return ok;
}
static int h_save(const char *name, const u8 *data, u64 n) {
	if (!disk_open()) return 0;
	u64 cap = (n + 511) / 512 * 512 + 512; u8 *b = h_alloc(cap); int ok = 0;
	if (b) { for (u64 j = 0; j < n; j++) b[j] = data[j]; ok = dsk->escribir(name, b, n); h_free(b, cap); }
	dsk->cerrar();
	return ok;
}

/* ---- El motor de red (como IA.MOD, ia.c web_engine) ---- */
#define WR_BYTES 0x8000000ull
#define WR_FONT 0x200000ull
#define WR_SINK 0x1000000ull
#define WR_SINK_BYTES 0x800000u
#define WR_DATA 0x7400000ull
#define WR_INFO 0x7500000ull
#define WR_RED_SLOT 0x7500800ull
#define WR_CODE 0x7600000ull
#define JS_READY 0x5944414552534aull
struct JsInfo { u64 ready, unix_ms, tsc0, tsc_hz; u32 fnv, loads, reads, error; };
struct NetJob {
	u32 magic, op, token, pad; char url[192];
	u32 state, error, status, flags, header_bytes, body_bytes, redirects, sock;
	char final[192]; char headers[1024]; u64 sent, received;
	u64 post_body; u32 post_bytes, post_long; char post_head[1536];
};
static const u8 *pack_entry(const char *name, u32 *bytes) {
	const struct BootInfo *b = K->boot_info(); if (!b->pack || !b->pack_bytes) return 0;
	const u8 *p = (const u8 *)b->pack; u32 count = *(const u32 *)(p + 16);
	for (u32 i = 0; i < count; i++) { const char *n = (const char *)(p + 64 + i * 20); u32 k = 0; while (name[k] && n[k] == name[k]) k++;
		if (!name[k] && (k == 12 || !n[k])) { *bytes = *(const u32 *)(p + 64 + i * 20 + 16); return p + *(const u32 *)(p + 64 + i * 20 + 12); } }
	return 0;
}
static u64 days_from_1970(u32 y, u32 m, u32 d) { y -= m <= 2; u32 era = y / 400, yoe = y - era * 400, doy = (153 * (m + (m > 2 ? -3 : 9)) + 2) / 5 + d - 1, doe = yoe * 365 + yoe / 4 - yoe / 100 + doy; return (u64)era * 146097 + doe - 719468; }

/* ---- El estado: se queda en memoria entre una orden y otra ---- */
#define CL_MAGIC 0x31445541414c43ull /* "CLAAUD1" */
#define HIST_BYTES 0x400000u    /* the messages array, JSON, without its brackets */
#define BODY_BYTES 0x480000u    /* one request */
#define OUT_BYTES 0x40000u      /* one tool's answer */
struct Claude {
	u64 magic; u64 (*orden)(const char *a);
	u64 region; u32 token;
	char *hist; u32 hist_n, turns;
	char *body; char *out;
	char model[40]; char key[256]; char url[192];  /* url: only for tests (claude servidor) */
	u32 perm;                   /* 0 ask, 1 all, 2 none */
	u64 in_tokens, out_tokens;
	struct NetJob job;
};
static struct Claude *C;

static int engine(void) {
	if (C->region) return 1;
	struct Red *red = (struct Red *)K->find("red");
	if (!red) { K->run("red", ""); red = (struct Red *)K->find("red"); }
	if (!red || red->magic != RED_MAGIC) { K->print("Claude: no hay red (servicio \"red\").\n"); return 0; }
	u32 bytes = 0; const u8 *m = pack_entry("MOTOR", &bytes);
	if (!m || bytes < 64 || *(const u64 *)m != 0x31544f4d324e534aull) { K->print("Claude: falta el motor de red (MOTOR).\n"); return 0; }
	u32 code = *(const u32 *)(m + 8), data = *(const u32 *)(m + 12), bss = *(const u32 *)(m + 16), nrel = *(const u32 *)(m + 20);
	if (64ull + code + data + nrel * 4ull > bytes || code > 0x200000 || data + bss > 0x100000) return 0;
	u8 *R = K->alloc(WR_BYTES / 4096); if (!R) { K->print("Claude: sin memoria para el motor.\n"); return 0; }
	memcpy(R + WR_CODE, m + 64, code); memcpy(R + WR_DATA, m + 64 + code, data); memset(R + WR_DATA + data, 0, bss);
	const u32 *rel = (const u32 *)(m + 64 + code + data);
	for (u32 i = 0; i < nrel; i++) { u32 off = rel[i]; if ((off >= WR_DATA && off + 8 <= WR_DATA + data) || (off >= WR_CODE && off + 8 <= WR_CODE + code)) *(u64 *)(R + off) += (u64)R; }
	memcpy(R + WR_FONT, (const void *)0xB000ull, 4096);
	u64 c0 = K->ticks(); while (K->ticks() == c0) K->dormir(1); c0 = K->ticks(); u64 t0 = tsc(); while (K->ticks() < c0 + 200) K->dormir(5);
	u64 hz = (tsc() - t0) * 5;
	volatile struct JsInfo *in = (volatile struct JsInfo *)(R + WR_INFO);
	u8 rtc[6] = {1, 1, 26, 0, 0, 0}; K->rtc(rtc);
	in->tsc_hz = hz; in->unix_ms = (days_from_1970(2000 + rtc[2], rtc[1], rtc[0]) * 86400ull + rtc[3] * 3600ull + rtc[4] * 60ull + rtc[5]) * 1000ull; in->tsc0 = tsc();
	*(struct Red **)(R + WR_RED_SLOT) = red; __asm__ volatile("" ::: "memory"); in->ready = JS_READY;
	C->region = (u64)R; return 1;
}
static u32 net(u32 op) { struct NetJob *j = &C->job; j->magic = 0x3154454eu; j->op = op; return ((u32 (*)(struct NetJob *))(C->region + WR_CODE + 32))(j); }
/* POST body to url; the answer (any status) in *ans. 1 done, 0 failed (said), -1 stopped by a key. */
static int post(const char *url, const char *head, const char *body, u32 n, const u8 **ans, u32 *ans_n, u32 *status) {
	struct NetJob *j = &C->job; memset(j, 0, sizeof(*j)); j->token = ++C->token;
	u32 k = 0; for (; url[k] && k < 191; k++) j->url[k] = url[k]; j->url[k] = 0;
	k = 0; for (; head[k] && k < sizeof(j->post_head) - 1; k++) j->post_head[k] = head[k]; j->post_head[k] = 0;
	j->post_body = (u64)body; j->post_bytes = n; j->post_long = 1;
	u32 r = net(5);
	if (r != 1) { K->print("Claude: el motor no acepta la peticion (error "); K->print_dec(j->error); K->print(").\n"); return 0; }
	u64 t0 = K->ticks(), dot = t0;
	while (j->state != 7 && j->state != 8) {
		K->dormir(10); net(2);
		long key = K->trykey();
		if (key == 27) { net(3); K->print("\nClaude: parado.\n"); return -1; }
		u64 now = K->ticks(); if (now - dot >= 3000) { dot = now; K->putc('.'); }
		if (now - t0 > 900000) { net(3); K->print("\nClaude: sin respuesta en 15 minutos.\n"); return 0; }
	}
	if (j->state == 8 || !(j->flags & 8)) {
		static const char *const why[] = {"", "direccion mal", "demasiadas redirecciones", "", "sin conexiones libres", "no encuentro el nombre (DNS)", "no conecta", "tiempo agotado"};
		K->print("\nClaude: fallo la conexion: ");
		if (j->error < 8 && why[j->error][0]) K->print(why[j->error]); else if (j->error == 17) K->print("cifrado (TLS)"); else { K->print("error "); K->print_dec(j->error); }
		K->print(".\n"); return 0;
	}
	*ans = (const u8 *)(C->region + WR_SINK); *ans_n = j->body_bytes < WR_SINK_BYTES ? j->body_bytes : WR_SINK_BYTES; *status = j->status;
	return 1;
}

/* ---- JSON: lo justo para leer la respuesta ---- */
static u32 js_ws(const u8 *b, u32 n, u32 i) { while (i < n && (b[i] == ' ' || b[i] == '\n' || b[i] == '\r' || b[i] == '\t')) i++; return i; }
/* End of the value starting at i (after its last byte), or n if broken. */
static u32 js_skip(const u8 *b, u32 n, u32 i) {
	i = js_ws(b, n, i); if (i >= n) return n;
	if (b[i] == '"') { i++; while (i < n && b[i] != '"') { if (b[i] == '\\') i++; i++; } return i < n ? i + 1 : n; }
	if (b[i] == '{' || b[i] == '[') {
		u32 depth = 0;
		for (; i < n; i++) {
			if (b[i] == '"') { i++; while (i < n && b[i] != '"') { if (b[i] == '\\') i++; i++; } continue; }
			if (b[i] == '{' || b[i] == '[') depth++;
			else if (b[i] == '}' || b[i] == ']') { if (!--depth) return i + 1; }
		}
		return n;
	}
	while (i < n && b[i] != ',' && b[i] != '}' && b[i] != ']' && b[i] != ' ' && b[i] != '\n' && b[i] != '\r') i++;
	return i;
}
/* The value of key in the object at i (only its own members), or n. */
static u32 js_key(const u8 *b, u32 n, u32 i, const char *key) {
	i = js_ws(b, n, i); if (i >= n || b[i] != '{') return n; i++;
	u32 kl = slen(key);
	for (;;) {
		i = js_ws(b, n, i); if (i >= n || b[i] == '}') return n;
		if (b[i] != '"') return n;
		u32 ks = i + 1, ke = js_skip(b, n, i); if (ke >= n) return n;
		i = js_ws(b, n, ke); if (i >= n || b[i] != ':') return n; i++;
		u32 vs = js_ws(b, n, i);
		if (ke - 1 - ks == kl) { u32 q = 0; while (q < kl && b[ks + q] == (u8)key[q]) q++; if (q == kl) return vs; }
		i = js_ws(b, n, js_skip(b, n, vs)); if (i < n && b[i] == ',') i++;
	}
}
/* Elements of the array at i: *at is 0 the first time; the next element's start, or n at the end. */
static u32 js_next(const u8 *b, u32 n, u32 arr, u32 *at) {
	u32 i;
	if (!*at) { i = js_ws(b, n, arr); if (i >= n || b[i] != '[') return n; i = js_ws(b, n, i + 1); }
	else { i = js_ws(b, n, js_skip(b, n, *at)); if (i < n && b[i] == ',') i = js_ws(b, n, i + 1); }
	if (i >= n || b[i] == ']') return n;
	*at = i; return i;
}
/* The string at i decoded to UTF-8 in o (cap bytes); its length. */
static u32 js_str(const u8 *b, u32 n, u32 i, char *o, u32 cap) {
	u32 k = 0; if (i >= n || b[i] != '"') { o[0] = 0; return 0; } i++;
	while (i < n && b[i] != '"' && k + 4 < cap) {
		u8 c = b[i++];
		if (c != '\\') { o[k++] = (char)c; continue; }
		if (i >= n) break; c = b[i++];
		if (c == 'n') o[k++] = '\n'; else if (c == 't') o[k++] = '\t'; else if (c == 'r') o[k++] = '\r'; else if (c == 'b' || c == 'f') o[k++] = ' ';
		else if (c == 'u' && i + 4 <= n) {
			u32 cp = 0; for (u32 q = 0; q < 4; q++) { u8 h = b[i + q]; cp = cp * 16 + (h >= '0' && h <= '9' ? h - '0' : h >= 'a' && h <= 'f' ? h - 'a' + 10 : h >= 'A' && h <= 'F' ? h - 'A' + 10 : 0); }
			i += 4;
			if (cp >= 0xd800 && cp < 0xdc00 && i + 6 <= n && b[i] == '\\' && b[i + 1] == 'u') { i += 6; cp = 0x2753; }
			k = put_utf8(o, k, cp);
		} else o[k++] = (char)c;
	}
	o[k] = 0; return k;
}
static int js_is(const u8 *b, u32 n, u32 i, const char *s) { if (i >= n || b[i] != '"') return 0; i++; while (*s) { if (i >= n || b[i++] != (u8)*s++) return 0; } return i < n && b[i] == '"'; }
static u64 js_num(const u8 *b, u32 n, u32 i) { u64 v = 0; while (i < n && b[i] >= '0' && b[i] <= '9') v = v * 10 + (b[i++] - '0'); return v; }

/* ---- Escribir JSON ---- */
static u32 add(char *o, u32 k, u32 cap, const char *s) { while (*s && k + 1 < cap) o[k++] = *s++; o[k] = 0; return k; }
/* A JSON string from UTF-8 text. */
static u32 add_js(char *o, u32 k, u32 cap, const u8 *t, u32 n) {
	if (k + 2 >= cap) return k; o[k++] = '"';
	for (u32 i = 0; i < n && k + 8 < cap; i++) {
		u8 c = t[i];
		if (c == '"' || c == '\\') { o[k++] = '\\'; o[k++] = (char)c; }
		else if (c == '\n') { o[k++] = '\\'; o[k++] = 'n'; }
		else if (c == '\r') { o[k++] = '\\'; o[k++] = 'r'; }
		else if (c == '\t') { o[k++] = '\\'; o[k++] = 't'; }
		else if (c < 0x20) { static const char H[] = "0123456789abcdef"; k = add(o, k, cap, "\\u00"); o[k++] = H[c >> 4]; o[k++] = H[c & 15]; }
		else o[k++] = (char)c;
	}
	o[k++] = '"'; o[k] = 0; return k;
}
/* Latin-1 (the disk's text) to UTF-8, or the other way. */
static u32 lat_utf8(const u8 *t, u32 n, char *o, u32 cap) { u32 k = 0; for (u32 i = 0; i < n && k + 3 < cap; i++) { u8 c = t[i]; if (c == 0) continue; k = put_utf8(o, k, c); } o[k] = 0; return k; }
static u32 utf8_lat(const u8 *t, u32 n, u8 *o, u32 cap) {
	u32 k = 0; for (u32 i = 0; i < n && k + 3 < cap;) {
		u32 cp = utf8_next(t, n, &i);
		if (cp < 0x100) o[k++] = (u8)cp;
		else if (cp == 0x2026) { o[k++] = '.'; o[k++] = '.'; o[k++] = '.'; }
		else { char c = uni_437(cp); o[k++] = (u8)(c == '?' ? '?' : (u8)c < 0x80 ? (u8)c : '?'); }
	}
	return k;
}

/* ---- La conversación en el disco, para leerla después en el editor ---- */
static void log_append(const char *who, const u8 *utf, u32 n) {
	u8 *old = 0; u64 on = 0; int had = h_load("Claude/conversacion.txt", &old, &on);
	if (on > 0x300000) { h_free(old, on + 513); had = 0; on = 0; }
	u32 cap = (u32)on + n + 256; u8 *b = h_alloc(cap); if (!b) { if (had) h_free(old, on + 513); return; }
	u32 k = 0; if (had) { memcpy(b, old, on); k = (u32)on; h_free(old, on + 513); }
	u8 t[6] = {1, 1, 26, 0, 0, 0}; K->rtc(t);
	char hd[64]; u32 q = 0; hd[q++] = '\n'; hd[q++] = '['; hd[q++] = (char)('0' + t[0] / 10); hd[q++] = (char)('0' + t[0] % 10); hd[q++] = '/'; hd[q++] = (char)('0' + t[1] / 10); hd[q++] = (char)('0' + t[1] % 10);
	hd[q++] = ' '; hd[q++] = (char)('0' + t[3] / 10); hd[q++] = (char)('0' + t[3] % 10); hd[q++] = ':'; hd[q++] = (char)('0' + t[4] / 10); hd[q++] = (char)('0' + t[4] % 10); hd[q++] = ']'; hd[q++] = ' ';
	for (const char *w = who; *w; w++) hd[q++] = *w; hd[q++] = ':'; hd[q++] = '\n';
	memcpy(b + k, hd, q); k += q;
	k += utf8_lat(utf, n, b + k, cap - k - 2); b[k++] = '\n';
	h_save("Claude/conversacion.txt", b, k); h_free(b, cap);
}

/* ---- Herramientas (paso 2) ---- */
static const char TOOLS[] =
	"[{\"name\":\"leer_archivo\",\"description\":\"Lee un archivo del disco de datos de Sistema IA Ñ (texto). Los nombres llevan carpetas con barras, por ejemplo Documentos/notas.txt o IA/Lab/prueba.c.\","
	"\"input_schema\":{\"type\":\"object\",\"properties\":{\"nombre\":{\"type\":\"string\"}},\"required\":[\"nombre\"],\"additionalProperties\":false}},"
	"{\"name\":\"escribir_archivo\",\"description\":\"Crea o sustituye un archivo de texto en el disco de datos de Sistema IA Ñ. Pide permiso al usuario.\","
	"\"input_schema\":{\"type\":\"object\",\"properties\":{\"nombre\":{\"type\":\"string\"},\"contenido\":{\"type\":\"string\"}},\"required\":[\"nombre\",\"contenido\"],\"additionalProperties\":false}},"
	"{\"name\":\"ver_carpeta\",\"description\":\"Nombres y tamanos de los archivos cuyo nombre empieza por la carpeta dada (vacia = todos, hasta 400).\","
	"\"input_schema\":{\"type\":\"object\",\"properties\":{\"carpeta\":{\"type\":\"string\"}},\"required\":[\"carpeta\"],\"additionalProperties\":false}},"
	"{\"name\":\"ejecutar_orden\",\"description\":\"Ejecuta una orden de la consola de Sistema IA Ñ (el nombre de un modulo y sus argumentos, como en la consola). Lo que escribe sale en la pantalla del usuario, no vuelve aqui: para leer la salida usa ordenes que la dejan en un archivo, como 'linux >IA/Claude/salida.txt !SEG tcc/tcc -run IA/Claude/p.c' o 'qbasic correr IA/Claude/p.bas >IA/Claude/salida.txt', y luego leer_archivo. Pide permiso al usuario.\","
	"\"input_schema\":{\"type\":\"object\",\"properties\":{\"orden\":{\"type\":\"string\"}},\"required\":[\"orden\"],\"additionalProperties\":false}}]";
static const char SYSTEM[] =
	"Eres Claude, de Anthropic, funcionando dentro de Sistema IA Ñ, un sistema operativo propio para PC (x86-64) hecho por su usuario, "
	"con su propio nucleo y modulos. El usuario te escribe desde la consola de texto de Sistema IA Ñ: responde en espanol, en texto plano "
	"y sin Markdown (ni asteriscos, ni almohadillas, ni tablas), con lineas cortas. Puedes usar herramientas para leer y escribir "
	"archivos del disco de datos y ejecutar ordenes de consola; no puedes modificar el nucleo ni los modulos del sistema.";

static int ask_yes(const char *what, const u8 *detail, u32 dn) {
	if (C->perm == 1) return 1;
	if (C->perm == 2) return 0;
	K->print("\nClaude quiere "); K->print(what); K->print(": "); say_utf8(detail, dn > 300 ? 300 : dn); if (dn > 300) K->print("...");
	K->print("\n  S = si, N = no: ");
	for (;;) { int c = K->getkey(); if (c == 's' || c == 'S') { K->print("si\n"); return 1; } if (c == 'n' || c == 'N' || c == 27) { K->print("no\n"); return 0; } }
}
/* Runs one tool; its answer (UTF-8) in C->out; 1 if it went wrong. */
static u32 tool_run(const u8 *b, u32 n, u32 name, u32 input, u32 *len) {
	char *o = C->out; u32 k = 0; static char a1[256]; int err = 0;
	if (js_is(b, n, name, "leer_archivo")) {
		js_str(b, n, js_key(b, n, input, "nombre"), a1, sizeof(a1));
		K->print("\n[Claude lee "); say_utf8((const u8 *)a1, slen(a1)); K->print("]");
		static u8 nl[256]; u32 ln = utf8_lat((const u8 *)a1, slen(a1), nl, sizeof(nl)); nl[ln] = 0;
		u8 *d = 0; u64 dn = 0;
		if (!h_load((const char *)nl, &d, &dn)) { k = add(o, 0, OUT_BYTES, "No existe ese archivo (o no se pudo leer)."); err = 1; }
		else { u32 m = dn > OUT_BYTES / 2 - 64 ? OUT_BYTES / 2 - 64 : (u32)dn; k = lat_utf8(d, m, o, OUT_BYTES - 64); if (m < dn) k = add(o, k, OUT_BYTES, "\n[... cortado]"); h_free(d, dn + 513); }
	} else if (js_is(b, n, name, "escribir_archivo")) {
		js_str(b, n, js_key(b, n, input, "nombre"), a1, sizeof(a1));
		u32 cs = js_key(b, n, input, "contenido");
		if (!ask_yes("escribir el archivo", (const u8 *)a1, slen(a1))) { k = add(o, 0, OUT_BYTES, "El usuario no lo permitio."); err = 1; }
		else {
			char *t = h_alloc(0x200000); u8 *l = h_alloc(0x200000);
			if (!t || !l) { k = add(o, 0, OUT_BYTES, "Sin memoria."); err = 1; }
			else {
				u32 tn = js_str(b, n, cs, t, 0x200000); u32 lnn = utf8_lat((const u8 *)t, tn, l, 0x200000);
				static u8 nl[256]; u32 ln = utf8_lat((const u8 *)a1, slen(a1), nl, sizeof(nl)); nl[ln] = 0;
				if (h_save((const char *)nl, l, lnn)) { k = add(o, 0, OUT_BYTES, "Escrito."); K->print("[Claude escribe "); say_utf8((const u8 *)a1, slen(a1)); K->print("]"); }
				else { k = add(o, 0, OUT_BYTES, "No se pudo escribir."); err = 1; }
			}
			if (t) h_free(t, 0x200000); if (l) h_free(l, 0x200000);
		}
	} else if (js_is(b, n, name, "ver_carpeta")) {
		js_str(b, n, js_key(b, n, input, "carpeta"), a1, sizeof(a1));
		static u8 nl[256]; u32 ln = utf8_lat((const u8 *)a1, slen(a1), nl, sizeof(nl)); nl[ln] = 0;
		if (!disk_open()) { k = add(o, 0, OUT_BYTES, "No hay disco de datos."); err = 1; }
		else {
			u32 shown = 0;
			for (u32 i = 0; i < MAX_FILES && shown < 400; i++) if (dsk->dir[i].used) {
				const char *f = dsk->dir[i].name; u32 q = 0; while (q < ln && f[q] == (char)nl[q]) q++;
				if (q < ln) continue;
				k = lat_utf8((const u8 *)f, slen(f), o + k, OUT_BYTES - k - 64) + k;
				char d[24]; u32 v = (u32)dsk->dir[i].bytes, z = 0; char tt[12]; u32 tz = 0; do { tt[tz++] = (char)('0' + v % 10); v /= 10; } while (v);
				d[z++] = ' '; while (tz) d[z++] = tt[--tz]; d[z++] = ' '; d[z++] = 'B'; d[z++] = '\n'; d[z] = 0; k = add(o, k, OUT_BYTES, d); shown++;
			}
			dsk->cerrar();
			if (!shown) k = add(o, k, OUT_BYTES, "Ningun archivo con ese principio.");
		}
	} else if (js_is(b, n, name, "ejecutar_orden")) {
		js_str(b, n, js_key(b, n, input, "orden"), a1, sizeof(a1));
		if (!ask_yes("ejecutar la orden", (const u8 *)a1, slen(a1))) { k = add(o, 0, OUT_BYTES, "El usuario no lo permitio."); err = 1; }
		else {
			static char line[256]; u32 ln = 0;
			for (u32 i = 0, m = slen(a1); i < m && ln + 1 < sizeof(line);) { u32 cp = utf8_next((const u8 *)a1, m, &i); line[ln++] = uni_437(cp); } line[ln] = 0;
			char mod[16]; u32 q = 0; const char *p = line; while (*p == ' ') p++;
			while (*p && *p != ' ' && q < 12) { char c = *p++; mod[q++] = c >= 'A' && c <= 'Z' ? (char)(c + 32) : c; } mod[q] = 0; while (*p == ' ') p++;
			if (!q || same(mod, "claude")) { k = add(o, 0, OUT_BYTES, "Orden no valida."); err = 1; }
			else { K->print("\n[Claude ejecuta: "); K->print(line); K->print("]\n"); K->run(mod, p); k = add(o, 0, OUT_BYTES, "Ejecutada (lo que escribio salio en la pantalla del usuario)."); }
		}
	} else { k = add(o, 0, OUT_BYTES, "Herramienta desconocida."); err = 1; }
	*len = k; return (u32)err;
}

/* ---- Una vuelta con la API ---- */
static const char *model_id(void) { return C->model[0] ? C->model : "claude-opus-5-5"; }
static int hist_add(const char *s, u32 n) {
	if (C->hist_n + n + 2 >= HIST_BYTES) { K->print("Claude: la conversacion es demasiado larga; empieza otra con \"claude nueva\".\n"); return 0; }
	if (C->hist_n) C->hist[C->hist_n++] = ',';
	memcpy(C->hist + C->hist_n, s, n); C->hist_n += n; C->hist[C->hist_n] = 0; return 1;
}
/* Sends the conversation; shows the answer; runs tools until Claude ends. */
static int talk(void) {
	for (u32 round = 0; round < 40; round++) {
		char *b = C->body; u32 k = 0, cap = BODY_BYTES;
		k = add(b, k, cap, "{\"model\":\""); k = add(b, k, cap, model_id()); k = add(b, k, cap, "\",\"max_tokens\":16000,\"system\":");
		k = add_js(b, k, cap, (const u8 *)SYSTEM, slen(SYSTEM));
		k = add(b, k, cap, ",\"tools\":"); k = add(b, k, cap, TOOLS);
		if (!same(model_id(), "claude-haiku-5-5")) k = add(b, k, cap, ",\"fallbacks\":\"default\"");
		k = add(b, k, cap, ",\"messages\":["); if (k + C->hist_n + 8 >= cap) { K->print("Claude: peticion demasiado grande.\n"); return 0; }
		memcpy(b + k, C->hist, C->hist_n); k += C->hist_n; k = add(b, k, cap, "]}");
		static char head[600]; u32 h = 0;
		h = add(head, h, sizeof(head), "x-api-key: "); h = add(head, h, sizeof(head), C->key); h = add(head, h, sizeof(head), "\r\nanthropic-version: 2023-06-01\r\n");
		if (!same(model_id(), "claude-haiku-5-5")) h = add(head, h, sizeof(head), "anthropic-beta: server-side-fallback-2026-07-01\r\n");
		const u8 *a; u32 an, st;
		int r = post(C->url[0] ? C->url : "https://api.anthropic.com/v1/messages", head, b, k, &a, &an, &st);
		if (r <= 0) return 0;
		if (st != 200) {
			static char msg[600]; u32 e = js_key(a, an, 0, "error");
			u32 m = e < an ? js_str(a, an, js_key(a, an, e, "message"), msg, sizeof(msg)) : 0;
			K->print("\nClaude: la API contesta "); K->print_dec(st); K->print(": ");
			if (m) say_utf8((const u8 *)msg, m); else say_utf8(a, an > 300 ? 300 : an);
			if (st == 401) K->print("\n  (Revisa la clave: claude clave CLAVE)");
			K->print("\n"); return 0;
		}
		u32 us = js_key(a, an, 0, "usage");
		if (us < an) { C->in_tokens += js_num(a, an, js_key(a, an, us, "input_tokens")); C->out_tokens += js_num(a, an, js_key(a, an, us, "output_tokens")); }
		u32 content = js_key(a, an, 0, "content"); if (content >= an) { K->print("\nClaude: respuesta sin contenido.\n"); return 0; }
		u32 ce = js_skip(a, an, content);
		/* The assistant's turn as it came (thinking and fallback blocks too), for the next request. */
		{ static char pre[] = "{\"role\":\"assistant\",\"content\":"; u32 need = sizeof(pre) - 1 + (ce - content) + 1;
			char *t = h_alloc(need + 1); if (!t) return 0; memcpy(t, pre, sizeof(pre) - 1); memcpy(t + sizeof(pre) - 1, a + content, ce - content); t[need - 1] = '}';
			int ok = hist_add(t, need); h_free(t, need + 1); if (!ok) return 0; }
		K->putc('\n');
		/* Text first, then the tools it asked for. */
		u32 at = 0, tools = 0;
		for (u32 e; (e = js_next(a, an, content, &at)) < an;) {
			u32 ty = js_key(a, an, e, "type");
			if (js_is(a, an, ty, "text")) {
				static char tx[0x40000]; u32 tn = js_str(a, an, js_key(a, an, e, "text"), tx, sizeof(tx));
				say_utf8((const u8 *)tx, tn); K->putc('\n'); log_append("Claude", (const u8 *)tx, tn);
			} else if (js_is(a, an, ty, "tool_use")) tools++;
		}
		u32 sr = js_key(a, an, 0, "stop_reason");
		if (js_is(a, an, sr, "refusal")) { K->print("Claude: no responde a esto (lo rechazan sus filtros de seguridad).\n"); return 0; }
		if (js_is(a, an, sr, "max_tokens")) K->print("[la respuesta se corto por su longitud]\n");
		if (!tools || !js_is(a, an, sr, "tool_use")) return 1;
		/* tool_result blocks, all in one user message. The answer stays where it is until the next request. */
		char *r2 = h_alloc(OUT_BYTES * 2 + 0x10000); if (!r2) return 0;
		u32 rk = add(r2, 0, OUT_BYTES * 2, "{\"role\":\"user\",\"content\":["); u32 first = 1; at = 0;
		for (u32 e; (e = js_next(a, an, content, &at)) < an;) {
			if (!js_is(a, an, js_key(a, an, e, "type"), "tool_use")) continue;
			static char id[128]; js_str(a, an, js_key(a, an, e, "id"), id, sizeof(id));
			u32 len; u32 bad = tool_run(a, an, js_key(a, an, e, "name"), js_key(a, an, e, "input"), &len);
			if (!first) r2[rk++] = ','; first = 0;
			rk = add(r2, rk, OUT_BYTES * 2, "{\"type\":\"tool_result\",\"tool_use_id\":\""); rk = add(r2, rk, OUT_BYTES * 2, id); rk = add(r2, rk, OUT_BYTES * 2, "\",\"content\":");
			rk = add_js(r2, rk, OUT_BYTES * 2 + 0x8000, (const u8 *)C->out, len);
			if (bad) rk = add(r2, rk, OUT_BYTES * 2 + 0x8000, ",\"is_error\":true");
			rk = add(r2, rk, OUT_BYTES * 2 + 0x8000, "}");
		}
		rk = add(r2, rk, OUT_BYTES * 2 + 0x10000, "]}");
		int ok = hist_add(r2, rk); h_free(r2, OUT_BYTES * 2 + 0x10000); if (!ok) return 0;
		K->print("\n");
	}
	K->print("Claude: demasiadas vueltas con herramientas; escribele para seguir.\n");
	return 1;
}

/* ---- Las órdenes ---- */
static void load_key(void) {
	if (C->key[0]) return;
	u8 *d = 0; u64 n = 0; if (!h_load("Claude/clave.txt", &d, &n)) return;
	u32 k = 0; for (u64 i = 0; i < n && k + 1 < sizeof(C->key); i++) { u8 c = d[i]; if (c > ' ' && c < 127) C->key[k++] = (char)c; } C->key[k] = 0;
	h_free(d, n + 513);
}
static u64 orden(const char *a) {
	while (*a == ' ') a++;
	if (!*a || word(&a, "ayuda")) {
		K->print("claude PREGUNTA        habla con Claude (sigue la conversacion; Esc la para)\n"
		         "claude nueva           empieza otra conversacion\n"
		         "claude clave CLAVE     guarda la clave de la API de Anthropic (console.anthropic.com)\n"
		         "claude modelo opus|sonnet|haiku\n"
		         "claude permisos pedir|todo|nada   (escribir archivos y ejecutar ordenes)\n"
		         "claude estado\n");
		return 0;
	}
	if (word(&a, "nueva")) { C->hist_n = 0; C->hist[0] = 0; C->turns = 0; K->print("Claude: conversacion nueva.\n"); return 0; }
	if (word(&a, "clave")) {
		u32 k = 0; while (*a && k + 1 < sizeof(C->key)) { char c = *a++; if (c > ' ' && c < 127) C->key[k++] = c; } C->key[k] = 0;
		if (k < 20) { C->key[0] = 0; K->print("Claude: esa clave es demasiado corta.\n"); return 1; }
		if (!h_save("Claude/clave.txt", (const u8 *)C->key, k)) { K->print("Claude: no pude guardarla en el disco (queda solo en memoria).\n"); return 1; }
		K->print("Claude: clave guardada en Claude/clave.txt (termina en "); K->print(C->key + k - 4); K->print(").\n"); return 0;
	}
	if (word(&a, "modelo")) {
		if (word(&a, "opus")) C->model[0] = 0;
		else if (word(&a, "sonnet")) { char *m = C->model; const char *s = "claude-sonnet-5-5"; while ((*m++ = *s++)); }
		else if (word(&a, "haiku")) { char *m = C->model; const char *s = "claude-haiku-5-5"; while ((*m++ = *s++)); }
		else if (*a) { u32 k = 0; while (*a && *a != ' ' && k + 1 < sizeof(C->model)) C->model[k++] = *a++; C->model[k] = 0; }
		K->print("Claude: modelo "); K->print(model_id()); K->print(".\n"); return 0;
	}
	if (word(&a, "servidor")) { u32 k = 0; while (*a && *a != ' ' && k + 1 < sizeof(C->url)) C->url[k++] = *a++; C->url[k] = 0; K->print("Claude: servidor "); K->print(C->url[0] ? C->url : "de Anthropic"); K->print(".\n"); return 0; }
	if (word(&a, "permisos")) {
		if (word(&a, "todo")) C->perm = 1; else if (word(&a, "nada")) C->perm = 2; else if (word(&a, "pedir")) C->perm = 0;
		K->print("Claude: permisos "); K->print(C->perm == 1 ? "todo (escribe y ejecuta sin preguntar)" : C->perm == 2 ? "nada (no escribe ni ejecuta)" : "pedir (pregunta antes de escribir o ejecutar)"); K->print(".\n"); return 0;
	}
	if (word(&a, "estado")) {
		load_key();
		K->print("Claude: modelo "); K->print(model_id()); K->print(", clave "); K->print(C->key[0] ? "puesta" : "sin poner");
		K->print(", "); K->print_dec(C->turns); K->print(" preguntas en esta conversacion, gastados ");
		K->print_dec(C->in_tokens); K->print(" tokens de entrada y "); K->print_dec(C->out_tokens); K->print(" de salida.\n");
		/* Opus 5.5: 4 $ / 20 $ por millón; sonnet 2 / 10; haiku 0,10 / 0,50 (2026-12). */
		u64 ci = same(model_id(), "claude-haiku-5-5") ? 10 : same(model_id(), "claude-sonnet-5-5") ? 200 : 400, co = ci * 5;
		u64 cents = (C->in_tokens * ci + C->out_tokens * co) / 1000000;
		K->print("  Unos "); K->print_dec(cents / 100); K->putc(','); K->putc((char)('0' + cents % 100 / 10)); K->putc((char)('0' + cents % 10)); K->print(" $ en esta sesion (aproximado).\n");
		return 0;
	}
	/* A question. */
	load_key();
	if (!C->key[0]) { K->print("Claude: falta la clave de la API. Sacala en console.anthropic.com y ponla con: claude clave CLAVE\n"); return 1; }
	if (!engine()) return 1;
	static char q[1024]; u32 k = 0;
	for (const char *p = a; *p && k + 4 < sizeof(q); p++) k = put_utf8(q, k, cp437_uni((u8)*p));
	q[k] = 0;
	static char m[2400]; u32 mk = add(m, 0, sizeof(m), "{\"role\":\"user\",\"content\":"); mk = add_js(m, mk, sizeof(m), (const u8 *)q, k); mk = add(m, mk, sizeof(m), "}");
	u32 before = C->hist_n;
	if (!hist_add(m, mk)) return 1;
	log_append("Usuario", (const u8 *)q, k);
	C->turns++;
	K->print("Claude piensa");
	/* A turn that failed leaves the conversation as it was (an unanswered tool call would break the next one). */
	if (!talk()) { C->hist_n = before; C->hist[before] = 0; C->turns--; }
	return 0;
}

u64 mod_main(const struct Kapi *k, const char *args) {
	K = k;
	struct Claude *c = (struct Claude *)k->find("claude");
	if (c && c->magic == CL_MAGIC) { C = c; return c->orden(args ? args : ""); }
	if (!KAPI_HAS(k, dormir)) { k->print("Claude necesita el nucleo con tareas.\n"); return 1; }
	C = h_alloc(sizeof(struct Claude));
	if (!C) { k->print("Claude: sin memoria.\n"); return 1; }
	C->hist = h_alloc(HIST_BYTES + 16); C->body = h_alloc(BODY_BYTES); C->out = h_alloc(OUT_BYTES);
	if (!C->hist || !C->body || !C->out) { k->print("Claude: sin memoria.\n"); return 1; }
	C->magic = CL_MAGIC; C->orden = orden;
	k->publish("claude", (u64)C); k->keep();
	return orden(args ? args : "");
}
