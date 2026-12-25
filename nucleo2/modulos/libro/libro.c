/* Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
 * Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
 * Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
 * Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE. */
/* LIBRO.MOD (2026-12-22, usuario: "tenemos que poner un lector de libros en voz alta", "todos los formatos de texto
 * conocidos"): el lector. El programa es trabajo_fuentes/libro/libro.h (los formatos en formatos.h, zip.h y pdf.h,
 * probados en el Lenovo con libro/prueba.c); aquí está lo de Sistema IA Ñ: la pantalla entera (la de antes vuelve al
 * salir), el ratón, el teclado español, los libros del disco de datos y la voz de VOZ.MOD.
 *   libro [lama]            la lista de libros
 *   libro leer ARCHIVO      lo abre y empieza a leer donde se dejó (el modo voz, 2026-12-23; include/libro.h)
 *   libro texto ARCHIVO     el texto que se leería, en la consola (para probar los formatos) */
#include "../../include/kapi.h"
#include "../../include/ventana.h"
#include "../../include/disco.h"
#include "../../include/fuentes.h"
#include "../../include/voz.h"
#include "../../include/libro.h"
#define LB_NO_STDINT
static u32 bt_lado(void) { return P.width >= 1600 ? 48 : 32; }
#include "../../../libro/libro.h"

/* ---- Memoria y disco ---- */
static void *h_alloc(uint64_t n) { u64 p = (n + 4095) / 4096; return K->alloc(p ? p : 1); }
static void h_free(void *p, uint64_t n) { u64 g = (n + 4095) / 4096; if (p) K->free(p, g ? g : 1); }
static struct Disco *dsk;
static int disk_open(void) {
	dsk = (struct Disco *)K->find("disco");
	if (!dsk) { K->run("disco", ""); dsk = (struct Disco *)K->find("disco"); }
	return dsk && dsk->magic == DISCO_MAGIC && dsk->abrir();
}
static int h_load(const char *name, uint8_t **data, uint64_t *bytes) {
	if (!disk_open()) return 0;
	int ok = 0;
	for (u32 i = 0; i < dsk->total; i++) if (dsk->dir[i].used && same(dsk->dir[i].name, name)) {
		u64 n = dsk->dir[i].bytes, sec = (n + 511) / 512;
		u8 *b = h_alloc(n + 1);                  /* whole pages: the last sector fits too; the caller frees n + 1 */
		if (!b) break;
		ok = 1; for (u64 s = 0; s < sec && ok; s += 256) { u32 c = (u32)(sec - s > 256 ? 256 : sec - s); ok = dsk->leer(dsk->dir[i].lba + s, b + s * 512, c); }
		if (ok) { b[n] = 0; *data = b; *bytes = n; } else h_free(b, n + 1);
		break;
	}
	dsk->cerrar();
	return ok;
}
static int h_save(const char *name, const char *data, uint64_t n) {
	if (!disk_open()) return 0;
	u64 cap = (n + 511) / 512 * 512 + 512; u8 *b = h_alloc(cap); int ok = 0;
	if (b) { for (u64 j = 0; j < n; j++) b[j] = (u8)data[j]; ok = dsk->escribir(name, b, n); h_free(b, cap); }
	dsk->cerrar();
	return ok;
}
/* What is a book: every known format in Libros/ and Documentos/; elsewhere on the disk only the book formats
 * (the system's own .txt and .html, like the AI's notes, are not books). */
