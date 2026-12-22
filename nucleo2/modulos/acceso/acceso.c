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
 * Console: acceso [si | no | frase NOMBRE | oir NOMBRE.wav]. See include/acceso.h. */
#include "../../include/kapi.h"
#include "../../include/disco.h"
#include "../../include/audio.h"
#include "../../include/voz.h"
#include "../../include/ia.h"
#include "../../include/cpu.h"
#include "../../include/acceso.h"
#include "oido.h"

const char mod_ayuda[] = "acceso [si | no | frase NOMBRE | oir NOMBRE.wav | sensibilidad 1..5 | silencio MS]  Modo voz para quien no ve la pantalla";
static const struct Kapi *K;
static struct Acceso X;
static struct Audio *AU;
static struct Oido O; static int oido_ok;
#define FLAG "Acceso/modo_voz.txt"
#define MODEL "Acceso/oido.bin"
/* The words Whisper is told to expect (its "previous text"): short orders come out right much more often. */
static const char PISTA[] = " Para. Repite. Ayuda. ¿Qué hora es? ¿Qué día es hoy? Sube el volumen. Baja el volumen. "
	"Abre el editor. Abre la calculadora. Apaga el ordenador. Sí. No. Adiós.";

void *memset(void *d, int c, unsigned long n) { u8 *p = d; while (n--) *p++ = (u8)c; return d; }
void *memcpy(void *d, const void *s, unsigned long n) { u8 *p = d; const u8 *q = s; while (n--) *p++ = *q++; return d; }
static void e9(const char *s) { while (*s) __asm__ volatile("outb %0,$0xe9" :: "a"(*s++)); }
static void e9n(u64 v) { char b[24]; int n = 0; do b[n++] = (char)('0' + v % 10); while (v /= 10); while (n) { char c[2] = { b[--n], 0 }; e9(c); } }
static void copy(char *o, u32 cap, const char *s) { u32 n = 0; while (s[n] && n + 1 < cap) { o[n] = s[n]; n++; } o[n] = 0; }
static u32 len(const char *s) { u32 n = 0; while (s[n]) n++; return n; }
static struct Disco *disco(void) { struct Disco *d = (struct Disco *)K->find("disco"); if (!d) { K->run("disco", ""); d = (struct Disco *)K->find("disco"); } return d && d->magic == DISCO_MAGIC ? d : 0; }
static int flag_on(void) {
	struct Disco *d = disco(); if (!d || !d->abrir()) return 0;
	int on = d->version >= 4 && d->buscar(FLAG) != DISCO_NADA;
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
static void decir(const char *t) {
	struct Voz *v = voz(); e9("[acceso: digo "); e9(t); e9("]\n");
	if (!v || !v->decir(t)) { e9("[acceso: sin voz]\n"); return; }
	K->dormir(200); while (v->hablando()) K->dormir(20);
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
	oido_pista(&O, PISTA);
	return 1;
}

/* ---- Text: UTF-8 to plain lower-case letters for comparing, and to code page 437 for the AI's box ---- */
static void plain(const char *s, char *o, u32 cap) {
	u32 n = 0; int sp = 1;
	for (const u8 *u = (const u8 *)s; *u && n + 1 < cap; u++) {
		u8 c = *u;
		if (c == 0xc3 && u[1]) {
			u8 d = *++u; const char *m = "aaaaaaaceeeeiiiidnooooo/ouuuuyty";   /* 0x80..0x9f and 0xa0..0xbf the same */
			c = (u8)m[d & 31];
		} else if (c >= 0x80) { while ((u[1] & 0xc0) == 0x80) u++; c = ' '; }
		if (c >= 'A' && c <= 'Z') c = (u8)(c + 32);
		if (!((c >= 'a' && c <= 'z') || (c >= '0' && c <= '9'))) c = ' ';
		if (c == ' ') { if (!sp) { o[n++] = ' '; sp = 1; } continue; }
		o[n++] = (char)c; sp = 0;
	}
	while (n && o[n - 1] == ' ') n--;
	o[n] = 0;
}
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
/* How alike two short texts are: 100 = the same, by the letters to change (Levenshtein). */
static u32 alike(const char *a, const char *b) {
	u32 la = len(a), lb = len(b); if (la > 63) la = 63; if (lb > 63) lb = 63;
	u32 row[64], prev;
	for (u32 j = 0; j <= lb; j++) row[j] = j;
	for (u32 i = 1; i <= la; i++) {
		prev = row[0]; row[0] = i;
		for (u32 j = 1; j <= lb; j++) {
			u32 t = row[j], c = prev + (a[i - 1] != b[j - 1]);
			if (row[j] + 1 < c) c = row[j] + 1;
			if (row[j - 1] + 1 < c) c = row[j - 1] + 1;
			row[j] = c; prev = t;
		}
	}
	u32 m = la > lb ? la : lb; return m ? 100 - row[lb] * 100 / m : 100;
}
static int has_words(const char *t, const char *w) {   /* w appears in t as whole words */
	u32 lw = len(w);
	for (const char *p = t; *p; p++) {
		if (p != t && p[-1] != ' ') continue;
		u32 i = 0; while (i < lw && p[i] == w[i]) i++;
		if (i == lw && (p[i] == 0 || p[i] == ' ')) return 1;
	}
	return 0;
}

/* ---- The system's orders, understood without the AI ---- */
enum { O_NADA, O_IA, O_AYUDA, O_PARA, O_REPITE, O_HORA, O_FECHA, O_SUBE, O_BAJA, O_APAGA, O_SI, O_NO, O_ADIOS };
static const struct { u32 o; const char *w; } ORDEN[] = {
	{O_IA, "enciende la inteligencia artificial"}, {O_IA, "despierta a la inteligencia artificial"}, {O_IA, "enciende la ia"},
	{O_IA, "despierta la ia"}, {O_IA, "llama a la inteligencia artificial"}, {O_IA, "quiero hablar con la inteligencia artificial"},
	{O_AYUDA, "ayuda"}, {O_AYUDA, "que puedo decir"}, {O_AYUDA, "que puedo hacer"}, {O_AYUDA, "que sabes hacer"},
	{O_PARA, "para"}, {O_PARA, "calla"}, {O_PARA, "callate"}, {O_PARA, "silencio"}, {O_PARA, "basta"}, {O_PARA, "stop"},
	{O_REPITE, "repite"}, {O_REPITE, "repitelo"}, {O_REPITE, "otra vez"}, {O_REPITE, "que has dicho"},
	{O_HORA, "que hora es"}, {O_HORA, "dime la hora"}, {O_HORA, "la hora"}, {O_HORA, "que horas son"},
	{O_FECHA, "que dia es hoy"}, {O_FECHA, "que dia es"}, {O_FECHA, "la fecha"}, {O_FECHA, "a que estamos hoy"},
	{O_SUBE, "sube el volumen"}, {O_SUBE, "sube volumen"}, {O_SUBE, "mas alto"}, {O_SUBE, "habla mas alto"},
	{O_BAJA, "baja el volumen"}, {O_BAJA, "baja volumen"}, {O_BAJA, "mas bajo"}, {O_BAJA, "habla mas bajo"},
	{O_APAGA, "apaga el ordenador"}, {O_APAGA, "apaga el sistema"}, {O_APAGA, "apaga el equipo"}, {O_APAGA, "apagar"},
	{O_SI, "si"}, {O_SI, "vale"}, {O_SI, "claro"}, {O_SI, "si por favor"}, {O_NO, "no"}, {O_NO, "no gracias"},
	{O_ADIOS, "adios"}, {O_ADIOS, "cierra"}, {O_ADIOS, "hasta luego"}, {O_ADIOS, "gracias"},
};
static u32 order_of(const char *t) {
	u32 best = O_NADA, score = 0, n = len(t);
	for (u32 i = 0; i < sizeof ORDEN / sizeof ORDEN[0]; i++) {
		u32 s = alike(t, ORDEN[i].w), lw = len(ORDEN[i].w);
		/* Short ones must be nearly exact; a longer order may sit inside a longer sentence ("por favor, que hora es"). */
		u32 need = lw <= 4 ? 75 : 70;
		if (lw >= 6 && n > lw && n <= lw + 14 && has_words(t, ORDEN[i].w)) s = 95;
		if (s >= need && s > score) { score = s; best = ORDEN[i].o; }
	}
	return best;
}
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
static u32 confirm;   /* 1 = "¿quieres que apague?" was asked */
static void heard(const char *utf8) {
	char p[256]; plain(utf8, p, sizeof p);
	copy(X.oido, sizeof X.oido, utf8);
	e9("[acceso: oido \""); e9(utf8); e9("\" -> \""); e9(p); e9("\"]\n");
	if (!p[0]) return;
	/* The AI is in charge: ACCESO only hears, everything said is the AI's to answer and do. */
	struct Ia *ai = ia();
	if (X.ia_manda && (!ai || !ai->cargada)) X.ia_manda = 0;
	u32 o = order_of(p);
	/* Only "adiós" stays ACCESO's: it ends the conversation (the AI's bubble closes), as the Esc key would. */
	if (X.ia_manda && o != O_ADIOS) { to437(utf8, X.pregunta, sizeof X.pregunta); X.nuevo = 1; return; }
	if (confirm) {
		confirm = 0;
		if (o == O_SI) { x_frase("apagando"); K->run("salir", "apagar"); return; }
		x_frase("cancelado"); return;
	}
	struct Voz *v;
	switch (o) {
	case O_IA:
		if (ai && ai->cargada) { X.ia_manda = 1; x_frase("lista"); return; }
		if (!ai || !any_model()) { x_frase("no_hay_ia"); return; }
		X.encender = 1; return;                      /* INTERFAZ switches it on and says so */
	case O_AYUDA: x_frase("ayuda"); return;
	case O_PARA: if ((v = (struct Voz *)K->find("voz")) && v->magic == VOZ_MAGIC) v->callar(); if (AU) AU->parar(); return;
	case O_REPITE: if ((v = voz()) && v->version >= 2 && v->repetir()) { K->dormir(200); while (v->hablando()) K->dormir(20); } else x_frase("no_entiendo"); return;
	case O_HORA: say_time(); return;
	case O_FECHA: say_date(); return;
	case O_SUBE: volume(1); return;
	case O_BAJA: volume(0); return;
	case O_APAGA: confirm = 1; x_frase("apagar_seguro"); return;
	case O_ADIOS: X.cerrar = 1; x_frase("adios"); return;
	case O_SI: case O_NO: x_frase("no_entiendo"); return;
	}
	/* "abre X": the AI opens programs by name without its model ("directo"). */
	if (has_words(p, "abre") || has_words(p, "abreme") || has_words(p, "abrir") || has_words(p, "abri")) {
		struct Ia *a = ai; const char *w = p; while (*w && *w != ' ') w++; while (*w == ' ') w++;
		if (a && *w && !a->ocupada) {
			char q[204]; u32 n = cat(q, 0, "abre "); copy(q + n, sizeof q - n, w); copy(a->pregunta, sizeof a->pregunta, q);
			if (a->orden("directo")) { e9("[acceso: abierto]\n"); return; }
		}
	}
	/* The rest is the AI's: INTERFAZ (or the AI's open bubble) takes it. With no model on the disk at all (the AIs were
	 * never downloaded) it is said at once, without trying to wake one. */
	if (!ai || (!ai->cargada && !any_model())) { x_frase("no_hay_ia"); return; }
	to437(utf8, X.pregunta, sizeof X.pregunta);
	X.nuevo = 1;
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
	char t[256]; u64 t0 = K->ticks();
	int k = oido_texto(&O, speech, (int)n, t, sizeof t);
	e9("[acceso: oido en "); e9n(K->ticks() - t0); e9(" ms (codificar "); e9n((u64)O.ms_enc); e9(", descifrar "); e9n((u64)O.ms_dec); e9(")]\n");
	if (k > 0) heard(t);
}
static void listen(void) {
	u32 floor = 0, have = 0, loud = 0, quiet = 0, on = 0, n = 0, pre = 0, was_talking = 0, armed = 1; u64 since = K->ticks();
	static short pend[PIECE]; u32 np = 0;
	for (;;) {
		if (X.pedida[0]) { char f[24]; copy(f, sizeof f, X.pedida); X.pedida[0] = 0; x_frase(f); }
		if (X.boton) {
			if (!X.pulsado) { if (armed) { AU->escuchar(0); armed = 0; } on = 0; n = 0; pre = 0; loud = 0; if (X.estado != 6) e9("[acceso: espero el boton]\n"); X.estado = 6; K->dormir(30); continue; }
			if (!armed) { X.estado = 5; if (!AU->escuchar(1)) { X.pulsado = 0; X.estado = 9; copy(X.error, sizeof X.error, AU->error); x_frase("sin_micro"); continue; } armed = 1; np = 0; since = K->ticks(); AU->oir(buf, 4000); }
			if (on || talking()) since = K->ticks();
			if (K->ticks() - since > 10000) { X.pulsado = 0; e9("[acceso: nadie habla, boton apagado]\n"); continue; }
		}
		u32 got = AU->oir(buf, 4000);
		if (X.boton && !got && !on && X.estado != 2) { K->dormir(20); continue; }   /* the microphone wakes up */
		int busy = talking();
		/* While the system speaks the mic hears it: nothing is taken, and a moment after it stops (the room's echo). */
		if (busy) { was_talking = 1; on = 0; n = 0; pre = 0; loud = 0; if (!got) K->dormir(20); continue; }
		if (was_talking) { was_talking = 0; K->dormir(300); AU->oir(buf, 4000); np = 0; continue; }
		X.estado = on ? 3 : X.boton && have < 25 ? 5 : 2;
		for (u32 i = 0; i < got; i++) {
			pend[np++] = buf[i];
			if (np < PIECE) continue;
			np = 0;
			u32 r = rms(pend, PIECE);
			if (have < 25) { floor = have ? (floor * have + r) / (have + 1) : r; have++; }   /* the room, the first half second */
			else if (!on && r < floor * 2) floor = (floor * 31 + r) / 32;
			/* sensibilidad 3: 3 times the room and 300 more; 5: 1.5 times and 100; 1: 5 times and 600 */
			static const u32 k10[6] = {0, 50, 40, 30, 20, 15}, add[6] = {0, 600, 450, 300, 200, 100};
			u32 start = floor * k10[sens] / 10 + add[sens], stay = floor * 2 + add[sens] * 2 / 3;
			if (X.boton) { start = floor * 3 / 2 + 150; stay = floor * 13 / 10 + 80; }   /* who pressed is going to speak: quiet voices too */
			if (!on) {
				/* Half a second kept before the start: the first sound of a word is quiet. */
				if (pre * PIECE >= SR / 2) { for (u32 j = PIECE; j < pre * PIECE; j++) speech[j - PIECE] = speech[j]; pre--; }
				for (u32 j = 0; j < PIECE; j++) speech[pre * PIECE + j] = pend[j] / 32768.0f;
				pre++;
				loud = r > start ? loud + 1 : 0;
				if (loud >= 3) { on = 1; n = pre * PIECE; quiet = 0; e9("[acceso: alguien habla]\n"); }
				continue;
			}
			if (n + PIECE <= MAXS) { for (u32 j = 0; j < PIECE; j++) speech[n + j] = pend[j] / 32768.0f; n += PIECE; }
			quiet = r < stay ? quiet + 1 : 0;
			if (quiet >= quiet_ms / 20 || n + PIECE > MAXS) {   /* the quiet of the settings (0.8 s), or 15 s */
				on = 0; pre = 0; loud = 0;
				transcribe(n > (u32)quiet * PIECE ? n - (quiet - 10) * PIECE : n);
				AU->oir(buf, 4000);   /* what was heard meanwhile is old */
				if (X.boton) X.pulsado = 0;
				break;
			}
		}
		if (!got) K->dormir(20);
	}
}
static void oir_archivo(const char *name);
static void task(void *arg) {
	(void)arg;
	AU = audio();
	if (!AU) { X.estado = 9; X.pulsado = 0; copy(X.error, sizeof X.error, "No hay sonido"); e9("[acceso: sin sonido]\n"); return; }
	X.estado = 1;
	ajustes_leer();
	if (!X.boton) x_frase("bienvenida");
	if (AU->version < 2 || !AU->entrada || !AU->escuchar(1) || AU->enchufado == 0) {
		X.estado = 9; X.pulsado = 0; e9("[acceso: sin microfono]\n");
		x_frase("sin_micro");
		return;
	}
	e9("[acceso: escucho por "); e9(AU->micro); e9("]\n");
	X.estado = 5;
	u64 t0 = K->ticks();
	oido_ok = cpu_avx2() && load_oido();
	if (!oido_ok) { X.estado = 10; X.pulsado = 0; if (X.boton) AU->escuchar(0); e9("[acceso: sin oido: "); e9(X.error); e9("]\n"); x_frase("sin_oido"); return; }
	e9("[acceso: oido listo en "); e9n(K->ticks() - t0); e9(" ms]\n");
	speech = K->alloc(MAXS * 4 / 4096 + 1); buf = K->alloc(4000 * 2 / 4096 + 1);
	if (!speech || !buf) { copy(X.error, sizeof X.error, "Sin memoria"); return; }
	AU->oir(buf, 4000);
	/* For tests where nobody can speak (QEMU): Acceso/prueba1.wav, prueba2.wav... are taken as if they had been said,
	 * each one when everything the one before started is over. */
	for (u32 i = 1; i <= 5; i++) {
		char f[32]; u32 k = cat(f, 0, "Acceso/prueba"); k = num(f, k, i); cat(f, k, ".wav");
		struct Disco *d = disco(); int t = d && d->abrir() && d->buscar(f) != DISCO_NADA; if (d) d->cerrar();
		if (!t) break;
		for (u32 calm = 0, w = 0; calm < 20 && w < 12000; w++) { struct Ia *a = ia(); int busy = X.nuevo || X.encender || X.pedida[0] || talking() || (a && (a->ocupada || a->cargando)); calm = busy ? 0 : calm + 1; if (X.pedida[0]) { char g[24]; copy(g, sizeof g, X.pedida); X.pedida[0] = 0; x_frase(g); } K->dormir(100); }
		e9("[acceso: "); e9(f); e9(" como si se hubiera dicho]\n"); oir_archivo(f);
	}
	listen();
}
static int otra(void) { X.error[0] = 0; X.estado = 0; X.pulsado = 1; return K->tarea(task, 0, 64) >= 0; }
static void start(void) {
	X.otra = otra;
	X.magic = ACCESO_MAGIC; X.version = 2; X.frase = x_frase;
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
		start(); return 0;
	}
	if (word(&s, "boton")) {   /* a press of Inicio's microphone */
		if (!KAPI_HAS(k, tarea_fin)) return 1;
		if (!x) { X.boton = X.pulsado = 1; start(); }
		else if (x->version < 2 || !x->boton) return 0;   /* the voice mode hears always */
		else if (x->estado == 9 || x->estado == 10) x->otra();
		else x->pulsado = !x->pulsado;
		return 0;
	}
	int on = word(&s, "si");
	if (on || word(&s, "no")) {
		struct Disco *d = disco(); int ok = d && d->abrir();
		if (ok) ok = on ? d->escribir(FLAG, (const u8 *)"si\n", 3) : (d->buscar(FLAG) == DISCO_NADA || d->borrar(FLAG));
		if (d) d->cerrar();
		k->print(!ok ? "Modo voz: no se pudo escribir en el disco\n" : on ? "Modo voz: se pondra al encender\n" : "Modo voz: quitado\n");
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
