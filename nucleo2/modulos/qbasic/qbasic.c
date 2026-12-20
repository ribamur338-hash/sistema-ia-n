/* Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
 * Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
 * Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
 * Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE. */
/* QBASIC.MOD (2026-12-13): our QBasic for Sistema IA Ñ. The interpreter (qb.c) knows nothing of the machine; this
 * file gives it Sistema IA Ñ: the whole screen (its picture scaled, the old one put back after), the keyboard
 * (Spanish layout, as HOJA), the files of the data disk (Documentos/), the clock and the sound card (AUDIO.MOD).
 *   qbasic                  the environment, as QBasic's own (editor, F5 runs, F1 help)
 *   qbasic NOMBRE           the environment with Documentos/NOMBRE(.bas) open
 *   qbasic ver NOMBRE       runs the program on the screen, without the editor
 *   qbasic correr NOMBRE [ENTRADA] [-t SEGUNDOS]
 *                           for the AI: no screen; what it prints goes to the console, INPUT reads the lines of
 *                           Documentos/ENTRADA, and it is stopped after 30 s (or SEGUNDOS). */
#include "../../include/kapi.h"
#include "../../include/ventana.h"
#include "../../include/disco.h"
#include "../../include/audio.h"
#define QB_NO_STDINT
#include "qb.h"

/* ---- Memory: the interpreter asks bytes, the kernel gives pages ---- */
static void *h_alloc(uint64_t n) { u64 p = (n + 4095) / 4096; return K->alloc(p ? p : 1); }
static void h_free(void *p, uint64_t n) { u64 g = (n + 4095) / 4096; if (p) K->free(p, g ? g : 1); }
static uint64_t h_ms(void) { return K->ticks(); }

/* ---- Text helpers ---- */
static int lo(int c) { return c >= 'A' && c <= 'Z' ? c + 32 : c; }
static int same_ci(const char *a, const char *b) { while (*a && lo((u8)*a) == lo((u8)*b)) { a++; b++; } return !*a && !*b; }
static u32 sl(const char *s) { u32 n = 0; while (s[n]) n++; return n; }
static void full_name(char *o, const char *name) {      /* plain names live in Documentos/ */
	u32 n = 0, slash = 0;
	for (const char *p = name; *p; p++) if (*p == '/') slash = 1;
	if (!slash) { const char *d = "Documentos/"; while (*d) o[n++] = *d++; }
	while (*name && n < 94) o[n++] = *name++;
	o[n] = 0;
}
static int match(const char *p, const char *s) {        /* * and ?, no case */
	if (!*p) return !*s;
	if (*p == '*') { for (;;) { if (match(p + 1, s)) return 1; if (!*s) return 0; s++; } }
	if (!*s) return 0;
	if (*p == '?' || lo((u8)*p) == lo((u8)*s)) return match(p + 1, s + 1);
	return 0;
}

/* ---- Files ---- */
static struct Disco *disco;
static int disk_open(void) {
	disco = (struct Disco *)K->find("disco");
	if (!disco) { K->run("disco", ""); disco = (struct Disco *)K->find("disco"); }
	return disco && disco->magic == DISCO_MAGIC && disco->abrir();
}
static int find_entry(const char *full) { for (u32 i = 0; i < disco->total; i++) if (disco->dir[i].used && same_ci(disco->dir[i].name, full)) return (int)i; return -1; }
static int read_file(const char *full, uint8_t **data, uint64_t *bytes) {    /* disk already open */
	int i = find_entry(full); if (i < 0) return 0;
	u64 n = disco->dir[i].bytes, lba = disco->dir[i].lba, sec = (n + 511) / 512;
	u8 *b = h_alloc(sec * 512 + 1); if (!b) return 0;
	int ok = 1; for (u64 s = 0; s < sec && ok; s += 256) { u32 c = (u32)(sec - s > 256 ? 256 : sec - s); ok = disco->leer(lba + s, b + s * 512, c); }
	if (!ok) { h_free(b, sec * 512 + 1); return 0; }
	for (u64 j = n; j < sec * 512; j++) b[j] = 0;
	*data = b; *bytes = n;
	return 1;
}
/* data from alloc((n+4095)&~4095, at least 4096): the interpreter frees it with that size */
static int h_load(const char *name, uint8_t **data, uint64_t *bytes) {
	char full[100]; full_name(full, name);
	if (!disk_open()) return 0;
	int i = find_entry(full); u64 n = i >= 0 ? disco->dir[i].bytes : 0;
	int ok = 0;
	if (i >= 0) {
		u64 sec = (n + 511) / 512, cap = n ? (n + 4095) & ~4095ull : 4096;
		u8 *b = h_alloc(cap > sec * 512 ? cap : sec * 512);
		if (b) {
			ok = 1; for (u64 s = 0; s < sec && ok; s += 256) { u32 c = (u32)(sec - s > 256 ? 256 : sec - s); ok = disco->leer(disco->dir[i].lba + s, b + s * 512, c); }
			for (u64 j = n; j < sec * 512; j++) b[j] = 0;
			/* the interpreter frees cap bytes; the sectors read may pass cap only when cap < sec*512, never */
			if (ok) { *data = b; *bytes = n; } else h_free(b, cap);
		}
	}
	disco->cerrar();
	return ok;
}
static int write_full(const char *full, const uint8_t *data, uint64_t n) {   /* disk already open */
	int i = find_entry(full);
	const char *nm = i >= 0 ? disco->dir[i].name : full;           /* the name as it is on the disk */
	char keep[96]; u32 k = 0; while (nm[k] && k < 95) { keep[k] = nm[k]; k++; } keep[k] = 0;
	u64 cap = (n + 511) / 512 * 512 + 512;
	u8 *b = h_alloc(cap); if (!b) return 0;
	for (u64 j = 0; j < n; j++) b[j] = data[j];
	int ok = disco->escribir(keep, b, n);
	h_free(b, cap);
	return ok;
}
static int h_save(const char *name, const uint8_t *data, uint64_t n) {
	char full[100]; full_name(full, name);
	if (!disk_open()) return 0;
	int ok = write_full(full, data, n);
	disco->cerrar();
	return ok;
}
static int h_kill(const char *name) {
	char full[100]; full_name(full, name);
	if (!disk_open()) return 0;
	int i = find_entry(full), ok = 0;
	if (i >= 0) { char keep[96]; u32 k = 0; while (disco->dir[i].name[k] && k < 95) { keep[k] = disco->dir[i].name[k]; k++; } keep[k] = 0; ok = disco->borrar(keep); }
	disco->cerrar();
	return ok;
}
static int h_rename(const char *from, const char *to) {
	char a[100], b[100]; full_name(a, from); full_name(b, to);
	if (!disk_open()) return 0;
	int ok = 0; uint8_t *d; uint64_t n;
	if (find_entry(b) < 0 && read_file(a, &d, &n)) {
		ok = write_full(b, d, n);
		if (ok) { int i = find_entry(a); if (i >= 0) { char keep[96]; u32 k = 0; while (disco->dir[i].name[k] && k < 95) { keep[k] = disco->dir[i].name[k]; k++; } keep[k] = 0; disco->borrar(keep); } }
		h_free(d, (n + 511) / 512 * 512 + 1);
	}
	disco->cerrar();
	return ok;
}
static int h_files(const char *pattern, void (*one)(void *, const char *, uint64_t), void *ctx) {
	char full[100]; full_name(full, pattern);
	u32 cut = 0; for (u32 i = 0; full[i]; i++) if (full[i] == '/') cut = i + 1;
	if (!disk_open()) return 0;
	int any = 0;
	for (u32 i = 0; i < disco->total; i++) {
		if (!disco->dir[i].used) continue;
		const char *nm = disco->dir[i].name; u32 j = 0;
		while (j < cut && lo((u8)nm[j]) == lo((u8)full[j])) j++;
		if (j < cut) continue;
		int deeper = 0; for (const char *p = nm + cut; *p; p++) if (*p == '/') deeper = 1;
		if (deeper || !match(full + cut, nm + cut)) continue;
		one(ctx, nm + cut, disco->dir[i].bytes); any = 1;
	}
	disco->cerrar();
	return any;
}
static void h_clock(int *y, int *mo, int *d, int *h, int *mi, int *s) {
	u8 t[6] = {1, 1, 26, 0, 0, 0}; if (KAPI_HAS(K, rtc)) K->rtc(t);
	*d = t[0]; *mo = t[1]; *y = 2000 + t[2]; *h = t[3]; *mi = t[4]; *s = t[5];
}

