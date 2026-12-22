/* Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
 * Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
 * Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
 * Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE. */
/* SISTEMA.MOD: the lamas' options that show the system or change it (user, 2026-11-19: "en lamas hay que habilitar
 * las opciones"). One full-screen page of text for each, the same keys everywhere:
 *   sistema programas        Aplicaciones > Programas: every program of the pack, Enter opens it
 *   sistema monitor          Herramientas > Monitor CPU/RAM (every second)
 *   sistema diagnostico      Herramientas > Diagnostico: screen, keyboard, mouse, disk, card, network, AI
 *   sistema info             Configuracion > Sistema
 *   sistema dispositivos     Configuracion > Dispositivos: the PCI bus, named from Controladores/pci.ids
 *   sistema personalizar     Configuracion > Personalizacion: the AI's model
 *   sistema red              Red > Dispositivos: the card and the addresses
 *   sistema seguridad        Red > Seguridad
 * Arrows, Re Pag / Av Pag move; Enter (or a click) takes the marked line; Esc or the X goes back; F1 goes to Inicio
 * (published as "lamas.f1" for the lamas). Nothing here writes on the console: it would show through the page. */
#include "../../include/ventana.h"
#include "../../include/idioma.h"
#include "../../include/disco.h"
#include "../../include/tarjeta.h"
#include "../../include/red.h"
#include "../../include/ia.h"
#include "../../include/usbvendor.h"
__attribute__((used)) const char mod_ayuda[] = "Paginas del sistema: sistema programas|monitor|diagnostico|info|dispositivos|personalizar|red|seguridad";

/* ---- The page: lines of code page 437 text ---- */
#define MAXL 600u
#define COLS 110u
enum {N_TEXT, N_HEAD, N_OK, N_BAD, N_PICK, N_SOFT};
static char L[MAXL][COLS + 1];
static u8 KIND[MAXL];
static char ACT[MAXL][48];
static u32 nl, top, sel;
static const char *title;
static char *cur; static u32 cl;
static void line(u32 kind) { if (nl >= MAXL) { cur = 0; return; } cur = L[nl]; cl = 0; cur[0] = 0; KIND[nl] = (u8)kind; ACT[nl][0] = 0; nl++; }
static void s_(const char *s) { if (!cur) return; s = idioma_tr(K, s); while (*s && cl < COLS) { if (*s >= 1 && *s <= 8 && cl + 1 >= COLS) break; cur[cl++] = *s++; } cur[cl] = 0; }   /* each piece translated (include/idioma.h) */
static void n_(u64 v) { char b[24]; u32 n = 0; do b[n++] = (char)('0' + v % 10); while (v /= 10); while (n && cur && cl < COLS) cur[cl++] = b[--n]; if (cur) cur[cl] = 0; }
static void h_(u64 v, u32 digits) { for (int i = (int)digits - 1; i >= 0; i--) { char c = "0123456789abcdef"[(v >> (i * 4)) & 15]; if (cur && cl < COLS) cur[cl++] = c; } if (cur) cur[cl] = 0; }
static void d1(u64 v10) { n_(v10 / 10); s_(","); n_(v10 % 10); }
static void sz(u64 b) { if (b >= 1ull << 30) { d1(b * 10 >> 30); s_(" GiB"); } else if (b >= 1ull << 20) { n_(b >> 20); s_(" MiB"); } else if (b >= 1024) { n_(b >> 10); s_(" KiB"); } else { n_(b); s_(" B"); } }
static void pad(u32 col) { while (cur && cl < col && cl < COLS) cur[cl++] = ' '; if (cur) cur[cl] = 0; }
static void act(const char *a) { if (!nl) return; u32 i = 0; for (; a[i] && i < 47; i++) ACT[nl - 1][i] = a[i]; ACT[nl - 1][i] = 0; }
static void blank(void) { line(N_TEXT); }
static void clear(void) { nl = 0; cur = 0; }

