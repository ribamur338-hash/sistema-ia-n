/* Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
 * Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
 * Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
 * Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE. */
/* AGENDA.MOD (2026-12-13): la agenda de Sistema IA Ñ. El programa es trabajo_fuentes/agenda/agenda.h, el mismo que el
 * usuario probó en el Lenovo; aquí está lo de Sistema IA Ñ: la pantalla entera (la de antes vuelve al salir), el ratón,
 * el teclado español (como HOJA), Documentos/agenda.txt en el disco, el reloj y la tarjeta de sonido.
 * Avisos con la agenda cerrada: la primera vez que se abre deja en memoria un vigilante (una tarea) que mira cada
 * 15 s las anotaciones con aviso; cuando toca, suena y pone una franja arriba de la pantalla durante 20 s, y la
 * agenda lo enseña la próxima vez que se abra.
 *   agenda [lama]     la agenda
 *   agenda avisos     estado del vigilante */
#include "../../include/kapi.h"
#include "../../include/ventana.h"
#include "../../include/disco.h"
#include "../../include/numerico.h"
#include "../../include/audio.h"
#include "../../include/fuentes.h"
static u32 bt_lado(void) { return P.width >= 1600 ? 48 : 32; }
#define AG_DERECHA (2 * (int)bt_lado())
#include "../../../agenda/agenda.h"

/* ---- Memoria, reloj, disco ---- */
static void *h_alloc(uint64_t n) { u64 p = (n + 4095) / 4096; return K->alloc(p ? p : 1); }
static void h_free(void *p, uint64_t n) { u64 g = (n + 4095) / 4096; if (p) K->free(p, g ? g : 1); }
static void h_clock(int *y, int *mo, int *d, int *h, int *mi, int *s) {
	u8 t[6] = {1, 1, 26, 0, 0, 0}; K->rtc(t);
	*d = t[0]; *mo = t[1]; *y = 2000 + t[2]; *h = t[3]; *mi = t[4]; *s = t[5];
}
static struct Disco *dsk;
static int disk_open(void) {
	dsk = (struct Disco *)K->find("disco");
	if (!dsk) { K->run("disco", ""); dsk = (struct Disco *)K->find("disco"); }
	return dsk && dsk->magic == DISCO_MAGIC && dsk->abrir();
}
static int h_load(const char *name, char **data, uint64_t *bytes) {
	if (!disk_open()) return 0;
	int ok = 0;
	for (u32 i = 0; i < dsk->total; i++) if (dsk->dir[i].used && same(dsk->dir[i].name, name)) {
		u64 n = dsk->dir[i].bytes, sec = (n + 511) / 512;
		u8 *b = h_alloc(n + 513);
		if (!b) break;
		ok = 1; for (u64 s = 0; s < sec && ok; s += 256) { u32 c = (u32)(sec - s > 256 ? 256 : sec - s); ok = dsk->leer(dsk->dir[i].lba + s, b + s * 512, c); }
		if (ok) { b[n] = 0; *data = (char *)b; *bytes = n; } else h_free(b, n + 513);
		break;
	}
	dsk->cerrar();
	return ok;
}
struct Vigia;
static void vigia_copia(void);
static int h_save(const char *name, const char *data, uint64_t n) {
	if (!disk_open()) return 0;
	u64 cap = (n + 511) / 512 * 512 + 512; u8 *b = h_alloc(cap); int ok = 0;
	if (b) { for (u64 j = 0; j < n; j++) b[j] = (u8)data[j]; ok = dsk->escribir(name, b, n); h_free(b, cap); }
	dsk->cerrar();
	vigia_copia();
	return ok;
}