/* ---- Sound: square waves to AUDIO.MOD, fed a little at a time ---- */
#define RATE 22050
static struct Audio *audio; static int audio_tried;
static struct { u32 hz; u32 frames; } tq[256]; static u32 tq_h, tq_t;
static u32 phase; static short pcm[RATE / 20];
static void sound_feed(void) {
	if (!audio || tq_h == tq_t) return;
	while (tq_h != tq_t && audio->en_cola() < 150) {
		u32 hz = tq[tq_t].hz, n = tq[tq_t].frames; if (n > RATE / 20) n = RATE / 20;
		for (u32 i = 0; i < n; i++) {
			if (!hz) { pcm[i] = 0; continue; }
			phase += hz * 2; if (phase >= RATE * 2) phase -= RATE * 2;
			pcm[i] = phase < RATE ? 5000 : -5000;
		}
		u32 took = audio->escribir(pcm, n, RATE, 1);
		if (!took) break;
		tq[tq_t].frames -= took;
		if (!tq[tq_t].frames) tq_t = (tq_t + 1) & 255;
	}
}
static void h_tone(uint32_t hz, uint32_t ms) {
	if (!audio_tried) {
		audio_tried = 1;
		audio = (struct Audio *)K->find("audio");
		if (!audio && KAPI_HAS(K, tarea_fin)) { K->run("audio", ""); audio = (struct Audio *)K->find("audio"); }
		if (audio && (audio->magic != AUDIO_MAGIC || !audio->listo)) audio = 0;
	}
	if (!audio || ((tq_h + 1) & 255) == tq_t) return;
	tq[tq_h].hz = hz > 20000 ? 0 : hz; tq[tq_h].frames = (u32)((u64)ms * RATE / 1000); tq_h = (tq_h + 1) & 255;
	sound_feed();
}
static void sound_stop(void) { tq_t = tq_h; if (audio) audio->vaciar(); }

#define QBV_MAGIC 0x4E564252u   /* "RBVN": version 2, with the window places */
#define QBV_MAX 8
#define TB 24u                  /* title bar */
#define BAR 30u                 /* the bar at the bottom */
struct QbWin {
	volatile int viva, min, max, cerrar, parar;
	volatile int x, y, w, h;               /* the frame, title bar included */
	u32 *volatile pic; volatile int pw, ph; /* its last picture */
	char titulo[48];
};
struct QbVentanas {
	u32 magic, version;
	volatile int turno, vivas, tareas, sucio, nz;
	volatile int z[QBV_MAX];               /* back to front */
	struct QbWin w[QBV_MAX];
	int (*abrir)(const char *args);        /* in the first copy: a new window running "qbasic sesion N ARGS" */
	volatile u32 entera;                   /* the launcher put other things on the screen: send all of it once (2026-12-20) */
};
static struct QbVentanas *VS; static int slot = -1, was_mine = 1;
static u32 *ult; static u64 ult_bytes; static int ult_w, ult_h;     /* this window's last picture */
static int VS_on(void) { return VS && slot >= 0; }
static int mine(void) { return !VS_on() || VS->turno == slot; }
static void win_next(void);

