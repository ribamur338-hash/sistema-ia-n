/* Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
 * Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
 * Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
 * Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE. */
/* LAMAS.MOD: the lamas, the second part of the interface (user, 2026-11-14: "lamas es la segunda parte del
 * interfaz", "modulo propio que llamara resto de modulos"). The interface calls it (F4, "Escritorio"); it
 * calls the other modules from its options. Nothing in the kernel.
 * It is the old kernel's lamas (web5/frame/src/lamas_native.h) moved out: the same artwork (pack entry
 * LAMAS, the old LAMDATA2 resource taken from the disk at 16 MiB), the same ten lamas, columns, titles,
 * options and selected card, without the opening animation. The option names are the ones the user chose
 * (Calculadora, Editor de texto, Damas, Ajedrez), written here instead of patched in memory.
 * Fonts come from the interface ("interfaz.fuentes"); the mouse from "raton"; arrows and F keys from
 * "teclas" (USB.MOD). Returns 0 to go back to Inicio, 1 for the console. */
#include "../../include/kapi.h"
#include "../../include/raton.h"
#include "../../include/teclas.h"
#include "../../include/fuentes.h"
#include "../../include/tarjeta.h"
#include "../../include/red.h"
#include "../../include/ia.h"
#include "../../include/idioma.h"
#include "../../include/minimo.h"
#include "../../include/volumen.h"
__attribute__((used)) const char mod_ayuda[] = "Las lamas (segunda parte de la interfaz); la abre F4";
typedef short int16_t;
typedef int int32_t;

void *memset(void *d, int c, unsigned long n) { u8 *p = d; while (n--) *p++ = (u8)c; return d; }
void *memcpy(void *d, const void *s, unsigned long n) { u8 *p = d; const u8 *q = s; while (n--) *p++ = *q++; return d; }

static const struct Kapi *K;
static const struct Fuentes *F;
static u32 W, H, PITCH;
static volatile u8 *FB;
static u32 *BB, *LB;                 /* the picture on screen, and the lamas without a card (for restoring) */
static const u8 *LA;                 /* LAMDATA2 */
static u32 selected, option;
static const char *message;
static volatile struct Teclas *tk;
static u32 tk_tail;

static const char lama_names[10][22] = {"IA", "Archivos", "Internet", "Aplicaciones", "Herramientas", "Configuraci\242n", "Red", "Multimedia", "Juegos", "Salir"};
static const u8 lama_counts[10] = {8, 4, 12, 7, 2, 5, 7, 4, 5, 3};   /* 2026-12-22: Lector de libros; 2026-12-11: loose options grouped in HERRAM.MOD windows; 2026-12-13: Agenda and QBASIC; 2026-12-18: Claude and Codex */
static const u16 lama_edges[11] = {0, 34, 69, 111, 145, 175, 206, 236, 267, 298, 336};
static const char lama_options[10][12][26] = {
	{"Asistente", "Investigaci\242n", "Automatizaci\242n", "Voz", "Estado de la IA", "Claude", "Codex", "Entrenar con im\240genes"},
	{"Explorar", "Organizar", "Buscar", "Almacenamiento"},
	{"Buscar", "Navegar", "Navegador alternativo", "Marcadores", "Historial", "Descargas", "Correo web", "V\241deos", "Compras", "Mapas", "Servicios online", "Configuraci\242n"},
	{"Programas", "Calculadora", "Editor de texto", "Hoja de c\240lculo", "Agenda", "QBASIC", "Lector de libros"},
	{"Consola", "Herramientas del sistema"},   /* 2026-12-08: the other tools went into HERRAM.MOD */
	{"Sistema", "Dispositivos", "Personalizaci\242n", "Sonido", "Pantalla remota"},
	{"Conexiones", "Dispositivos", "Seguridad", "Wi-Fi", "Tarjeta y estado", "Traza de red (mapa)", "Puertos (qui\202n entra)"},
	{"Im\240genes", "V\241deo", "Audio", "Controles"},
	{"Damas", "Ajedrez", "Cuatro en raya", "Bloques", "Tribus (cartas)"},
	{"Volver a Inicio", "Reiniciar", "Apagar"}};