static int ends(const char *s, const char *e) { int n = lb_len(s), m = lb_len(e); if (m > n) return 0; for (int i = 0; i < m; i++) if (lb_lower((lb_u8)s[n - m + i]) != (lb_u8)e[i]) return 0; return 1; }
static int starts(const char *s, const char *p) { while (*p) { if (lb_lower((lb_u8)*s) != lb_lower((lb_u8)*p)) return 0; s++; p++; } return 1; }
static int is_book(const char *n) {
	static const char *const BOOK[] = {".epub", ".pdf", ".mobi", ".azw", ".azw3", ".prc", ".pdb", ".fb2", ".fb2.zip", ".docx", ".odt", ".fodt", ".doc", ".rtf", 0};
	static const char *const TEXT[] = {".txt", ".text", ".md", ".markdown", ".htm", ".html", ".xhtml", ".sai", 0};
	for (int i = 0; BOOK[i]; i++) if (ends(n, BOOK[i])) return 1;
	if (starts(n, "Libros/") || starts(n, "Documentos/")) for (int i = 0; TEXT[i]; i++) if (ends(n, TEXT[i])) return 1;
	return 0;
}
static uint32_t h_list(char (*names)[96], uint32_t most) {
	if (!disk_open()) return 0;
	u32 n = 0;
	for (u32 i = 0; i < dsk->total && n < most; i++) if (dsk->dir[i].used && dsk->dir[i].bytes && is_book(dsk->dir[i].name)) { lb_scpy(names[n], dsk->dir[i].name, 96); n++; }
	dsk->cerrar();
	return n;
}

/* ---- La voz ---- */
static struct Voz *voz;
static struct Voz *voz_get(void) {
	if (!voz) { voz = (struct Voz *)K->find("voz"); if (!voz) { K->run("voz", ""); voz = (struct Voz *)K->find("voz"); } }
	if (voz && voz->magic != VOZ_MAGIC) voz = 0;
	return voz;
}
static int h_say(const char *t) { struct Voz *v = voz_get(); return v && v->decir(t); }
static void h_hush(void) { struct Voz *v = voz_get(); if (v) v->callar(); }
static int h_talking(void) { struct Voz *v = voz_get(); return v && v->hablando(); }
static void h_voice(int w) { struct Voz *v = voz_get(); if (v) v->elegir((u32)w); }
static int h_woman(void) { struct Voz *v = voz_get(); return v ? (int)v->mujer : 1; }
static void h_speed(uint32_t s) { struct Voz *v = voz_get(); if (v) v->velocidad = s; }
/* Warming: a blank said, so VOZ.MOD starts espeak and reads its model now; nothing is heard. */
static void h_warm(void) { struct Voz *v = voz_get(); if (v && !v->hablando()) v->decir(" "); }
/* The voice's record of times, on the disk for reading through the service (2026-12-22). */
static void h_log(void) { struct Voz *v = voz_get(); if (v && v->version >= 3 && v->registro && v->registro_n) h_save("Libros/tiempos_lectura.txt", v->registro, v->registro_n); }
static uint32_t h_get_speed(void) { struct Voz *v = voz_get(); return v ? v->velocidad : 125; }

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