/* ---- Keyboard: PS/2 set-1 bytes to characters (CP437, the font's) or 0x100 + scan code ---- */
static struct { int e0, e1, shift, ctrl, alt, altgr, caps, num, dead, brk; } kb = {.num = 1};
static int kring[128], kh, kt;
static void kput(int k) { if (((kh + 1) & 127) != kt) { kring[kh] = k; kh = (kh + 1) & 127; } }
static const char ROW_Q[] = "qwertyuiop", ROW_A[] = "asdfghjkl", ROW_Z[] = "zxcvbnm";
static u8 letter(u8 k) { if (k >= 0x10 && k <= 0x19) return (u8)ROW_Q[k - 0x10]; if (k >= 0x1e && k <= 0x26) return (u8)ROW_A[k - 0x1e]; if (k >= 0x2c && k <= 0x32) return (u8)ROW_Z[k - 0x2c]; return 0; }
static u8 compose(int dead, u8 c) {          /* 1 acute, 2 diaeresis, 3 grave, 4 circumflex; CP437 */
	static const char base[] = "aeiouAEIOU";
	static const u8 tab[4][10] = {
		{0xa0, 0x82, 0xa1, 0xa2, 0xa3, 'A', 0x90, 'I', 'O', 'U'},
		{0x84, 0x89, 0x8b, 0x94, 0x81, 0x8e, 'E', 'I', 0x99, 0x9a},
		{0x85, 0x8a, 0x8d, 0x95, 0x97, 'A', 'E', 'I', 'O', 'U'},
		{0x83, 0x88, 0x8c, 0x93, 0x96, 'A', 'E', 'I', 'O', 'U'}};
	for (int i = 0; i < 10; i++) if ((u8)base[i] == c) return tab[dead - 1][i];
	return 0;
}
static int key_char(u8 k) {
	int sh = kb.shift;
	u8 l = letter(k);
	if (l) { if (kb.altgr) return k == 0x12 ? 0xee : 0; return (sh ^ kb.caps) ? l - 32 : l; }
	if (kb.altgr) { switch (k) { case 0x02: return '|'; case 0x03: return '@'; case 0x04: return '#'; case 0x05: return '~'; case 0x07: return 0xaa; case 0x1a: return '['; case 0x1b: return ']'; case 0x28: return '{'; case 0x2b: return '}'; case 0x29: return '\\'; default: return 0; } }
	static const char digits[] = "1234567890", shifted[] = "!\"\xfa$%&/()=";
	if (k >= 0x02 && k <= 0x0b) return (u8)(sh ? shifted[k - 2] : digits[k - 2]);
	switch (k) {
	case 0x0c: return sh ? '?' : '\''; case 0x0d: return sh ? 0xa8 : 0xad; case 0x1b: return sh ? '*' : '+';
	case 0x27: return (sh ^ kb.caps) ? 0xa5 : 0xa4; case 0x29: return sh ? 0xa6 : 0xa7; case 0x2b: return (sh ^ kb.caps) ? 0x80 : 0x87;
	case 0x33: return sh ? ';' : ','; case 0x34: return sh ? ':' : '.'; case 0x35: return sh ? '_' : '-';
	case 0x56: return sh ? '>' : '<'; case 0x39: return ' ';
	}
	return 0;
}
static void key_byte(u8 k) {
	if (kb.e1) { kb.e1--; if (!kb.e1 && kb.ctrl) kb.brk = 1; return; }       /* Pausa: E1 1D 45 E1 9D C5 */
	if (k == 0xe1) { kb.e1 = 5; return; }
	if (k == 0xe0) { kb.e0 = 1; return; }
	int e0 = kb.e0; kb.e0 = 0;
	if (e0 && (k == 0x2a || k == 0xaa || k == 0x36 || k == 0xb6)) return;    /* the fake shifts some keys send */
	if (k == 0x2a || k == 0x36) { kb.shift = 1; return; } if (k == 0xaa || k == 0xb6) { kb.shift = 0; return; }
	if (k == 0x1d) { kb.ctrl = 1; return; } if (k == 0x9d) { kb.ctrl = 0; return; }
	if (k == 0x38) { if (e0) kb.altgr = 1; else kb.alt = 1; return; } if (k == 0xb8) { if (e0) kb.altgr = 0; else kb.alt = 0; return; }
	if (k >= 0x80) return;
	if (k == 0x3a) { kb.caps = !kb.caps; return; }
	if (k == 0x45 && !e0) { kb.num = !kb.num; return; }
	if (e0 && k == 0x46) { kb.brk = 1; return; }                                  /* Ctrl+Pausa */
	if (kb.ctrl && kb.alt && k == 0x53) return;
	/* function keys */
	if ((k >= 0x3b && k <= 0x44) || k == 0x57 || k == 0x58) {
		int f = k >= 0x57 ? k - 0x57 + 10 : k - 0x3b;     /* 0..11 */
		static const u8 F11[4] = {0x85, 0x87, 0x89, 0x8b}, F12[4] = {0x86, 0x88, 0x8a, 0x8c};
		int m = kb.alt ? 3 : kb.ctrl ? 2 : kb.shift ? 1 : 0;
		if (f < 10) kput(0x100 | (m == 0 ? 0x3b + f : m == 1 ? 0x54 + f : m == 2 ? 0x5e + f : 0x68 + f));
		else kput(0x100 | (f == 10 ? F11[m] : F12[m]));
		return;
	}
	/* the keypad and the navigation keys */
	if (k >= 0x47 && k <= 0x53 && k != 0x4a && k != 0x4e) {
		if (!e0 && kb.num && !kb.shift) { static const char pad[] = "789-456+1230."; kput(pad[k - 0x47]); return; }
		int c = k;
		if (kb.ctrl) { if (k == 0x4b) c = 0x73; else if (k == 0x4d) c = 0x74; else if (k == 0x47) c = 0x77; else if (k == 0x4f) c = 0x75; else if (k == 0x49) c = 0x84; else if (k == 0x51) c = 0x76; }
		kput(0x100 | c); return;
	}
	if (k == 0x4a) { kput('-'); return; } if (k == 0x4e) { kput('+'); return; }
	if (k == 0x37 && !e0) { kput('*'); return; }
	if (e0 && k == 0x35) { kput('/'); return; }
	if (k == 0x01) { kb.dead = 0; kput(27); return; }
	if (k == 0x1c) { kput(13); return; }
	if (k == 0x0e) { kput(8); return; }
	if (k == 0x0f && kb.ctrl) { win_next(); return; }                       /* Ctrl+Tab: the next QBASIC window */
	if (k == 0x0f) { kput(kb.shift ? 0x10f : 9); return; }
	if (kb.alt && !kb.altgr) { if (letter(k) || (k >= 0x02 && k <= 0x0d)) kput(0x100 | (k >= 0x02 && k <= 0x0d ? k + 0x76 : k)); return; }
	if (kb.ctrl && !kb.altgr) { u8 l = letter(k); if (l) kput(l & 31); return; }
	if (!kb.altgr && (k == 0x28 || k == 0x1a)) {                                  /* dead keys */
		int d = k == 0x28 ? (kb.shift ? 2 : 1) : (kb.shift ? 4 : 3);
		if (kb.dead) { static const u8 alone[5] = {0, '\'', '"', '`', '^'}; kput(alone[kb.dead]); if (kb.dead == d) { kb.dead = 0; return; } }
		kb.dead = d; return;
	}
	int c = key_char(k);
	if (!c) return;
	if (kb.dead) {
		static const u8 alone[5] = {0, '\'', '"', '`', '^'};
		u8 v = compose(kb.dead, (u8)c);
		if (v) c = v; else { kput(alone[kb.dead]); if (c == ' ') { kb.dead = 0; return; } }
		kb.dead = 0;
	}
	kput(c);
}
static void win_check(void);
static void pump(void) { win_check(); if (mine()) { int r; while ((r = tecla_cruda()) >= 0) key_byte((u8)r); } sound_feed(); }
static int h_key(void) { pump(); if (VS_on() && mine() && VS->w[slot].cerrar) { VS->w[slot].cerrar = 0; return QK_CLOSE; } if (kh == kt) return -1; int k = kring[kt]; kt = (kt + 1) & 127; return k; }
static int h_mods(void) { return kb.shift | kb.ctrl << 1 | kb.alt << 2; }

/* ---- Stop and wait ---- */
static u64 deadline;
static int h_stop(void) {
	pump();
	if (kb.brk) { kb.brk = 0; sound_stop(); return 1; }
	if (VS_on() && VS->w[slot].parar) { VS->w[slot].parar = 0; sound_stop(); return 1; }   /* the X while a program runs */
	if (deadline && K->ticks() > deadline) return 1;
	return 0;
}
static void h_idle(void) { pump(); if (KAPI_HAS(K, dormir)) K->dormir(mine() ? 2 : 20); else __asm__ volatile("sti; hlt"); }

/* ---- Windows (2026-12-13, as the user asked: overlapping in part, a click on one brings it to the front, each
 * with its title bar and the buttons to minimise, fill the screen and close; a bar at the bottom with all of
 * them). Each window is a copy of QBASIC.MOD (its own interpreter and editor) in its own task, started by the
 * copy the lamas ran first, which stays in memory (keep) to start the others. The front window (VS->turno) has
 * the keyboard and the mouse and draws the screen: all the windows from their last pictures, back to front;
 * the others only keep their picture up to date and say so (VS->sucio). ---- */