/* The module each option calls, by its console word; "" = no module for it yet. */
static const char lama_module[10][12][10] = {
	{"ia", "ia", "ia", "herram", "herram", "claude", "codex", "ia"}, {"archivos", "archivos", "archivos", "herram"}, {"nav", "nav", "linux"}, {"sistema", "calc", "editor", "hoja", "agenda", "qbasic", "libro"},
	{"", "herram"}, {"sistema", "sistema", "sistema", "audio", "remoto"},
	{"red", "sistema", "sistema", "herram", "herram", "traza", "puertos"}, {"imagenes", "video", "audio", "herram"}, {"damas", "ajedrez", "cuatro", "bloques", "cartas"}, {"", "salir", "salir"}};
/* What each option says to its module (SISTEMA.MOD has one page per option; IA and Salir, which of theirs).
 * An argument starting with '!' is for a module that only writes on the console (2026-11-28, "mas opciones
 * para las lamas"): the screen is cleared, the module runs, and a key or a click comes back to the lamas. */
static const char lama_args[10][12][48] = {
	{"ventana lama", "investigacion lama", "autonomo lama", "voz", "iaestado", "ventana", "ventana", "entrenar"},
	{"lama", "lama", "lama", "almacen"}, {"lama", "lama", "wk7 https://html.duckduckgo.com/html/"}, {"programas", "lama", "lama", "lama", "lama", "lama", "lama"},
	{"", "lama"},
	{"info", "dispositivos", "personalizar", "control", "!"},
	{"lama", "red", "seguridad", "wifi", "tarjeta", "lama", "lama"}, {"", "lama", "lama", "controles"}, {"lama", "lama", "lama", "lama", "lama"},
	{"", "lama reiniciar", "lama apagar"}};

static u32 lama_left(u32 i) { return lama_edges[i] * W / 336; }
#define LAMA_W 670u
#define LAMA_H 449u
static u32 mix(u32 a, u32 b, u32 alpha) {
	u32 r = (((a >> 16) & 255) * (255 - alpha) + ((b >> 16) & 255) * alpha) / 255;
	u32 g = (((a >> 8) & 255) * (255 - alpha) + ((b >> 8) & 255) * alpha) / 255;
	u32 bl = ((a & 255) * (255 - alpha) + (b & 255) * alpha) / 255;
	return (r << 16) | (g << 8) | bl;
}
static u32 lama_rgb(u32 x, u32 y) {
	u32 bit = (y * LAMA_W + x) * 6, at = 80704 + (bit >> 3), index = (((u32)LA[at] | ((u32)LA[at + 1] << 8)) >> (bit & 7)) & 63;
	return ((const u32 *)(LA + 64))[((y >> 5) * 21 + (x >> 5)) * 64 + index];
}
static u32 lama_pixel(u32 x, u32 y) {
	u32 sx = x * (LAMA_W - 1) * 256 / (W - 1), sy = y * (LAMA_H - 1) * 256 / (H - 1), ix = sx >> 8, iy = sy >> 8;
	u32 nx = ix + 1 < LAMA_W ? ix + 1 : ix, ny = iy + 1 < LAMA_H ? iy + 1 : iy;
	return mix(mix(lama_rgb(ix, iy), lama_rgb(nx, iy), sx & 255), mix(lama_rgb(ix, ny), lama_rgb(nx, ny), sx & 255), sy & 255);
}
static void alpha(int32_t x, int32_t y, u32 color, u32 a) { if (x >= 0 && y >= 0 && (u32)x < W && (u32)y < H) BB[(u32)y * W + (u32)x] = mix(BB[(u32)y * W + (u32)x], color, a); }
static void glyph(int32_t x, int32_t y, const struct Glyph82 *g, const u8 *al, u32 color) {
	for (u32 j = 0; j < g->h; j++) for (u32 i = 0; i < g->w; i++) {
		u32 n = j * g->w + i; u8 a = al[g->offset + n / 2]; a = (n & 1) ? a & 15 : a >> 4;
		if (a) alpha(x + g->dx + (int32_t)i, y + g->dy + (int32_t)j, color, a * 17u);
	}
}
static void text(u32 x, u32 y, u32 width, const char *s, u32 f, u32 color) {
	u32 end = x + width;
	s = idioma_tr(K, s);   /* the language chosen with the flags of Inicio (include/idioma.h) */
	const u8 *al;
	while (*s) { const struct Glyph82 *g = fuente_letra(F, f, &s, &al); if (x + g->advance > end) break; glyph((int32_t)x, (int32_t)y, g, al, color); x += g->advance; }
}
/* Where "Esc consola" starts in the footer's "F1 Inicio | Esc consola", in any language: each half does what it says
 * (user, 2026-12-22: a click on "F1 Inicio" went to the console). */
