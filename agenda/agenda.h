/* Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
 * Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
 * Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
 * Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE. */
/* AGENDA de SYSTEM AI (2026-12-13, usuario: «una agenda con alarmas, santoral, etc. al estilo de las mejores agendas
 * impresas»). El programa entero, sin biblioteca: lo usan igual la versión de Windows (para probar en el Lenovo) y
 * el módulo de SYSTEM AI. Todo lo de fuera llega por struct AgHost; la agenda dibuja en una imagen 0x00RRGGBB.
 * Vistas: día (dos páginas: el día con su santo, luna, sol, festivos y refrán; las horas), semana, mes, año y
 * tareas. Anotaciones con hora, aviso y repetición; los avisos suenan aunque la agenda esté en otra vista. */
#include "astro.h"
#include "santoral.h"
#include "refranes.h"

#ifndef GLYPH82_DEFINED
#define GLYPH82_DEFINED
struct Glyph82 { uint32_t offset; uint16_t w, h, advance; short dx, dy; };
#endif
struct AgHost {
	void *(*alloc)(uint64_t bytes);
	void (*free)(void *p, uint64_t bytes);
	void (*clock)(int *y, int *mo, int *d, int *h, int *mi, int *s);   /* hora local */
	int (*load)(const char *name, char **data, uint64_t *bytes);       /* datos de alloc(bytes + 1) */
	int (*save)(const char *name, const char *data, uint64_t bytes);
	void (*sound)(int on);                     /* el aviso suena (1) o calla (0); el anfitrión lo repite */
	const struct Glyph82 *glyph;               /* [5][256] letras CP437, 14 18 24 32 44 px */
	const uint8_t *alpha;                      /* 4 bits por punto */
	const char *file;                          /* "agenda.txt" o "Documentos/agenda.txt" */
};
/* Teclas especiales (las demás: el carácter Unicode) */
enum { K_ARRIBA = 0x110001, K_ABAJO, K_IZQ, K_DER, K_REPAG, K_AVPAG, K_INICIO, K_FIN, K_SUPR, K_F1, K_TAB_ATRAS };

static const struct AgHost *AH;

/* ---- Datos ---- */
#define MAXA 3000
#define MAXT 400
#define TXT 112
enum { R_NO, R_DIA, R_SEMANA, R_MES, R_ANO };
struct Anot { int id, dia, min, aviso, rep; char t[TXT]; };     /* dia: desde 1970; min -1 todo el día; aviso -1 ninguno */
struct Tarea { int hecha; char t[TXT]; };
static struct Anot AN[MAXA]; static int NA, next_id = 1;
static struct Tarea TA[MAXT]; static int NT;
static char lugar[40] = "Madrid"; static double LAT = 40.4168, LON = -3.7038;

/* ---- Texto ---- */
static int ag_len(const char *s) { int n = 0; while (s[n]) n++; return n; }
static void ag_cpy(char *d, const char *s, int cap) { int i = 0; while (s[i] && i < cap - 1) { d[i] = s[i]; i++; } d[i] = 0; }
static void ag_cat(char *d, const char *s, int cap) { int n = ag_len(d); ag_cpy(d + n, s, cap - n); }
static void ag_num(char *d, int v, int cap) { char t[16]; int k = 0, neg = v < 0; if (neg) v = -v; do { t[k++] = (char)('0' + v % 10); v /= 10; } while (v); if (neg) t[k++] = '-'; char o[16]; int j = 0; while (k) o[j++] = t[--k]; o[j] = 0; ag_cat(d, o, cap); }
static void ag_hora(char *d, int min, int cap) { char t[8]; t[0] = 0; ag_num(t, min / 60, 8); ag_cat(t, ":", 8); if (min % 60 < 10) ag_cat(t, "0", 8); ag_num(t, min % 60, 8); ag_cat(d, t, cap); }
static const char *const MESES[12] = {"enero", "febrero", "marzo", "abril", "mayo", "junio", "julio", "agosto", "septiembre", "octubre", "noviembre", "diciembre"};
static const char *const MESES_M[12] = {"Enero", "Febrero", "Marzo", "Abril", "Mayo", "Junio", "Julio", "Agosto", "Septiembre", "Octubre", "Noviembre", "Diciembre"};
static const char *const DIAS[7] = {"Lunes", "Martes", "Miércoles", "Jueves", "Viernes", "Sábado", "Domingo"};
static const char *const DIAS2[7] = {"L", "M", "X", "J", "V", "S", "D"};
/* UTF-8 a la letra de la fuente (CP437) */
static int cp437(const char **s) {
	const uint8_t *p = (const uint8_t *)*s; uint32_t c = p[0];
	if (c < 0x80) { (*s)++; return (int)c; }
	if ((c & 0xE0) == 0xC0 && p[1]) { c = (c & 31) << 6 | (p[1] & 63); *s += 2; }
	else if ((c & 0xF0) == 0xE0 && p[1] && p[2]) { c = (c & 15) << 12 | (uint32_t)(p[1] & 63) << 6 | (p[2] & 63); *s += 3; }
	else { (*s)++; return '?'; }
	switch (c) {
	case 0xE1: return 0xA0; case 0xE9: return 0x82; case 0xED: return 0xA1; case 0xF3: return 0xA2; case 0xFA: return 0xA3;
	case 0xF1: return 0xA4; case 0xD1: return 0xA5; case 0xFC: return 0x81; case 0xDC: return 0x9A; case 0xBF: return 0xA8; case 0xA1: return 0xAD;
	case 0xC9: return 0x90; case 0xE0: return 0x85; case 0xE8: return 0x8A; case 0xE7: return 0x87; case 0xC7: return 0x80; case 0xE4: return 0x84;
	case 0xF6: return 0x94; case 0xE2: return 0x83; case 0xEA: return 0x88; case 0xEE: return 0x8C; case 0xF4: return 0x93; case 0xFB: return 0x96;
	case 0xEF: return 0x8B; case 0xEB: return 0x89; case 0xF2: return 0x95; case 0xF9: return 0x97; case 0xEC: return 0x8D;
	case 0xC1: return 'A'; case 0xCD: return 'I'; case 0xD3: return 'O'; case 0xDA: return 'U'; case 0xBA: return 'o'; case 0xAA: return 'a';
	case 0xB7: return 0xFA; case 0x2013: case 0x2014: return '-'; case 0x2019: return '\''; case 0x201C: case 0x201D: return '"'; case 0x20AC: return 'E';
	}
	return '?';
}
static void utf8_put(char *b, int *n, int cap, uint32_t c) {
	if (c < 0x80) { if (*n + 1 < cap) b[(*n)++] = (char)c; }
	else if (c < 0x800) { if (*n + 2 < cap) { b[(*n)++] = (char)(0xC0 | c >> 6); b[(*n)++] = (char)(0x80 | (c & 63)); } }
	else if (c < 0x10000) { if (*n + 3 < cap) { b[(*n)++] = (char)(0xE0 | c >> 12); b[(*n)++] = (char)(0x80 | ((c >> 6) & 63)); b[(*n)++] = (char)(0x80 | (c & 63)); } }
	b[*n] = 0;
}
static void utf8_back(char *b, int *n) { if (!*n) return; (*n)--; while (*n && ((uint8_t)b[*n] & 0xC0) == 0x80) (*n)--; b[*n] = 0; }