static u64 lock(void) { u64 f; __asm__ volatile("pushfq; pop %0; cli" : "=r"(f) :: "memory"); return f; }
static void unlock(u64 f) { __asm__ volatile("push %0; popfq" :: "r"(f) : "memory", "cc"); }
static void z_del(int i) { int n = 0; for (int j = 0; j < VS->nz; j++) if (VS->z[j] != i) VS->z[n++] = VS->z[j]; VS->nz = n; }
static void z_top(int i) { u64 f = lock(); z_del(i); if (VS->nz < QBV_MAX) VS->z[VS->nz++] = i; VS->sucio = 1; unlock(f); }
static void to_front(int i) { VS->w[i].min = 0; z_top(i); VS->turno = i; }
static int top_visible(int but) { for (int j = VS->nz - 1; j >= 0; j--) { int i = VS->z[j]; if (i != but && VS->w[i].viva && !VS->w[i].min) return i; } return -1; }
static void win_next(void) {               /* Ctrl+Tab: the window at the back comes to the front */
	if (!VS_on() || VS->nz < 2) return;
	for (int j = 0; j < VS->nz; j++) { int i = VS->z[j]; if (i != slot && VS->w[i].viva) { to_front(i); return; } }
}
/* the screen of the front window: a back buffer for the whole picture, the pointer drawn on top */
static u32 *bb; static u32 *xm;
static void put_px(u32 *d, u32 x, u32 y, u32 c) { if (x < P.width && y < P.height) d[(u64)y * P.width + x] = c; }
static void box(u32 *d, int x, int y, int w, int h, u32 c) {
	int x0 = x < 0 ? 0 : x, y0 = y < 0 ? 0 : y, x1 = x + w > (int)P.width ? (int)P.width : x + w, y1 = y + h > (int)P.height ? (int)P.height : y + h;
	for (int j = y0; j < y1; j++) { u32 *o = d + (u64)j * P.width; for (int i = x0; i < x1; i++) o[i] = c; }
}
static void words(u32 *d, int x, int y, const char *s, u32 c, int maxw) {   /* the BIOS letters, CP437 */
	const u8 *f = (const u8 *)0xB000;
	for (int n = 0; s[n] && (n + 1) * 8 <= maxw; n++)
		for (int j = 0; j < 16; j++) { u8 b = f[(u8)s[n] * 16 + j]; for (int i = 0; i < 8; i++) if (b & (0x80 >> i)) put_px(d, (u32)(x + n * 8 + i), (u32)(y + j), c); }
}
static void geom(int i, int *x, int *y, int *w, int *h) {
	struct QbWin *v = &VS->w[i];
	if (v->max) { *x = 0; *y = 0; *w = (int)P.width; *h = (int)(P.height - BAR); }
	else { *x = v->x; *y = v->y; *w = v->w; *h = v->h; }
}
static void content(int i, int *x, int *y, int *w, int *h) { int a, b, c, e; geom(i, &a, &b, &c, &e); *x = a + 2; *y = b + (int)TB; *w = c - 4; *h = e - (int)TB - 2; }
static void blit(u32 *d, int i) {           /* window i's picture, scaled into its place */
	int cx, cy, cw, ch; content(i, &cx, &cy, &cw, &ch);
	u32 *pic = VS->w[i].pic; int pw = VS->w[i].pw, ph = VS->w[i].ph;
	if (!pic || pw <= 0 || ph <= 0 || cw <= 0 || ch <= 0 || !xm) { box(d, cx, cy, cw, ch, 0); return; }
	int x0 = cx < 0 ? -cx : 0, x1 = cx + cw > (int)P.width ? (int)P.width - cx : cw;
	for (int x = x0; x < x1; x++) xm[x] = (u32)((u64)x * (u32)pw / (u32)cw);
	for (int y = 0; y < ch; y++) {
		int sy = cy + y; if (sy < 0 || sy >= (int)P.height) continue;
		const u32 *s = pic + (u64)((u64)y * (u32)ph / (u32)ch) * (u32)pw;
		u32 *o = d + (u64)sy * P.width + cx;
		for (int x = x0; x < x1; x++) o[x] = s[xm[x]];
	}
}
static const u8 GLYPH_MIN[8] = {0, 0, 0, 0, 0, 0, 0x7e, 0x7e}, GLYPH_MAX[8] = {0xff, 0xff, 0x81, 0x81, 0x81, 0x81, 0x81, 0xff}, GLYPH_X[8] = {0xc3, 0x66, 0x3c, 0x18, 0x3c, 0x66, 0xc3, 0};
static void glyph8(u32 *d, int x, int y, const u8 *g, u32 c) { for (int j = 0; j < 8; j++) for (int i = 0; i < 8; i++) if (g[j] & (0x80 >> i)) put_px(d, (u32)(x + i), (u32)(y + j), c); }
static void frame_of(u32 *d, int i, int front) {
	int x, y, w, h; geom(i, &x, &y, &w, &h);
	u32 bar = front ? 0x1F4E9A : 0x6B7785, edge = front ? 0x0E2C5C : 0x444C55;
	box(d, x, y, w, h, edge); box(d, x + 1, y + 1, w - 2, (int)TB - 2, bar);
	words(d, x + 8, y + 4, VS->w[i].titulo[0] ? VS->w[i].titulo : "QBASIC", 0xFFFFFF, w - 3 * 26 - 16);
	int bx = x + w - 3 * 26 - 2;
	for (int k = 0; k < 3; k++) {
		u32 bg = k == 2 ? (front ? 0xC42B1C : 0x8A5A55) : (front ? 0x3A66B0 : 0x7E8A96);
		box(d, bx + k * 26, y + 3, 24, (int)TB - 6, bg);
		glyph8(d, bx + k * 26 + 8, y + 3 + ((int)TB - 6 - 8) / 2, k == 0 ? GLYPH_MIN : k == 1 ? GLYPH_MAX : GLYPH_X, 0xFFFFFF);
	}
	blit(d, i);
}
static void bar_draw(u32 *d) {
	int y = (int)(P.height - BAR);
	box(d, 0, y, (int)P.width, (int)BAR, 0x1A2633); box(d, 0, y, (int)P.width, 1, 0x3B4F66);
	words(d, 8, y + 7, "QBASIC", 0x8FB3D9, 64);
	int x = 72;
	for (int i = 0; i < QBV_MAX; i++) {
		if (!VS->w[i].viva) continue;
		int front = i == VS->turno;
		box(d, x, y + 3, 176, (int)BAR - 6, front ? 0x1F4E9A : VS->w[i].min ? 0x26323F : 0x34475C);
		words(d, x + 6, y + 7, VS->w[i].titulo[0] ? VS->w[i].titulo : "QBASIC", VS->w[i].min ? 0x9AA8B6 : 0xFFFFFF, 164);
		x += 180;
	}
}
/* the pointer: an arrow with what was under it kept */
#define PTR_W 12
#define PTR_H 19
static u32 under[PTR_W * PTR_H]; static int pt_x, pt_y, pt_on;
static u32 ptr_shape(int x, int y) { if (y < 12) return x > y ? 0 : (x == 0 || x == y || y == 11) ? 1 : 2; if (y < PTR_H && x >= 3 && x <= 6) return (x == 3 || x == 6 || y == PTR_H - 1) ? 1 : 2; return 0; }
static void ptr_show(void) {
	if (pt_on || !raton->ready || !mine()) return;
	pt_x = raton->x; pt_y = raton->y;
	for (int j = 0; j < PTR_H; j++) for (int i = 0; i < PTR_W; i++) { u32 k = ptr_shape(i, j); if (k) { under[j * PTR_W + i] = px_get((u32)(pt_x + i), (u32)(pt_y + j)); px_set((u32)(pt_x + i), (u32)(pt_y + j), k == 1 ? 0 : 0xFFFFFF); } }
	pt_on = 1;
}
/* The pointer to where the mouse is now: what it leaves is put back and the new place drawn, never blank between */
static void ptr_move(void) {
	if (!pt_on) { ptr_show(); return; }
	int nx = raton->x, ny = raton->y, ox = pt_x, oy = pt_y; u32 nu[PTR_W * PTR_H];
	if (nx == ox && ny == oy) return;
	for (int j = 0; j < PTR_H; j++) for (int i = 0; i < PTR_W; i++) {
		if (!ptr_shape(i, j)) continue;
		int a = nx + i - ox, b = ny + j - oy;
		nu[j * PTR_W + i] = a >= 0 && b >= 0 && a < PTR_W && b < PTR_H && ptr_shape(a, b) ? under[b * PTR_W + a] : px_get((u32)(nx + i), (u32)(ny + j));
	}
	for (int j = 0; j < PTR_H; j++) for (int i = 0; i < PTR_W; i++) {
		if (!ptr_shape(i, j)) continue;
		int a = ox + i - nx, b = oy + j - ny;
		if (!(a >= 0 && b >= 0 && a < PTR_W && b < PTR_H && ptr_shape(a, b))) px_set((u32)(ox + i), (u32)(oy + j), under[j * PTR_W + i]);
	}
	for (int j = 0; j < PTR_H; j++) for (int i = 0; i < PTR_W; i++) { u32 k = ptr_shape(i, j); if (k) { under[j * PTR_W + i] = nu[j * PTR_W + i]; px_set((u32)(nx + i), (u32)(ny + j), k == 1 ? 0 : 0xFFFFFF); } }
	pt_x = nx; pt_y = ny;
}
/* Row y of the back buffer to the screen, from x0 to x1, with the pointer in it (2026-12-19: hiding it for each
 * picture made it flicker) */