static u32 foot_bar(void) {
	const char *s = idioma_tr(K, "F1 Inicio | Esc consola"); const u8 *al; u32 x = W - 260;
	while (*s && *s != '|') x += fuente_letra(F, 0, &s, &al)->advance;
	return x;
}
static void fill(u32 x0, u32 y0, u32 x1, u32 y1, u32 color) { for (u32 y = y0; y < y1 && y < H; y++) for (u32 x = x0; x < x1 && x < W; x++) BB[y * W + x] = color; }
static void flush(u32 x, u32 y, u32 w, u32 h) {
	if (x >= W || y >= H) return;
	if (w > W - x) w = W - x;
	if (h > H - y) h = H - y;
	for (u32 j = y; j < y + h; j++) { volatile u32 *d = (volatile u32 *)(FB + (u64)j * PITCH) + x; const u32 *s = BB + j * W + x; for (u32 i = 0; i < w; i++) d[i] = s[i]; }
}
static u32 lama_font(void) { return W >= 2560 ? 2 : W >= 1600 ? 1 : 0; }
static void circle(int32_t cx, int32_t cy, int32_t r, u32 color) {
	for (int32_t y = -r - 1; y <= r + 1; y++) for (int32_t x = -r - 1; x <= r + 1; x++) { int32_t d = x * x + y * y; if (d <= r * r && d >= (r - 2) * (r - 2)) alpha(cx + x, cy + y, color, 255); }
}
/* The Internet lama's artwork has its twelve options painted in Spanish (2026-12-05): in another language each one
 * is painted over with the panel's colour beside it and written again, translated. Rows of the 670x449 artwork. */