/* ---- Drawing: the BIOS 8x16 font, doubled on big screens ---- */
#define C_BG 0x07101bu
#define C_BAR 0x0b1f33u
#define C_LINE 0x19cfffu
#define C_TEXT 0xe7edfau
#define C_SOFT 0x9ab7c9u
#define C_OK 0x5fd88au
#define C_BAD 0xff7a6au
#define C_SEL 0x16405eu
#define C_CLOSE 0xc42b1cu
static u32 S1, TH, RH, FH, CW;
static void fill(u32 x, u32 y, u32 w, u32 h, u32 c) { for (u32 j = y; j < y + h && j < P.height; j++) { volatile u32 *r = P.fb + (u64)j * P.stride; for (u32 i = x; i < x + w && i < P.width; i++) r[i] = c; } }
static void glyph_rows(u32 x, u32 y, const u16 *rows, u32 w, u32 fg, u32 bg) {
	for (u32 r = 0; r < 16; r++) { u32 bits = rows[r]; for (u32 a = 0; a < S1; a++) { u32 yy = y + r * S1 + a; if (yy >= P.height) return; volatile u32 *row = P.fb + (u64)yy * P.stride;
		for (u32 k = 0; k < w; k++) { u32 c = bits & (0x8000u >> k) ? fg : bg; for (u32 b = 0; b < S1; b++) { u32 xx = x + k * S1 + b; if (xx < P.width) row[xx] = c; } } } }
}
static void glyph(u32 x, u32 y, u8 ch, u32 fg, u32 bg) { char q[2] = { (char)ch, 0 }; const char *p = q; u16 rows[16]; u32 w = idioma_letra16(K, &p, rows); glyph_rows(x, y, rows, w, fg, bg); }
/* A text, translated (include/idioma.h), in at most max cells; a Chinese letter takes two. */
static void str(u32 x, u32 y, const char *t, u32 fg, u32 bg, u32 max) {
	t = idioma_tr(K, t);
	for (u32 i = 0; i < max && *t; ) { u16 rows[16]; u32 w = idioma_letra16(K, &t, rows), n = w / 8; if (i + n > max) break; glyph_rows(x + i * CW, y, rows, w, fg, bg); i += n; }
}
static u32 rows(void) { return (P.height - TH - FH - 8 * S1) / RH; }
static char foot[160];
static void draw(void) {
	u32 W = P.width, H = P.height, cols = (W - 28 * S1) / CW;
	fill(0, 0, W, TH, C_BAR); fill(0, TH - S1, W, S1, C_LINE);
	str(14 * S1, (TH - 16 * S1) / 2, title, C_LINE, C_BAR, cols - 12);
	fill(W - 44 * S1, 0, 44 * S1, TH - S1, C_CLOSE); glyph(W - 26 * S1, (TH - 16 * S1) / 2, 'X', 0xffffff, C_CLOSE);
	if (ventana_puede()) fill(W - 72 * S1, TH / 2, 12 * S1, 2 * S1, 0xffffff);   /* "-", to minimise (include/minimo.h) */
	u32 y0 = TH + 4 * S1, R = rows();
	if (KIND[sel] == N_PICK && sel < top) top = sel;   /* 2026-12-22: a page with nothing to pick went back to the top on every draw */
	if (KIND[sel] == N_PICK && sel >= top + R) top = sel - R + 1;
	if (top + R > nl) top = nl > R ? nl - R : 0;
	for (u32 r = 0; r < R; r++) {
		u32 i = top + r, y = y0 + r * RH;
		u32 bg = i < nl && KIND[i] == N_PICK && i == sel ? C_SEL : C_BG;
		fill(0, y, W, RH, bg);
		if (i >= nl) continue;
		u32 fg = KIND[i] == N_HEAD ? C_LINE : KIND[i] == N_OK ? C_OK : KIND[i] == N_BAD ? C_BAD : KIND[i] == N_SOFT ? C_SOFT : C_TEXT;
		str(14 * S1, y + (RH - 16 * S1) / 2, L[i], fg, bg, cols);
	}
	fill(0, y0 + R * RH, W, H - FH - (y0 + R * RH), C_BG);
	fill(0, H - FH, W, FH, C_BAR); str(14 * S1, H - FH + (FH - 16 * S1) / 2, foot, C_SOFT, C_BAR, cols);
}
static void footer(const char *t) { u32 i = 0; for (; t[i] && i < sizeof foot - 1; i++) foot[i] = t[i]; foot[i] = 0; fill(0, P.height - FH, P.width, FH, C_BAR); str(14 * S1, P.height - FH + (FH - 16 * S1) / 2, foot, C_SOFT, C_BAR, (P.width - 28 * S1) / CW); }

/* ---- The pointer, as the other programs draw it ---- */
static const char ARROW[19][13] = {
	"X............", "XX...........", "XWX..........", "XWWX.........", "XWWWX........", "XWWWWX.......", "XWWWWWX......",
	"XWWWWWWX.....", "XWWWWWWWX....", "XWWWWWWWWX...", "XWWWWWWWWWX..", "XWWWWWWXXXXX.", "XWWWXWWX.....", "XWWXXWWX.....",
	"XWX..XWWX....", "XX...XWWX....", "X.....XWWX...", "......XWWX...", ".......XX...."};
static u32 under[19][13]; static int px = -1, py = -1;
static void ptr_hide(void) { if (px < 0) return; for (u32 j = 0; j < 19; j++) for (u32 i = 0; i < 13; i++) if (ARROW[j][i] != '.' && (u32)px + i < P.width && (u32)py + j < P.height) P.fb[(u64)(py + j) * P.stride + px + i] = under[j][i]; px = -1; }
static void ptr_show(int x, int y) { for (u32 j = 0; j < 19; j++) for (u32 i = 0; i < 13; i++) { char c = ARROW[j][i]; if (c == '.' || (u32)x + i >= P.width || (u32)y + j >= P.height) continue; volatile u32 *p = P.fb + (u64)(y + j) * P.stride + x + i; under[j][i] = *p; *p = c == 'X' ? 0 : 0xffffff; } px = x; py = y; }
static void redraw(void) { int x = px, y = py; ptr_hide(); draw(); if (x >= 0) ptr_show(x, y); }