/* ---- Sonido: un carillón por AUDIO.MOD ---- */
#define RATE 22050
static struct Audio *audio;
static short *carillon; static u32 carillon_n;
static void sonido_prepara(void) {
	if (!audio) { audio = (struct Audio *)K->find("audio"); if (!audio) { K->run("audio", ""); audio = (struct Audio *)K->find("audio"); } }
	if (audio && (audio->magic != AUDIO_MAGIC || !audio->listo)) audio = 0;
	if (!audio || carillon) return;
	static const int notas[3] = {880, 1175, 880};
	u32 per = RATE * 22 / 100; carillon_n = per * 3 + RATE / 2;
	carillon = h_alloc((u64)carillon_n * 2); if (!carillon) return;
	for (u32 k = 0; k < 3; k++) for (u32 i = 0; i < per; i++) {
		double t = (double)i / RATE, env = i < 200 ? i / 200.0 : (double)(per - i) / per;
		carillon[k * per + i] = (short)(9000 * env * m_sin(2 * PI * notas[k] * t));
	}
}
static void sonido_toca(void) {        /* un carillón, si la tarjeta tiene sitio */
	if (!audio || !carillon) return;
	if (audio->en_cola() > 300) return;
	u32 hecho = 0, vueltas = 0;
	while (hecho < carillon_n && vueltas++ < 50) { u32 t = audio->escribir(carillon + hecho, carillon_n - hecho, RATE, 1); hecho += t; if (!t) K->dormir(20); }
}
static int sonar; static u64 sonar_ultimo;
static void h_sound(int on) { sonar = on; if (on) { sonido_prepara(); sonar_ultimo = 0; } else if (audio) audio->vaciar(); }

/* ---- Letra: la de la interfaz o, sin ella, la de la BIOS agrandada ---- */
static struct Glyph82 *gly_bios; static u8 *alpha_bios; static u64 gly_bytes, alpha_bytes;
static int letra_bios(void) {
	static const int alto[5] = {14, 18, 24, 32, 44};
	const u8 *f = (const u8 *)0xB000;
	u64 total = 0; for (int s = 0; s < 5; s++) { int h = alto[s], w = h / 2; total += 256ull * (u64)((w * h + 1) / 2); }
	gly_bytes = sizeof(struct Glyph82) * 5 * 256; alpha_bytes = total;
	gly_bios = h_alloc(gly_bytes); alpha_bios = h_alloc(alpha_bytes);
	if (!gly_bios || !alpha_bios) return 0;
	u32 off = 0;
	for (int s = 0; s < 5; s++) {
		int h = alto[s], w = h / 2;
		for (int c = 0; c < 256; c++) {
			struct Glyph82 *g = &gly_bios[s * 256 + c]; g->offset = off; g->w = (u16)w; g->h = (u16)h; g->advance = (u16)w; g->dx = 0; g->dy = 0;
			for (int j = 0; j < h; j++) for (int i = 0; i < w; i++) {
				int n = j * w + i, sy = j * 16 / h, sx = i * 8 / w;
				u8 a = (f[c * 16 + sy] & (0x80 >> sx)) ? 15 : 0;
				u8 *p = &alpha_bios[off + n / 2]; if (n & 1) *p |= a; else *p |= (u8)(a << 4);
			}
			off += (u32)((w * h + 1) / 2);
		}
	}
	return 1;
}