static const char *const art_opts[12] = {"Buscar", "Navegar", "Marcadores", "Historial", "Descargas", "Extensiones", "Correo web", "V\241deos", "Compras", "Mapas", "Servicios online", "Configuraci\242n"};
static const u16 art_rows[12][2] = {{76, 89}, {102, 114}, {126, 138}, {151, 162}, {175, 187}, {200, 211}, {225, 236}, {250, 260}, {274, 286}, {300, 310}, {319, 335}, {344, 360}};
static void art_labels(u32 font, u32 row) {
	static const char es[] = "Buscar";
	if (idioma_tr(K, es) == es) return;
	u32 x0 = 169 * W / LAMA_W, x1 = 215 * W / LAMA_W, tx = 172 * W / LAMA_W;
	for (u32 i = 0; i < 12; i++) {
		u32 y0 = art_rows[i][0] * H / LAMA_H, y1 = art_rows[i][1] * H / LAMA_H;
		for (u32 y = y0; y < y1 && y < H; y++) { u32 c = BB[y * W + x0]; for (u32 x = x0 + 1; x < x1 && x < W; x++) BB[y * W + x] = c; }
		u32 cy = (y0 + y1) / 2;
		text(tx, cy > row / 2 ? cy - row / 2 : 0, x1 - tx, art_opts[i], font, 0xd2e6f6);
	}
}
/* The whole lamas without a selected card, as lama_base and lama_labels. */
static void lama_base(void) {
	for (u32 y = 0; y < H; y++) for (u32 x = 0; x < W; x++) BB[y * W + x] = lama_pixel(x, y);
	{ u32 f = lama_font(); art_labels(f, f == 2 ? 28 : f == 1 ? 22 : 18); }
	static const u8 title_top[10] = {42, 46, 48, 48, 53, 57, 60, 61, 65, 66};
	u32 font = lama_font(), row = font == 2 ? 28 : font == 1 ? 22 : 18, head = H * 16 / 449 + 2;
	for (u32 id = 0; id < 10; id++) {
		u32 l = lama_left(id) + 4, right = lama_left(id + 1) - 4, y = title_top[id] * H / 449;
		fill(l, y, right, y + head, 0x071a27);
		text(l, y + (head > row ? (head - row) / 2 : 0), right - l, lama_names[id], font, 0xd2f4ff);
		y = H * 74 / 100;
		fill(l, y - 2, right, H * 85 / 100, 0x06121c);
		for (u32 i = 0; i < lama_counts[id] && i < 3; i++) text(l, y + i * row, right - l, lama_options[id][i], font, 0xc2dce9);
	}
	u32 top = H * 94 / 100;
	fill(0, top, W, H, 0x031724);
	circle(24, (int32_t)(top + (H - top) / 2), 10, 0x20cfff);
	text(44, top + (H - top) / 2 - 10, W, "Sistema IA \245", 1, 0xd2f4ff);
	text(W - 260, top + (H - top) / 2 - 8, W, "F1 Inicio | Esc consola", 0, 0xc2dce9);
	for (u64 i = 0; i < (u64)W * H; i++) LB[i] = BB[i];
}
/* The selected lama opened as a card, as lama_card at its last phase. */
static void lama_card(u32 id) {
	u32 left = lama_left(id), right = lama_left(id + 1), top = H / 40, bottom = H * 85 / 100;
	fill(left, top, right, bottom, 0x07101b);
	for (u32 y = top; y < bottom; y++) for (u32 x = left; x < right; x++) BB[y * W + x] = y > H * 9 / 100 ? 0x041b2c : lama_pixel(x, y);
	for (u32 x = left; x < right; x++) { BB[top * W + x] = 0x19cfff; BB[(bottom - 1) * W + x] = 0x19cfff; }
	for (u32 y = top; y < bottom; y++) { BB[y * W + left] = 0x19cfff; BB[y * W + right - 1] = 0x19cfff; }
	text(left + 4, H * 12 / 100, right - left - 8, lama_names[id], lama_font(), 0x8cecff);
	u32 row = H * 52 / 1000, y0 = H * 18 / 100;
	for (u32 i = 0; i < lama_counts[id]; i++) {
		u32 y = y0 + i * row;
		if (y + row >= bottom) break;
		if (i == option) fill(left + 2, y - 3, right - 2, y + 21 < bottom ? y + 21 : bottom, 0x064f70);
		text(left + 4, y, right - left - 8, lama_options[id][i], lama_font(), i == option ? 0xffffff : 0xc2dce9);
	}
}
static void restore_card(u32 id) {
	u32 left = lama_left(id), right = lama_left(id + 1), top = H / 40, bottom = H * 85 / 100;
	for (u32 y = top; y < bottom; y++) for (u32 x = left; x < right; x++) BB[y * W + x] = LB[y * W + x];
	flush(left, top, right - left, bottom - top);
}
static void draw_message(void) {
	u32 y = H * 89 / 100;
	for (u32 yy = y - 3; yy < y + 23; yy++) for (u32 x = 0; x < W; x++) BB[yy * W + x] = LB[yy * W + x];
	if (message) { fill(0, y - 3, W, y + 23, 0x07101b); text(18, y, W, message, 0, 0xb9deef); }
	flush(0, y - 3, W, 26);
}
static void show_card(void) {
	lama_card(selected);
	u32 left = lama_left(selected);
	flush(left, H / 40, lama_left(selected + 1) - left, H * 85 / 100 - H / 40);
}
static void select_lama(u32 id) {
	if (id >= 10 || id == selected) return;
	restore_card(selected);
	selected = id; option = 0;
	show_card();
}
/* The pointer, as in the interface. */
static const char ARROW[19][13] = {
	"X............", "XX...........", "XWX..........", "XWWX.........", "XWWWX........", "XWWWWX.......", "XWWWWWX......",
	"XWWWWWWX.....", "XWWWWWWWX....", "XWWWWWWWWX...", "XWWWWWWWWWX..", "XWWWWWWXXXXX.", "XWWWXWWX.....", "XWWXXWWX.....",
	"XWX..XWWX....", "XX...XWWX....", "X.....XWWX...", "......XWWX...", ".......XX...."};