/* ---- Dibujo ---- */
static uint32_t *PX; static int W, H;
static uint32_t mix(uint32_t a, uint32_t b, uint32_t t) {
	uint32_t r = ((a >> 16 & 255) * (255 - t) + (b >> 16 & 255) * t) / 255, g = ((a >> 8 & 255) * (255 - t) + (b >> 8 & 255) * t) / 255, l = ((a & 255) * (255 - t) + (b & 255) * t) / 255;
	return r << 16 | g << 8 | l;
}
static void punto(int x, int y, uint32_t c, uint32_t a) { if (x >= 0 && y >= 0 && x < W && y < H) PX[y * W + x] = a >= 255 ? c : mix(PX[y * W + x], c, a); }
static void rect(int x0, int y0, int x1, int y1, uint32_t c) {
	if (x0 < 0) x0 = 0; if (y0 < 0) y0 = 0; if (x1 > W) x1 = W; if (y1 > H) y1 = H;
	for (int y = y0; y < y1; y++) for (int x = x0; x < x1; x++) PX[y * W + x] = c;
}
static void rect_a(int x0, int y0, int x1, int y1, uint32_t c, uint32_t a) { for (int y = y0; y < y1; y++) for (int x = x0; x < x1; x++) punto(x, y, c, a); }
static void marco(int x0, int y0, int x1, int y1, uint32_t c) { rect(x0, y0, x1, y0 + 1, c); rect(x0, y1 - 1, x1, y1, c); rect(x0, y0, x0 + 1, y1, c); rect(x1 - 1, y0, x1, y1, c); }
static void disco(int cx, int cy, int r, uint32_t c) { for (int y = -r; y <= r; y++) for (int x = -r; x <= r; x++) { int d = x * x + y * y; if (d <= r * r) punto(cx + x, cy + y, c, d > (r - 1) * (r - 1) ? 140 : 255); } }
static void aro(int cx, int cy, int r, uint32_t c) { for (int y = -r - 1; y <= r + 1; y++) for (int x = -r - 1; x <= r + 1; x++) { int d = x * x + y * y; if (d <= r * r && d >= (r - 2) * (r - 2)) punto(cx + x, cy + y, c, 255); } }
static int alto_letra(int f) { static const int a[5] = {14, 18, 24, 32, 44}; return a[f]; }
/* Texto en tamaño f (0..4), escala s (1, 2); devuelve el ancho. maxw > 0 corta con "...". */
static int texto_ancho(const char *s, int f) { int w = 0; while (*s) { int c = cp437(&s); w += AH->glyph[f * 256 + c].advance; } return w; }
static int texto(int x, int y, const char *s, int f, uint32_t c, int maxw) {
	int x0 = x;
	while (*s) {
		const char *t = s; int ch = cp437(&s);
		const struct Glyph82 *g = &AH->glyph[f * 256 + ch];
		if (maxw > 0 && x - x0 + g->advance > maxw - (*s ? texto_ancho("...", f) : 0) && (*s || x - x0 + g->advance > maxw)) {
			const struct Glyph82 *p = &AH->glyph[f * 256 + '.'];
			for (int k = 0; k < 3; k++) { for (int j = 0; j < p->h; j++) for (int i = 0; i < p->w; i++) { int n = j * p->w + i; uint8_t a = AH->alpha[p->offset + n / 2]; a = (n & 1) ? a & 15 : a >> 4; if (a) punto(x + p->dx + i, y + p->dy + j, c, a * 17u); } x += p->advance; }
			(void)t; break;
		}
		for (int j = 0; j < g->h; j++) for (int i = 0; i < g->w; i++) {
			int n = j * g->w + i; uint8_t a = AH->alpha[g->offset + n / 2]; a = (n & 1) ? a & 15 : a >> 4;
			if (a) punto(x + g->dx + i, y + g->dy + j, c, a * 17u);
		}
		x += g->advance;
	}
	return x - x0;
}
static int texto_grande(int x, int y, const char *s, int f, int esc, uint32_t c) {     /* escalado (el número del día) */
	int x0 = x;
	while (*s) {
		int ch = cp437(&s); const struct Glyph82 *g = &AH->glyph[f * 256 + ch];
		for (int j = 0; j < g->h * esc; j++) for (int i = 0; i < g->w * esc; i++) {
			int n = (j / esc) * g->w + i / esc; uint8_t a = AH->alpha[g->offset + n / 2]; a = (n & 1) ? a & 15 : a >> 4;
			if (a) punto(x + g->dx * esc + i, y + g->dy * esc + j, c, a * 17u);
		}
		x += g->advance * esc;
	}
	return x - x0;
}
/* Texto en varias líneas de ancho w; devuelve las líneas usadas (como mucho maxl). */
static int parrafo(int x, int y, int w, const char *s, int f, uint32_t c, int maxl) {
	int lines = 0, lh = alto_letra(f) + 4;
	while (*s && lines < maxl) {
		const char *p = s, *corte = 0; int ancho = 0;
		while (*p) {
			const char *q = p; int ch = cp437(&q); int a = AH->glyph[f * 256 + ch].advance;
			if (ancho + a > w) break;
			ancho += a; if (*p == ' ') corte = p; p = q;
		}
		if (*p && corte && lines + 1 < maxl) p = corte;
		char buf[256]; int n = (int)(p - s); if (n > 255) n = 255; for (int i = 0; i < n; i++) buf[i] = s[i]; buf[n] = 0;
		texto(x, y + lines * lh, buf, f, c, *p && lines + 1 == maxl ? w : 0);
		lines++; s = p; while (*s == ' ') s++;
	}
	return lines;
}
/* La luna: disco con su parte iluminada (creciente a la derecha). */
static void luna(int cx, int cy, int r, double ilum, int creciente) {
	for (int y = -r; y <= r; y++) {
		int hw2 = r * r - y * y; if (hw2 < 0) continue;
		double hw = m_sqrt((double)hw2), t = hw * (1 - 2 * ilum);
		for (int x = -r; x <= r; x++) {
			int d = x * x + y * y; if (d > r * r) continue;
			int luz = creciente ? x > t : x < -t;
			punto(cx + x, cy + y, luz ? 0xF4EBC8 : 0x3A4250, d > (r - 1) * (r - 1) ? 160 : 255);
		}
	}
	aro(cx, cy, r, 0x8A8F99);
}
static void campana(int x, int y, uint32_t c) {       /* el dibujo del aviso */
	for (int j = 0; j < 9; j++) { int w = j < 2 ? 1 : j < 7 ? 2 + (j - 2) / 2 : 5; rect(x + 5 - w, y + j, x + 6 + w, y + j + 1, c); }
	rect(x + 4, y + 10, x + 7, y + 12, c);
}

/* ---- Colores (papel de agenda) ---- */
enum { C_CUERO = 0x4A2A22, C_CUERO2 = 0x5C352B, C_PAPEL = 0xFBF6E8, C_PAPEL2 = 0xF3ECD9, C_RAYA = 0xD3DCE6, C_MARGEN = 0xE6A3A3,
	C_TINTA = 0x2B2B2B, C_GRANATE = 0x7A1F1F, C_ROJO = 0xC0392B, C_GRIS = 0x7D7A72, C_AZUL = 0x1F4E8C, C_CINTA = 0xA4161A, C_HOY = 0xFFE9A8 };

/* ---- Días especiales y festivos ---- */
static int dia_especial(int z, char *out, int cap) {      /* devuelve 1 si es festivo nacional */
	int y, m, d; fecha_de_dias(z, &y, &m, &d);
	out[0] = 0; int fest = 0;
	#define AD(s) do { if (out[0]) ag_cat(out, "; ", cap); ag_cat(out, s, cap); } while (0)
	int md = m * 100 + d;
	switch (md) {
	case 101: AD("Año Nuevo"); fest = 1; break; case 106: AD("Epifanía del Señor (Reyes)"); fest = 1; break;
	case 214: AD("San Valentín"); break; case 319: AD("Día del Padre"); break; case 501: AD("Fiesta del Trabajo"); fest = 1; break;
	case 815: AD("Asunción de la Virgen"); fest = 1; break; case 1012: AD("Fiesta Nacional de España"); fest = 1; break;
	case 1101: AD("Todos los Santos"); fest = 1; break; case 1206: AD("Día de la Constitución"); fest = 1; break;
	case 1208: AD("Inmaculada Concepción"); fest = 1; break; case 1224: AD("Nochebuena"); break; case 1225: AD("Navidad"); fest = 1; break;
	case 1228: AD("Santos Inocentes"); break; case 1231: AD("Nochevieja"); break; case 1105: break;
	}
	if (m == 5 && dia_semana(z) == 6 && d <= 7) AD("Día de la Madre");
	int p = pascua(y);
	if (z == p - 47) AD("Martes de Carnaval"); if (z == p - 46) AD("Miércoles de Ceniza"); if (z == p - 7) AD("Domingo de Ramos");
	if (z == p - 3) AD("Jueves Santo (festivo en casi todas las comunidades)"); if (z == p - 2) { AD("Viernes Santo"); fest = 1; }
	if (z == p) AD("Domingo de Resurrección"); if (z == p + 1) AD("Lunes de Pascua (festivo en algunas comunidades)");
	if (z == p + 39) AD("Ascensión del Señor"); if (z == p + 49) AD("Pentecostés"); if (z == p + 60) AD("Corpus Christi");
	if (z == ultimo_domingo(y, 3)) AD("Cambio de hora: a las 2 serán las 3");
	if (z == ultimo_domingo(y, 10)) AD("Cambio de hora: a las 3 serán las 2");
	static const char *const EST[4] = {"Empieza la primavera", "Empieza el verano", "Empieza el otoño", "Empieza el invierno"};
	for (int e = 0; e < 4; e++) { int dz, mm; juliano_a_local(estacion(y, e), &dz, &mm); if (dz == z) { char t[64]; t[0] = 0; ag_cat(t, EST[e], 64); ag_cat(t, " (", 64); ag_hora(t, mm, 64); ag_cat(t, ")", 64); AD(t); } }
	#undef AD
	return fest;
}
static int es_festivo(int z) { char t[200]; return dia_especial(z, t, sizeof t); }