/* ---- Teclado: bytes PS/2 a letras Unicode (Latin-1) o a las teclas de la agenda ---- */
static struct { int e0, shift, ctrl, alt, altgr, caps, dead, numoff; } kb;
static const char ROW_Q[] = "qwertyuiop", ROW_A[] = "asdfghjkl", ROW_Z[] = "zxcvbnm";
static u32 letter(u8 k) { if (k >= 0x10 && k <= 0x19) return (u8)ROW_Q[k - 0x10]; if (k >= 0x1e && k <= 0x26) return (u8)ROW_A[k - 0x1e]; if (k >= 0x2c && k <= 0x32) return (u8)ROW_Z[k - 0x2c]; return 0; }
static u32 compose(int dead, u32 c) {
	static const char base[] = "aeiouAEIOU";
	static const u8 tab[4][10] = {{0xe1, 0xe9, 0xed, 0xf3, 0xfa, 0xc1, 0xc9, 0xcd, 0xd3, 0xda}, {0xe4, 0xeb, 0xef, 0xf6, 0xfc, 0xc4, 0xcb, 0xcf, 0xd6, 0xdc},
		{0xe0, 0xe8, 0xec, 0xf2, 0xf9, 0xc0, 0xc8, 0xcc, 0xd2, 0xd9}, {0xe2, 0xea, 0xee, 0xf4, 0xfb, 0xc2, 0xca, 0xce, 0xd4, 0xdb}};
	for (int i = 0; i < 10; i++) if ((u8)base[i] == c) return tab[dead - 1][i];
	return 0;
}
static u32 key_char(u8 k) {
	int sh = kb.shift;
	u32 l = letter(k); if (l) { if (kb.altgr) return 0; return (sh ^ kb.caps) ? l - 32 : l; }
	if (kb.altgr) { switch (k) { case 0x02: return '|'; case 0x03: return '@'; case 0x04: return '#'; case 0x05: return '~'; case 0x1a: return '['; case 0x1b: return ']'; case 0x28: return '{'; case 0x2b: return '}'; case 0x29: return '\\'; default: return 0; } }
	static const char digits[] = "1234567890", shifted[] = "!\"\xb7$%&/()=";
	if (k >= 0x02 && k <= 0x0b) return (u8)(sh ? shifted[k - 2] : digits[k - 2]);
	switch (k) {
	case 0x0c: return sh ? '?' : '\''; case 0x0d: return sh ? 0xbf : 0xa1; case 0x1b: return sh ? '*' : '+'; case 0x27: return (sh ^ kb.caps) ? 0xd1 : 0xf1;
	case 0x29: return sh ? 0xaa : 0xba; case 0x2b: return (sh ^ kb.caps) ? 0xc7 : 0xe7; case 0x33: return sh ? ';' : ','; case 0x34: return sh ? ':' : '.';
	case 0x35: return sh ? '_' : '-'; case 0x56: return sh ? '>' : '<'; case 0x39: return ' ';
	}
	return 0;
}
/* Una tecla para la agenda, o 0; -1 = F1 (a Inicio) */
static int tecla(u8 k) {
	if (k == 0xe0) { kb.e0 = 1; return 0; }
	int e0 = kb.e0; kb.e0 = 0;
	if (e0 && (k == 0x2a || k == 0xaa || k == 0x36 || k == 0xb6)) return 0;
	if (k == 0x2a || k == 0x36) { kb.shift = 1; return 0; } if (k == 0xaa || k == 0xb6) { kb.shift = 0; return 0; }
	if (k == 0x1d) { kb.ctrl = 1; return 0; } if (k == 0x9d) { kb.ctrl = 0; return 0; }
	if (k == 0x38) { if (e0) kb.altgr = 1; else kb.alt = 1; return 0; } if (k == 0xb8) { kb.altgr = 0; kb.alt = 0; return 0; }
	if (k >= 0x80) return 0;
	if (k == 0x3a) { kb.caps = !kb.caps; return 0; }
	if (k == 0x45 && !e0 && !kb.ctrl) { kb.numoff = !kb.numoff; return 0; }
	if (!kb.ctrl && !kb.alt) { u8 p = numerico(k, e0, kb.numoff, kb.shift); if (p) { kb.dead = 0; return p; } }
	switch (k) {
	case 0x01: kb.dead = 0; return 27; case 0x1c: return 13; case 0x0e: return 8; case 0x0f: return kb.shift ? K_TAB_ATRAS : 9;
	case 0x3b: return -1;
	case 0x48: return K_ARRIBA; case 0x50: return K_ABAJO; case 0x4b: return K_IZQ; case 0x4d: return K_DER;
	case 0x49: return K_REPAG; case 0x51: return K_AVPAG; case 0x47: return K_INICIO; case 0x4f: return K_FIN; case 0x53: return K_SUPR;
	}
	if (kb.ctrl || kb.alt) return 0;
	if (!kb.altgr && (k == 0x28 || k == 0x1a)) { kb.dead = k == 0x28 ? (kb.shift ? 2 : 1) : (kb.shift ? 4 : 3); return 0; }
	u32 c = key_char(k); if (!c) return 0;
	if (kb.dead) { u32 v = compose(kb.dead, c); int d = kb.dead; kb.dead = 0; if (v) return (int)v; if (c == ' ') { static const u8 solo[5] = {0, 0xb4, 0xa8, '`', '^'}; return solo[d]; } }
	return (int)c;
}