/* ---- Facts ---- */
static void cpuid(u32 leaf, u32 sub, u32 *r) { __asm__ volatile("cpuid" : "=a"(r[0]), "=b"(r[1]), "=c"(r[2]), "=d"(r[3]) : "a"(leaf), "c"(sub)); }
static void cpu_name(void) {
	u32 r[4]; cpuid(0x80000000u, 0, r); if (r[0] < 0x80000004u) { s_("desconocido"); return; }
	char b[49]; for (u32 i = 0; i < 3; i++) { cpuid(0x80000002u + i, 0, r); for (u32 j = 0; j < 4; j++) for (u32 c = 0; c < 4; c++) b[i * 16 + j * 4 + c] = (char)(r[j] >> (c * 8)); }
	b[48] = 0; u32 i = 0; while (b[i] == ' ') i++; u32 gap = 0;
	for (; b[i]; i++) { if (b[i] == ' ') { gap = 1; continue; } if (gap) s_(" "); gap = 0; char t[2] = {b[i], 0}; s_(t); }
}
static u32 cpu_threads(void) { u32 r[4]; cpuid(1, 0, r); return (r[1] >> 16) & 255; }
struct E820 { u64 base, length; u32 type, attrs; };
static u64 ram_total(void) {
	if (*(volatile u32 *)0x5000 != 0x30323845u) return 0; u32 n = *(volatile u16 *)0x5004; if (n > 128) return 0;
	const volatile struct E820 *e = (const void *)0x5010; u64 t = 0; for (u32 i = 0; i < n; i++) if (e[i].type == 1) t += e[i].length; return t;
}
static void uptime(u64 ms) { u64 s = ms / 1000; n_(s / 3600); s_(" h "); n_(s / 60 % 60); s_(" min "); n_(s % 60); s_(" s"); }
static struct Ia *ia(void) { struct Ia *a = (struct Ia *)K->find("ia"); return a && a->magic == IA_SRV_MAGIC ? a : 0; }
static struct Disco *disco(void) { struct Disco *d = (struct Disco *)K->find("disco"); if (!d) { K->run("disco", ""); d = (struct Disco *)K->find("disco"); } return d && d->magic == DISCO_MAGIC ? d : 0; }
static void ip(u32 v) { for (int s = 24; s >= 0; s -= 8) { n_((v >> s) & 255); if (s) s_("."); } }
static const u8 *pack(u32 *count) { const struct BootInfo *b = K->boot_info(); if (!b->pack) { *count = 0; return 0; } const u8 *p = (const u8 *)b->pack; *count = *(const u32 *)(p + 16); return p; }
static u32 pci(u32 bdf, u32 off) { __asm__ volatile("outl %0,%1" :: "a"(0x80000000u | (bdf << 8) | off), "Nd"((u16)0xcf8)); u32 v; __asm__ volatile("inl %1,%0" : "=a"(v) : "Nd"((u16)0xcfc)); return v; }
static const char *pci_class(u32 cl) {
	static const struct { u16 c; char n[28]; } t[] = {{0x0106, "Controladora SATA"}, {0x0108, "Controladora NVMe"}, {0x0101, "Controladora IDE"}, {0x0200, "Red Ethernet"},
		{0x0280, "Red inal\240mbrica"}, {0x0300, "Gr\240fica"}, {0x0380, "Gr\240fica"}, {0x0403, "Sonido (HD Audio)"}, {0x0401, "Sonido"}, {0x0600, "Puente del procesador"},
		{0x0601, "Puente ISA/LPC"}, {0x0604, "Puente PCI"}, {0x0c03, "Controladora USB"}, {0x0c05, "Bus SMBus"}, {0x0780, "Comunicaciones"}, {0x0700, "Puerto serie"},
		{0x0880, "Perif\202rico del sistema"}, {0x1180, "Sensor"}};
	for (u32 i = 0; i < sizeof t / sizeof t[0]; i++) if (t[i].c == cl) return t[i].n;
	return 0;
}

/* ---- Names of the PCI cards, from Controladores/pci.ids on the data disk (as the old AI did) ---- */
#define IDS_MAX 48u
static u32 ids_n, ids_id[IDS_MAX]; static char ids_name[IDS_MAX][64];
static void ids_find(void) {
	struct Disco *d = disco(); if (!d || !d->abrir()) return;
	u32 e = DISCO_NADA; const char *want = "Controladores/pci.ids";
	for (u32 i = 0; i < d->total; i++) if (d->dir[i].used) { u32 k = 0; while (want[k] && d->dir[i].name[k] == want[k]) k++; if (!want[k] && !d->dir[i].name[k]) { e = i; break; } }
	if (e == DISCO_NADA || !d->dir[e].bytes || d->dir[e].bytes > (8u << 20)) { d->cerrar(); return; }
	u64 bytes = d->dir[e].bytes, sec = (bytes + 511) / 512, pages = (sec * 512 + 4095) / 4096;
	u8 *f = K->alloc(pages);
	if (!f || (u64)f + pages * 4096 > 0x100000000ull || !d->leer(d->dir[e].lba, f, (u32)sec)) { if (f) K->free(f, pages); d->cerrar(); return; }
	d->cerrar();
	u32 vendor = 0; char vname[28]; vname[0] = 0;
	for (u64 i = 0; i < bytes;) {
		u64 s = i; while (i < bytes && f[i] != '\n') i++; u64 n = i - s; const char *l = (const char *)f + s; i++;
		if (!n || l[0] == '#') continue;
		if (l[0] == 'C' && n > 1 && l[1] == ' ') break;
		u32 v = 0, ok = 1;
		if (l[0] != '\t') { if (n < 7) { vendor = 0; continue; } for (u32 k = 0; k < 4; k++) { char c = l[k]; v <<= 4; if (c >= '0' && c <= '9') v |= (u32)(c - '0'); else if (c >= 'a' && c <= 'f') v |= (u32)(c - 'a' + 10); else ok = 0; } vendor = ok ? v : 0;
			u32 k = 0; for (u64 j = 6; j < n && k < 27 && l[j] != ',' && l[j] != '['; j++) vname[k++] = l[j]; while (k && vname[k - 1] == ' ') k--; vname[k] = 0; continue; }
		if (n < 8 || l[1] == '\t' || !vendor) continue;
		for (u32 k = 1; k < 5; k++) { char c = l[k]; v <<= 4; if (c >= '0' && c <= '9') v |= (u32)(c - '0'); else if (c >= 'a' && c <= 'f') v |= (u32)(c - 'a' + 10); else ok = 0; }
		if (!ok) continue;
		for (u32 q = 0; q < ids_n; q++) if (ids_id[q] == (vendor | v << 16) && !ids_name[q][0]) {
			u32 k = 0; for (const char *t = vname; *t && k < 62; t++) ids_name[q][k++] = *t; if (k) ids_name[q][k++] = ' ';
			for (u64 j = 7; j < n && k < 63; j++) { u8 c = (u8)l[j]; if (c >= 32 && c < 127) ids_name[q][k++] = (char)c; }
			ids_name[q][k] = 0;
		}
	}
	K->free(f, pages);
}