/* ---- Anotaciones ---- */
static int ocurre(const struct Anot *a, int z) {
	if (z < a->dia) return 0;
	if (a->rep == R_NO) return z == a->dia;
	if (a->rep == R_DIA) return 1;
	if (a->rep == R_SEMANA) return (z - a->dia) % 7 == 0;
	int y, m, d, y0, m0, d0; fecha_de_dias(z, &y, &m, &d); fecha_de_dias(a->dia, &y0, &m0, &d0);
	if (a->rep == R_MES) return d == d0 || (d0 > dias_mes(y, m) && d == dias_mes(y, m));
	return m == m0 && d == d0;
}
/* Las del día z por hora (las de todo el día primero); índices en idx, devuelve cuántas. */
static int del_dia(int z, int *idx, int cap) {
	int n = 0;
	for (int i = 0; i < NA && n < cap; i++) if (ocurre(&AN[i], z)) idx[n++] = i;
	for (int i = 1; i < n; i++) { int v = idx[i], j = i; while (j > 0 && AN[idx[j - 1]].min > AN[v].min) { idx[j] = idx[j - 1]; j--; } idx[j] = v; }
	return n;
}

/* ---- Guardar y leer: agenda.txt, una línea por cosa, campos separados por tabuladores ---- */
static void guardar(void) {
	uint64_t cap = (uint64_t)(NA + NT + 4) * (TXT + 64);
	char *b = AH->alloc(cap); if (!b) return;
	uint64_t n = 0;
	#define PUT(s) do { const char *q_ = (s); while (*q_ && n < cap - 2) b[n++] = *q_++; } while (0)
	char t[64]; static const char REP[] = "NDSMA";
	t[0] = 0; ag_cat(t, "L\t", 64); PUT(t); PUT(lugar); PUT("\t");
	{ char c[48]; c[0] = 0; int la = (int)(LAT * 10000 + (LAT < 0 ? -0.5 : 0.5)), lo = (int)(LON * 10000 + (LON < 0 ? -0.5 : 0.5)); ag_num(c, la, 48); ag_cat(c, "\t", 48); ag_num(c, lo, 48); PUT(c); }
	PUT("\n");
	for (int i = 0; i < NA; i++) {
		struct Anot *a = &AN[i]; int y, m, d; fecha_de_dias(a->dia, &y, &m, &d);
		t[0] = 0; ag_cat(t, "A\t", 64); ag_num(t, y, 64); ag_cat(t, "-", 64); if (m < 10) ag_cat(t, "0", 64); ag_num(t, m, 64); ag_cat(t, "-", 64); if (d < 10) ag_cat(t, "0", 64); ag_num(t, d, 64);
		ag_cat(t, "\t", 64); ag_num(t, a->min, 64); ag_cat(t, "\t", 64); ag_num(t, a->aviso, 64); ag_cat(t, "\t", 64);
		char r[2] = {REP[a->rep], 0}; ag_cat(t, r, 64); ag_cat(t, "\t", 64); PUT(t); PUT(a->t); PUT("\n");
	}
	for (int i = 0; i < NT; i++) { PUT(TA[i].hecha ? "T\t1\t" : "T\t0\t"); PUT(TA[i].t); PUT("\n"); }
	#undef PUT
	AH->save(AH->file, b, n);
	AH->free(b, cap);
}
static int leer_num(const char **p) { int neg = 0, v = 0; if (**p == '-') { neg = 1; (*p)++; } while (**p >= '0' && **p <= '9') v = v * 10 + (*(*p)++ - '0'); return neg ? -v : v; }
static void leer(void) {
	char *b; uint64_t n;
	NA = NT = 0;
	if (!AH->load(AH->file, &b, &n)) return;
	uint64_t i = 0;
	while (i < n) {
		uint64_t e = i; while (e < n && b[e] != '\n') e++;
		char line[512]; int k = 0; for (uint64_t j = i; j < e && k < 511; j++) if (b[j] != '\r') line[k++] = b[j]; line[k] = 0;
		i = e + 1;
		const char *p = line;
		if (p[0] == 'A' && p[1] == '\t' && NA < MAXA) {
			p += 2; int y = leer_num(&p); p++; int m = leer_num(&p); p++; int d = leer_num(&p); if (*p != '\t') continue; p++;
			struct Anot *a = &AN[NA]; a->dia = dias_desde_1970(y, m, d);
			a->min = leer_num(&p); if (*p++ != '\t') continue; a->aviso = leer_num(&p); if (*p++ != '\t') continue;
			a->rep = *p == 'D' ? R_DIA : *p == 'S' ? R_SEMANA : *p == 'M' ? R_MES : *p == 'A' ? R_ANO : R_NO; p++; if (*p++ != '\t') continue;
			ag_cpy(a->t, p, TXT); a->id = next_id++; NA++;
		} else if (p[0] == 'T' && p[1] == '\t' && NT < MAXT) {
			TA[NT].hecha = p[2] == '1'; if (p[3] != '\t') continue; ag_cpy(TA[NT].t, p + 4, TXT); NT++;
		} else if (p[0] == 'L' && p[1] == '\t') {
			p += 2; int k2 = 0; char nm[40]; while (*p && *p != '\t' && k2 < 39) nm[k2++] = *p++; nm[k2] = 0; if (*p++ != '\t') continue;
			int la = leer_num(&p); if (*p++ != '\t') continue; int lo = leer_num(&p);
			ag_cpy(lugar, nm, 40); LAT = la / 10000.0; LON = lo / 10000.0;
		}
	}
	AH->free(b, n + 513);        /* load gives alloc(n + 513): whole sectors and the 0 at the end */
}

/* ---- Estado de la pantalla ---- */
enum { V_DIA, V_SEMANA, V_MES, V_ANO, V_TAREAS };
static int vista = V_DIA, sel;                 /* sel: el día elegido */
static int hoy, ahora_min;                    /* el día y el minuto de ahora */
/* El cuadro de una anotación */
static struct { int abierto, nuevo, idx, campo; char t[TXT]; int tn; char hora[6]; int hn; int aviso, rep, dia; } DLG;
static const int AVISOS[7] = {-1, 0, 5, 15, 30, 60, 1440};
static const char *const AVISOS_T[7] = {"Sin aviso", "A la hora", "5 min antes", "15 min antes", "30 min antes", "1 hora antes", "1 día antes"};
static const char *const REP_T[5] = {"No se repite", "Cada día", "Cada semana", "Cada mes", "Cada año"};
/* La tarea que se escribe */
static char nueva_t[TXT]; static int nueva_n;
/* Avisos que suenan */
static struct { int abierto, idx, dia; char t[TXT]; int min; } SUENA;
static struct { int id, dia; } dados[256]; static int ndados;
static struct { int activo; long long cuando; char t[TXT]; int min, dia; } pospuesto[16];

/* Zonas donde se puede pulsar */
enum { Z_ANT = 1, Z_SIG, Z_HOY, Z_VISTA, Z_DIA, Z_NUEVA, Z_EDITA, Z_TAREA, Z_TAREA_BORRA, Z_CAMPO, Z_AVISO, Z_REP, Z_GUARDAR, Z_BORRAR, Z_CANCELAR, Z_OK, Z_POSPONER, Z_FONDO_DLG };
static struct { int x0, y0, x1, y1, que, arg; } ZN[600]; static int NZ;
static void zona(int x0, int y0, int x1, int y1, int que, int arg) { if (NZ < 600) { ZN[NZ].x0 = x0; ZN[NZ].y0 = y0; ZN[NZ].x1 = x1; ZN[NZ].y1 = y1; ZN[NZ].que = que; ZN[NZ].arg = arg; NZ++; } }

/* ---- El libro: dos páginas ---- */
static int BX0, BY0, BX1, BY1, MID;
static int letra(void) { return H >= 1000 ? 2 : H >= 700 ? 1 : 0; }     /* tamaño de letra normal */
static void libro(void) {
	rect(0, 0, W, H, C_CUERO);
	for (int y = 0; y < H; y += 3) rect_a(0, y, W, y + 1, 0x000000, 18);          /* grano del cuero */
	int top = 54;
	BX0 = 18; BY0 = top; BX1 = W - 18; BY1 = H - 16; MID = (BX0 + BX1) / 2;
	rect(BX0 + 4, BY0 + 6, BX1 + 4, BY1 + 6, 0x2A1712);                               /* sombra */
	for (int k = 3; k >= 1; k--) marco(BX0 - k, BY0 - k, BX1 + k, BY1 + k, mix(C_PAPEL2, 0x000000, 40 * k)); /* cantos de las hojas */
	rect(BX0, BY0, BX1, BY1, C_PAPEL);
	for (int x = MID - 26; x < MID + 26; x++) {                                       /* el lomo: sombra hacia el centro */
		int d = x < MID ? MID - x : x - MID; uint32_t a = (uint32_t)(26 - d) * 4;
		rect_a(x, BY0, x + 1, BY1, 0x5A4A30, a);
	}
}
static void cinta(void) { int x = BX1 - 40; rect(x, BY0 - 6, x + 14, BY0 + 34, C_CINTA); for (int i = 0; i < 7; i++) rect(x + i, BY0 + 34 + i, x + 14 - i, BY0 + 35 + i, C_CINTA); }
static void rayas(int x0, int y0, int x1, int y1, int paso) { for (int y = y0; y < y1; y += paso) rect(x0, y, x1, y + 1, C_RAYA); }