/* ---- Pantalla y puntero ---- */
static u32 *BB;
#define PTR_W 12u
#define PTR_H 19u
static u32 debajo[PTR_W * PTR_H]; static int pt_x, pt_y, pt_on;
static u32 forma(u32 x, u32 y) { if (y < 12) return x > y ? 0 : (x == 0 || x == y || y == 11) ? 1 : 2; if (y < PTR_H && x >= 3 && x <= 6) return (x == 3 || x == 6 || y == PTR_H - 1) ? 1 : 2; return 0; }
static void puntero_quita(void) { if (!pt_on) return; for (u32 j = 0; j < PTR_H; j++) for (u32 i = 0; i < PTR_W; i++) if (forma(i, j)) px_set((u32)pt_x + i, (u32)pt_y + j, debajo[j * PTR_W + i]); pt_on = 0; }
static void puntero_pon(void) {
	if (pt_on || !raton->ready) return;
	for (u32 j = 0; j < PTR_H; j++) for (u32 i = 0; i < PTR_W; i++) { u32 k = forma(i, j); if (k) { debajo[j * PTR_W + i] = px_get((u32)pt_x + i, (u32)pt_y + j); px_set((u32)pt_x + i, (u32)pt_y + j, k == 1 ? 0 : 0xffffff); } }
	pt_on = 1;
}
/* 2026-12-18 (user: "carecen del simbolito de minimizar y algunas la x"): "-" and X, at the top right. */
static void botones_ventana(void) {
	u32 d = bt_lado(), a = d / 3, g = d / 16;
	for (u32 n = 0; n < (ventana_puede() ? 2u : 1u); n++) { u32 x0 = P.width - d * (n + 1);
		for (u32 y = 0; y < d; y++) for (u32 x = 0; x < d; x++) {
			int in = y >= a && y < d - a && x >= a && x < d - a; u32 s = x > y ? x - y : y - x, t = x + y > d - 1 ? x + y - d + 1 : d - 1 - x - y;
			int on = n ? (x >= a && x < d - a && y >= d / 2 - g / 2 - 1 && y <= d / 2 + g / 2) : (in && (s < g || t < g));
			BB[(u64)y * P.width + x0 + x] = on ? 0xffffff : n ? 0x334155 : 0xc42b1c; } }
}
static void mostrar(void) {
	ag_draw(); botones_ventana();
	puntero_quita();
	for (u32 y = 0; y < P.height; y++) { volatile u32 *d = P.fb + (u64)y * P.stride; const u32 *s = BB + (u64)y * P.width; for (u32 x = 0; x < P.width; x++) d[x] = s[x]; }
	puntero_pon();
}

