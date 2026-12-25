/* Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
 * Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
 * Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
 * Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE. */
/* ACCESO.MOD: the voice mode (2026-12-21, user: "imagínate un señor ciego, solo puede hacer funcionar el sistema con
 * su voz"; "la ia funciona bajo demanda, por lo tanto las primeras frases han de estar grabadas y no las emite la ia
 * sino un programa inicial"; "el reconocimiento de voz ha de reconocer todas las instrucciones", even where no AI was
 * downloaded). Started by INTERFAZ on every boot; it stays only with Acceso/modo_voz.txt on the data disk.
 * In its own task: the recorded greeting through AUDIO.MOD, the recogniser (oido.c) read from Acceso/oido.bin, then
 * for ever: wait for someone to speak, the words to text, the system's orders done here, the rest to the AI.
 * 2026-12-23 (user: "tanto el programa como la ia han de manejar el portatil"): what it understands and does without the
 * AI is in maneja.h (dictating and saving, sums in calcula.h, books, programs); here are its hands and its ears. On a
 * laptop it is on from the first boot ("el micro y sonido han de estar encendido siempre por defecto"); "acceso no" ends it.
 * Console: acceso [si | no | di FRASE | frase NOMBRE | oir NOMBRE.wav]. See include/acceso.h. */
#include "../../include/kapi.h"
#include "../../include/disco.h"
#include "../../include/audio.h"
#include "../../include/voz.h"
#include "../../include/ia.h"
#include "../../include/cpu.h"
#include "../../include/libro.h"
#include "../../include/teclas.h"
#include "../../include/acceso.h"
#include "oido.h"

const char mod_ayuda[] = "acceso [si | no | di FRASE | frase NOMBRE | oir NOMBRE.wav | sensibilidad 1..5 | silencio MS]  Modo voz para quien no ve la pantalla";
static const struct Kapi *K;
static struct Acceso X;
static struct Audio *AU;
static struct Oido O; static int oido_ok;
#define FLAG "Acceso/modo_voz.txt"
#define MODEL "Acceso/oido.bin"
void *memset(void *d, int c, unsigned long n) { u8 *p = d; while (n--) *p++ = (u8)c; return d; }
void *memcpy(void *d, const void *s, unsigned long n) { u8 *p = d; const u8 *q = s; while (n--) *p++ = *q++; return d; }
static void e9(const char *s) { while (*s) __asm__ volatile("outb %0,$0xe9" :: "a"(*s++)); }
static void e9n(u64 v) { char b[24]; int n = 0; do b[n++] = (char)('0' + v % 10); while (v /= 10); while (n) { char c[2] = { b[--n], 0 }; e9(c); } }
static void copy(char *o, u32 cap, const char *s) { u32 n = 0; while (s[n] && n + 1 < cap) { o[n] = s[n]; n++; } o[n] = 0; }
static u32 len(const char *s) { u32 n = 0; while (s[n]) n++; return n; }
static struct Disco *disco(void) { struct Disco *d = (struct Disco *)K->find("disco"); if (!d) { K->run("disco", ""); d = (struct Disco *)K->find("disco"); } return d && d->magic == DISCO_MAGIC ? d : 0; }
/* On with Acceso/modo_voz.txt, off if it says "no". With no such file: on where there is a battery (a laptop, with its
 * own microphone and speakers) and the recogniser is on the disk. */
static int flag_on(void) {
	struct Disco *d = disco(); if (!d || !d->abrir()) return 0;
	static u8 sec[512]; int on = 0;
	if (d->version >= 4) {
		u32 e = d->buscar(FLAG);
		if (e != DISCO_NADA) on = !(d->dir[e].bytes && d->leer(d->dir[e].lba, sec, 1) && sec[0] == 'n');
		else on = K->find("bateria") && d->buscar(MODEL) != DISCO_NADA;
	}
	d->cerrar(); return on;
}
static struct Audio *audio(void) {
	struct Audio *a = (struct Audio *)K->find("audio"); if (!a) { K->run("audio", "callado"); a = (struct Audio *)K->find("audio"); }
	return a && a->magic == AUDIO_MAGIC && a->listo ? a : 0;
}
static struct Voz *voz(void) {
	struct Voz *v = (struct Voz *)K->find("voz"); if (!v) { K->run("voz", ""); v = (struct Voz *)K->find("voz"); }
	return v && v->magic == VOZ_MAGIC ? v : 0;
}
static struct Ia *ia(void) { struct Ia *a = (struct Ia *)K->find("ia"); return a && a->magic == IA_SRV_MAGIC ? a : 0; }
static volatile u32 speaking;   /* a recorded sentence is playing */
static int x_frase(const char *nombre) {
	if (!AU) return 0;
	char f[96]; copy(f, sizeof f, "Acceso/"); u32 n = len(f);
	while (*nombre && n < 88) f[n++] = *nombre++;
	f[n] = 0; copy(f + n, sizeof f - n, ".wav");
	e9("[acceso: frase "); e9(f); e9("]\n");
	speaking = 1;
	if (!AU->tocar(f)) { speaking = 0; copy(X.error, sizeof X.error, AU->error); e9("[acceso: "); e9(AU->error); e9("]\n"); return 0; }
	while (AU->sonando()) K->dormir(20);
	speaking = 0;
	return 1;
}
/* The system speaks (a sentence, the voice, or the AI through the voice): the mic hears it too. */
static int talking(void) { struct Voz *v = (struct Voz *)K->find("voz"); return speaking || (v && v->magic == VOZ_MAGIC && v->hablando()) || (AU && AU->en_cola() > 0); }
/* What it says goes out while it keeps listening: a long text in pieces, the next when the one before is over. */
static char dicho[9000]; static u32 dpos; static u32 mio; /* mio = a recorded sentence of ours is playing */
static u32 habla;
static void parla(void) {
	struct Voz *v = voz(); static char p[700]; u32 n = 0, cut = 0;
	while (dicho[dpos + n] && n < 600) { p[n] = dicho[dpos + n]; n++; if ((p[n - 1] == '.' || p[n - 1] == '\n' || p[n - 1] == '?') && (dicho[dpos + n] == ' ' || dicho[dpos + n] == '\n' || p[n - 1] == '\n')) { cut = n; if (n > 300) break; } }
	if (dicho[dpos + n] && cut) n = cut;
	while (n && ((u8)dicho[dpos + n] & 0xc0) == 0x80) n--;      /* never inside a letter */
	p[n] = 0; dpos += n;
	e9("[acceso: digo "); e9(p); e9("]\n");
	if (!v || !(v->version >= 4 ? v->decir_con(p, habla) : v->decir(p))) { e9("[acceso: sin voz]\n"); dpos += len(dicho + dpos); }
}
static void corta(void) { dpos += len(dicho + dpos); if (mio && AU && AU->sonando()) AU->parar(); mio = 0; }
static void decir(const char *t) {
	corta(); copy(dicho, sizeof dicho, t); dpos = 0;
	u32 n = len(dicho); while (n && ((u8)dicho[n - 1] & 0x80) && len(t) > n) dicho[--n] = 0;
	parla();
}