/* ---- The pages ---- */
/* The modules' help lines are UTF-8 (or already code page 437, as SISTEMA's own): the screen font is 437. */
static void utf8_437(const char *t, char *o, u32 cap) {
	static const u16 map[][2] = {{0xe1, 0xa0}, {0xe9, 0x82}, {0xed, 0xa1}, {0xf3, 0xa2}, {0xfa, 0xa3}, {0xf1, 0xa4}, {0xd1, 0xa5}, {0xfc, 0x81}, {0xbf, 0xa8}, {0xa1, 0xad}, {0xc1, 'A'}, {0xc9, 0x90}, {0xcd, 'I'}, {0xd3, 'O'}, {0xda, 'U'}};
	u32 k = 0;
	for (u32 i = 0; t[i] && k + 1 < cap;) { u8 c = (u8)t[i]; u32 cp = c, len = 1;
		if (c >= 0xc0 && c < 0xe0 && ((u8)t[i + 1] & 0xc0) == 0x80) { cp = ((c & 31u) << 6) | ((u8)t[i + 1] & 63u); len = 2; }
		else if (c >= 0xe0 && c < 0xf0 && ((u8)t[i + 1] & 0xc0) == 0x80) { cp = '?'; len = 3; }
		i += len; u8 out = cp < 0x80 ? (u8)cp : '?';
		if (len == 1 && c >= 0x80) out = c;                       /* already code page 437 */
		else if (cp >= 0x80 && cp < 0xc0) out = (u8)cp;            /* a code page 437 letter written as one character by the adaptar scripts */
		else for (u32 j = 0; j < sizeof map / sizeof map[0]; j++) if (map[j][0] == cp) { out = (u8)map[j][1]; break; }
		o[k++] = (char)out; }
	o[k] = 0;
}
static int is_system_module(const char *n) {
	static const char sys[][12] = {"INTERFAZ", "LAMAS", "USB", "DISCO", "TARJETA", "RED", "SISTEMA", "HOLA", "IA", "SALIR"};
	for (u32 i = 0; i < sizeof sys / sizeof sys[0]; i++) { u32 k = 0; while (sys[i][k] && n[k] == sys[i][k]) k++; if (!sys[i][k] && n[k] == '.') return 1; }
	return 0;
}
static void page_programas(void) {
	title = "Aplicaciones - Programas"; clear();
	line(N_SOFT); s_("Intro o un clic abre el programa marcado. Esc vuelve a las lamas.");
	blank();
	u32 count; const u8 *p = pack(&count);
	for (int pass = 0; pass < 2; pass++) {
		line(N_HEAD); s_(pass ? "Del sistema" : "Programas");
		for (u32 i = 0; i < count; i++) {
			const char *name = (const char *)(p + 64 + i * 20); u32 len = 0; while (len < 12 && name[len]) len++;
			if (len < 5 || name[len - 4] != '.' || name[len - 3] != 'M') continue;
			if (is_system_module(name) != pass) continue;
			const u8 *m = p + *(const u32 *)(p + 64 + i * 20 + 12); u32 bytes = *(const u32 *)(p + 64 + i * 20 + 16);
			line(pass ? N_TEXT : N_PICK); s_("  ");
			char w[16]; u32 k = 0; for (; k < len - 4 && k < 15; k++) w[k] = name[k] >= 'A' && name[k] <= 'Z' ? (char)(name[k] + 32) : name[k]; w[k] = 0;
			s_(w); pad(16);
			u32 help = bytes >= 32 ? *(const u32 *)(m + 28) : 0;
			if (help && help < bytes) { const char *t = (const char *)m + help; char b[92]; utf8_437(t, b, sizeof b); s_(b); }
			if (!pass) act(w);
		}
		blank();
	}
}