/* ---- La barra de arriba ---- */
#ifndef AG_DERECHA   /* sitio libre a la derecha, para los botones de la ventana (en SYSTEM AI) */
#define AG_DERECHA 0
#endif
static void boton(int x, int y, int w, int h, const char *t, int activo, int que, int arg) {
	rect(x, y, x + w, y + h, activo ? C_PAPEL : C_CUERO2);
	marco(x, y, x + w, y + h, activo ? C_PAPEL2 : 0x7A4A3C);
	int f = 1, tw = texto_ancho(t, f);
	texto(x + (w - tw) / 2, y + (h - 18) / 2, t, f, activo ? C_GRANATE : 0xF2E6D8, 0);
	zona(x, y, x + w, y + h, que, arg);
}
static void barra(void) {
	int y = 10, h = 34;
	boton(18, y, 40, h, "<", 0, Z_ANT, 0); boton(62, y, 64, h, "Hoy", 0, Z_HOY, 0); boton(130, y, 40, h, ">", 0, Z_SIG, 0);
	int yy, m, d; fecha_de_dias(sel, &yy, &m, &d); char t[80]; t[0] = 0;
	if (vista == V_DIA) { ag_cat(t, DIAS[dia_semana(sel)], 80); ag_cat(t, ", ", 80); ag_num(t, d, 80); ag_cat(t, " de ", 80); ag_cat(t, MESES[m - 1], 80); ag_cat(t, " de ", 80); ag_num(t, yy, 80); }
	else if (vista == V_SEMANA) { ag_cat(t, "Semana ", 80); ag_num(t, semana_iso(sel), 80); ag_cat(t, " de ", 80); int lun = sel - dia_semana(sel), y2, m2, d2; fecha_de_dias(lun + 3, &y2, &m2, &d2); ag_num(t, y2, 80); }
	else if (vista == V_MES) { ag_cat(t, MESES_M[m - 1], 80); ag_cat(t, " de ", 80); ag_num(t, yy, 80); }
	else if (vista == V_ANO) { ag_cat(t, "Año ", 80); ag_num(t, yy, 80); }
	else ag_cat(t, "Tareas", 80);
	texto(184, y + 6, t, 2, 0xF7EAD3, W / 2 - 200);
	static const char *const V[5] = {"Día", "Semana", "Mes", "Año", "Tareas"};
	int bw = 92, x = W - 18 - AG_DERECHA - 5 * (bw + 4);
	for (int i = 0; i < 5; i++) boton(x + i * (bw + 4), y, bw, h, V[i], vista == i, Z_VISTA, i);
}

/* ---- Calendario pequeño (día y año) ---- */
static void mini_mes(int x, int y, int w, int yy, int m, int titulo) {
	int cw = w / 7, f = 0, lh = 20;
	if (titulo) { texto(x, y, MESES_M[m - 1], 1, C_GRANATE, 0); y += 26; }
	for (int i = 0; i < 7; i++) texto(x + i * cw + (cw - texto_ancho(DIAS2[i], f)) / 2, y, DIAS2[i], f, i == 6 ? C_ROJO : C_GRIS, 0);
	y += lh;
	int z1 = dias_desde_1970(yy, m, 1), col = dia_semana(z1), n = dias_mes(yy, m), fila = 0;
	for (int d = 1; d <= n; d++) {
		int z = z1 + d - 1; char t[4]; t[0] = 0; ag_num(t, d, 4);
		int cx = x + col * cw, cy = y + fila * lh;
		if (z == sel && vista == V_DIA) rect(cx + 1, cy - 2, cx + cw - 1, cy + lh - 3, C_RAYA);
		if (z == hoy) aro(cx + cw / 2, cy + 7, 9, C_ROJO);
		uint32_t c = col == 6 || es_festivo(z) ? C_ROJO : C_TINTA;
		texto(cx + (cw - texto_ancho(t, f)) / 2, cy, t, f, c, 0);
		zona(cx, cy - 2, cx + cw, cy + lh - 2, Z_DIA, z);
		if (++col == 7) { col = 0; fila++; }
	}
}