/* ---- El vigilante de los avisos (se queda en memoria) ---- */
#define VIGIA_MAGIC 0x41494756u   /* "VGIA" */
struct Vigia {
	u32 magic, version;
	volatile u32 abierta;          /* la agenda está en pantalla: avisa ella */
	volatile u32 cambio;           /* sube cada vez que la agenda guarda */
	int n; struct Anot an[MAXA];
	char pendiente[TXT]; int pend_min; volatile int hay_pendiente;
	u32 avisos_dados;
};
static struct Vigia *V;
static void vigia_copia(void) {
	if (!V) return;
	int n = NA; for (int i = 0; i < n; i++) V->an[i] = AN[i];
	V->n = n; V->cambio++;
}
static struct { int id, dia; } vdados[256]; static int nvd;
static int v_dado(int id, int dia) { for (int i = 0; i < nvd; i++) if (vdados[i].id == id && vdados[i].dia == dia) return 1; return 0; }
static void v_dar(int id, int dia) { if (nvd == 256) { for (int i = 1; i < 256; i++) vdados[i - 1] = vdados[i]; nvd--; } vdados[nvd].id = id; vdados[nvd].dia = dia; nvd++; }
static void franja(const char *t, int pon, u32 *guarda, u32 gw, u32 gh) {   /* el aviso arriba de cualquier pantalla */
	u32 x0 = (P.width - gw) / 2, y0 = 8;
	if (!pon) { for (u32 y = 0; y < gh; y++) for (u32 x = 0; x < gw; x++) px_set(x0 + x, y0 + y, guarda[y * gw + x]); return; }
	for (u32 y = 0; y < gh; y++) for (u32 x = 0; x < gw; x++) { guarda[y * gw + x] = px_get(x0 + x, y0 + y); px_set(x0 + x, y0 + y, y < 6 ? C_CINTA : x < 2 || x >= gw - 2 || y >= gh - 2 ? C_GRANATE : C_PAPEL); }
	const u8 *f = (const u8 *)0xB000; u32 x = x0 + 20, y = y0 + 22;
	const char *s = t;
	while (*s && x + 16 < x0 + gw - 10) {
		int c = cp437(&s);
		for (u32 j = 0; j < 32; j++) { u8 b = f[c * 16 + j / 2]; for (u32 i = 0; i < 16; i++) if (b & (0x80 >> (i / 2))) px_set(x + i, y + j, C_TINTA); }
		x += 16;
	}
}
static void vigia(void *arg) {
	(void)arg;
	int y, mo, d, h, mi, s; h_clock(&y, &mo, &d, &h, &mi, &s);
	int z = dias_desde_1970(y, mo, d); long long ahora = (long long)z * 1440 + h * 60 + mi;
	for (int dd = 0; dd < 2; dd++) for (int i = 0; i < V->n; i++) {      /* lo ya pasado no suena */
		struct Anot *a = &V->an[i]; if (a->aviso < 0 || !ocurre(a, z + dd)) continue;
		long long t = (long long)(z + dd) * 1440 + (a->min >= 0 ? a->min : 9 * 60) - a->aviso; if (t < ahora) v_dar(a->id, z + dd);
	}
	u32 gw = P.width < 1000 ? P.width - 20 : 980, gh = 70;
	u32 *guarda = h_alloc((u64)gw * gh * 4);
	for (;;) {
		K->dormir(15000);
		if (V->abierta) { nvd = 0; continue; }       /* la agenda abierta avisa ella; al cerrarse se empieza de nuevo */
		h_clock(&y, &mo, &d, &h, &mi, &s);
		z = dias_desde_1970(y, mo, d); ahora = (long long)z * 1440 + h * 60 + mi;
		if (!nvd) for (int dd = 0; dd < 2; dd++) for (int i = 0; i < V->n; i++) {
			struct Anot *a = &V->an[i]; if (a->aviso < 0 || !ocurre(a, z + dd)) continue;
			long long t = (long long)(z + dd) * 1440 + (a->min >= 0 ? a->min : 9 * 60) - a->aviso; if (t < ahora) v_dar(a->id, z + dd);
		}
		for (int dd = 0; dd < 2; dd++) for (int i = 0; i < V->n; i++) {
			struct Anot *a = &V->an[i]; if (a->aviso < 0 || !ocurre(a, z + dd)) continue;
			long long t = (long long)(z + dd) * 1440 + (a->min >= 0 ? a->min : 9 * 60) - a->aviso;
			if (ahora < t || ahora >= t + 3 || v_dado(a->id, z + dd)) continue;
			v_dar(a->id, z + dd); V->avisos_dados++;
			char msg[TXT + 40]; msg[0] = 0; ag_cat(msg, "Agenda: ", sizeof msg);
			if (a->min >= 0) { ag_hora(msg, a->min, sizeof msg); ag_cat(msg, " ", sizeof msg); }
			ag_cat(msg, a->t, sizeof msg);
			ag_cpy(V->pendiente, a->t, TXT); V->pend_min = a->min; V->hay_pendiente = 1;
			sonido_prepara();
			if (guarda) franja(msg, 1, guarda, gw, gh);
			for (int k = 0; k < 4 && !V->abierta; k++) { sonido_toca(); K->dormir(5000); }
			if (guarda && !V->abierta) franja(msg, 0, guarda, gw, gh);
		}
	}
}