/* ---- Memory for the recogniser: big pieces straight from the kernel, small ones from 1 MiB blocks ---- */
static u8 *pool; static u64 pool_left;
static void *mem(size_t n) {
	n = (n + 31) & ~(size_t)31;
	if (n >= 65536) return K->alloc((n + 4095) / 4096);
	if (n > pool_left) { pool = K->alloc(256); pool_left = pool ? 256 * 4096 : 0; if (!pool) return 0; }
	void *p = pool; pool += n; pool_left -= n; return p;
}
static uint64_t now(void) { return K->ticks(); }
static int load_oido(void) {
	struct Disco *d = disco(); if (!d || !d->abrir()) { copy(X.error, sizeof X.error, "No se abre el disco de datos"); return 0; }
	u32 e = d->version >= 4 ? d->buscar(MODEL) : DISCO_NADA;
	if (e == DISCO_NADA) { d->cerrar(); copy(X.error, sizeof X.error, "Falta " MODEL); return 0; }
	u64 bytes = d->dir[e].bytes, lba = d->dir[e].lba, pages = (bytes + 4095) / 4096 + 1;
	u8 *buf = K->alloc(pages); if (!buf) { d->cerrar(); copy(X.error, sizeof X.error, "El oido no cabe en la memoria"); return 0; }
	u64 sec = (bytes + 511) / 512; int ok = 1;
	for (u64 s = 0; s < sec && ok; s += 128) { u32 c = sec - s > 128 ? 128 : (u32)(sec - s); ok = d->leer(lba + s, buf + s * 512, c); }
	d->cerrar();
	if (!ok) { copy(X.error, sizeof X.error, "Error de lectura de " MODEL); return 0; }
	O.now = now;
	/* 15 s of speech and the second of silence after it (positions of 20 ms). */
	if (!oido_cargar(&O, buf, (size_t)bytes, 800, mem)) { copy(X.error, sizeof X.error, O.error); return 0; }
	return 1;
}