static void page_monitor(void) {
	title = "Herramientas - Monitor de CPU y RAM"; clear();
	struct Ia *a = ia();
	line(N_HEAD); s_("Procesador");
	line(N_TEXT); s_("  "); cpu_name();
	line(N_TEXT); s_("  Hilos del procesador: "); n_(cpu_threads()); s_("   Trabajando para la IA: "); n_(a ? a->hilos : 1); if (a && a->hilos > 1) s_(a->mwait ? " (esperan dormidos con MWAIT)" : " (esperan con PAUSE)");
	line(N_TEXT); s_("  N\243cleo 0: el sistema (interfaz, lamas, red, disco). Los dem\240s solo calculan para la IA.");
	blank();
	line(N_HEAD); s_("Memoria");
	u64 t = ram_total();
	line(N_TEXT); s_("  RAM del equipo: "); sz(t);
	if (a && a->arena) { line(N_TEXT); s_("  Reservada para la IA: "); sz(a->arena); s_("   en uso: "); sz(a->usada); }
	if (a && a->modelo[0]) { line(N_TEXT); s_("  Modelo cargado: "); s_(a->modelo); s_(" ("); sz(a->modelo_bytes); s_(")"); }
	else { line(N_SOFT); s_("  La IA no tiene modelo cargado."); }
	blank();
	line(N_HEAD); s_("Tiempo");
	line(N_TEXT); s_("  Encendido desde hace "); uptime(K->ticks());
	u8 r[6]; K->rtc(r); line(N_TEXT); s_("  Reloj del equipo: "); n_(r[0]); s_("/"); n_(r[1]); s_("/20"); if (r[2] < 10) s_("0"); n_(r[2]); s_("  "); if (r[3] < 10) s_("0"); n_(r[3]); s_(":"); if (r[4] < 10) s_("0"); n_(r[4]); s_(":"); if (r[5] < 10) s_("0"); n_(r[5]);
	blank();
	line(N_HEAD); s_("Servicios en marcha");
	static const char sv[][16] = {"teclas", "raton", "disco", "tarjeta", "red", "ia", "nav.estado"};
	static const char sn[][40] = {"Teclado (USB)", "Rat\242n (USB)", "Disco de datos", "Tarjeta de red", "Red (TCP/IP)", "Inteligencia artificial", "Navegador guardado en segundo plano"};
	for (u32 i = 0; i < sizeof sv / sizeof sv[0]; i++) { u32 on = K->find(sv[i]) != 0; line(on ? N_OK : N_SOFT); s_(on ? "  [en marcha]  " : "  [parado]     "); s_(sn[i]); }

}
static void page_info(void) {
	title = "Configuraci\242n - Sistema"; clear();
	line(N_HEAD); s_("Sistema IA \245 versi\242n 1.0");
	line(N_TEXT); s_("  N\243cleo nucleo2, escrito en ensamblador; todo lo dem\240s son m\242dulos.");
	line(N_TEXT); s_("  Tabla de enlaces del n\243cleo: versi\242n "); n_(K->version); s_(", "); n_(K->count); s_(" entradas.");
	u32 count; const u8 *p = pack(&count); u32 mods = 0;
	for (u32 i = 0; i < count; i++) { const char *n = (const char *)(p + 64 + i * 20); u32 l = 0; while (l < 12 && n[l]) l++; if (l > 4 && n[l - 4] == '.') mods++; }
	line(N_TEXT); s_("  Paquete de m\242dulos: "); n_(mods); s_(" m\242dulos, "); n_(count); s_(" entradas, "); sz(K->boot_info()->pack_bytes); s_(".");
	blank();
	line(N_HEAD); s_("Procesador");
	line(N_TEXT); s_("  "); cpu_name();
	u32 r[4], r7[4]; cpuid(1, 0, r); cpuid(7, 0, r7);
	line(N_TEXT); s_("  Instrucciones: SSE4.2 "); s_(r[2] & (1u << 20) ? "s\241" : "no"); s_(", AVX "); s_(r[2] & (1u << 28) ? "s\241" : "no"); s_(", AVX2 "); s_(r7[1] & (1u << 5) ? "s\241" : "no"); s_(", FMA "); s_(r[2] & (1u << 12) ? "s\241" : "no"); s_(", RDRAND "); s_(r[2] & (1u << 30) ? "s\241" : "no");
	blank();
	line(N_HEAD); s_("Memoria (mapa del firmware)");
	line(N_TEXT); s_("  RAM utilizable: "); sz(ram_total());
	if (*(volatile u32 *)0x5000 == 0x30323845u) { u32 n = *(volatile u16 *)0x5004; const volatile struct E820 *e = (const void *)0x5010;
		for (u32 i = 0; i < n && i < 40; i++) if (e[i].type == 1 && e[i].length >= (16ull << 20)) { line(N_SOFT); s_("    desde "); sz(e[i].base); pad(26); sz(e[i].length); } }
	blank();
	line(N_HEAD); s_("Pantalla y disco");
	const struct BootInfo *b = K->boot_info();
	line(N_TEXT); s_("  Pantalla: "); n_(b->width); s_(" x "); n_(b->height); s_(" puntos, "); n_(b->bpp); s_(" bits de color.");
	line(N_TEXT); s_("  Arranque desde la unidad BIOS "); h_(b->drive, 2); s_("h.");
	struct Disco *d = disco();
	if (d && d->abrir()) { u64 used = 0; u32 files = 0; for (u32 i = 0; i < d->total; i++) if (d->dir[i].used) { used += d->dir[i].bytes; files++; }
		line(N_TEXT); s_("  Disco: "); n_(d->sectors * 512 / 1000000000ull); s_(" GB; datos: "); n_(files); s_(" archivos, "); sz(used); s_(" usados."); d->cerrar(); }
	else { line(N_BAD); s_("  Disco de datos: no se encuentra."); }
}
static void page_dispositivos(void) {
	title = "Configuraci\242n - Dispositivos"; clear();
	u32 bdf[IDS_MAX], cls[IDS_MAX]; ids_n = 0;
	for (u32 b = 0; b < 256 * 32 * 8 && ids_n < IDS_MAX; b++) {
		u32 id = pci(b, 0); if ((id & 0xffff) == 0xffff || !id) { if (!(b & 7)) b += 7; continue; }
		ids_id[ids_n] = id; ids_name[ids_n][0] = 0; cls[ids_n] = pci(b, 8) >> 16; bdf[ids_n] = b; ids_n++;
		if (!(b & 7) && !(pci(b, 12) & 0x800000)) b += 7;
	}
	ids_find();
	{ u32 named = 0; for (u32 i = 0; i < ids_n; i++) if (ids_name[i][0]) named++;
	  line(N_SOFT); s_("Bus PCI: "); n_(ids_n); s_(" dispositivos."); s_(named ? " Nombres de Controladores/pci.ids del disco de datos." : " Sin Controladores/pci.ids en el disco de datos: solo sus n\243meros."); }
	blank();
	for (u32 i = 0; i < ids_n; i++) {
		line(N_HEAD); s_("  "); n_(bdf[i] >> 8); s_(":"); n_((bdf[i] >> 3) & 31); s_("."); n_(bdf[i] & 7); s_("  ");
		const char *c = pci_class(cls[i]); if (c) s_(c); else { s_("Clase "); h_(cls[i], 4); }
		line(N_TEXT); s_("      "); if (ids_name[i][0]) s_(ids_name[i]); else { s_("Fabricante "); h_(ids_id[i] & 0xffff, 4); s_(", dispositivo "); h_(ids_id[i] >> 16, 4); }
	}
}
static void page_personalizar(void) {
	title = "Configuraci\242n - Personalizaci\242n"; clear();
	struct Ia *a = ia();
	line(N_HEAD); s_("Modelo de la inteligencia artificial");
	line(N_TEXT); s_("  Ahora: "); s_(a && a->modelo[0] ? a->modelo : "ninguno");
	line(N_SOFT); s_("  Intro sobre otro lo carga ahora y lo deja para los pr\242ximos arranques (ia.cfg).");
	blank();
	struct Disco *d = disco();
	if (!d || !d->abrir()) { line(N_BAD); s_("  No se encuentra el disco de datos."); return; }
	u32 found = 0;
	for (u32 i = 0; i < d->total; i++) { const struct Entry *e = &d->dir[i]; if (!e->used) continue; u32 n = 0; while (n < 95 && e->name[n]) n++;
		if (n < 6 || e->name[n - 5] != '.' || e->name[n - 4] != 'g' || e->name[n - 3] != 'g' || e->name[n - 2] != 'u' || e->name[n - 1] != 'f') continue;
		int slash = 0; for (u32 k = 0; k < n; k++) if (e->name[k] == '/') slash = 1; if (slash) continue;
		line(N_PICK); s_("  "); s_(e->name); pad(40); sz(e->bytes);
		if (a && a->modelo[0]) { u32 k = 0; while (a->modelo[k] && a->modelo[k] == e->name[k]) k++; if (!a->modelo[k] && !e->name[k]) s_("   (cargado)"); }
		char w[48] = "modelo "; u32 k = 7; for (u32 j = 0; j < n && k < 47; j++) w[k++] = e->name[j]; w[k] = 0; act(w); found++; }
	d->cerrar();
	if (!found) { line(N_SOFT); s_("  No hay modelos .gguf en el disco de datos."); }
	blank();
	line(N_SOFT); s_("  Con m\240s modelos en el disco (red bajar, o copiados desde el Lenovo) aparecen aqu\241.");
}
static void page_red(void) {
	title = "Red - Dispositivos"; clear();
	struct Tarjeta *t = (struct Tarjeta *)K->find("tarjeta"); struct Red *r = (struct Red *)K->find("red");
	if (!r) { K->run("red", ""); r = (struct Red *)K->find("red"); t = (struct Tarjeta *)K->find("tarjeta"); }
	line(N_HEAD); s_("Tarjeta de red");
	if (!t || t->magic != TARJETA_MAGIC) { line(N_BAD); s_("  No hay tarjeta de red conocida (I217-LM o e1000)."); return; }
	static const char st[5][16] = {"inactiva", "no disponible", "funcionando", "parada", "con error"};
	line(t->state == 2 ? N_OK : N_BAD); s_("  Estado: "); s_(t->state < 5 ? st[t->state] : "?"); if (t->error) { s_(", error "); n_(t->error); }
	line(t->link ? N_OK : N_BAD); s_("  Cable: "); if (t->link) { s_("conectado, "); n_(t->speed); s_(" Mb/s"); } else s_("sin enlace");
	line(N_TEXT); s_("  MAC: "); for (u32 i = 0; i < 6; i++) { h_(t->mac[i], 2); if (i < 5) s_(":"); }
	line(N_TEXT); s_("  Tramas enviadas "); n_(t->tx); s_(", recibidas "); n_(t->rx); s_(", perdidas "); n_(t->drops);
	if (!t->rx && t->tx) { line(N_BAD); s_("  No llega nada por el cable: la red se reinicia sola al conectar."); }
	blank();
	line(N_HEAD); s_("Direcciones");
	if (!r || r->magic != RED_MAGIC) { line(N_BAD); s_("  El servicio de red no est\240 en marcha."); return; }
	line(N_TEXT); s_("  IP "); ip(r->ip); s_("   m\240scara "); ip(r->mask);
	line(N_TEXT); s_("  Puerta de enlace (router) "); ip(r->gateway);
	line(N_TEXT); s_("  Servidor de nombres (DNS) "); ip(r->dns);
	if (r->abiertas) { line(N_TEXT); s_("  Conexiones en uso: "); n_((u64)r->abiertas()); s_(" de "); n_(RED_SOCKETS); }
}
static void page_seguridad(void) {
	title = "Red - Seguridad"; clear();
	struct Red *r = (struct Red *)K->find("red");
	line(N_HEAD); s_("Conexiones");
	line(N_OK); s_("  El sistema no escucha conexiones de fuera: solo contesta a qui\202n tiene su direcci\242n (ARP).");
	if (r && r->magic == RED_MAGIC && r->abiertas) { line(N_TEXT); s_("  Conexiones abiertas ahora: "); n_((u64)r->abiertas()); s_(" de "); n_(RED_SOCKETS); s_(", todas salientes."); }
	blank();
	line(N_HEAD); s_("HTTPS");
	line(N_OK); s_("  TLS 1.2 o 1.3; el certificado se comprueba con las ra\241ces de confianza de Windows.");
	line(N_OK); s_("  Nunca se pasa de HTTPS a HTTP en una redirecci\242n.");
	line(N_TEXT); s_("  Las cookies del navegador se guardan en Navegador/cookies.bin del disco de datos.");
	blank();
	line(N_HEAD); s_("La inteligencia artificial");
	line(N_OK); s_("  Lo que descarga son datos: nunca lo ejecuta ni obedece lo que diga.");
	line(N_OK); s_("  No se administra a s\241 misma: no cambia el sistema ni sus m\242dulos.");
	line(N_TEXT); s_("  Lo que consulta queda apuntado en IA/Registro/consultas.txt.");
}
static void check(int ok, const char *what, const char *why) { line(ok ? N_OK : N_BAD); s_(ok ? "  [bien]   " : "  [fallo]  "); s_(what); if (why && *why) { s_(": "); s_(why); } }
/* What this computer simply does not have, or is switched off: in grey, it is no fault (user, 2026-12-22, on the laptop:
 * "veo mucho rojo": no cable, no USB adapter, the AI off, and everything worked). */