static void fila(int y, int x0, int x1) {
	volatile u32 *o = P.fb + (u64)y * P.stride; const u32 *s = bb + (u64)y * P.width;
	int j = y - pt_y;
	if (!pt_on || j < 0 || j >= PTR_H) { for (int x = x0; x < x1; x++) o[x] = s[x]; return; }
	for (int x = x0; x < x1; x++) {
		int i = x - pt_x; u32 k = i >= 0 && i < PTR_W ? ptr_shape(i, j) : 0;
		if (k) { under[j * PTR_W + i] = s[x]; o[x] = k == 1 ? 0 : 0xFFFFFF; } else o[x] = s[x];
	}
}
/* What the screen shows, to send only what is different (2026-12-20, user: with a second window the flicker of the
 * 19th was back: the one behind asked for the whole screen ten times a second and it was all sent each time). */
static u32 *sc, ent_vista; static int forzar = 1;
static u64 composed_at;
static void enviar(void) {
	int todo = forzar || !sc || ent_vista != VS->entera; ent_vista = VS->entera; forzar = 0;
	for (u32 y = 0; y < P.height; y++) {
		const u32 *n = bb + (u64)y * P.width; u32 a = 0, b = P.width;
		if (sc) {
			u32 *o = sc + (u64)y * P.width;
			if (!todo) { while (a < b && n[a] == o[a]) a++; if (a == b) continue; while (n[b - 1] == o[b - 1]) b--; }
			for (u32 x = a; x < b; x++) o[x] = n[x];
		}
		fila((int)y, (int)a, (int)b);
	}
}
static void componer(void) {                 /* the whole screen again (only the front window does it) */
	if (!VS_on() || !mine()) return;
	if (!bb) { bb = h_alloc((u64)P.width * P.height * 4); if (!bb) return; }
	if (!xm) xm = h_alloc((u64)P.width * 4 + 4096);
	if (!sc) { sc = h_alloc((u64)P.width * P.height * 4); forzar = 1; }
	VS->sucio = 0; composed_at = K->ticks();
	box(bb, 0, 0, (int)P.width, (int)P.height, 0x2B4560);
	for (int j = 0; j < VS->nz; j++) { int i = VS->z[j]; if (VS->w[i].viva && !VS->w[i].min && i != VS->turno) frame_of(bb, i, 0); }
	if (VS->turno >= 0 && !VS->w[VS->turno].min) frame_of(bb, VS->turno, 1);
	bar_draw(bb);
	enviar();
	ptr_move();
}
static void place_new(int i) {              /* a new window: three quarters of the screen, a step lower and to the right */
	int w = (int)P.width * 62 / 100, ch = (w - 4) * 3 / 4, h = ch + (int)TB + 2, maxh = (int)(P.height - BAR) - 40;
	if (h > maxh) { h = maxh; w = (h - (int)TB - 2) * 4 / 3 + 4; }
	VS->w[i].w = w; VS->w[i].h = h; VS->w[i].x = 30 + i * 36; VS->w[i].y = 14 + i * 30;
	if (VS->w[i].x + w > (int)P.width) VS->w[i].x = (int)P.width - w;
	if (VS->w[i].y + h > (int)(P.height - BAR)) VS->w[i].y = (int)(P.height - BAR) - h;
}
/* the mouse, read by the front window: what is the host's (bar, frames, buttons, dragging) and what the IDE's */
static int drag = -1, drag_dx, drag_dy, ide_press; static u32 pb;
static void hit(int mx, int my, int *win, int *part) {    /* part: 0 inside, 1 title, 2 minimise, 3 fill, 4 close, 5 bar */
	*win = -1; *part = 0;
	if (my >= (int)(P.height - BAR)) {
		int x = 72; for (int i = 0; i < QBV_MAX; i++) { if (!VS->w[i].viva) continue; if (mx >= x && mx < x + 176) { *win = i; *part = 5; return; } x += 180; }
		return;
	}
	for (int j = VS->nz - 1; j >= 0; j--) {
		int i = VS->z[j]; if (!VS->w[i].viva || VS->w[i].min) continue;
		int x, y, w, h; geom(i, &x, &y, &w, &h);
		if (mx < x || mx >= x + w || my < y || my >= y + h) continue;
		*win = i;
		if (my < y + (int)TB) { int bx = x + w - 3 * 26 - 2; *part = mx >= bx ? 2 + (mx - bx) / 26 : 1; if (*part > 4) *part = 4; }
		return;
	}
}
static void minimise(int i) {
	VS->w[i].min = 1; VS->sucio = 1;
	if (VS->turno == i) VS->turno = top_visible(i);        /* -1: all minimised, back to the lamas */
}
static void mouse_pump(void) {
	if (!VS_on() || !mine() || !raton->ready) return;
	int mx = raton->x, my = raton->y; u32 b = raton->buttons;
	if (!pt_on || mx != pt_x || my != pt_y) ptr_move();
	int press = (b & 1) && !(pb & 1);
	if (!(b & 1)) { ide_press = 0; drag = -1; }
	if (drag >= 0 && (b & 1)) {
		int nx = mx - drag_dx, ny = my - drag_dy, w = VS->w[drag].w;
		if (nx < -w + 80) nx = -w + 80; if (nx > (int)P.width - 80) nx = (int)P.width - 80;
		if (ny < 0) ny = 0; if (ny > (int)(P.height - BAR) - (int)TB) ny = (int)(P.height - BAR) - (int)TB;
		if (nx != VS->w[drag].x || ny != VS->w[drag].y) { VS->w[drag].x = nx; VS->w[drag].y = ny; if (K->ticks() - composed_at >= 30) componer(); else VS->sucio = 1; }
	}
	if (press) {
		int i, part; hit(mx, my, &i, &part);
		if (i >= 0 && part == 5) { if (i == slot && !VS->w[i].min) minimise(i); else to_front(i); }
		else if (i >= 0 && i != slot) { to_front(i); if (part == 2) minimise(i); else if (part == 3) VS->w[i].max ^= 1; else if (part == 4) { VS->w[i].cerrar = 1; VS->w[i].parar = 1; } }
		else if (i == slot) {
			if (part == 0) ide_press = 1;
			else if (part == 1 && !VS->w[i].max) { drag = i; drag_dx = mx - VS->w[i].x; drag_dy = my - VS->w[i].y; }
			else if (part == 2) minimise(i);
			else if (part == 3) { VS->w[i].max ^= 1; componer(); }
			else if (part == 4) { VS->w[i].cerrar = 1; VS->w[i].parar = 1; }
		}
	}
	pb = b;
	if (VS->sucio && mine() && K->ticks() - composed_at >= 150) componer();
}
static void h_present(const uint32_t *rgb, int w, int h);
static void win_check(void) {               /* the screen came to this window: all drawn again, old keys out */
	int m = mine();
	if (!m && was_mine) pt_on = 0;            /* the pointer is the new front window's now */
	if (m && !was_mine) { teclas_vaciar(); kh = kt = 0; kb.shift = kb.ctrl = kb.alt = kb.altgr = 0; pb = raton->buttons; ide_press = 0; drag = -1; was_mine = 1; forzar = 1; componer(); }
	was_mine = m;
	if (m) mouse_pump();
}
static void win_end(void) {                 /* this window closes: the front to the next one */
	if (!VS_on()) return;
	u64 f = lock();
	VS->w[slot].viva = 0; VS->w[slot].pic = 0; VS->vivas--; z_del(slot); VS->sucio = 1;
	if (VS->turno == slot) VS->turno = top_visible(slot);
	unlock(f);
	pt_on = 0;
}
/* the first copy: the tasks of the windows */
static char lz_args[QBV_MAX][200];
static void lz_task(void *p) {
	int i = (int)(u64)p;
	K->run("qbasic", lz_args[i]);
	u64 f = lock();
	if (VS->w[i].viva) { VS->w[i].viva = 0; VS->w[i].pic = 0; VS->vivas--; z_del(i); if (VS->turno == i) VS->turno = top_visible(i); VS->sucio = 1; }   /* it ended badly */
	VS->tareas--;
	unlock(f);
}
static int lz_open(const char *args) {
	u64 f = lock(); int i = -1;
	for (int j = 0; j < QBV_MAX; j++) if (!VS->w[j].viva) { i = j; break; }
	if (i >= 0) { struct QbWin *v = &VS->w[i]; v->viva = 1; v->min = v->max = v->cerrar = v->parar = 0; v->pic = 0; v->titulo[0] = 0; VS->vivas++; VS->tareas++; }
	unlock(f);
	if (i < 0) return -2;
	place_new(i);
	char *o = lz_args[i]; const char *w = "sesion "; u32 n = 0;
	while (*w) o[n++] = *w++;
	o[n++] = (char)('0' + i); o[n++] = ' ';
	while (*args && n < 198) o[n++] = *args++;
	o[n] = 0;
	if (K->tarea(lz_task, (void *)(u64)i, 16) < 0) { f = lock(); VS->w[i].viva = 0; VS->vivas--; VS->tareas--; unlock(f); return -2; }
	to_front(i);
	return i;
}
static void set_title(const char *t) {
	if (!VS_on()) return;
	char *d = VS->w[slot].titulo; int n = 0, same = 1;
	while (t[n] && n < 47) { if (d[n] != t[n]) same = 0; n++; }
	if (d[n]) same = 0;
	if (same) return;
	for (int i = 0; i < n; i++) d[i] = t[i];
	d[n] = 0; VS->sucio = 1;
}