/* ---- Text: UTF-8 to code page 437 for the AI's box ---- */
static void to437(const char *s, char *o, u32 cap) {
	static const u8 lo[32] = {'A','A','A','A',0x8e,'A',0x92,0x80,'E',0x90,'E','E','I','I','I','I',0,0xa5,'O','O','O','O',0x99,0,0,'U','U','U',0x9a,'Y',0,0};
	static const u8 hi[32] = {0x85,0xa0,0x83,0,0x84,0,0,0x87,0x8a,0x82,0x88,0x89,0x8d,0xa1,0x8c,0x8b,0,0xa4,0x95,0xa2,0x93,0,0x94,0,0,0x97,0xa3,0x96,0x81,0,0,0};
	u32 n = 0;
	for (const u8 *u = (const u8 *)s; *u && n + 1 < cap; u++) {
		u8 c = *u;
		if (c == 0xc3 && u[1]) { u8 d = *++u; c = d >= 0xa0 ? hi[d - 0xa0] : d >= 0x80 ? lo[d - 0x80] : 0; if (!c) c = '?'; }
		else if (c == 0xc2 && u[1]) { u8 d = *++u; c = d == 0xbf ? 0xa8 : d == 0xa1 ? 0xad : ' '; }
		else if (c >= 0x80) { while ((u[1] & 0xc0) == 0x80) u++; c = ' '; }
		o[n++] = (char)c;
	}
	o[n] = 0;
}
#include "calcula.h"
#include "maneja.h"
#include "lucia.h"
#define LLAMAME "Hola, soy Lucía. Ya estoy aquí. Cuando quieras algo de mí, di primero mi nombre."
static const char *const MES[12] = {"enero", "febrero", "marzo", "abril", "mayo", "junio", "julio", "agosto", "septiembre", "octubre", "noviembre", "diciembre"};
static const char *const DIA[7] = {"domingo", "lunes", "martes", "miércoles", "jueves", "viernes", "sábado"};
static u32 num(char *o, u32 n, u32 v) { char b[12]; u32 k = 0; do b[k++] = (char)('0' + v % 10); while (v /= 10); while (k) o[n++] = b[--k]; o[n] = 0; return n; }
static u32 cat(char *o, u32 n, const char *s) { while (*s) o[n++] = *s++; o[n] = 0; return n; }
static void say_time(void) {
	u8 c[6]; K->rtc(c); u32 h = c[3], m = c[4], h12 = h % 12 ? h % 12 : 12; char t[96]; u32 n = 0;
	n = cat(t, n, h12 == 1 ? "Es la una" : "Son las ");
	if (h12 != 1) n = num(t, n, h12);
	if (m) { n = cat(t, n, " y "); n = num(t, n, m); }
	n = cat(t, n, h < 6 ? " de la madrugada." : h < 13 ? " de la mañana." : h < 21 ? " de la tarde." : " de la noche.");
	decir(t);
}
static void say_date(void) {
	u8 c[6]; K->rtc(c); u32 d = c[0], mo = c[1], y = 2000 + c[2];
	u32 yy = mo < 3 ? y - 1 : y, mm = mo < 3 ? mo + 12 : mo;
	u32 w = (d + 13 * (mm + 1) / 5 + yy % 100 + yy % 100 / 4 + yy / 400 - 2 * (yy / 100) + 700) % 7;   /* Zeller: 0 = sábado */
	char t[96]; u32 n = cat(t, 0, "Hoy es "); n = cat(t, n, DIA[(w + 6) % 7]); n = cat(t, n, ", ");
	n = num(t, n, d); n = cat(t, n, " de "); n = cat(t, n, MES[(mo - 1) % 12]); n = cat(t, n, " de "); n = num(t, n, y); cat(t, n, ".");
	decir(t);
}
static void volume(int up) {
	if (!AU) return;
	u32 v = AU->vol; v = up ? (v + 20 > 100 ? 100 : v + 20) : (v > 20 ? v - 20 : 10);
	AU->volumen(v);
	char t[64]; u32 n = cat(t, 0, "Volumen al "); n = num(t, n, v); cat(t, n, " por ciento.");
	decir(t);
}
static int any_model(void) {   /* a .gguf file anywhere on the data disk */
	struct Disco *d = disco(); if (!d || !d->abrir()) return 0;
	int found = 0;
	for (u32 i = 0; i < d->total && !found; i++) {
		if (!d->dir[i].used) continue;
		const char *n = d->dir[i].name; u32 l = len(n);
		found = l > 5 && n[l - 5] == '.' && (n[l - 4] | 32) == 'g' && (n[l - 3] | 32) == 'g' && (n[l - 2] | 32) == 'u' && (n[l - 1] | 32) == 'f';
	}
	d->cerrar(); return found;
}
/* ---- The hands of maneja.h ---- */
static u32 sigue_luego;            /* the book stopped to hear someone: it goes on when the answer is over */
static struct { u32 on; char w[12], a[128]; u32 tries; u64 at, seen; } G;   /* on: 1 close, then open; 2 close; 3 close, then ask */
static struct Libro *libro(void) { struct Libro *l = (struct Libro *)K->find("libro"); return l && l->magic == LIBRO_MAGIC ? l : 0; }
static int libro_haz(u32 o) {      /* done before it returns */
	struct Libro *l = libro(); if (!l) return 0;
	l->orden = o; for (u32 i = 0; i < 100 && l->orden && libro(); i++) K->dormir(10);
	return 1;
}
static u64 s_ms(void) { return K->ticks(); }
static void s_di(const char *t) { decir(t); }
static void s_frase(const char *wav, const char *t) {
	struct Voz *v = (struct Voz *)K->find("voz"); if (v && v->magic == VOZ_MAGIC && v->hablando()) v->callar();
	corta();
	char f[64]; copy(f, sizeof f, "Acceso/"); copy(f + 7, 40, wav); u32 n = len(f); copy(f + n, sizeof f - n, ".wav");
	struct Disco *d = disco(); int is = d && d->abrir(); if (is) { is = d->buscar(f) != DISCO_NADA; d->cerrar(); }
	if (is && AU && AU->tocar(f)) { e9("[acceso: frase "); e9(f); e9("]\n"); mio = 1; copy(dicho, sizeof dicho, t); dpos = len(dicho); }
	else decir(t);
}
static void calla_voz(void) {      /* the voice only: what the AI is writing goes on */
	corta(); struct Voz *v = (struct Voz *)K->find("voz"); if (v && v->magic == VOZ_MAGIC && v->hablando()) v->callar();
}
static void s_calla(void) {
	corta(); sigue_luego = 0; if (libro()) libro_haz(LO_PAUSA);
	struct Voz *v = (struct Voz *)K->find("voz"); if (v && v->magic == VOZ_MAGIC) v->callar();
	{ struct Ia *a = ia(); if (a && a->version >= 4 && a->respondiendo) a->parar = 1; }   /* the answer it is writing too */
	if (AU) AU->parar();
}
static void s_repite(void) { if (dicho[0]) { static char again[sizeof dicho]; copy(again, sizeof again, dicho); decir(again); } else s_frase("no_entiendo", "No te he entendido bien. ¿Puedes repetirlo?"); }
static void s_tono(u32 hz) {       /* 90 ms, soft at both ends */
	static short w[1440]; if (!AU) return; u32 half = 16000 / hz / 2, up = 0, c = 0; int v = 0;
	for (u32 i = 0; i < 1440; i++) { if (++c >= half) { c = 0; up = !up; } int to = up ? 5000 : -5000; v += (to - v) / 4; u32 e = i < 160 ? i : i > 1280 ? 1440 - i : 160; w[i] = (short)(v * (int)e / 160); }
	AU->escribir(w, 1440, 16000, 1);
}
static int s_dentro(void) { return X.donde == 2 || X.donde == 3 || X.abrir || G.on == 1; }
static void gira(u32 on) {         /* what is open will be closed first */
	sigue_luego = 0; if (libro()) libro_haz(LO_PAUSA);
	G.on = on; G.tries = 0; G.at = G.seen = 0; X.cerrando = 1;
}
static char (*RAW)[96]; static u32 raws;   /* the names as the disk has them (some in Latin-1), beside BOOK */
static void s_abre(const char *word, const char *args) {
	copy(G.w, sizeof G.w, word); copy(G.a, sizeof G.a, args);
	if (args[0] == 'l' && args[1] == 'e' && args[4] == ' ') for (u32 i = 0; i < raws; i++) if (c_eq(BOOK[i], args + 5)) { copy(G.a + 5, sizeof G.a - 5, RAW[i]); break; }
	gira(1);
}
static void s_cierra(void) { gira(2); }
static u64 shut(void) { u64 f; __asm__ volatile("pushfq;popq %0;cli" : "=r"(f) :: "memory"); return f; }
static void openi(u64 f) { __asm__ volatile("pushq %0;popfq" :: "r"(f) : "memory", "cc"); }
static void key_byte(u8 code, int e0) {   /* as USB.MOD hands a key (claude/manejar.h) */
	volatile struct Teclas *t = (volatile struct Teclas *)K->find("teclas"), *s = (volatile struct Teclas *)K->find("teclas.scan");
	u64 f = shut();
	if (e0) { K->key_scan(0xe0); if (s) { s->ring[s->head & 63] = 0xe0; s->head = (s->head + 1) & 63; } }
	K->key_scan(code); if (s) { s->ring[s->head & 63] = code; s->head = (s->head + 1) & 63; }
	if (t && !(code & 0x80)) {
		u8 k = 0;
		if (!e0 && code >= 0x3b && code <= 0x43) k = (u8)(TK_F1 + code - 0x3b);
		else if (e0) k = code == 0x4d ? TK_RIGHT : code == 0x4b ? TK_LEFT : code == 0x50 ? TK_DOWN : code == 0x48 ? TK_UP : 0;
		if (k) { t->ring[t->head & 63] = k; t->head++; }
	}
	openi(f);
}
static void press(u32 code) { int e = code >> 8 & 1; key_byte((u8)code, e); K->dormir(25); key_byte((u8)(code | 0x80), e); K->dormir(15); }
static void s_tecla(u32 code, u32 times) { while (times--) press(code); }
/* A letter on the Spanish keyboard: 0x100 with Shift, 0x400 after the accent. */
static u32 key_of(u32 c) {
	static const char *const ROW[3] = {"qwertyuiop", "asdfghjkl", "zxcvbnm"}; static const u8 AT[3] = {0x10, 0x1e, 0x2c};
	static const u8 ONE[][2] = {{' ', 0x39}, {'\'', 0x0c}, {0xa1, 0x0d}, {'+', 0x1b}, {0xf1, 0x27}, {0xe7, 0x2b}, {',', 0x33}, {'.', 0x34}, {'-', 0x35}, {'<', 0x56}},
		UP[][2] = {{'!', 2}, {'"', 3}, {'$', 5}, {'%', 6}, {'&', 7}, {'/', 8}, {'(', 9}, {')', 10}, {'=', 11}, {'?', 0x0c}, {0xbf, 0x0d}, {'*', 0x1b}, {0xd1, 0x27}, {';', 0x33}, {':', 0x34}, {'_', 0x35}, {'>', 0x56}},
		AC[][2] = {{0xe1, 'a'}, {0xe9, 'e'}, {0xed, 'i'}, {0xf3, 'o'}, {0xfa, 'u'}, {0xc1, 'A'}, {0xc9, 'E'}, {0xcd, 'I'}, {0xd3, 'O'}, {0xda, 'U'}};
	for (u32 i = 0; i < 10; i++) if (c == AC[i][0]) return key_of(AC[i][1]) | 0x400;
	if (c >= '1' && c <= '9') return c - '1' + 2; if (c == '0') return 0x0b;
	u32 up = c >= 'A' && c <= 'Z' ? 0x100 : 0, l = up ? c + 32 : c;
	for (u32 r = 0; r < 3; r++) for (u32 i = 0; ROW[r][i]; i++) if ((u8)ROW[r][i] == l) return (AT[r] + i) | up;
	for (u32 i = 0; i < sizeof ONE / 2; i++) if (ONE[i][0] == c) return ONE[i][1];
	for (u32 i = 0; i < sizeof UP / 2; i++) if (UP[i][0] == c) return UP[i][1] | 0x100;
	return 0;
}
static void s_teclas(const char *t) {
	for (const u8 *u = (const u8 *)t; *u; u++) {
		u32 c = *u; if (c == 0xc2 && u[1]) c = *++u; else if (c == 0xc3 && u[1]) c = (*++u & 0x3f) | 0xc0; else if (c >= 0x80) continue;
		u32 k = key_of(c); if (!k) continue;
		if (k & 0x400) press(0x28);
		if (k & 0x100) key_byte(0x2a, 0);
		press(k & 0xff);
		if (k & 0x100) key_byte(0xaa, 0);
	}
}
/* ---- Files ---- */
static int ends(const char *s, const char *e) { u32 n = len(s), m = len(e); if (m > n) return 0; for (u32 i = 0; i < m; i++) if ((s[n - m + i] | 32) != (e[i] | 32)) return 0; return 1; }
static int begins(const char *s, const char *p) { while (*p) if (*s++ != *p++) return 0; return 1; }
static int utf_ok(const char *s) { for (const u8 *u = (const u8 *)s; *u; u++) if (*u >= 0x80) { u32 m = *u >= 0xe0 ? 2 : *u >= 0xc2 ? 1 : 9; if (m == 9) return 0; while (m--) if ((*++u & 0xc0) != 0x80) return 0; } return 1; }
static void to_utf(const char *s, char *o, u32 cap) { if (utf_ok(s)) { copy(o, cap, s); return; } u32 n = 0; for (const u8 *u = (const u8 *)s; *u && n + 2 < cap; u++) { if (*u < 0x80) o[n++] = (char)*u; else { o[n++] = (char)(0xc0 | *u >> 6); o[n++] = (char)(0x80 | (*u & 0x3f)); } } o[n] = 0; }
static u32 to_l1(const char *s, u32 n, u8 *o) {   /* as the AI saves its documents: the editor reads both */
	u32 m = 0; for (u32 i = 0; i < n; i++) { u8 c = (u8)s[i]; if ((c == 0xc2 || c == 0xc3) && i + 1 < n) { o[m++] = (u8)((c & 3) << 6 | (s[++i] & 0x3f)); continue; } if (c >= 0xe0) { o[m++] = '?'; i += c >= 0xf0 ? 3 : 2; continue; } if (c < 0x80) o[m++] = c; } return m;
}
static int readable(const char *n, int docs) {   /* the formats LIBRO.MOD knows, where it looks for them */
	static const char *const B[] = {".epub", ".pdf", ".mobi", ".azw", ".azw3", ".prc", ".pdb", ".fb2", ".fb2.zip", ".docx", ".odt", ".fodt", ".doc", ".rtf"}, *const T[] = {".txt", ".text", ".md", ".markdown", ".htm", ".html", ".xhtml", ".sai"};
	int d = begins(n, "Documentos/"); if (docs && !d) return 0;
	if (c_eq(n, "Libros/marcas.txt") || c_eq(n, "Libros/tiempos_lectura.txt")) return 0;
	for (u32 i = 0; i < 14; i++) if (ends(n, B[i])) return 1;
	if (d || begins(n, "Libros/")) for (u32 i = 0; i < 8; i++) if (ends(n, T[i])) return 1;
	return 0;
}
static u32 s_lista(char (*names)[96], u32 most, int docs) {
	struct Disco *d = disco(); raws = 0; if (!RAW) RAW = K->alloc(256 * 96 / 4096 + 1); if (!RAW || !d || !d->abrir()) return 0;
	for (u32 i = 0; i < d->total && raws < most; i++) if (d->dir[i].used && d->dir[i].bytes && readable(d->dir[i].name, docs)) { copy(RAW[raws], 96, d->dir[i].name); to_utf(RAW[raws], names[raws], 96); raws++; }
	d->cerrar(); return raws;
}
static int s_existe(const char *name) {
	u8 n[100]; n[to_l1(name, len(name), n)] = 0; struct Disco *d = disco(); if (!d || !d->abrir()) return 0;
	int is = d->buscar((const char *)n) != DISCO_NADA; d->cerrar(); return is;
}
static int s_guarda(const char *name, const char *t, u32 n) {
	u8 f[100]; f[to_l1(name, len(name), f)] = 0; u64 pg = (n + 512) / 4096 + 1; u8 *b = K->alloc(pg); if (!b) return 0;
	u32 m = to_l1(t, n, b); struct Disco *d = disco(); int ok = d && d->abrir(); if (ok) { ok = d->escribir((const char *)f, b, m); d->cerrar(); }
	K->free(b, pg); e9(ok ? "[acceso: guardado " : "[acceso: sin guardar "); e9(name); e9("]\n"); return ok;
}
static int s_libro(u32 o) { struct Libro *l = libro(); if (!l || !l->abierto) return 0; if (o) { sigue_luego = 0; libro_haz(o); } return 1; }
static int s_leyendo(void) { struct Libro *l = libro(); return l && l->leyendo; }
static void s_hora(void) { say_time(); }
static void s_fecha(void) { say_date(); }
static void s_volumen(int up) { volume(up); }
static void s_apaga(void) { x_frase("apagando"); K->run("salir", "apagar"); }
static int s_ia_puesta(void) { struct Ia *a = ia(); return a && a->cargada; }
static int s_ia_hay(void) { return ia() && any_model(); }
static void s_ia_enciende(void) {
	if (s_ia_puesta()) { X.ia_manda = 1; habla = 1; s_di(LLAMAME); return; }
	if (!s_ia_hay()) { s_frase("no_hay_ia", "En este ordenador no está instalada la inteligencia artificial."); return; }
	if (s_dentro()) gira(2);
	X.encender = 1;                                  /* INTERFAZ switches it on and says so */
}
static void s_ia_apaga(void) { struct Ia *a = ia(); habla = 0; X.ia_manda = 0; if (!a || !a->cargada) { s_di("Lucía ya está apagada."); return; } if (a->orden("fondo apagar ia")) s_di("Apago a Lucía. Me quedo yo contigo."); else s_di("Ahora está ocupada. Pídemelo otra vez en un momento."); }
static void s_pregunta(const char *t) {
	if (!s_ia_puesta() && !s_ia_hay()) { s_frase("no_hay_ia", "En este ordenador no está instalada la inteligencia artificial."); return; }
	to437(t, X.pregunta, sizeof X.pregunta); if (s_dentro()) gira(3); else X.nuevo = 1;
}
/* What takes its time, a step at a time between two pieces of sound: the next piece to say, and closing and opening. */
static void gestor(void) {
	if (mio && !AU->sonando()) mio = 0;
	int t = talking() || mio;
	if (!t && dicho[dpos]) parla();
	else if (!t && sigue_luego && modo == M_NADA) { sigue_luego = 0; libro_haz(LO_SIGUE); }
	if (!G.on) return;
	u64 now = K->ticks();
	if (X.donde == 1 && !X.abrir) {
		if (!G.seen) { G.seen = now; return; }
		if (now - G.seen < 400) return;               /* the last Esc must not be Inicio's */
		if (G.on == 1) { if (c_eq(G.w, "libro") && (t || dicho[dpos])) return; copy(X.palabra, sizeof X.palabra, G.w); copy(X.argumentos, sizeof X.argumentos, G.a); X.abrir = 1; e9("[acceso: abre "); e9(G.w); e9(" "); e9(G.a); e9("]\n"); }
		if (G.on == 3) X.nuevo = 1;
		G.on = 0; X.cerrando = 0; return;
	}
	G.seen = 0;
	if (G.at && now - G.at < 900) return;
	if (G.tries++ >= 9) { G.on = 0; X.cerrando = 0; s_di(X.donde ? "No consigo cerrar el programa que hay abierto." : "Ahora no puedo: el ordenador no está en la pantalla de inicio."); return; }
	G.at = now; if (!X.donde) return;
	struct Libro *l = libro();
	if (X.donde == 4) X.cerrar = 1;
	else if (l) l->orden = LO_CIERRA;
	else if (K->find("linux.ocupado") && !K->find("linux.escondido")) press(0x58);                         /* the browser: F12 */
	else if (X.donde == 2 && !K->find("lamas.dentro")) press(0x3b);         /* the lamas: F1 is Inicio (Esc, the console) */
	else press(0x01);
	e9("[acceso: cierro]\n");
}
static u64 hablo;                  /* when the speakers last gave a voice */
static u32 encima;                 /* what is heard began: 2 over her own voice, 1 just after it, 0 in silence */
static void cede(void) {           /* she stops talking to attend; a book goes on after the answer */
	struct Libro *l = libro(); if (l && l->leyendo) { libro_haz(LO_PAUSA); sigue_luego = 1; corta(); return; }
	calla_voz();
}
static int dime_q;                 /* of whom */
static u64 dime;                   /* only her name was said: until then the next sentence needs none */
static void heard(const char *utf8) {
	char p[512]; plain(utf8, p, sizeof p);
	copy(X.oido, sizeof X.oido, utf8);
	e9("[acceso: oido \""); e9(utf8); e9("\" -> \""); e9(p); e9("\"]\n");
	if (!p[0]) return;
	/* The AI is in charge: ACCESO only hears, everything said is the AI's to answer and do. */
	struct Ia *ai = ia();
	if (X.ia_manda && (!ai || !ai->cargada)) X.ia_manda = 0;
	int on = ai && ai->cargada; int q; const char *a = a_quien(utf8, &q);
	if (a && !*a && si_o_no(utf8)) a = si_o_no(utf8);
	if ((modo == M_APAGA || modo == M_IA) && s_ms() - entendido > 40000) modo = M_NADA;   /* a "sí" much later is about something else */
	if (!X.boton && encima && es_eco(utf8, dicho)) { e9("[acceso: soy yo]\n"); return; }
	if (!X.boton && (modo != M_TEXTO || talking()) && es_para(utf8, talking() || (on && ai->version >= 4 && ai->respondiendo))) { e9("[acceso: callo]\n"); dime = 0; s_calla(); return; }
	if (!X.boton && !a && K->ticks() > dime && !(es_respuesta(utf8) && !(encima == 2 && (modo == M_APAGA || modo == M_IA)))) { e9("[acceso: no me llaman]\n"); return; }
	if (!a) q = dime > K->ticks() ? dime_q : 0;
	if (modo != M_NADA && modo != M_TEXTO && modo != M_NOMBRE && q == LUCIA && a && *a && (ORDER(p, GENERAL, 1) == O_SI || es_respuesta(a))) q = TOMAS;   /* it was he who asked */
	nombrado = q != 0; dime = 0; habla = on && q == LUCIA;
	if (!X.boton) cede();
	if (a) {
		if (!*a && q == LUCIA && !on) {
			if (!s_ia_hay()) { s_frase("no_hay_ia", "En este ordenador no está instalada la inteligencia artificial."); return; }
			pendiente[0] = 0; modo = M_IA; entendido = s_ms(); s_di("Lucía está apagada. ¿La enciendo? Di sí, o no."); return;
		}
		if (!*a) { dime = K->ticks() + 12000; dime_q = q; s_di("Dime."); return; }
		utf8 = a; plain(utf8, p, sizeof p); e9("[acceso: para "); e9(q == LUCIA ? "Lucia" : "Tomas"); e9(" \""); e9(p); e9("\"]\n");
	}
	if (X.ia_manda && !s_dentro() && (X.boton || q == LUCIA)) {
		/* Its own are "adiós" (the AI's bubble closes, as with the Esc key), "para", putting the AI out, and opening a
		 * program: with it open the bubble is gone, and ACCESO attends until it is closed. */
		u32 o = ORDER(p, GENERAL, 1); const char *w = open_what(p); int i = w ? program_of(w) : -1;
		if (o == O_ADIOS) { X.cerrar = 1; s_frase("adios", "De acuerdo. Si me necesitas, aquí estoy."); return; }
		if (o == O_PARA) { s_calla(); return; }
		if (o == O_IANO) { X.cerrar = 1; s_ia_apaga(); return; }
		if (i >= 0) { open_program(i); return; }
		if (ai->version >= 4 && ai->respondiendo) ai->parar = 1;   /* she leaves the answer before */
		to437(utf8, X.pregunta, sizeof X.pregunta); X.nuevo = 1; return;
	}
	modo_boton = X.boton; m_oye(utf8); nombrado = 0;
}