/* ---- Vista del día ---- */
static void vista_dia(void) {
	int y, m, d; fecha_de_dias(sel, &y, &m, &d);
	int f = letra(), lh = alto_letra(f) + 8;
	int px = BX0 + 34, pw = MID - 30 - px, top = BY0 + 22;
	/* página izquierda: el día */
	char t[300]; t[0] = 0; ag_num(t, d, 8);
	char esp[300]; int fest = dia_especial(sel, esp, sizeof esp);
	uint32_t rojo = dia_semana(sel) == 6 || fest ? C_ROJO : C_GRANATE;
	int nw = texto_grande(px, top, t, 4, 2, rojo);
	texto(px + nw + 18, top + 8, DIAS[dia_semana(sel)], 3, rojo, 0);
	t[0] = 0; ag_cat(t, MESES_M[m - 1], 300); ag_cat(t, " de ", 300); ag_num(t, y, 300);
	texto(px + nw + 18, top + 50, t, 2, C_TINTA, 0);
	int yy = top + 104;
	t[0] = 0; ag_cat(t, "Día ", 300); ag_num(t, dia_del_ano(y, m, d), 300); ag_cat(t, " del año, quedan ", 300); ag_num(t, (bisiesto(y) ? 366 : 365) - dia_del_ano(y, m, d), 300);
	ag_cat(t, ", semana ", 300); ag_num(t, semana_iso(sel), 300);
	texto(px, yy, t, f > 0 ? f - 1 : 0, C_GRIS, pw); yy += lh;
	rect(px, yy, px + pw, yy + 2, C_GRANATE); yy += 12;
	texto(px, yy, "Santoral", f, C_GRANATE, 0); yy += lh;
	const char *santo = SANTORAL[m - 1][d - 1];
	yy += parrafo(px, yy, pw, santo && *santo ? santo : "—", f, C_TINTA, 3) * (alto_letra(f) + 4) + 10;
	if (esp[0]) { yy += parrafo(px, yy, pw, esp, f, fest ? C_ROJO : C_AZUL, 3) * (alto_letra(f) + 4) + 10; }
	/* luna */
	double ilum; double edad = edad_luna(sel, &ilum); int mfase, q = fase_del_dia(sel, &mfase);
	int r = 22; luna(px + r, yy + r, r, ilum, edad < 29.530588861 / 2);
	static const char *const FASES[4] = {"Luna nueva", "Cuarto creciente", "Luna llena", "Cuarto menguante"};
	t[0] = 0;
	if (q >= 0) { ag_cat(t, FASES[q], 300); ag_cat(t, " a las ", 300); ag_hora(t, mfase, 300); }
	else { ag_cat(t, edad < 29.530588861 / 2 ? "Luna creciente, " : "Luna menguante, ", 300); ag_num(t, (int)(ilum * 100 + 0.5), 300); ag_cat(t, " % iluminada", 300); }
	texto(px + 2 * r + 14, yy + r - 10, t, f, C_TINTA, pw - 2 * r - 14);
	yy += 2 * r + 14;
	/* sol */
	int sa, po; sol(sel, LAT, LON, &sa, &po);
	t[0] = 0;
	if (sa >= 0) { ag_cat(t, "Sol: sale a las ", 300); ag_hora(t, sa, 300); ag_cat(t, ", se pone a las ", 300); ag_hora(t, po, 300);
	}
	aro(px + r, yy + 10, 8, 0xE0A020);
	disco(px + r, yy + 10, 6, 0xF2B632);
	texto(px + 2 * r + 14, yy, t, f, C_TINTA, pw - 2 * r - 14); yy += lh - 4;
	t[0] = 0; if (sa >= 0) { int luz = po - sa; ag_num(t, luz / 60, 300); ag_cat(t, " h ", 300); ag_num(t, luz % 60, 300); ag_cat(t, " min de luz en ", 300); ag_cat(t, lugar, 300); }
	texto(px + 2 * r + 14, yy, t, f > 0 ? f - 1 : 0, C_GRIS, pw - 2 * r - 14); yy += lh + 6;
	/* el calendario del mes y el refrán, abajo */
	int mw = pw < 280 ? pw : 280, my = BY1 - 26 - 7 * 20 - 40;
	/* próximos días: lo anotado y las fechas señaladas de las dos semanas siguientes */
	if (my - yy > 70) {
		rect(px, yy, px + pw, yy + 1, C_RAYA); yy += 8;
		texto(px, yy, "Próximos días", f, C_GRANATE, 0); yy += lh;
		int fs = f > 0 ? f - 1 : 0, l2 = alto_letra(fs) + 6;
		for (int z = sel + 1; z <= sel + 21 && yy + l2 < my - 8; z++) {
			int y2, m2, d2; fecha_de_dias(z, &y2, &m2, &d2);
			char cab[40]; cab[0] = 0; static const char *const D3[7] = {"Lun", "Mar", "Mié", "Jue", "Vie", "Sáb", "Dom"}; ag_cat(cab, D3[dia_semana(z)], 40); ag_cat(cab, " ", 40); ag_num(cab, d2, 40); ag_cat(cab, ":", 40);
			char e2[300]; int fe = dia_especial(z, e2, sizeof e2);
			int ix[16], k = del_dia(z, ix, 16);
			if (!k && !fe && !e2[0]) continue;
			int cw2 = texto_ancho("Mié 30: ", fs);
			texto(px, yy, cab, fs, dia_semana(z) == 6 || fe ? C_ROJO : C_GRIS, 0);
			if (e2[0]) { texto(px + cw2, yy, e2, fs, fe ? C_ROJO : C_AZUL, pw - cw2); yy += l2; }
			for (int j = 0; j < k && yy + l2 < my - 8; j++) {
				char s2[TXT + 16]; s2[0] = 0; struct Anot *a2 = &AN[ix[j]];
				if (a2->min >= 0) { ag_hora(s2, a2->min, TXT + 16); ag_cat(s2, " ", TXT + 16); }
				ag_cat(s2, a2->t, TXT + 16); texto(px + cw2, yy, s2, fs, C_TINTA, pw - cw2); yy += l2;
			}
		}
	}
	if (my > yy) mini_mes(px, my, mw, y, m, 0);
	const char *ref = REFRANES[(dia_del_ano(y, m, d) * 7) % NREFRANES];
	int rx = px + mw + 24; if (rx + 120 < MID - 30) parrafo(rx, my + 30, MID - 30 - rx, ref, f > 0 ? f - 1 : 0, C_GRIS, 5);
	/* página derecha: las horas */
	int rx0 = MID + 30, rx1 = BX1 - 28, ty = BY0 + 22;
	texto(rx0, ty, "Anotaciones", 2, C_GRANATE, 0);
	texto(rx1 - 50 - texto_ancho("Intro o clic: nueva", 0), ty + 8, "Intro o clic: nueva", 0, C_GRIS, 0);
	ty += 44;
	int idx[64], n = del_dia(sel, idx, 64);
	int filas = 17, hy0 = ty, fh = (BY1 - 20 - hy0) / filas;     /* todo el día + 7..22 */
	rect(rx0 + 64, hy0, rx0 + 65, hy0 + filas * fh, C_MARGEN);
	for (int i = 0; i < filas; i++) {
		int yl = hy0 + i * fh; rect(rx0, yl + fh - 1, rx1, yl + fh, C_RAYA);
		char h[24]; h[0] = 0; int hora = i == 0 ? -1 : 6 + i;
		if (i == 0) ag_cat(h, "Día", 24); else ag_num(h, hora, 24);
		int ahora = sel == hoy && hora == ahora_min / 60;
		if (ahora) rect_a(rx0, yl, rx1, yl + fh - 1, C_HOY, 160);
		texto(rx0 + 4, yl + (fh - alto_letra(f)) / 2, h, f, i == 0 ? C_GRANATE : C_GRIS, 0);
		zona(rx0, yl, rx1, yl + fh, Z_NUEVA, hora);
		/* las anotaciones de esa hora */
		int x = rx0 + 74;
		for (int k = 0; k < n; k++) {
			struct Anot *a = &AN[idx[k]]; int ah = a->min < 0 ? -1 : a->min / 60;
			int fila_de = a->min < 0 || ah < 7 || ah > 22 ? 0 : ah - 6;    /* las de fuera de 7 a 22, arriba con su hora */
			if (fila_de != i) continue;
			char s[TXT + 16]; s[0] = 0;
			if (a->min >= 0 && (a->min % 60 || i == 0)) { ag_hora(s, a->min, TXT + 16); ag_cat(s, " ", TXT + 16); }
			ag_cat(s, a->t, TXT + 16);
			int x0 = x;
			if (a->aviso >= 0) { campana(x, yl + (fh - 12) / 2, C_GRANATE); x += 16; }
			if (a->rep != R_NO) { texto(x, yl + (fh - alto_letra(0)) / 2, "~", 1, C_GRIS, 0); x += 12; }
			int w = texto(x, yl + (fh - alto_letra(f)) / 2, s, f, C_AZUL, rx1 - x - 4);
			zona(x0, yl, x + w + 4, yl + fh, Z_EDITA, idx[k]);
			x += w + 16; if (x > rx1 - 40) break;
		}
	}
	cinta();
}

/* ---- Vista de la semana: lunes a miércoles a la izquierda, jueves a domingo a la derecha ---- */
static void caja_dia(int z, int x0, int y0, int x1, int y1) {
	int y, m, d; fecha_de_dias(z, &y, &m, &d); int f = letra() > 0 ? letra() - 1 : 0;
	char esp[300]; int fest = dia_especial(z, esp, sizeof esp); uint32_t c = dia_semana(z) == 6 || fest ? C_ROJO : C_GRANATE;
	if (z == hoy) rect_a(x0, y0, x1, y1, C_HOY, 120);
	char t[40]; t[0] = 0; ag_num(t, d, 40);
	int w = texto(x0 + 6, y0 + 4, t, 3, c, 0);
	texto(x0 + w + 14, y0 + 6, DIAS[dia_semana(z)], 1, c, 0);
	int sw = texto_ancho(DIAS[dia_semana(z)], 1);
	const char *s = SANTORAL[m - 1][d - 1];
	texto(x0 + w + 14, y0 + 28, s, 0, C_GRIS, x1 - x0 - w - 20);
	(void)sw;
	int yy = y0 + 50;
	if (esp[0]) { texto(x0 + 6, yy, esp, 0, fest ? C_ROJO : C_AZUL, x1 - x0 - 12); yy += 20; }
	int mfase, q = fase_del_dia(z, &mfase);
	if (q >= 0) { double il; edad_luna(z, &il); luna(x1 - 16, y0 + 16, 9, q == 0 ? 0 : q == 2 ? 1 : 0.5, q == 1); }
	int idx[32], n = del_dia(z, idx, 32), lh = alto_letra(f) + 6;
	rayas(x0 + 4, yy + lh - 2, x1 - 4, y1 - 2, lh);
	for (int k = 0; k < n && yy + lh < y1; k++) {
		struct Anot *a = &AN[idx[k]]; char s2[TXT + 16]; s2[0] = 0;
		if (a->min >= 0) { ag_hora(s2, a->min, TXT + 16); ag_cat(s2, " ", TXT + 16); }
		ag_cat(s2, a->t, TXT + 16);
		int x = x0 + 8; if (a->aviso >= 0) { campana(x, yy + 2, C_GRANATE); x += 16; }
		texto(x, yy, s2, f, C_AZUL, x1 - x - 6); yy += lh;
	}
	zona(x0, y0, x1, y1, Z_DIA, z);
}
static void vista_semana(void) {
	int lun = sel - dia_semana(sel);
	int lx0 = BX0 + 24, lx1 = MID - 24, rx0 = MID + 24, rx1 = BX1 - 24, y0 = BY0 + 16, y1 = BY1 - 14;
	int h = (y1 - y0) / 3, mitad = (rx0 + rx1) / 2;
	for (int i = 0; i < 3; i++) {                     /* lunes, martes, miércoles */
		caja_dia(lun + i, lx0, y0 + i * h, lx1, y0 + (i + 1) * h - 6);
		if (i < 2) rect(lx0, y0 + (i + 1) * h - 4, lx1, y0 + (i + 1) * h - 2, C_GRANATE);
	}
	for (int i = 0; i < 2; i++) {                     /* jueves, viernes */
		caja_dia(lun + 3 + i, rx0, y0 + i * h, rx1, y0 + (i + 1) * h - 6);
		rect(rx0, y0 + (i + 1) * h - 4, rx1, y0 + (i + 1) * h - 2, C_GRANATE);
	}
	caja_dia(lun + 5, rx0, y0 + 2 * h, mitad - 4, y1);    /* sábado y domingo, juntos */
	caja_dia(lun + 6, mitad + 4, y0 + 2 * h, rx1, y1);
	rect(mitad, y0 + 2 * h, mitad + 1, y1, C_GRANATE);
	cinta();
}