/* ---- The picture of this window ---- */
static u8 cambia[1024]; static u64 entera_at;      /* the rows of the picture that changed; the last time all were sent */
static void h_present(const uint32_t *rgb, int w, int h) {
	if (!VS_on()) return;
	int todo = w != ult_w || h != ult_h || h > (int)sizeof cambia || (const u32 *)rgb == ult;
	u64 nb = (u64)w * (u64)h * 4;
	if (nb != ult_bytes) {
		u32 *n = h_alloc(nb); u32 *o = ult; u64 ob = ult_bytes;
		u64 f = lock(); ult = n; ult_bytes = n ? nb : 0; VS->w[slot].pic = 0; unlock(f);
		if (o) h_free(o, ob);
	}
	if (!ult) return;
	int nuevo = todo || VS->w[slot].pic != ult;
	if ((const u32 *)rgb != ult) for (int y = 0; y < h; y++) {
		const u32 *s = rgb + (u64)y * (u32)w; u32 *d = ult + (u64)y * (u32)w, dif = 0;
		for (int x = 0; x < w; x++) { dif |= d[x] ^ s[x]; d[x] = s[x]; }
		if (h <= (int)sizeof cambia) cambia[y] = dif != 0;
		if (dif) nuevo = 1;
	}
	ult_w = w; ult_h = h;
	VS->w[slot].pw = w; VS->w[slot].ph = h; VS->w[slot].pic = ult;
	if (!mine()) { if (nuevo && !VS->w[slot].min) VS->sucio = 1; pump(); return; }   /* behind: only if its picture changed */
	if (VS->w[slot].min) return;
	/* the front window: only its own place, and of it only the rows that changed (2026-12-19); all of them once a
	 * second, in case something else wrote on the screen */
	if (!bb || !xm || VS->sucio) { componer(); pump(); return; }
	int cx, cy, cw, ch; content(slot, &cx, &cy, &cw, &ch);
	if (K->ticks() - entera_at >= 1000) todo = 1;
	if (todo) { entera_at = K->ticks(); blit(bb, slot); }
	int x0 = cx < 0 ? 0 : cx, x1 = cx + cw > (int)P.width ? (int)P.width : cx + cw;
	if (!todo) for (int x = x0; x < x1; x++) xm[x - cx] = (u32)((u64)(x - cx) * (u32)w / (u32)cw);
	for (int y = cy < 0 ? 0 : cy; y < cy + ch && y < (int)P.height; y++) {
		if (!todo) {
			u32 sy = (u32)((u64)(y - cy) * (u32)h / (u32)ch); if (!cambia[sy]) continue;
			const u32 *s = ult + (u64)sy * (u32)w; u32 *o = bb + (u64)y * P.width;
			for (int x = x0; x < x1; x++) o[x] = s[xm[x - cx]];
		}
		if (sc) { const u32 *n = bb + (u64)y * P.width; u32 *o = sc + (u64)y * P.width; for (int x = x0; x < x1; x++) o[x] = n[x]; }
		fila(y, x0, x1);
	}
	pump();
}
static int h_mouse(int *x, int *y, int *w) {
	if (!VS_on() || !mine() || !raton->ready || VS->w[slot].min || !ult_w) return -1;
	int cx, cy, cw, ch; content(slot, &cx, &cy, &cw, &ch);
	if (cw <= 0 || ch <= 0) return -1;
	int rx = raton->x - cx, ry = raton->y - cy;
	int inside = rx >= 0 && ry >= 0 && rx < cw && ry < ch;
	if (rx < 0) rx = 0; if (ry < 0) ry = 0; if (rx >= cw) rx = cw - 1; if (ry >= ch) ry = ch - 1;
	*x = (int)((u64)rx * (u32)ult_w / (u32)cw); *y = (int)((u64)ry * (u32)ult_h / (u32)ch);
	static int wheel; if (inside) wheel = (int)raton->pad; *w = wheel;
	return ide_press ? (int)(raton->buttons & 3) : 0;
}