/* ---- Listening: someone speaks when 20 ms pieces are clearly louder than the room for a moment ---- */
#define SR 16000
#define PIECE 320
#define MAXS (15 * SR)
static float *speech; static short *buf;
/* For voices that are quiet, shaky or with long pauses (2026-12-21, user: "o un tetrapléjico, o párkinson, o varias
 * otras"): Acceso/ajustes.txt, "sensibilidad=1..5" (5 hears the quietest voice) and "silencio=MS" (the quiet that ends
 * a sentence, 400..3000). Console: acceso sensibilidad N, acceso silencio MS. */
#define AJUSTES "Acceso/ajustes.txt"
static u32 sens = 3, quiet_ms = 800;
static u32 numero(const char *t) { u32 v = 0; while (*t >= '0' && *t <= '9') v = v * 10 + (u32)(*t++ - '0'); return v; }
static void ajustes_leer(void) {
	struct Disco *d = disco(); if (!d || !d->abrir()) return;
	u32 e = d->buscar(AJUSTES); char t[512]; u32 n = 0;
	if (e != DISCO_NADA && d->dir[e].bytes < 512) { static u8 sec[512]; if (d->leer(d->dir[e].lba, sec, 1)) { n = (u32)d->dir[e].bytes; for (u32 i = 0; i < n; i++) t[i] = (char)sec[i]; } }
	d->cerrar(); t[n] = 0;
	for (u32 i = 0; i < n; i++) {
		if (i && t[i - 1] != '\n') continue;
		if (t[i] == 's' && t[i + 1] == 'e' && t[i + 12] == '=') { u32 v = numero(t + i + 13); if (v >= 1 && v <= 5) sens = v; }
		if (t[i] == 's' && t[i + 1] == 'i' && t[i + 8] == '=') { u32 v = numero(t + i + 9); if (v >= 400 && v <= 3000) quiet_ms = v; }
	}
}
static int ajustes_guardar(void) {
	char t[64]; u32 n = cat(t, 0, "sensibilidad="); n = num(t, n, sens); n = cat(t, n, "\nsilencio="); n = num(t, n, quiet_ms); n = cat(t, n, "\n");
	struct Disco *d = disco(); int ok = d && d->abrir() && d->escribir(AJUSTES, (const u8 *)t, n); if (d) d->cerrar(); return ok;
}
static u32 rms(const short *s, u32 n) { u64 a = 0; for (u32 i = 0; i < n; i++) a += (u64)((int)s[i] * (int)s[i]); u64 v = a / n, r = 0, b = 1ull << 30; while (b > v) b >>= 2; while (b) { if (v >= r + b) { v -= r + b; r = (r >> 1) + b; } else r >>= 1; b >>= 2; } return (u32)r; }
static void transcribe(u32 n) {
	X.estado = 4;
	static char t[600]; u64 t0 = K->ticks(); modo_boton = X.boton; oido_pista(&O, m_pista());
	int k = oido_texto(&O, speech, (int)n, t, sizeof t);
	e9("[acceso: oido en "); e9n(K->ticks() - t0); e9(" ms (codificar "); e9n((u64)O.ms_enc); e9(", descifrar "); e9n((u64)O.ms_dec); e9(")]\n");
	if (k > 0) heard(t);
	encima = 0;
}
/* The microphone's sound and, beside it, what the speakers played (AUDIO.MOD 4; without it, silence). */
static short *loudspk;
/* The system's own voice, taken away (2026-12-23): an adaptive filter (NLMS, 128 ms) learns how the speakers sound in
 * this room and subtracts it, so what is left is who speaks over it. It does not learn while someone does. */