static int px = -1, py = -1;
static void pointer_hide(void) { if (px >= 0) flush((u32)px, (u32)py, 13, 19); px = -1; }
static void pointer_show(int x, int y) {
	for (u32 j = 0; j < 19; j++) for (u32 i = 0; i < 13; i++) {
		char c = ARROW[j][i];
		if (c == '.' || (u32)x + i >= W || (u32)y + j >= H) continue;
		((volatile u32 *)(FB + (u64)(y + j) * PITCH))[x + i] = c == 'X' ? 0x000000 : 0xffffff;
	}
	px = x; py = y;
}
/* Is NAME.MOD in the pack? */
static int has_module(const char *word) {
	const struct BootInfo *b = K->boot_info();
	if (!b->pack || !b->pack_bytes) return 0;
	const u8 *p = (const u8 *)b->pack; u32 count = *(const u32 *)(p + 16);
	char want[13]; u32 n = 0;
	while (word[n] && n < 8) { char c = word[n]; want[n++] = c >= 'a' && c <= 'z' ? (char)(c - 32) : c; }
	want[n++] = '.'; want[n++] = 'M'; want[n++] = 'O'; want[n++] = 'D';
	for (u32 i = 0; i < count; i++) {
		const char *name = (const char *)(p + 64 + i * 20); u32 k = 0;
		while (k < n && name[k] == want[k]) k++;
		if (k == n && (n == 12 || !name[n])) return 1;
	}
	return 0;
}
static const u8 *pack_entry(const char *name, u32 *bytes) {
	const struct BootInfo *b = K->boot_info();
	if (!b->pack || !b->pack_bytes) return 0;
	const u8 *p = (const u8 *)b->pack; u32 count = *(const u32 *)(p + 16);
	for (u32 i = 0; i < count; i++) {
		const char *n = (const char *)(p + 64 + i * 20); u32 k = 0;
		while (name[k] && n[k] == name[k]) k++;
		if (!name[k] && (k == 12 || !n[k])) { *bytes = *(const u32 *)(p + 64 + i * 20 + 16); return p + *(const u32 *)(p + 64 + i * 20 + 12); }
	}
	return 0;
}
/* The minimised programs, in the footer (include/minimo.h): a click brings one back. */
/* The volume, before "F1 Inicio" (2026-12-24, include/volumen.h). */
static u32 vol_x(void) { struct Volumen *v = volumen(K, W); return v ? W - 274 - v->ancho : W - 270; }
static u32 vol_y(void) { u32 top = H * 94 / 100; return top + (H - top) / 2 - 14; }
static void draw_vol(void) {
	struct Volumen *v = volumen(K, W); if (!v) return;
	fill(vol_x(), H * 94 / 100, vol_x() + v->ancho, H, 0x031724); v->pinta(BB, W, H, vol_x(), vol_y()); vol_visto = v->clave();
}
static struct Minimo *mins(void) { struct Minimo *m = (struct Minimo *)K->find("ventana.min"); return m && m->magic == MINIMO_MAGIC ? m : 0; }
static u32 chip_n, chip_w, chip_id[MINIMO_MAX + 5];
/* The ones that are put away in their own way: the AI, the browser and QBASIC. */
static const struct {char name[16], word[8], args[20];} OWN[5] = {{"Asistente", "ia", "ventana lama"}, {"Navegador", "nav", "lama"}, {"QBASIC", "qbasic", "lama"},
	{"Automatizaci\242n", "ia", "autonomo lama"}, {"Investigaci\242n", "ia", "investigacion lama"}};