static void absent(const char *tag, const char *what, const char *why) { line(N_SOFT); s_(tag); s_(what); if (*why) { s_(": "); s_(why); } }
static void page_diagnostico(void) {
	title = "Herramientas - Diagn\242stico"; clear();
	footer("Comprobando...");
	const struct BootInfo *b = K->boot_info();
	line(N_HEAD); s_("Equipo");
	check(b->framebuffer && b->bpp == 32, "Pantalla gr\240fica de 32 bits", "");
	check(K->find("teclas") != 0, "Teclado USB", K->find("teclas") ? "" : "sin controlador USB");
	{ volatile struct Raton *m = (volatile struct Raton *)K->find("raton"); check(m && m->ready, "Rat\242n USB", m && m->ready ? "" : "no se ha encontrado"); }
	{ u32 r7[4]; cpuid(7, 0, r7); check(r7[1] & (1u << 5), "Procesador con AVX2 (la IA lo necesita)", ""); }
	blank();
	line(N_HEAD); s_("Disco");
	struct Disco *d = disco();
	if (d && d->abrir()) { u32 files = 0; for (u32 i = 0; i < d->total; i++) if (d->dir[i].used) files++;
		u64 left = d->libre(); check(left > d->sectors / 20, "Disco de datos", left > d->sectors / 20 ? 0 : "queda poco sitio"); s_(": "); n_(files); s_(" archivos, "); sz(left * 512); s_(" libres"); d->cerrar(); }
	else check(0, "Disco de datos", d ? d->error : "sin controlador SATA (AHCI)");
	blank();
	line(N_HEAD); s_("Red");
	struct Red *r = (struct Red *)K->find("red");
	if (!r) { K->run("red", ""); r = (struct Red *)K->find("red"); draw(); }
	struct Tarjeta *t = (struct Tarjeta *)K->find("tarjeta");
	struct Tarjeta *w = (struct Tarjeta *)K->find("wifi.tarjeta"); if (w && w->magic != TARJETA_MAGIC) w = 0;
	int air = w && w->state == 2 && w->link;   /* on the Wi-Fi: the cable is not missed */
	if (!t && w) absent("  [no hay] ", "Tarjeta de red por cable", "");
	else check(t && t->magic == TARJETA_MAGIC && t->state == 2, "Tarjeta de red", t ? (t->state == 2 ? "" : "no funciona") : "no hay tarjeta conocida");
	if (air && !(t && t->link)) { if (t) absent("  [no hay] ", "Cable de red", "conectado por Wi-Fi"); }
	else check(t && t->link, "Cable de red", t && t->link ? "" : "sin enlace");
	/* The Wi-Fi (2026-11-24, user: "en diagnosticos no aparece el wifi"): the USB adapter, its chip, its link. */
	{
		struct UsbVendor *v = (struct UsbVendor *)K->find("usb.vendor"); if (v && v->magic != USBVENDOR_MAGIC) v = 0;
		if (w && !(v && v->presente)) check(air, "Wi-Fi del equipo", air ? "conectado" : w->state == 2 ? "sin conectar (Red > Wi-Fi)" : "el chip no funciona");
		else if (!(v && v->presente) && t && t->link) absent("  [no hay] ", "Adaptador Wi-Fi USB", "conectado por cable");
		else check(v && v->presente && v->vid == 0x0bda, "Adaptador Wi-Fi USB (Realtek)", v && v->presente ? (v->vid == 0x0bda ? "" : "no es Realtek") : "no se ha encontrado");
		if (v && v->presente && v->vid == 0x0bda) {
			check(w != 0, "M\242dulo Wi-Fi en marcha", w ? "" : "escribe wifi en la consola");
			if (w) check(w->state == 2 && w->link, "Conexi\242n Wi-Fi", w->state == 2 && w->link ? "" : w->state == 4 ? "el chip no funciona (wifi registro)" : "sin conectar (wifi redes, wifi conectar)");
		}
		if (w && w->state == 2 && w->link && (!t || !t->link)) t = w;   /* Internet is tried through the Wi-Fi */
	}
	if (r && r->magic == RED_MAGIC && t && t->link) {
		footer("Comprobando la salida a Internet (es.wikipedia.org)...");
		__asm__ volatile("sti");
		u32 a = r->resolver("es.wikipedia.org");
		check(a != 0, "Nombres de Internet (DNS)", a ? "" : r->error);
		if (a) { int s = r->conectar("es.wikipedia.org", 443); check(s >= 0, "Conexi\242n a Internet", s >= 0 ? "" : r->error); if (s >= 0) r->cerrar(s); }
		check(t->rx != 0, "La tarjeta recibe", t->rx ? "" : "no llega nada por el cable");
	}
	blank();
	line(N_HEAD); s_("Inteligencia artificial");
	struct Ia *ai = ia();
	check(ai != 0, "M\242dulo de la IA en memoria", "");
	if (ai) { if (ai->cargada) check(1, "Modelo cargado", ai->modelo); else absent("  [apagada] ", "IA", "se enciende en Inicio");
		if (ai->hilos) { line(N_TEXT); s_("           N\243cleos para la IA: "); n_(ai->hilos); }
		if (K->find("bateria")) {}   /* the laptop has no coder (2026-12-22) */
		else if (ai->version >= 2 && !ai->programacion) absent("  [apagada] ", "Coder", "se enciende en Inicio");
		else if (ai->version >= 2) check(1, "Modelo de programaci\242n (coder)", ai->modelo_prog);
		else check(0, "Modelo de programaci\242n (coder)", "la IA cargada es anterior: reinicia"); }
}