#define TAPS 2048
typedef float v8f __attribute__((vector_size(32), aligned(4)));
static float *eh, *ex; static u32 ep; static float een; static int eon;
static int eco_quita(int mic, int spk, int learn) {
	if (ep == 0) { for (u32 i = 0; i < TAPS; i++) ex[TAPS * 3 + i] = ex[i]; ep = TAPS * 3; een = 0; for (u32 i = 0; i < TAPS; i++) een += ex[ep + i] * ex[ep + i]; }
	float x = (float)spk; ep--; een -= ex[ep + TAPS] * ex[ep + TAPS]; ex[ep] = x; een += x * x; if (een < 0) een = 0;
	if (een < 2e5f) return mic;                       /* nothing was played in the last 128 ms */
	v8f s = {0}; const float *p = ex + ep;
	for (u32 i = 0; i < TAPS; i += 8) s += *(const v8f *)(eh + i) * *(const v8f *)(p + i);
	float y = 0; for (u32 i = 0; i < 8; i++) y += s[i];
	float e = (float)mic - y;
	if (learn) { float g = 0.2f * e / (een + 3e8f); v8f G8 = {g, g, g, g, g, g, g, g}; for (u32 i = 0; i < TAPS; i += 8) *(v8f *)(eh + i) += G8 * *(const v8f *)(p + i); }
	return e > 32767 ? 32767 : e < -32767 ? -32767 : (int)e;
}
static u32 oye(void) { if (AU->version >= 4 && loudspk) return AU->oir2(buf, loudspk, 4000); return AU->oir(buf, 4000); }
/* Someone speaks while the system does (2026-12-23: "para" must stop it): what the speakers give comes back through the
 * microphone multiplied by eco/1000, the most it was in the last 4 s of the system's own voice (the greeting is enough
 * to learn it); clearly more than that for a moment is a person. The system stops talking at once and hears the rest of the sentence. */