/* ---- Vista del mes ---- */
static void vista_mes(void) {
	int y, m, d; fecha_de_dias(sel, &y, &m, &d);
	int x0 = BX0 + 20, x1 = BX1 - 20, y0 = BY0 + 14;
	texto(x0 + 4, y0, MESES_M[m - 1], 3, C_GRANATE, 0);
	const char *ref = REFRANES_MES[m - 1][y % 3];
	texto(x0 + texto_ancho(MESES_M[m - 1], 3) + 30, y0 + 12, ref, 1, C_GRIS, x1 - x0 - 300);
	y0 += 46;
	int cw = (x1 - x0) / 7; for (int i = 0; i < 7; i++) texto(x0 + i * cw + 8, y0, DIAS[i], 1, i == 6 ? C_ROJO : C_GRANATE, cw - 10);
	y0 += 28;
	int z1 = dias_desde_1970(y, m, 1), col = dia_semana(z1), n = dias_mes(y, m), filas = (col + n + 6) / 7, ch = (BY1 - 14 - y0) / filas;
	for (int r = 0; r <= filas; r++) rect(x0, y0 + r * ch, x1, y0 + r * ch + 1, C_RAYA);
	for (int c = 0; c <= 7; c++) rect(x0 + c * cw, y0, x0 + c * cw + 1, y0 + filas * ch, C_RAYA);
	int fila = 0;
	for (int dd = 1; dd <= n; dd++) {
		int z = z1 + dd - 1, cx = x0 + col * cw, cy = y0 + fila * ch;
		char esp[300]; int fest = dia_especial(z, esp, sizeof esp);
		if (z == hoy) rect_a(cx + 1, cy + 1, cx + cw, cy + ch, C_HOY, 150);
		if (z == sel) marco(cx + 1, cy + 1, cx + cw, cy + ch, C_GRANATE);
		char t[4]; t[0] = 0; ag_num(t, dd, 4);
		texto(cx + 6, cy + 4, t, 2, col == 6 || fest ? C_ROJO : C_TINTA, 0);
		int mf, q = fase_del_dia(z, &mf); if (q >= 0) luna(cx + cw - 14, cy + 14, 8, q == 0 ? 0 : q == 2 ? 1 : 0.5, q == 1);
		int yy = cy + 32;
		if (esp[0] && yy + 16 < cy + ch) { texto(cx + 6, yy, esp, 0, fest ? C_ROJO : C_AZUL, cw - 10); yy += 17; }
		int idx[16], k = del_dia(z, idx, 16);
		for (int j = 0; j < k && yy + 16 < cy + ch; j++) {
			struct Anot *a = &AN[idx[j]]; char s[TXT + 16]; s[0] = 0;
			if (a->min >= 0) { ag_hora(s, a->min, TXT + 16); ag_cat(s, " ", TXT + 16); }
			ag_cat(s, a->t, TXT + 16); texto(cx + 6, yy, s, 0, C_AZUL, cw - 10); yy += 17;
		}
		zona(cx, cy, cx + cw, cy + ch, Z_DIA, z);
		if (++col == 7) { col = 0; fila++; }
	}
	cinta();
}

/* ---- Vista del año ---- */
static void vista_ano(void) {
	int y, m, d; fecha_de_dias(sel, &y, &m, &d);
	int x0 = BX0 + 30, y0 = BY0 + 16, cols = 6, rows = 2;
	int cw = (BX1 - 30 - x0) / cols, rh = (BY1 - 10 - y0) / rows;
	for (int i = 0; i < 12; i++) {
		int c = i % cols, r = i / cols; int x = x0 + c * cw + (c >= 3 ? 20 : 0), w = cw - 34;
		mini_mes(x, y0 + r * rh, w, y, i + 1, 1);
	}
}

/* ---- Tareas ---- */
static void vista_tareas(void) {
	int f = letra(), lh = alto_letra(f) + 14;
	int lx0 = BX0 + 34, lx1 = MID - 30, rx0 = MID + 34, rx1 = BX1 - 30, y0 = BY0 + 22;
	texto(lx0, y0, "Por hacer", 3, C_GRANATE, 0); texto(rx0, y0, "Hechas", 3, C_GRANATE, 0);
	int yl = y0 + 54, yr = y0 + 54;
	rayas(lx0, yl + lh - 4, lx1, BY1 - 60, lh); rayas(rx0, yr + lh - 4, rx1, BY1 - 20, lh);
	for (int i = 0; i < NT; i++) {
		int izq = !TA[i].hecha; int x0 = izq ? lx0 : rx0, x1 = izq ? lx1 : rx1, *yy = izq ? &yl : &yr;
		if (*yy + lh > (izq ? BY1 - 70 : BY1 - 20)) continue;
		int by = *yy + 2;
		marco(x0, by, x0 + 18, by + 18, C_GRANATE); rect(x0 + 1, by + 1, x0 + 17, by + 17, C_PAPEL);
		if (TA[i].hecha) { for (int k = 0; k < 6; k++) { rect(x0 + 3 + k, by + 9 + k / 2, x0 + 5 + k, by + 11 + k / 2, C_GRANATE); } for (int k = 0; k < 9; k++) rect(x0 + 8 + k, by + 12 - k, x0 + 10 + k, by + 14 - k, C_GRANATE); }
		zona(x0, by, x0 + 20, by + 20, Z_TAREA, i);
		texto(x0 + 30, *yy, TA[i].t, f, TA[i].hecha ? C_GRIS : C_AZUL, x1 - x0 - 64);
		if (TA[i].hecha) rect(x0 + 30, *yy + alto_letra(f) / 2 + 2, x0 + 30 + texto_ancho(TA[i].t, f), *yy + alto_letra(f) / 2 + 3, C_GRIS);
		texto(x1 - 20, *yy, "x", f, C_ROJO, 0); zona(x1 - 26, *yy, x1, *yy + lh - 4, Z_TAREA_BORRA, i);
		*yy += lh;
	}
	/* la tarea nueva */
	int ny = BY1 - 56;
	rect(lx0, ny, lx1, ny + 36, 0xFFFFFF); marco(lx0, ny, lx1, ny + 36, C_GRANATE);
	int w = texto(lx0 + 10, ny + 8, nueva_n ? nueva_t : "", f, C_TINTA, lx1 - lx0 - 30);
	if (!nueva_n) texto(lx0 + 10, ny + 8, "Escribe una tarea y pulsa Intro", f, 0xB0A898, 0);
	rect(lx0 + 11 + w, ny + 7, lx0 + 13 + w, ny + 29, C_TINTA);
	cinta();
}