/* ---- The console runner's output ---- */
static char obuf[256]; static u32 on;
/* "qbasic correr NOMBRE >ARCHIVO": what it writes goes to ARCHIVO, with "[fin, codigo N]" at the end (coder's practice, 2026-12-13) */
static char fname[100], *fout; static u32 fon;
#define FOUT_CAP 65536u
static void fput(const char *t) { while (*t && fon < FOUT_CAP - 1) fout[fon++] = *t++; }
static void oflush(void) { if (on) { obuf[on] = 0; if (fout) fput(obuf); else K->print(obuf); on = 0; } }
static void h_out(const char *s, int n) {
	for (int i = 0; i < n; i++) {
		u8 c = (u8)s[i];
		if (c == '\r') continue;
		if (!c) continue;
		obuf[on++] = (char)c;
		if (c == '\n' || on >= sizeof obuf - 1) oflush();
	}
}

/* ---- Running on our own stack: the interpreter is recursive (GOSUB, SUB, expressions) ---- */
__asm__(".text\n.globl qb_on_stack\n.hidden qb_on_stack\nqb_on_stack:\n"
	"\tpush %rbp\n\tmov %rsp, %rbp\n\tmov %rdx, %rsp\n\tand $-16, %rsp\n\tmov %rdi, %rax\n\tmov %rsi, %rdi\n\tcall *%rax\n"
	"\tmov %rbp, %rsp\n\tpop %rbp\n\tret\n");
void qb_on_stack(void (*fn)(void *), void *arg, void *top);
#define STACK_PAGES 2048     /* 8 MiB */

static struct QbHost host;
static const char *A; static int mode_ver, mode_run, mode_hijo, depth;
static char prog[100], entrada[100]; static u64 limit_s = 30;
static u64 result;
static void say(const char *s) { K->print(s); }
static void cat(char *o, u32 *n, const char *t) { while (*t && *n < 196) o[(*n)++] = *t++; o[*n] = 0; }
static void cat_num(char *o, u32 *n, u64 v) { char t[20]; int m = 0; do { t[m++] = (char)('0' + v % 10); v /= 10; } while (v); while (m && *n < 196) o[(*n)++] = t[--m]; o[*n] = 0; }
static void body(void *unused) {
	(void)unused;
	if (mode_run) {
		uint8_t *src = 0, *in = 0; uint64_t n = 0, inn = 0;
		if (!h_load(prog, &src, &n)) { char f[100]; full_name(f, prog); say("QBASIC: no encuentro "); say(f); say("\n"); result = 1; return; }
		if (entrada[0] && !h_load(entrada, &in, &inn)) { char f[100]; full_name(f, entrada); say("QBASIC: no encuentro "); say(f); say("\n"); h_free(src, n ? n : 1); result = 1; return; }
		host.present = 0; host.tone = 0; host.input = in ? (const char *)in : "";
		deadline = K->ticks() + limit_s * 1000;
		if (fname[0]) { fout = h_alloc(FOUT_CAP); fon = 0; }
		int r = qb_run(&host, (const char *)src, (uint32_t)n);
		oflush();
		if (fout) {
			if (r) { fput("\n["); fput(qb_message); fput("]\n"); }
			char e[40]; u32 k = 0; cat(e, &k, "\n[fin, codigo "); cat_num(e, &k, (u64)r); cat(e, &k, "]\n"); fput(e);
			h_save(fname, (const uint8_t *)fout, fon); h_free(fout, FOUT_CAP); fout = 0;
		} else if (r) { say("\n["); say(qb_message); say("]\n"); }
		deadline = 0;
		h_free(src, n ? n : 1); if (in) h_free(in, inn ? inn : 1);
		/* With >ARCHIVO the code is already in the file ("[fin, codigo N]"): returning it made the kernel write
		 * "El modulo devolvio N" on the console for every failed program of coder's practice (2026-12-14). */
		result = fname[0] ? 0 : (u64)r; return;
	}
	if (mode_ver) {
		uint8_t *src = 0; uint64_t n = 0;
		if (!h_load(prog, &src, &n)) { char f[100]; full_name(f, prog); say("QBASIC: no encuentro "); say(f); say("\n"); result = 1; return; }
		int r = qb_run(&host, (const char *)src, (uint32_t)n);
		h_free(src, n ? n : 1);
		if (mode_hijo && !r) { result = 0; return; }
		/* as QBasic: the program's screen stays until a key (or a click on it), with the message on its last row */
		const char *m = r ? qb_message : "Pulse una tecla para continuar";
		if (ult && ult_h >= 16) {
			const u8 *font = (const u8 *)0xB000; u32 *row = ult + (u64)(ult_h - 16) * (u32)ult_w;
			for (u64 i = 0; i < (u64)16 * (u32)ult_w; i++) row[i] = 0;
			for (int i = 0; m[i] && (i + 1) * 8 <= ult_w; i++)
				for (int y = 0; y < 16; y++) { u8 bits = font[(u8)m[i] * 16 + y]; for (int x = 0; x < 8; x++) if (bits & (0x80 >> x)) row[(u64)y * (u32)ult_w + (u32)(i * 8 + x)] = r ? 0xff5555 : 0xaaaaaa; }
			h_present(ult, ult_w, ult_h);
		}
		while (h_key() >= 0) {}
		for (;;) { int mx, my, mw; if (h_key() >= 0 || (h_mouse(&mx, &my, &mw) > 0 && (raton->buttons & 1))) break; h_idle(); }
		result = (u64)r; return;
	}
	result = (u64)qb_ide(&host, prog[0] ? prog : 0);
}
static int word_is(const char **p, const char *w) { const char *s = *p; while (*w) if (lo((u8)*s++) != *w++) return 0; if (*s && *s != ' ') return 0; while (*s == ' ') s++; *p = s; return 1; }
static void take(const char **p, char *o) { const char *s = *p; u32 n = 0; while (*s && *s != ' ' && n < 90) o[n++] = *s++; o[n] = 0; while (*s == ' ') s++; *p = s; }
static void with_bas(char *nm) {
	u32 n = sl(nm), dot = 0; for (u32 i = 0; i < n; i++) { if (nm[i] == '.') dot = 1; if (nm[i] == '/') dot = 0; }
	if (!dot && n && n < 90) { nm[n] = '.'; nm[n + 1] = 'b'; nm[n + 2] = 'a'; nm[n + 3] = 's'; nm[n + 4] = 0; }
}