static u32 eco, eco_n, eco_now, eco_c, eco_i, eco_s[4], eco_k[12], eco_j;
static void interrumpe(void) {
	e9("[acceso: me interrumpen, eco "); e9n(eco); e9("]\n");
	/* It goes on speaking until it knows that it is for her: any noise cut her (2026-12-24, lucia.h). */
	if (!X.boton) return;
	struct Libro *l = libro(); if (l && l->leyendo) { libro_haz(LO_PAUSA); sigue_luego = 1; corta(); return; }
	corta(); struct Voz *v = (struct Voz *)K->find("voz"); if (v && v->magic == VOZ_MAGIC && v->hablando()) v->callar();
}
/* What INTERFAZ asks to be said, about waking the AI up. */
static void pedida(void) {
	if (!X.pedida[0]) return;
	char f[24]; copy(f, sizeof f, X.pedida); X.pedida[0] = 0; habla = 0; if (c_eq(f, "lista") && !X.boton) { habla = 1; s_di(LLAMAME); } else if (c_eq(f, "despertando") && !X.boton) s_di("Un momento, estoy despertando a Lucía."); else s_frase(f, c_eq(f, "lista") ? "Ya puedo contestarte. Dime." : c_eq(f, "despertando") ? "Un momento, estoy despertando a la inteligencia artificial." : "No he podido despertar a la inteligencia artificial.");
}
static void listen(void) {
	u32 floor = 0, have = 0, loud = 0, quiet = 0, on = 0, n = 0, pre = 0, was_talking = 0, armed = 1, over = 0, voiced = 0; u64 since = K->ticks();
	static short pend[PIECE]; u32 np = 0, vm = AU->version >= 3 ? AU->vol_mic : 0;
	static u32 spk[12]; u32 si = 0, pk = 0;               /* the speakers in the last 240 ms: the room's echo */
	int always = !X.boton && AU->version >= 4 && loudspk;
	for (;;) {
		pedida();
		if (!on) gestor();
		if (talking()) hablo = K->ticks();
		if (X.boton) {
			if (!X.pulsado) { if (armed) { AU->escuchar(0); armed = 0; } on = 0; n = 0; pre = 0; loud = 0; if (X.estado != 6) e9("[acceso: espero el boton]\n"); X.estado = 6; K->dormir(30); continue; }
			if (!armed) { X.estado = 5; if (!AU->escuchar(1)) { X.pulsado = 0; X.estado = 9; copy(X.error, sizeof X.error, AU->error); x_frase("sin_micro"); continue; } armed = 1; np = 0; since = K->ticks(); AU->oir(buf, 4000); }
			if (on || talking()) since = K->ticks();
			if (K->ticks() - since > 10000) { X.pulsado = 0; e9("[acceso: nadie habla, boton apagado]\n"); continue; }
		} else if (X.pausa) {                             /* put to rest with Inicio's microphone button */
			if (armed) { AU->escuchar(0); armed = 0; } on = n = pre = loud = np = 0; X.estado = 6; K->dormir(50); continue;
		} else if (!armed) { armed = AU->escuchar(1) ? 1 : 0; if (!armed) { K->dormir(500); continue; } have = 0; AU->oir(buf, 4000); }
		/* 2026-12-23: another microphone volume is another room. Measured while silenced it was 0, and "r < floor * 2" never
		 * let it rise again: any noise was then a voice. */
		if (!on && AU->version >= 3 && AU->vol_mic != vm) { vm = AU->vol_mic; have = floor = np = loud = eco = eco_n = eco_now = eco_c = 0; for (u32 j = 0; j < 4; j++) eco_s[j] = 0; }
		u32 got = oye();
		if (X.boton && !got && !on && X.estado != 2) { K->dormir(20); continue; }   /* the microphone wakes up */
		if (!always) {
			/* While the system speaks the mic hears it: nothing is taken, and a moment after it stops (the room's echo). */
			if (talking()) { was_talking = 1; on = 0; n = 0; pre = 0; loud = 0; if (!got) K->dormir(20); continue; }
			if (was_talking) { was_talking = 0; K->dormir(300); AU->oir(buf, 4000); np = 0; continue; }
		}
		X.estado = on ? 3 : X.boton && have < 25 ? 5 : 2;
		for (u32 i = 0; i < got; i++) {
			if (always) { int l = loudspk[i] < 0 ? -loudspk[i] : loudspk[i]; if ((u32)l > pk) pk = (u32)l; if (eon) buf[i] = (short)eco_quita(buf[i], loudspk[i], !on && over < 3); }
			pend[np++] = buf[i];
			if (np < PIECE) continue;
			np = 0;
			u32 r = rms(pend, PIECE), top = 0;
			if (always) { spk[si] = pk; si = (si + 1) % 12; pk = 0; for (u32 j = 0; j < 12; j++) if (spk[j] > top) top = spk[j]; }
			u32 e = (u32)((u64)top * eco / 1000);
			if (top < 40) {
				if (have < 25) { floor = have ? (floor * have + r) / (have + 1) : r; have++; }   /* the room, the first half second */
				else if (!on && r < floor * 2) floor = (floor * 31 + r) / 32;
			} else if (top >= 1500 && !on) {
				/* by seconds, and 0.24 s late: what came when someone starts to speak over it is thrown away */
				u32 k = r > floor ? (u32)((u64)(r - floor) * 1000 / top) : 0, was = eco_k[eco_j % 12]; eco_k[eco_j++ % 12] = k; if (was > eco_now) eco_now = was;
				if (eco_n < 1000) eco_n++;
				if (eco_n < 60 && k > eco) eco = k;
				if (eco_n == 60) eco_s[(eco_i + 3) & 3] = eco;
				if (++eco_c >= 50) { eco_s[eco_i++ & 3] = eco_now; eco_c = eco_now = 0; if (eco_n >= 60) { eco = 0; for (u32 j = 0; j < 4; j++) if (eco_s[j] > eco) eco = eco_s[j]; } }
			}
			/* sensibilidad 3: 3 times the room and 300 more; 5: 1.5 times and 100; 1: 5 times and 600 */
			static const u32 k10[6] = {0, 50, 40, 30, 20, 15}, add[6] = {0, 600, 450, 300, 200, 100};
			u32 start = floor * k10[sens] / 10 + add[sens], stay = floor * 2 + add[sens] * 2 / 3;
			if (X.boton) { start = floor * 3 / 2 + 150; stay = floor * 13 / 10 + 80; }   /* who pressed is going to speak: quiet voices too */
			if (top >= 40) { start += e * 14 / 10; stay += e * 11 / 10; }
			if (!on) {
				/* Half a second kept before the start: the first sound of a word is quiet. */
				if (pre * PIECE >= SR / 2) { for (u32 j = PIECE; j < pre * PIECE; j++) speech[j - PIECE] = speech[j]; pre--; }
				for (u32 j = 0; j < PIECE; j++) speech[pre * PIECE + j] = pend[j] / 32768.0f;
				pre++;
				if (top >= 40) {                          /* over the system's voice: a fifth of a second of it */
					loud = 0; if (eco_n < 60 || have < 25) over = 0; else if (r > start) over++; else if (over) over--;
					if (over >= 9) { on = 1; n = pre * PIECE; quiet = over = 0; voiced = 9; encima = 2; for (u32 j = 0; j < 12; j++) eco_k[j] = 0; interrumpe(); }
					continue;
				}
				over = 0;
				loud = r > start ? loud + 1 : 0;
				if (loud >= 3) { on = 1; n = pre * PIECE; quiet = 0; voiced = 3; encima = K->ticks() - hablo < 1000; e9("[acceso: alguien habla]\n"); }
				continue;
			}
			if (n + PIECE <= MAXS) { for (u32 j = 0; j < PIECE; j++) speech[n + j] = pend[j] / 32768.0f; n += PIECE; }
			quiet = r < stay ? quiet + 1 : 0; if (r >= stay) voiced++;
			if (quiet >= quiet_ms / 20 || n + PIECE > MAXS) {   /* the quiet of the settings (0.8 s), or 15 s */
				on = 0; pre = 0; loud = 0;
				if (!X.boton && voiced < 8) { e9("[acceso: solo un golpe]\n"); break; }   /* less than 0.16 s of sound is no word */
				transcribe(n > (u32)quiet * PIECE ? n - (quiet - 10) * PIECE : n);
				AU->oir(buf, 4000);   /* what was heard meanwhile is old */
				while (always && AU->oir(buf, 4000) == 4000) {}
				if (X.boton) X.pulsado = 0;
				break;
			}
		}
		if (!got) K->dormir(20);
	}
}
static void oir_archivo(const char *name);
static int libre(void) { if (talking()) hablo = K->ticks(); struct Ia *a = ia(); return !(X.nuevo || X.encender || X.pedida[0] || G.on || X.abrir || dicho[dpos] || mio || talking() || (a && (a->ocupada || a->cargando))); }
static void espera(u32 max) { for (u32 calm = 0, w = 0; calm < 20 && w < max; w++) { gestor(); calm = libre() ? calm + 1 : 0; pedida(); K->dormir(50); } }
/* For tests where nobody can speak: Acceso/prueba.txt, each line as if it had been said and understood. "+N" waits N s.
 * "!" before a line: without waiting for the one before to be over (2026-12-24, what is said while the AI answers). */