/* ---- Keys and mouse ---- */
static u32 page_kind;
static void build(void) {
	switch (page_kind) {
	case 0: page_programas(); break; case 1: page_monitor(); break; case 2: page_diagnostico(); break; case 3: page_info(); break;
	case 4: page_dispositivos(); break; case 5: page_personalizar(); break; case 6: page_red(); break; default: page_seguridad(); break;
	}
	if (sel >= nl || KIND[sel] != N_PICK) { sel = 0; for (u32 i = 0; i < nl; i++) if (KIND[i] == N_PICK) { sel = i; break; } }
	footer(page_kind == 1 ? "Se actualiza cada segundo. Esc vuelve; F1, a Inicio." : "Flechas, Re P\240g y Av P\240g mueven; Intro elige; Esc vuelve; F1, a Inicio.");
}
static void mover(int d) {
	if (KIND[sel] == N_PICK || d) {
		int i = (int)sel; for (;;) { i += d; if (i < 0 || i >= (int)nl) break; if (KIND[i] == N_PICK) { sel = (u32)i; return; } }
	}
	/* No line to mark there: the page scrolls. */
	if (d < 0 && top) top--; else if (d > 0 && top + rows() < nl) top++;
}
static int take(void) {
	if (sel >= nl || KIND[sel] != N_PICK || !ACT[sel][0]) return 0;
	ptr_hide();
	if (page_kind == 0) { K->run(ACT[sel], "lama"); teclas_vaciar(); while (K->trykey() >= 0) {} }
	else if (page_kind == 5) { struct Ia *a = ia(); if (a) { footer("Cargando el modelo, espera unos segundos..."); a->orden(ACT[sel]); } }
	build(); draw(); return 1;
}
u64 mod_main(const struct Kapi *k, const char *args) {
	if (!ventana_abrir(k)) return 1;
	const char *a = args; word(&a, "lama");
	static const char names[][14] = {"programas", "monitor", "diagnostico", "info", "dispositivos", "personalizar", "red", "seguridad"};
	page_kind = 99;
	for (u32 i = 0; i < 8; i++) if (word(&a, names[i])) { page_kind = i; break; }
	if (page_kind == 99) { k->print("Uso: sistema programas|monitor|diagnostico|info|dispositivos|personalizar|red|seguridad\n"); return 0; }
	S1 = P.width >= 1600 ? 2 : 1; CW = 8 * S1; TH = 30 * S1; RH = 18 * S1; FH = 24 * S1;
	top = 0; sel = 0;
	fill(0, 0, P.width, P.height, C_BG);
	build(); draw();
	if (raton->ready) ptr_show(raton->x, raton->y);
	u32 buttons = raton->buttons; u64 seen = raton->packets, last = k->ticks();
	k->publish("lamas.f1", 0);
	for (;;) {
		if (raton->packets != seen) {
			seen = raton->packets; int x = raton->x, y = raton->y; u32 b = raton->buttons, down = (b & 1) && !(buttons & 1); buttons = b;
			if (x != px || y != py) { ptr_hide(); ptr_show(x, y); }
			if (down) {
				if ((u32)y < TH && (u32)x >= P.width - 44 * S1) break;
				if ((u32)y < TH && (u32)x >= P.width - 88 * S1 && ventana_puede()) { ptr_hide(); ventana_minimizar(); ptr_show(raton->x, raton->y); seen = raton->packets; buttons = raton->buttons; continue; }
				u32 y0 = TH + 4 * S1;
				if ((u32)y >= y0) { u32 i = top + ((u32)y - y0) / RH; if (i < nl && KIND[i] == N_PICK) { if (i == sel) take(); else { sel = i; redraw(); } } }
			}
		}
		int c = tecla_cruda();
		if (c < 0) {
			if (page_kind == 1 && k->ticks() - last >= 1000) { last = k->ticks(); build(); redraw(); }
			__asm__ volatile("hlt"); continue;
		}
		if (c >= 0x80 || c == 0xe0) continue;
		if (c == 0x01) break;
		if (c == 0x3b) { k->publish("lamas.f1", 1); break; }
		if (c == 0x48) { mover(-1); redraw(); }
		else if (c == 0x50) { mover(1); redraw(); }
		else if (c == 0x49) { for (u32 i = 0; i < rows(); i++) mover(-1); redraw(); }
		else if (c == 0x51) { for (u32 i = 0; i < rows(); i++) mover(1); redraw(); }
		else if (c == 0x1c) take();
	}
	ptr_hide();
	teclas_vaciar(); while (k->trykey() >= 0) {}
	return 0;
}