/* ---- Teclado: bytes PS/2 a las teclas del lector ---- */
static struct { int e0, shift; } kb;
static const char ROW_Q[] = "qwertyuiop", ROW_A[] = "asdfghjkl", ROW_Z[] = "zxcvbnm";
static int tecla(u8 k) {   /* 0 nothing, -1 F1 */
	if (k == 0xe0) { kb.e0 = 1; return 0; }
	int e0 = kb.e0; kb.e0 = 0;
	if (e0 && (k == 0x2a || k == 0xaa || k == 0x36 || k == 0xb6)) return 0;
	if (k == 0x2a || k == 0x36) { kb.shift = 1; return 0; } if (k == 0xaa || k == 0xb6) { kb.shift = 0; return 0; }
	if (k >= 0x80) return 0;
	switch (k) {
	case 0x01: return 27; case 0x1c: return 13; case 0x39: return ' '; case 0x3b: return -1;
	case 0x48: return LK_ARRIBA; case 0x50: return LK_ABAJO; case 0x4b: return LK_IZQ; case 0x4d: return LK_DER;
	case 0x49: return LK_REPAG; case 0x51: return LK_AVPAG; case 0x47: return LK_INICIO; case 0x4f: return LK_FIN;
	case 0x1b: case 0x4e: return '+'; case 0x35: case 0x4a: return '-';
	}
	if (e0) return 0;
	if (k >= 0x10 && k <= 0x19) return ROW_Q[k - 0x10]; if (k >= 0x1e && k <= 0x26) return ROW_A[k - 0x1e]; if (k >= 0x2c && k <= 0x32) return ROW_Z[k - 0x2c];
	return 0;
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
static void botones_ventana(void) {   /* "-" and X, at the top right, as in the other programs */
	u32 d = bt_lado(), a = d / 3, g = d / 16;
	for (u32 n = 0; n < (ventana_puede() ? 2u : 1u); n++) { u32 x0 = P.width - d * (n + 1);
		for (u32 y = 0; y < d; y++) for (u32 x = 0; x < d; x++) {
			int in = y >= a && y < d - a && x >= a && x < d - a; u32 s = x > y ? x - y : y - x, t = x + y > d - 1 ? x + y - d + 1 : d - 1 - x - y;
			int on = n ? (x >= a && x < d - a && y >= d / 2 - g / 2 - 1 && y <= d / 2 + g / 2) : (in && (s < g || t < g));
			BB[(u64)y * P.width + x0 + x] = on ? 0xffffff : n ? 0x334155 : 0xc42b1c; } }
}
static void copia(void) {
	puntero_quita();
	for (u32 y = 0; y < P.height; y++) { volatile u32 *d = P.fb + (u64)y * P.stride; const u32 *s = BB + (u64)y * P.width; for (u32 x = 0; x < P.width; x++) d[x] = s[x]; }
	puntero_pon();
}
static void mostrar(void) { lb_draw(); botones_ventana(); copia(); }
static void h_busy(const char *t) {   /* while a big book is opened */
	int w = lb_text_w(t, 2) + 60, h = lb_lh(2) + 40, x = ((int)P.width - w) / 2, y = ((int)P.height - h) / 2;
	lb_rect(x, y, x + w, y + h, C_BARRA); lb_text(x + 30, y + 20, t, 2, 0xffffff, 0); copia();
}

/* "libro texto ARCHIVO": the text that would be read, on the console */
static void texto(const char *name) {
	lb_u8 *d; lb_u64 n;
	if (!h_load(name, &d, &n)) { K->print("Libro: no se encuentra "); K->print(name); K->print("\n"); return; }
	struct LbOut t; lb_set(&t, 0, sizeof t); char err[128]; err[0] = 0;
	u64 t0 = K->ticks(); int ok = lb_extract(name, d, n, &t, err); h_free(d, n + 1);
	K->print(name); K->print(ok ? ": BIEN, " : ": FALLO, "); K->print_dec(t.n); K->print(" bytes, "); K->print_dec(K->ticks() - t0); K->print(" ms");
	if (err[0]) { K->print(" - "); K->print(err); }
	K->print("\n");
	if (t.o) { char b[401]; u64 m = t.n < 400 ? t.n : 400; lb_cpy(b, t.o, m); b[m] = 0; K->print(b); K->print("\n"); h_free(t.o, t.cap); }
}

/* Orders from the voice mode (include/libro.h). 1 = close the program. */
static struct Libro LV;
static int mando(void) {
	u32 o = LV.orden; LV.leyendo = (u32)playing; LV.abierto = (u32)in_book; LV.fin = in_book && !playing && cur >= TN;
	if (!o) return 0;
	if (o == LO_CIERRA) { LV.orden = 0; return 1; }
	if (in_book) {
		if (o == LO_PAUSA) { if (playing) lb_action(0); }
		else if (o == LO_SIGUE) { if (!playing) { if (cur >= TN) cur = 0; lb_action(0); } }
		else if (o == LO_VOZ) lb_action(5);
		else { static const int k[] = {0, 0, 0, LK_IZQ, LK_DER, LK_ARRIBA, LK_ABAJO, '-', '+', 0, 0, LK_INICIO}; if (o <= LO_INICIO && k[o]) lb_key(k[o]); }
	}
	LV.leyendo = (u32)playing; LV.fin = 0; LV.orden = 0; return 0;
}
static void abre_nombre(const char *n) {   /* any readable file, on the list or not */
	lb_u32 i = 0; while (i < NBK && !lb_seq(BK[i], n)) i++;
	if (i == NBK) { if (NBK == LB_BOOKS) i--; else NBK++; lb_scpy(BK[i], n, 96); }
	bsel = i; lb_open(i); if (in_book) { if (cur >= TN) cur = 0; lb_action(0); } else lb_scpy(LV.error, msg, sizeof LV.error);
}
u64 mod_main(const struct Kapi *k, const char *args) {
	const char *a = args ? args : ""; while (*a == ' ') a++;
	if (!ventana_abrir(k)) return 1;
	static struct LbHost host;
	host.alloc = h_alloc; host.free = h_free; host.load = h_load; host.save = h_save; host.list = h_list;
	host.say = h_say; host.hush = h_hush; host.talking = h_talking; host.voice = h_voice; host.woman = h_woman; host.speed = h_speed; host.get_speed = h_get_speed; host.busy = h_busy; host.warm = h_warm; host.log = h_log;
	LH = &host;
	if (word(&a, "texto")) { texto(a); return 0; }
	int leer = word(&a, "leer");
	const struct Fuentes *F = (const struct Fuentes *)k->find("interfaz.fuentes");
	if (F && F->magic == FUENTES_MAGIC) { host.glyph = F->glyph; host.alpha = F->alpha; }
	else { if (!letra_bios()) { k->print("Libro: sin memoria\n"); return 1; } host.glyph = gly_bios; host.alpha = alpha_bios; }
	u64 bp = ((u64)P.width * P.height * 4 + 4095) / 4096;
	BB = k->alloc(bp); u32 *antes = k->alloc(bp);
	if (!BB || !antes) { k->print("Libro: sin memoria\n"); if (BB) k->free(BB, bp); if (antes) k->free(antes, bp); return 1; }
	for (u32 y = 0; y < P.height; y++) for (u32 x = 0; x < P.width; x++) antes[(u64)y * P.width + x] = P.fb[(u64)y * P.stride + x];
	lb_init(&host, BB, (int)P.width, (int)P.height);
	pt_x = raton->x; pt_y = raton->y;
	u32 botones = raton->buttons;
	teclas_vaciar();
	mostrar();
	LV.magic = LIBRO_MAGIC; LV.version = 1; k->publish("libro", (u64)&LV);
	if (leer && *a) { abre_nombre(a); mostrar(); }
	int salir = 0, f1 = 0; u64 ultimo = 0;
	while (!salir) {
		int pinta = 0, r; u32 had = LV.orden;
		if (mando()) break;
		if (had) pinta = 1;
		while ((r = tecla_cruda()) >= 0) {
			int t = tecla((u8)r);
			if (t == -1) { salir = f1 = 1; break; }
			if (t) { if (lb_key(t)) { salir = 1; break; } pinta = 1; }
		}
		if (raton->x != pt_x || raton->y != pt_y) { puntero_quita(); pt_x = raton->x; pt_y = raton->y; puntero_pon(); }
		u32 b = raton->buttons;
		if ((b & 1) && !(botones & 1)) {
			u32 d = bt_lado(), in = (u32)pt_y < d;
			if (in && (u32)pt_x >= P.width - d) break;
			if (in && (u32)pt_x >= P.width - 2 * d && ventana_puede()) { puntero_quita(); ventana_minimizar(); b = raton->buttons; }
			else lb_click(pt_x, pt_y);
			pinta = 1;
		}
		botones = b;
		u64 ahora = K->ticks();
		if (ahora - ultimo >= 200) { ultimo = ahora; if (lb_tick()) pinta = 1; }
		if (pinta) mostrar();
		K->dormir(10);
	}
	k->publish("libro", 0);
	lb_quit();
	puntero_quita();
	for (u32 y = 0; y < P.height; y++) for (u32 x = 0; x < P.width; x++) P.fb[(u64)y * P.stride + x] = antes[(u64)y * P.width + x];
	teclas_vaciar();
	if (f1) K->publish("lamas.f1", 1);
	k->free(antes, bp); k->free(BB, bp); BB = 0;
	if (!F && gly_bios) { h_free(gly_bios, gly_bytes); h_free(alpha_bios, alpha_bytes); gly_bios = 0; }
	return 0;
}