static void prueba_texto(void) {
	struct Disco *d = disco(); if (!d || !d->abrir()) return; static u8 t[4096]; u32 e = d->buscar("Acceso/prueba.txt"), n = 0;
	if (e != DISCO_NADA && d->dir[e].bytes < 3584 && d->leer(d->dir[e].lba, t, (u32)(d->dir[e].bytes + 511) / 512)) n = (u32)d->dir[e].bytes; d->cerrar(); t[n] = 0;
	for (u32 i = 0; i < n;) { char l[256]; u32 k = 0; while (i < n && t[i] != '\n') { if (t[i] != '\r' && k < 255) l[k++] = (char)t[i]; i++; } i++; l[k] = 0; if (!k) continue; int now = l[0] == '!'; if (now) { for (u32 j = 0; j < k; j++) l[j] = l[j + 1]; } else espera(12000); if (l[0] == '+') { K->dormir(1000 * numero(l + 1)); continue; } heard(l); }
}
static void task(void *arg) {
	(void)arg;
	AU = audio();
	if (!AU) { X.estado = 9; X.pulsado = 0; copy(X.error, sizeof X.error, "No hay sonido"); e9("[acceso: sin sonido]\n"); return; }
	X.estado = 1;
	ajustes_leer();
	/* The microphone is on before the greeting: hearing its own voice it learns the echo. The recogniser is read meanwhile. */
	if (AU->version < 2 || !AU->entrada || !AU->escuchar(1) || AU->enchufado == 0) {
		X.estado = 9; X.pulsado = 0; e9("[acceso: sin microfono]\n");
		if (!X.boton) x_frase("bienvenida");
		x_frase("sin_micro");
		return;
	}
	e9("[acceso: escucho por "); e9(AU->micro); e9("]\n");
	X.estado = X.boton ? 5 : 1;
	u64 t0 = K->ticks();
	if (!X.boton) { s_frase("bienvenida3", "Hola, soy Tomás. Ya estoy en marcha. Cuando quieras algo, llámame."); }
	if (!X.boton) prueba_texto();
	oido_ok = cpu_avx2() && load_oido();
	if (!oido_ok) { X.estado = 10; X.pulsado = 0; if (X.boton) AU->escuchar(0); e9("[acceso: sin oido: "); e9(X.error); e9("]\n"); x_frase("sin_oido"); return; }
	e9("[acceso: oido listo en "); e9n(K->ticks() - t0); e9(" ms]\n");
	loudspk = K->alloc(4000 * 2 / 4096 + 1); eh = K->alloc(TAPS * 4 / 4096); ex = K->alloc(TAPS * 16 / 4096); eon = eh && ex; speech = K->alloc(MAXS * 4 / 4096 + 1); buf = K->alloc(4000 * 2 / 4096 + 1);
	if (!speech || !buf) { copy(X.error, sizeof X.error, "Sin memoria"); return; }
	while (AU->oir(buf, 4000) == 4000) {}
	/* For tests where nobody can speak (QEMU): Acceso/prueba1.wav, prueba2.wav... are taken as if they had been said,
	 * each one when everything the one before started is over. */
	for (u32 i = 1; i <= 5; i++) {
		char f[32]; u32 k = cat(f, 0, "Acceso/prueba"); k = num(f, k, i); cat(f, k, ".wav");
		struct Disco *d = disco(); int t = d && d->abrir() && d->buscar(f) != DISCO_NADA; if (d) d->cerrar();
		if (!t) break;
		espera(12000);
		e9("[acceso: "); e9(f); e9(" como si se hubiera dicho]\n"); oir_archivo(f);
	}
	listen();
}
static int otra(void) { X.error[0] = 0; X.estado = 0; X.pulsado = 1; return K->tarea(task, 0, 64) >= 0; }
static void start(void) {
	X.otra = otra; X.probar = heard;
	X.magic = ACCESO_MAGIC; X.version = 3; X.frase = x_frase;
	K->publish("acceso", (u64)&X);
	K->keep();
	if (K->tarea(task, 0, 64) < 0) copy(X.error, sizeof X.error, "No hay sitio para otra tarea");
}
/* acceso oir NOMBRE.wav: the recogniser on a sound file of the data disk (16-bit PCM), what it understood and does. */
static void oir_archivo(const char *name) {
	if (!oido_ok) { if (!cpu_avx2() || !(oido_ok = load_oido())) { K->print("Oido: "); K->print(X.error); K->print("\n"); return; } }
	struct Disco *d = disco(); if (!d || !d->abrir()) { K->print("Oido: sin disco\n"); return; }
	u32 e = d->buscar(name); if (e == DISCO_NADA) { d->cerrar(); K->print("Oido: no existe ese archivo\n"); return; }
	u64 bytes = d->dir[e].bytes, lba = d->dir[e].lba, pages = (bytes + 4095) / 4096 + 1; u8 *f = K->alloc(pages);
	if (f) for (u64 s = 0; s < (bytes + 511) / 512; s += 128) { u32 c = (bytes + 511) / 512 - s > 128 ? 128 : (u32)((bytes + 511) / 512 - s); d->leer(lba + s, f + s * 512, c); }
	d->cerrar(); if (!f) return;
	u32 ch = 1, rate = 16000; const short *data = 0; u64 frames = 0;
	for (u64 at = 12; at + 8 <= bytes;) { u32 id = *(u32 *)(f + at), m = *(u32 *)(f + at + 4);
		if (id == 0x20746d66) { ch = *(u16 *)(f + at + 10); rate = *(u32 *)(f + at + 12); }
		else if (id == 0x61746164) { data = (const short *)(f + at + 8); frames = m / 2 / ch; break; }
		at += 8 + m + (m & 1); }
	u32 n = (u32)(frames * SR / rate); if (n > MAXS) n = MAXS;
	if (!speech) speech = K->alloc(MAXS * 4 / 4096 + 1);
	for (u32 i = 0; i < n; i++) { u64 j = (u64)i * rate / SR; float s = 0; for (u32 c = 0; c < ch; c++) s += data[j * ch + c]; speech[i] = s / ch / 32768.0f; }
	K->free(f, pages);
	if (!AU) AU = audio();
	transcribe(n);
	if (K->find("acceso") == (u64)&X && X.estado) return;   /* the voice mode's own test: INTERFAZ takes the question */
	K->print("Oido: \""); K->print(X.oido); K->print("\"\n");
	if (X.nuevo) { K->print("Para la IA: "); K->print(X.pregunta); K->print("\n"); X.nuevo = 0; }
}
static int word(const char **p, const char *w) { const char *s = *p; while (*w) if (*s++ != *w++) return 0; if (*s && *s != ' ') return 0; while (*s == ' ') s++; *p = s; return 1; }
u64 mod_main(const struct Kapi *k, const char *args) {
	K = k;
	const char *s = args ? args : ""; while (*s == ' ') s++;
	struct Acceso *x = (struct Acceso *)k->find("acceso");
	if (word(&s, "inicio")) {
		if (x || !KAPI_HAS(k, tarea_fin) || !flag_on()) return 0;
		audio(); voz(); start(); return 0;
	}
	if (word(&s, "boton")) {   /* a press of Inicio's microphone */
		if (!KAPI_HAS(k, tarea_fin)) return 1;
		if (!x) { X.boton = X.pulsado = 1; start(); }
		else if (x->version >= 3 && !x->boton) { if (x->estado >= 9) x->otra(); else x->pausa = !x->pausa; }   /* it hears always: put to rest, or back */
		else if (x->version < 2) return 0;
		else if (x->estado == 9 || x->estado == 10) x->otra();
		else x->pulsado = !x->pulsado;
		return 0;
	}
	int on = word(&s, "si");
	if (on || word(&s, "no")) {
		struct Disco *d = disco(); int ok = d && d->abrir();
		if (ok) ok = on ? d->escribir(FLAG, (const u8 *)"si\n", 3) : d->escribir(FLAG, (const u8 *)"no\n", 3);
		if (d) d->cerrar();
		k->print(!ok ? "Modo voz: no se pudo escribir en el disco\n" : on ? "Modo voz: se pondra al encender\n" : "Modo voz: quitado\n");
		return 0;
	}
	if (word(&s, "di")) {   /* as if it had been said and understood */
		if (!x) { k->print("Modo voz: no esta puesto\n"); return 0; }
		if (x->probar) x->probar(s);
		return 0;
	}
	if (word(&s, "frase")) {
		if (!x) { AU = audio(); X.frase = x_frase; x = &X; }
		if (!x->frase(s)) { k->print("Modo voz: "); k->print(X.error); k->print("\n"); }
		return 0;
	}
	if (word(&s, "sensibilidad")) { u32 v = numero(s); if (v < 1 || v > 5) { k->print("Uso: acceso sensibilidad 1..5 (5 oye la voz mas baja)\n"); return 0; } ajustes_leer(); sens = v; k->print(ajustes_guardar() ? "Modo voz: sensibilidad guardada\n" : "Modo voz: no se pudo guardar\n"); return 0; }
	if (word(&s, "silencio")) { u32 v = numero(s); if (v < 400 || v > 3000) { k->print("Uso: acceso silencio 400..3000 (ms de silencio que acaban una frase)\n"); return 0; } ajustes_leer(); quiet_ms = v; k->print(ajustes_guardar() ? "Modo voz: silencio guardado\n" : "Modo voz: no se pudo guardar\n"); return 0; }
	if (word(&s, "oir")) { if (x && x->estado >= 2 && x->estado <= 4) { k->print("Oido: ya esta escuchando el microfono\n"); return 0; } oir_archivo(s); return 0; }
	if (!x) { k->print(flag_on() ? "Modo voz: puesto, empieza al encender\n" : "Modo voz: quitado (acceso si lo pone)\n"); return 0; }
	static const char *const st[] = {"arrancando", "saludando", "escuchando", "oyendo a alguien", "pasando a texto", "cargando el oido", "esperando el boton"};
	k->print("Modo voz: "); k->print(x->estado == 9 ? "sin microfono" : x->estado == 10 ? "sin oido" : x->estado < 7 ? st[x->estado] : "?");
	if (x->error[0]) { k->print(" ("); k->print(x->error); k->print(")"); }
	if (x->oido[0]) { k->print(". Ultimo: "); k->print(x->oido); }
	k->print("\n");
	return 0;
}