/* ---- Cuadros: anotación y aviso ---- */
static void opciones(int x, int y, int w, const char *const *t, int n, int elegida, int que, int foco) {
	int cx = x;
	for (int i = 0; i < n; i++) {
		int tw = texto_ancho(t[i], 1) + 20;
		if (cx + tw > x + w) { cx = x; y += 34; }
		rect(cx, y, cx + tw, y + 28, i == elegida ? C_GRANATE : 0xFFFFFF);
		marco(cx, y, cx + tw, y + 28, foco && i == elegida ? C_TINTA : 0xC8BBA8);
		texto(cx + 10, y + 4, t[i], 1, i == elegida ? 0xFFFFFF : C_TINTA, 0);
		zona(cx, y, cx + tw, y + 28, que, i);
		cx += tw + 6;
	}
}
static void cuadro_anot(void) {
	rect_a(0, 0, W, H, 0x000000, 110);
	int w = 640, h = 420, x = (W - w) / 2, y = (H - h) / 2;
	rect(x + 6, y + 8, x + w + 6, y + h + 8, 0x20140F);
	rect(x, y, x + w, y + h, C_PAPEL); marco(x, y, x + w, y + h, C_GRANATE);
	zona(x, y, x + w, y + h, Z_FONDO_DLG, 0);
	int yy, m, d; fecha_de_dias(DLG.dia, &yy, &m, &d);
	char t[120]; t[0] = 0; ag_cat(t, DLG.nuevo ? "Nueva anotación: " : "Anotación: ", 120); ag_cat(t, DIAS[dia_semana(DLG.dia)], 120); ag_cat(t, " ", 120); ag_num(t, d, 120); ag_cat(t, " de ", 120); ag_cat(t, MESES[m - 1], 120);
	texto(x + 24, y + 18, t, 2, C_GRANATE, w - 48);
	int fy = y + 70;
	texto(x + 24, fy + 6, "Texto", 1, DLG.campo == 0 ? C_GRANATE : C_GRIS, 0);
	rect(x + 110, fy, x + w - 24, fy + 34, 0xFFFFFF); marco(x + 110, fy, x + w - 24, fy + 34, DLG.campo == 0 ? C_GRANATE : 0xC8BBA8);
	int tw = texto(x + 118, fy + 6, DLG.t, 1, C_TINTA, w - 150); if (DLG.campo == 0) rect(x + 119 + tw, fy + 6, x + 121 + tw, fy + 28, C_TINTA);
	zona(x + 110, fy, x + w - 24, fy + 34, Z_CAMPO, 0);
	fy += 54;
	texto(x + 24, fy + 6, "Hora", 1, DLG.campo == 1 ? C_GRANATE : C_GRIS, 0);
	rect(x + 110, fy, x + 200, fy + 34, 0xFFFFFF); marco(x + 110, fy, x + 200, fy + 34, DLG.campo == 1 ? C_GRANATE : 0xC8BBA8);
	tw = texto(x + 118, fy + 6, DLG.hora, 1, C_TINTA, 0); if (DLG.campo == 1) rect(x + 119 + tw, fy + 6, x + 121 + tw, fy + 28, C_TINTA);
	texto(x + 214, fy + 8, DLG.hn ? "(hh:mm)" : "vacía = todo el día", 0, C_GRIS, 0);
	zona(x + 110, fy, x + 200, fy + 34, Z_CAMPO, 1);
	fy += 54;
	texto(x + 24, fy + 4, "Aviso", 1, DLG.campo == 2 ? C_GRANATE : C_GRIS, 0);
	opciones(x + 110, fy, w - 134, AVISOS_T, 7, DLG.aviso, Z_AVISO, DLG.campo == 2);
	fy += 80;
	texto(x + 24, fy + 4, "Repetir", 1, DLG.campo == 3 ? C_GRANATE : C_GRIS, 0);
	opciones(x + 110, fy, w - 134, REP_T, 5, DLG.rep, Z_REP, DLG.campo == 3);
	int by = y + h - 56;
	boton(x + w - 24 - 120, by, 120, 36, "Guardar", 0, Z_GUARDAR, 0);
	boton(x + w - 24 - 250, by, 120, 36, "Cancelar", 1, Z_CANCELAR, 0);
	if (!DLG.nuevo) boton(x + 24, by, 120, 36, "Borrar", 0, Z_BORRAR, 0);
	texto(x + 24, by - 26, "Tab: siguiente campo; flechas: elegir; Intro: guardar; Esc: cancelar", 0, C_GRIS, 0);
}
static void cuadro_aviso(void) {
	rect_a(0, 0, W, H, 0x000000, 130);
	int w = 560, h = 230, x = (W - w) / 2, y = (H - h) / 2;
	rect(x + 6, y + 8, x + w + 6, y + h + 8, 0x20140F);
	rect(x, y, x + w, y + h, C_PAPEL); rect(x, y, x + w, y + 8, C_CINTA); marco(x, y, x + w, y + h, C_GRANATE);
	campana(x + 26, y + 30, C_ROJO); campana(x + 28, y + 30, C_ROJO);
	char t[80]; t[0] = 0; ag_cat(t, "Aviso", 80);
	if (SUENA.min >= 0) { ag_cat(t, " a las ", 80); ag_hora(t, SUENA.min, 80); }
	texto(x + 56, y + 24, t, 3, C_GRANATE, 0);
	parrafo(x + 30, y + 80, w - 60, SUENA.t, 2, C_TINTA, 3);
	boton(x + w - 30 - 140, y + h - 54, 140, 36, "Aceptar", 1, Z_OK, 0);
	boton(x + w - 30 - 300, y + h - 54, 150, 36, "Posponer 5 min", 0, Z_POSPONER, 0);
}

/* ---- Pintar todo ---- */
void ag_draw(void) {
	if (!PX) return;
	NZ = 0;
	libro(); barra();
	if (vista == V_DIA) vista_dia(); else if (vista == V_SEMANA) vista_semana(); else if (vista == V_MES) vista_mes(); else if (vista == V_ANO) vista_ano(); else vista_tareas();
	if (DLG.abierto) { NZ = 0; cuadro_anot(); }
	if (SUENA.abierto) { NZ = 0; cuadro_aviso(); }
}
void ag_size(uint32_t *px, int w, int h) { PX = px; W = w; H = h; }

/* ---- Acciones ---- */
static void abrir_anot(int z, int hora, int idx) {
	DLG.abierto = 1; DLG.campo = 0; DLG.dia = z;
	if (idx >= 0) {
		struct Anot *a = &AN[idx]; DLG.nuevo = 0; DLG.idx = idx; ag_cpy(DLG.t, a->t, TXT); DLG.tn = ag_len(DLG.t);
		DLG.hora[0] = 0; if (a->min >= 0) ag_hora(DLG.hora, a->min, 6); DLG.hn = ag_len(DLG.hora);
		DLG.aviso = 0; for (int i = 0; i < 7; i++) if (AVISOS[i] == a->aviso) DLG.aviso = i;
		DLG.rep = a->rep; DLG.dia = a->rep == R_NO ? a->dia : z;
	} else {
		DLG.nuevo = 1; DLG.idx = -1; DLG.t[0] = 0; DLG.tn = 0; DLG.hora[0] = 0;
		if (hora >= 0) ag_hora(DLG.hora, hora * 60, 6);
		DLG.hn = ag_len(DLG.hora); DLG.aviso = hora >= 0 ? 3 : 0; DLG.rep = R_NO;
	}
}
static int hora_valida(const char *s, int *min) {
	if (!*s) { *min = -1; return 1; }
	int h = 0, m = 0, k = 0; while (*s >= '0' && *s <= '9' && k < 2) { h = h * 10 + (*s++ - '0'); k++; }
	if (!k) return 0;
	if (*s == ':' || *s == '.') { s++; k = 0; while (*s >= '0' && *s <= '9' && k < 2) { m = m * 10 + (*s++ - '0'); k++; } if (k != 2) return 0; }
	if (*s || h > 23 || m > 59) return 0;
	*min = h * 60 + m; return 1;
}
static void guardar_anot(void) {
	int min; if (!hora_valida(DLG.hora, &min)) { DLG.campo = 1; return; }
	int i = 0; while (DLG.t[i] == ' ') i++; if (!DLG.t[i]) { DLG.campo = 0; return; }
	struct Anot *a;
	if (DLG.nuevo) { if (NA >= MAXA) return; a = &AN[NA++]; a->id = next_id++; a->dia = DLG.dia; }
	else { a = &AN[DLG.idx]; if (a->rep == R_NO) a->dia = DLG.dia; }
	a->min = min; a->aviso = AVISOS[DLG.aviso]; a->rep = DLG.rep; ag_cpy(a->t, DLG.t, TXT);
	if (a->rep != R_NO && DLG.nuevo) a->dia = DLG.dia;
	DLG.abierto = 0; guardar();
}
static void borrar_anot(void) {
	if (DLG.nuevo) return;
	for (int i = DLG.idx; i < NA - 1; i++) AN[i] = AN[i + 1];
	NA--; DLG.abierto = 0; guardar();
}
static void mover(int paso) {
	int y, m, d; fecha_de_dias(sel, &y, &m, &d);
	if (vista == V_DIA) sel += paso;
	else if (vista == V_SEMANA) sel += 7 * paso;
	else if (vista == V_MES || vista == V_ANO) {
		if (vista == V_MES) { m += paso; while (m > 12) { m -= 12; y++; } while (m < 1) { m += 12; y--; } } else y += paso;
		if (d > dias_mes(y, m)) d = dias_mes(y, m);
		sel = dias_desde_1970(y, m, d);
	}
}
static void tarea_nueva(void) {
	int i = 0; while (nueva_t[i] == ' ') i++;
	if (!nueva_t[i] || NT >= MAXT) return;
	TA[NT].hecha = 0; ag_cpy(TA[NT].t, nueva_t, TXT); NT++; nueva_t[0] = 0; nueva_n = 0; guardar();
}
static void cerrar_aviso(int posponer) {
	if (posponer) for (int i = 0; i < 16; i++) if (!pospuesto[i].activo) {
		pospuesto[i].activo = 1; pospuesto[i].cuando = (long long)hoy * 1440 + ahora_min + 5; ag_cpy(pospuesto[i].t, SUENA.t, TXT); pospuesto[i].min = SUENA.min; pospuesto[i].dia = SUENA.dia; break; }
	SUENA.abierto = 0; AH->sound(0);
}
static void accion(int que, int arg) {
	switch (que) {
	case Z_ANT: mover(-1); break; case Z_SIG: mover(1); break; case Z_HOY: sel = hoy; break;
	case Z_VISTA: vista = arg; break;
	case Z_DIA: sel = arg; if (vista != V_DIA) vista = V_DIA; break;
	case Z_NUEVA: abrir_anot(sel, arg, -1); break;
	case Z_EDITA: abrir_anot(sel, -1, arg); break;
	case Z_TAREA: TA[arg].hecha = !TA[arg].hecha; guardar(); break;
	case Z_TAREA_BORRA: for (int i = arg; i < NT - 1; i++) TA[i] = TA[i + 1]; NT--; guardar(); break;
	case Z_CAMPO: DLG.campo = arg; break;
	case Z_AVISO: DLG.aviso = arg; DLG.campo = 2; break;
	case Z_REP: DLG.rep = arg; DLG.campo = 3; break;
	case Z_GUARDAR: guardar_anot(); break; case Z_BORRAR: borrar_anot(); break; case Z_CANCELAR: DLG.abierto = 0; break;
	case Z_OK: cerrar_aviso(0); break; case Z_POSPONER: cerrar_aviso(1); break;
	}
}