static int own_away(u32 i) { if (i == 0) return K->find("ia.minimizada") != 0; if (i == 1) return K->find("nav.estado") != 0; if (i >= 3) return K->find("ia.estudio") == i - 2; const volatile int *v = (const volatile int *)K->find("qbasic.vivas"); return v && *v > 0; }
static void draw_chips(void) {
	struct Minimo *m = mins(); u32 top = H * 94 / 100; chip_n = 0;
	draw_vol();
	for (u32 i = 0; m && i < MINIMO_MAX; i++) if (m->v[i].estado == 2) chip_id[chip_n++] = i;
	for (u32 i = 0; i < 5; i++) if (own_away(i)) chip_id[chip_n++] = 100 + i;
	if (!chip_n) return;
	chip_w = (vol_x() - 210) / chip_n; if (chip_w > 190) chip_w = 190;
	for (u32 n = 0; n < chip_n; n++) {
		u32 x = 210 + n * chip_w, e = x + chip_w - 8;
		fill(x, top + 5, e, H - 5, 0x19cfff); fill(x + 1, top + 6, e - 1, H - 6, 0x0b3a52);
		text(x + 8, top + (H - top) / 2 - 8, chip_w - 20, chip_id[n] >= 100 ? OWN[chip_id[n] - 100].name : m->v[chip_id[n]].titulo, 0, 0xffffff);
	}
}
static void redraw_all(void) {
	for (u64 i = 0; i < (u64)W * H; i++) BB[i] = LB[i];
	lama_card(selected); draw_chips();
	flush(0, 0, W, H);
	draw_message();
}
/* Red > Conexiones: RED.MOD only writes on the console, so the lama shows the state itself on its message line. */
static char net_text[160];
static u32 put_s(u32 n, const char *t) { while (*t && n < sizeof net_text - 1) net_text[n++] = *t++; net_text[n] = 0; return n; }
static u32 put_u(u32 n, u64 v) { char d[24]; u32 k = 0; do d[k++] = (char)('0' + v % 10); while (v /= 10); while (k && n < sizeof net_text - 1) net_text[n++] = d[--k]; net_text[n] = 0; return n; }
static u32 put_ip(u32 n, u32 ip) { for (int i = 3; i >= 0; i--) { n = put_u(n, (ip >> (i * 8)) & 255); if (i) n = put_s(n, "."); } return n; }
static const char *net_state(void) {
	if (!K->find("red")) { K->run("red", "lama"); redraw_all(); }   /* RED.MOD writes on the console: draw over it */
	const struct Tarjeta *t = (const struct Tarjeta *)K->find("tarjeta");
	const struct Red *r = (const struct Red *)K->find("red");
	u32 n = 0;
	if (!t || t->magic != TARJETA_MAGIC) return "Red: no se ha encontrado la tarjeta de red.";
	n = put_s(n, t->state == 2 && t->link ? "Red conectada" : t->state == 2 ? "Red sin cable (sin enlace)" : "Red parada");
	if (t->state != 2) { n = put_s(n, ": estado "); n = put_u(n, t->state); n = put_s(n, " error "); n = put_u(n, t->error); }
	if (r && r->magic == RED_MAGIC) { n = put_s(n, "   IP "); n = put_ip(n, r->ip); n = put_s(n, "   puerta "); n = put_ip(n, r->gateway); n = put_s(n, "   DNS "); n = put_ip(n, r->dns); }
	n = put_s(n, "   enviadas "); n = put_u(n, t->tx); n = put_s(n, " recibidas "); n = put_u(n, t->rx);
	return net_text;
}
/* A module that only writes on the console: its text on a clear screen until a key or a click. */
static volatile struct Raton *M;
static void (*usb_scan)(void);
static void run_text(const char *label, const char *word, const char *args) {
	K->cls();
	K->print(idioma_tr_consola(K, label)); K->print("\n\n");
	K->run(word, args);
	K->print("\n"); K->print(idioma_tr_consola(K, "Hecho.")); K->print("\n\n"); K->print(idioma_tr_consola(K, "Pulsa una tecla o haz clic para volver a las lamas.")); K->print("\n");
	while (K->trykey() >= 0) {}
	if (tk) tk_tail = tk->head;
	u32 buttons = M ? M->buttons : 0;
	u64 last = K->ticks();
	for (;;) {
		if (K->trykey() >= 0) break;
		if (tk && tk_tail != tk->head) break;
		if (M) { u32 b = M->buttons; if ((b & 1) && !(buttons & 1)) break; buttons = b; }
		if (K->ticks() - last >= 1000) { last = K->ticks(); if (usb_scan) usb_scan(); }
		__asm__ volatile("hlt");
	}
}
/* The program closed, or was minimised: the lamas again. 1 = it was closed with F1 (Inicio). */
static int lamas_again(void) {
	while (K->trykey() >= 0) {}             /* what was typed inside the program stays there */
	if (tk) tk_tail = tk->head;
	message = 0;
	redraw_all();
	if (K->find("lamas.f1")) { K->publish("lamas.f1", 0); return 1; }   /* a page closed with F1: Inicio */
	return 0;
}
static int same_word(const char *a, const char *b) { while (*a && *a == *b) { a++; b++; } return *a == *b; }
/* These have their own way of being put away (their "-" leaves them in memory), or are not windows. */
static int runs_here(const char *w) { static const char own[6][8] = {"ia", "nav", "linux", "qbasic", "salir", "red"}; for (u32 i = 0; i < 6; i++) if (same_word(w, own[i])) return 1; return !mins(); }
/* What an option does. 0 = stay, 1 = back to Inicio, 2 = console. */
static int action(void) {
	u32 id = selected, opt = option;
	if (id == 9 && opt == 0) return 1;
	if (id == 4 && opt == 0) return 2;
	const char *word = lama_module[id][opt];
	if (id == 6 && opt == 0) { message = net_state(); draw_message(); return 0; }
	if (word[0] && has_module(word)) {
		pointer_hide();
		K->publish("lamas.f1", 0); K->publish("lamas.dentro", 1);   /* for the voice mode: how to close what is open */
		const char *arg = lama_args[id][opt];
		if (arg[0] == '!') run_text(lama_options[id][opt], word, arg + 1);
		else if (runs_here(word) && !(mins() && word[0] == 'l' && arg[0] == 'w' && arg[1] == 'k')) K->run(word, arg);   /* wk, the browser, minimises (2026-12-23) */
		else mins()->lanzar(word, arg, lama_options[id][opt]);
		K->publish("lamas.dentro", 0);
		int f1 = lamas_again();
		/* The AI's windows tell which function key closed them: F1 is Inicio. */
		if (id == 0 && word[0] == 'i') { const struct Ia *a = (const struct Ia *)K->find("ia"); if (a && a->magic == IA_SRV_MAGIC && a->tecla == TK_F1) return 1; }
		return f1;
	}
	message = "M\242dulo pendiente: a\243n no est\240 adaptado al n\243cleo nuevo. F1 vuelve a Inicio.";
	draw_message();
	return 0;
}