static int h_window(int op, const char *arg) {
	if (op == QW_COUNT) return VS_on() ? VS->vivas : 1;
	if (op == QW_INDEX) { if (!VS_on()) return 1; int n = 1; for (int j = 0; j < slot; j++) if (VS->w[j].viva) n++; return n; }
	if (op == QW_NEXT) { win_next(); return 0; }
	if (op == QW_TITLE) { set_title(arg); return 0; }
	char nm[100]; u32 i = 0; while (arg[i] && i < 90) { nm[i] = arg[i]; i++; } nm[i] = 0;
	if (nm[0]) { with_bas(nm); uint8_t *d = 0; uint64_t n = 0; if (!h_load(nm, &d, &n)) return -1; h_free(d, n ? n : 1); }
	char a[200]; u32 n = 0; a[0] = 0;
	if (op == QW_CALL || (op == QW_LAUNCH && !VS_on())) {   /* run it here and wait (in the console runner, LANZAR too) */
		if (depth >= 4 || !nm[0]) return -2;
		if (mode_run) {
			oflush();
			u64 now = K->ticks(), left = deadline > now ? (deadline - now) / 1000 + 1 : 1;
			cat(a, &n, "correr "); cat(a, &n, nm); cat(a, &n, " -t "); cat_num(a, &n, left);
			K->run("qbasic", a);
			return 0;
		}
		cat(a, &n, "sesion "); cat_num(a, &n, (u64)(slot < 0 ? 0 : slot)); cat(a, &n, " hijo "); cat_num(a, &n, (u64)depth + 1); cat(a, &n, " "); cat(a, &n, nm);
		K->run("qbasic", a);
		forzar = 1;
		teclas_vaciar(); kh = kt = 0;       /* our keys again, and our picture (the child had the window) */
		if (VS_on()) { VS->w[slot].pw = ult_w; VS->w[slot].ph = ult_h; VS->w[slot].pic = ult; VS->sucio = 1; }
		return 0;
	}
	if (!VS_on() || !VS->abrir) return -2;
	if (op == QW_LAUNCH) cat(a, &n, "ver ");
	cat(a, &n, nm);
	return VS->abrir(a) >= 0 ? 0 : -2;
}

/* The copy the lamas (or the console) ran: it opens a window, or brings back the minimised ones, and waits
 * until they are all closed or minimised; then the screen it found is put back. The first of these copies stays
 * in memory (keep): the windows' tasks run its code. */
static u64 launcher(const struct Kapi *k, const char *a) {
	struct QbVentanas *v = (struct QbVentanas *)k->find("qbasic.ventanas");
	if (!v || v->magic != QBV_MAGIC) {
		v = k->alloc((sizeof(struct QbVentanas) + 4095) / 4096);
		if (!v) { k->print("QBASIC: sin memoria\n"); return 1; }
		v->magic = QBV_MAGIC; v->version = 2; v->turno = -1; v->abrir = lz_open;
		VS = v; k->publish("qbasic.ventanas", (u64)v); k->publish("qbasic.vivas", (u64)&v->vivas); k->keep();   /* the lamas show it when minimised */
	}
	u64 sp = ((u64)P.width * P.height * 4 + 4095) / 4096;
	u32 *saved = k->alloc(sp);
	if (saved) for (u32 y = 0; y < P.height; y++) for (u32 x = 0; x < P.width; x++) saved[(u64)y * P.width + x] = P.fb[(u64)y * P.stride + x];
	int r = 0;
	if (v->vivas > 0 && !*a) {                  /* QBASIC was minimised: its windows come back */
		int top = -1; for (int j = v->nz - 1; j >= 0; j--) if (v->w[v->z[j]].viva) { top = v->z[j]; break; }
		for (int i = 0; i < QBV_MAX; i++) if (v->w[i].viva) v->w[i].min = 0;
		v->entera++; v->sucio = 1; v->turno = top;
	} else r = v->abrir(a) >= 0 ? 0 : 1;
	while (v->vivas > 0 && v->turno >= 0) k->dormir(30);
	if (saved) { for (u32 y = 0; y < P.height; y++) for (u32 x = 0; x < P.width; x++) P.fb[(u64)y * P.stride + x] = saved[(u64)y * P.width + x]; k->free(saved, sp); }
	teclas_vaciar();
	return (u64)r;
}

u64 mod_main(const struct Kapi *k, const char *args) {
	A = args ? args : ""; while (*A == ' ') A++;
	if (word_is(&A, "sesion")) {
		K = k;
		VS = (struct QbVentanas *)k->find("qbasic.ventanas");
		if (!VS || VS->magic != QBV_MAGIC || *A < '0' || *A > '7') { VS = 0; k->print("QBASIC: sesion sin ventanas\n"); return 1; }
		slot = *A++ - '0'; while (*A == ' ') A++;
		if (word_is(&A, "hijo")) { mode_hijo = 1; depth = *A >= '0' && *A <= '9' ? *A++ - '0' : 1; while (*A == ' ') A++; }
	} else if (!word_is((const char *[]){A}, "correr")) {
		if (!ventana_abrir(k)) return 1;
		if (word_is(&A, "lama")) A = "";
		return launcher(k, A);
	}
	if (mode_hijo) { if (!ventana_abrir(k)) return 1; mode_ver = 1; take(&A, prog); with_bas(prog); }
	else if (word_is(&A, "correr")) {
		K = k; mode_run = 1;
		take(&A, prog);
		while (*A) {
			if (A[0] == '-' && lo((u8)A[1]) == 't' && (A[2] == ' ' || !A[2])) { A += 2; while (*A == ' ') A++; u64 v = 0; while (*A >= '0' && *A <= '9') v = v * 10 + (u64)(*A++ - '0'); while (*A == ' ') A++; if (v) limit_s = v > 3600 ? 3600 : v; }
			else if (A[0] == '>') { A++; take(&A, fname); }
			else take(&A, entrada);
		}
		if (!prog[0]) { k->print("Uso: qbasic correr NOMBRE [ENTRADA] [-t SEGUNDOS] [>SALIDA]\n"); return 1; }
		with_bas(prog);
	} else {
		if (!ventana_abrir(k)) return 1;
		if (word_is(&A, "ver")) { mode_ver = 1; take(&A, prog); with_bas(prog); }
		else { take(&A, prog); if (prog[0]) with_bas(prog); }
		set_title(prog[0] ? prog : "Sin t\xa1tulo");
	}
	host.alloc = h_alloc; host.free = h_free; host.ms = h_ms; host.key = h_key; host.present = h_present; host.tone = h_tone;
	host.load = h_load; host.save = h_save; host.kill = h_kill; host.rename = h_rename; host.files = h_files; host.clock = h_clock;
	host.stop = h_stop; host.idle = h_idle; host.font16 = (const uint8_t *)0xB000; host.mods = h_mods;
	host.window = h_window; if (!mode_run) host.mouse = h_mouse;
	if (mode_run) host.out = h_out;
	u8 *stack = k->alloc(STACK_PAGES);
	if (!stack) { k->print("QBASIC: sin memoria\n"); if (!mode_run && !mode_hijo) win_end(); return 1; }
	if (!mode_run) { teclas_vaciar(); if (raton->ready) pb = raton->buttons; }
	qb_on_stack(body, 0, stack + (u64)STACK_PAGES * 4096);
	sound_stop();
	if (!mode_run) {
		if (mode_hijo) { if (VS->w[slot].pic == ult) VS->w[slot].pic = 0; }
		else win_end();
	}
	if (ult) { h_free(ult, ult_bytes); ult = 0; }
	if (bb) { h_free(bb, (u64)P.width * P.height * 4); bb = 0; }
	if (sc) { h_free(sc, (u64)P.width * P.height * 4); sc = 0; }
	if (xm) { h_free(xm, (u64)P.width * 4 + 4096); xm = 0; }
	k->free(stack, STACK_PAGES);
	return result;
}