u64 mod_main(const struct Kapi *k, const char *args) {
	const char *a = args ? args : ""; while (*a == ' ') a++;
	if (!ventana_abrir(k)) return 1;
	if (!KAPI_HAS(k, tarea_fin)) { k->print("La agenda necesita el nucleo con tareas.\n"); return 1; }
	V = (struct Vigia *)k->find("agenda.vigia");
	if (V && V->magic != VIGIA_MAGIC) V = 0;
	if (word(&a, "avisos")) {
		if (!V) { k->print("Agenda: el vigilante de avisos no esta en marcha (se pone al abrir la agenda).\n"); return 0; }
		k->print("Agenda: vigilante en marcha, "); k->print_dec((u64)V->n); k->print(" anotaciones, "); k->print_dec(V->avisos_dados); k->print(" avisos dados.\n");
		return 0;
	}
	static struct AgHost host;
	const struct Fuentes *F = (const struct Fuentes *)k->find("interfaz.fuentes");
	if (F && F->magic == FUENTES_MAGIC) { host.glyph = F->glyph; host.alpha = F->alpha; }
	else { if (!letra_bios()) { k->print("Agenda: sin memoria\n"); return 1; } host.glyph = gly_bios; host.alpha = alpha_bios; }
	host.alloc = h_alloc; host.free = h_free; host.clock = h_clock; host.load = h_load; host.save = h_save; host.sound = h_sound;
	host.file = "Documentos/agenda.txt";
	u64 bp = ((u64)P.width * P.height * 4 + 4095) / 4096;
	BB = k->alloc(bp); u32 *antes = k->alloc(bp);
	if (!BB || !antes) { k->print("Agenda: sin memoria\n"); if (BB) k->free(BB, bp); if (antes) k->free(antes, bp); return 1; }
	for (u32 y = 0; y < P.height; y++) for (u32 x = 0; x < P.width; x++) antes[(u64)y * P.width + x] = P.fb[(u64)y * P.stride + x];
	ag_init(&host);
	ag_size(BB, (int)P.width, (int)P.height);
	/* el vigilante: la primera vez, en esta copia del módulo, que se queda en memoria */
	if (!V) {
		u64 vp = (sizeof(struct Vigia) + 4095) / 4096;
		V = k->alloc(vp);
		if (V) {
			V->magic = VIGIA_MAGIC; V->version = 1; vigia_copia();
			if (k->tarea(vigia, 0, 16) >= 0) { k->publish("agenda.vigia", (u64)V); k->keep(); }
			else { k->free(V, vp); V = 0; }
		}
	} else vigia_copia();
	if (V) {
		V->abierta = 1;
		if (V->hay_pendiente) { V->hay_pendiente = 0; SUENA.abierto = 1; ag_cpy(SUENA.t, V->pendiente, TXT); SUENA.min = V->pend_min; SUENA.dia = hoy; }
	}
	pt_x = raton->x; pt_y = raton->y;
	u32 botones = raton->buttons, rueda = raton->pad;
	teclas_vaciar();
	mostrar();
	int salir = 0, f1 = 0; u64 ultimo_tick = 0;
	while (!salir) {
		int pinta = 0, r;
		while ((r = tecla_cruda()) >= 0) {
			int t = tecla((u8)r);
			if (t == -1) { salir = f1 = 1; break; }
			if (t) { if (ag_key(t)) { salir = 1; break; } pinta = 1; }
		}
		if (raton->x != pt_x || raton->y != pt_y) { puntero_quita(); pt_x = raton->x; pt_y = raton->y; puntero_pon(); }
		u32 b = raton->buttons;
		if ((b & 1) && !(botones & 1)) {
			u32 d = bt_lado(), in = (u32)pt_y < d;
			if (in && (u32)pt_x >= P.width - d) break;
			if (in && (u32)pt_x >= P.width - 2 * d && ventana_puede()) { if (V) V->abierta = 0; puntero_quita(); ventana_minimizar(); if (V) V->abierta = 1; b = raton->buttons; }
			else ag_click(pt_x, pt_y);
			pinta = 1;
		}
		botones = b;
		if (raton->pad != rueda) { int dlt = (int)(raton->pad - rueda); rueda = raton->pad; ag_rueda(dlt > 0 ? 120 : -120); pinta = 1; }
		u64 ahora = K->ticks();
		if (ahora - ultimo_tick >= 500) { ultimo_tick = ahora; if (ag_tick()) pinta = 1; }
		if (sonar && (!sonar_ultimo || ahora - sonar_ultimo > 2500)) { sonar_ultimo = ahora; sonido_toca(); }
		if (pinta) mostrar();
		K->dormir(10);
	}
	h_sound(0);
	if (V) V->abierta = 0;
	puntero_quita();
	for (u32 y = 0; y < P.height; y++) for (u32 x = 0; x < P.width; x++) P.fb[(u64)y * P.stride + x] = antes[(u64)y * P.width + x];
	teclas_vaciar();
	if (f1) K->publish("lamas.f1", 1);
	k->free(antes, bp); k->free(BB, bp); BB = 0;
	if (!F && gly_bios && !V) { h_free(gly_bios, gly_bytes); h_free(alpha_bios, alpha_bytes); }
	return 0;
}