u64 mod_main(const struct Kapi *k, const char *args) {
	(void)args;
	K = k;
	if (!KAPI_HAS(k, keep)) { k->print("LAMAS necesita una tabla de enlaces mas nueva.\n"); return 1; }
	F = (const struct Fuentes *)k->find("interfaz.fuentes");
	if (!F || F->magic != FUENTES_MAGIC) { k->print("LAMAS: se abre desde la interfaz (F4).\n"); return 1; }
	u32 bytes = 0;
	LA = pack_entry("LAMAS", &bytes);
	if (!LA || bytes != 306328 || *(const u64 *)LA != 0x32415441444d414cull || *(const u32 *)(LA + 12) != LAMA_W || *(const u32 *)(LA + 16) != LAMA_H || *(const u32 *)(LA + 32) != 80704) {
		k->print("LAMAS: falta el dibujo de las lamas (LAMAS) en el paquete.\n"); return 1;
	}
	const struct BootInfo *b = k->boot_info();
	W = b->width; H = b->height; PITCH = b->pitch; FB = (volatile u8 *)b->framebuffer;
	u64 pages = ((u64)W * H * 4 + 4095) / 4096;
	BB = k->alloc(pages); LB = k->alloc(pages);
	if (!BB || !LB) { k->print("LAMAS: sin memoria.\n"); return 1; }
	lama_base();
	selected = 0; option = 0; message = 0;
	lama_card(selected); draw_chips();
	flush(0, 0, W, H);
	volatile struct Raton *m = (volatile struct Raton *)k->find("raton");
	M = m;
	tk = (volatile struct Teclas *)k->find("teclas");
	volatile struct Teclas *t = tk;
	usb_scan = (void (*)(void))k->find("usb.buscar");
	tk_tail = t ? t->head : 0;
	u32 buttons = m ? m->buttons : 0;
	u64 seen = m ? m->packets : 0, last = k->ticks();
	if (m && m->ready) pointer_show(m->x, m->y);
	int result = 0;
	for (;;) {
		int act = -1;
		if (m && m->packets != seen) {
			seen = m->packets;
			int x = m->x, y = m->y;
			u32 b2 = m->buttons, down = (b2 & 1) && !(buttons & 1);
			buttons = b2;
			if (x != px || y != py) { pointer_hide(); pointer_show(x, y); }
			if (vol_raton(volumen(K, W), (int)vol_x(), (int)vol_y(), x, y, b2, down)) down = 0;
			if (down) {
				pointer_hide();
				/* The footer: Inicio on the left, Consola on the right (2026-11-27: both went to Inicio). */
				if ((u32)y >= H * 94 / 100) { if ((u32)x < 200) act = 1; else if ((u32)x >= W - 260) act = (u32)x < foot_bar() ? 1 : 2;
					else if (chip_n && (u32)x >= 210 && ((u32)x - 210) / chip_w < chip_n) { K->publish("lamas.f1", 0); { u32 id = chip_id[((u32)x - 210) / chip_w]; if (id >= 100) K->run(OWN[id - 100].word, OWN[id - 100].args); else mins()->volver(id); } if (lamas_again()) act = 1; seen = m->packets; buttons = m->buttons; x = m->x; y = m->y; }
				}
				else if ((u32)y < H * 85 / 100) for (u32 i = 0; i < 10; i++) if ((u32)x >= lama_left(i) && (u32)x < lama_left(i + 1)) {
					if (i != selected) select_lama(i);
					else if ((u32)y >= H * 18 / 100) { u32 row = ((u32)y - H * 18 / 100) / (H * 52 / 1000); if (row < lama_counts[i]) { option = row; show_card(); act = action(); seen = m->packets; buttons = m->buttons; x = m->x; y = m->y; } }
					break;
				}
				pointer_show(x, y);
			}
		}
		{ struct Volumen *v = volumen(K, W); if (v && v->clave() != vol_visto) { pointer_hide(); draw_vol(); flush(vol_x(), H * 94 / 100, v->ancho, H - H * 94 / 100); if (m && m->ready) pointer_show(m->x, m->y); } }
		while (t && tk_tail != t->head) {
			u8 c = t->ring[tk_tail & 63]; tk_tail++;
			pointer_hide();
			if (c == TK_RIGHT) select_lama((selected + 1) % 10);
			else if (c == TK_LEFT) select_lama((selected + 9) % 10);
			else if (c == TK_DOWN) { option = (option + 1) % lama_counts[selected]; show_card(); }
			else if (c == TK_UP) { option = option ? option - 1 : lama_counts[selected] - 1u; show_card(); }
			if (m && m->ready) pointer_show(m->x, m->y);
		}
		long c = k->trykey();
		if (c == 27) act = 2;
		else if (c == 5) act = 1;                       /* F1, as the console gives it */
		else if (c == 9) { pointer_hide(); select_lama((selected + 1) % 10); if (m && m->ready) pointer_show(m->x, m->y); }
		/* The click that closed or minimised the program is not one on the lamas. */
		else if (c == 10) { pointer_hide(); act = action(); if (m) { seen = m->packets; buttons = m->buttons; } if (m && m->ready) pointer_show(m->x, m->y); }
		if (act == 1 || act == 2) { result = act - 1; break; }
		if (c < 0) {
			if (k->ticks() - last >= 1000) { last = k->ticks(); if (usb_scan) usb_scan(); }
			__asm__ volatile("hlt");
		}
	}
	pointer_hide();
	k->free(BB, pages); k->free(LB, pages);
	/* The interface reads this after the call: a value, not a pointer, because this module leaves memory. */
	k->publish("lamas.consola", result ? 1 : 0);
	return 0;
}