/* Un clic (x, y). */
void ag_click(int x, int y) {
	for (int i = NZ - 1; i >= 0; i--) if (x >= ZN[i].x0 && x < ZN[i].x1 && y >= ZN[i].y0 && y < ZN[i].y1) { accion(ZN[i].que, ZN[i].arg); return; }
	if (DLG.abierto) DLG.abierto = 0;
}
/* Rueda: anterior o siguiente. */
void ag_rueda(int n) { if (!DLG.abierto && !SUENA.abierto) mover(n > 0 ? -1 : 1); }

/* Una tecla; 1 = salir de la agenda. */
int ag_key(int k) {
	if (SUENA.abierto) { if (k == 13 || k == 27 || k == ' ') cerrar_aviso(0); else if (k == 'p' || k == 'P') cerrar_aviso(1); return 0; }
	if (DLG.abierto) {
		if (k == 27) { DLG.abierto = 0; return 0; }
		if (k == 13) { guardar_anot(); return 0; }
		if (k == 9) { DLG.campo = (DLG.campo + 1) % 4; return 0; }
		if (k == K_TAB_ATRAS) { DLG.campo = (DLG.campo + 3) % 4; return 0; }
		if (k == K_SUPR && !DLG.nuevo && DLG.campo >= 2) { borrar_anot(); return 0; }
		if (DLG.campo == 2) { if (k == K_IZQ && DLG.aviso > 0) DLG.aviso--; else if (k == K_DER && DLG.aviso < 6) DLG.aviso++; else if (k == K_ABAJO) DLG.campo = 3; else if (k == K_ARRIBA) DLG.campo = 1; return 0; }
		if (DLG.campo == 3) { if (k == K_IZQ && DLG.rep > 0) DLG.rep--; else if (k == K_DER && DLG.rep < 4) DLG.rep++; else if (k == K_ARRIBA) DLG.campo = 2; return 0; }
		if (k == K_ABAJO) { DLG.campo++; return 0; } if (k == K_ARRIBA) { if (DLG.campo) DLG.campo--; return 0; }
		if (DLG.campo == 0) { if (k == 8) utf8_back(DLG.t, &DLG.tn); else if (k >= 32 && k < 0x110000) utf8_put(DLG.t, &DLG.tn, TXT - 4, (uint32_t)k); }
		else { if (k == 8) utf8_back(DLG.hora, &DLG.hn); else if ((k >= '0' && k <= '9') || k == ':' || k == '.') utf8_put(DLG.hora, &DLG.hn, 6, (uint32_t)k); }
		return 0;
	}
	if (vista == V_TAREAS && ((k >= 32 && k < 0x110000) || k == 8 || (k == 13 && nueva_n))) {
		if (k == 13) tarea_nueva(); else if (k == 8) utf8_back(nueva_t, &nueva_n); else utf8_put(nueva_t, &nueva_n, TXT - 4, (uint32_t)k);
		return 0;
	}
	switch (k) {
	case 27: return 1;
	case K_IZQ: if (vista == V_MES || vista == V_ANO) sel--; else mover(-1); break;
	case K_DER: if (vista == V_MES || vista == V_ANO) sel++; else mover(1); break;
	case K_ARRIBA: if (vista == V_MES || vista == V_ANO || vista == V_SEMANA) sel -= 7; break;
	case K_ABAJO: if (vista == V_MES || vista == V_ANO || vista == V_SEMANA) sel += 7; break;
	case K_REPAG: { int v = vista; vista = V_MES; mover(-1); vista = v; break; }
	case K_AVPAG: { int v = vista; vista = V_MES; mover(1); vista = v; break; }
	case K_INICIO: sel = hoy; break;
	case 13: if (vista == V_DIA) abrir_anot(sel, -1, -1); else vista = V_DIA; break;
	case 9: vista = (vista + 1) % 5; break;
	case K_TAB_ATRAS: vista = (vista + 4) % 5; break;
	case 'd': case 'D': vista = V_DIA; break; case 's': case 'S': vista = V_SEMANA; break; case 'm': case 'M': vista = V_MES; break;
	case 'a': case 'A': vista = V_ANO; break; case 't': case 'T': vista = V_TAREAS; break; case 'h': case 'H': sel = hoy; break;
	}
	return 0;
}

/* ---- El reloj: cada poco. Devuelve 1 si hay que pintar de nuevo. ---- */
static int ya_dado(int id, int dia) { for (int i = 0; i < ndados; i++) if (dados[i].id == id && dados[i].dia == dia) return 1; return 0; }
static void dar(int id, int dia) { if (ndados == 256) { for (int i = 1; i < 256; i++) dados[i - 1] = dados[i]; ndados--; } dados[ndados].id = id; dados[ndados].dia = dia; ndados++; }
static int ultimo_min = -1;
int ag_tick(void) {
	int y, mo, d, h, mi, s; AH->clock(&y, &mo, &d, &h, &mi, &s);
	int z = dias_desde_1970(y, mo, d), min = h * 60 + mi;
	int cambio = z != hoy || min != ahora_min;
	if (z != hoy && sel == hoy) sel = z;
	hoy = z; ahora_min = min;
	if (min == ultimo_min) return 0;
	ultimo_min = min;
	if (SUENA.abierto) return cambio;
	long long ahora = (long long)z * 1440 + min;
	/* pospuestos */
	for (int i = 0; i < 16; i++) if (pospuesto[i].activo && pospuesto[i].cuando <= ahora) {
		pospuesto[i].activo = 0; SUENA.abierto = 1; ag_cpy(SUENA.t, pospuesto[i].t, TXT); SUENA.min = pospuesto[i].min; SUENA.dia = pospuesto[i].dia; AH->sound(1); return 1; }
	/* las de hoy y mañana (el aviso de un día antes) */
	for (int dd = 0; dd < 2; dd++) for (int i = 0; i < NA; i++) {
		struct Anot *a = &AN[i]; if (a->aviso < 0 || !ocurre(a, z + dd)) continue;
		long long t = (long long)(z + dd) * 1440 + (a->min >= 0 ? a->min : 9 * 60) - a->aviso;
		if (ahora >= t && ahora < t + 3 && !ya_dado(a->id, z + dd)) {
			dar(a->id, z + dd); SUENA.abierto = 1; ag_cpy(SUENA.t, a->t, TXT); SUENA.min = a->min; SUENA.dia = z + dd; SUENA.idx = i;
			AH->sound(1); return 1;
		}
	}
	return cambio;
}
void ag_init(const struct AgHost *h) {
	AH = h; leer();
	int y, mo, d, hh, mi, s; AH->clock(&y, &mo, &d, &hh, &mi, &s);
	hoy = sel = dias_desde_1970(y, mo, d); ahora_min = hh * 60 + mi;
	/* lo que ya pasó antes de abrir no suena */
	long long ahora = (long long)hoy * 1440 + ahora_min;
	for (int dd = 0; dd < 2; dd++) for (int i = 0; i < NA; i++) {
		struct Anot *a = &AN[i]; if (a->aviso < 0 || !ocurre(a, hoy + dd)) continue;
		long long t = (long long)(hoy + dd) * 1440 + (a->min >= 0 ? a->min : 9 * 60) - a->aviso;
		if (t < ahora) dar(a->id, hoy + dd);
	}
	ultimo_min = ahora_min;
}
