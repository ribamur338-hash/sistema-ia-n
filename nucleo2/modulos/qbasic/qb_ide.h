/* Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
 * Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
 * Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
 * Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE. */
/* QBASIC: the environment, as QBasic's own: the blue editor with its menu bar, dialogs to open, save and find,
 * F5 to run, F4 to see the program's screen, F1 for help on the word under the cursor. Keywords are written in
 * capitals when the cursor leaves a line. It keeps its own memory (from the host): the interpreter frees all of
 * its own when a program ends. Keys: characters, or 0x100 + scan code (arrows, F keys, Alt+letter); host->mods
 * gives Shift (1), Ctrl (2), Alt (4). */

#define ED_W 256                        /* a line holds 255 characters, as in QBasic */
static struct Ide {
	char *buf; uint16_t *len; int32_t n, cap;       /* the lines */
	int32_t cy, cx, top, left;                       /* cursor and scroll */
	int32_t sy, sx, sel;                             /* selection anchor */
	int insert, dirty, touched_line;
	char name[100];
	char *clip; int32_t clipn, clipcap;              /* clipboard: lines joined by \n */
	char find[80];
	uint16_t cell[80 * 25];
	uint32_t *rgb;
	uint32_t *shot; int shot_w, shot_h;              /* the program's last screen (F4) */
	int quit, drag, want_close;
} E;
static const struct QbHost *IH;                      /* the host as the IDE got it */
static void *ide_alloc(uint64_t n) { void *p = IH->alloc((n + 4095) & ~4095ull); return p; }
static void ide_free(void *p, uint64_t n) { if (p) IH->free(p, (n + 4095) & ~4095ull); }
static int mods(void) { return IH->mods ? IH->mods() : 0; }

/* ---- Lines ---- */
static char *L(int32_t i) { return E.buf + (int64_t)i * ED_W; }
static void ed_grow(int32_t want) {
	if (want <= E.cap) return;
	int32_t c = E.cap ? E.cap * 2 : 1024; while (c < want) c *= 2;
	char *b = ide_alloc((uint64_t)c * ED_W); uint16_t *l = ide_alloc((uint64_t)c * 2);
	if (!b || !l) { ide_free(b, (uint64_t)c * ED_W); ide_free(l, (uint64_t)c * 2); return; }
	if (E.buf) { mcpy(b, E.buf, (uint64_t)E.n * ED_W); mcpy(l, E.len, (uint64_t)E.n * 2); ide_free(E.buf, (uint64_t)E.cap * ED_W); ide_free(E.len, (uint64_t)E.cap * 2); }
	E.buf = b; E.len = l; E.cap = c;
}
static int ed_insert_line(int32_t at) {
	ed_grow(E.n + 1); if (E.n + 1 > E.cap) return 0;
	mmove(L(at + 1), L(at), (uint64_t)(E.n - at) * ED_W); mmove(E.len + at + 1, E.len + at, (uint64_t)(E.n - at) * 2);
	E.len[at] = 0; E.n++; E.dirty = 1; return 1;
}
static void ed_delete_line(int32_t at) {
	if (E.n <= 1) { E.len[0] = 0; E.dirty = 1; return; }
	mmove(L(at), L(at + 1), (uint64_t)(E.n - at - 1) * ED_W); mmove(E.len + at, E.len + at + 1, (uint64_t)(E.n - at - 1) * 2);
	E.n--; E.dirty = 1;
}
static void ed_clear(void) { ed_grow(1); E.n = 1; E.len[0] = 0; E.cy = E.cx = E.top = E.left = 0; E.sel = 0; E.dirty = 0; }
static void ed_set_text(const char *s, uint64_t n) {
	ed_clear();
	int32_t line = 0; uint64_t i = 0;
	while (i < n) {
		char c = s[i++];
		if (c == '\r') continue;
		if (c == '\n') { if (!ed_insert_line(line + 1)) break; line++; continue; }
		if (c == '\t') { while (E.len[line] < ED_W - 1) { L(line)[E.len[line]++] = ' '; if (E.len[line] % 8 == 0) break; } continue; }
		if (E.len[line] < ED_W - 1) L(line)[E.len[line]++] = c;
	}
	if (E.n > 1 && E.len[E.n - 1] == 0) E.n--;
	E.dirty = 0;
}
static uint64_t ed_text(char *o) {          /* the program as text, lines ending in \r\n; o = 0 only counts */
	uint64_t k = 0;
	for (int32_t i = 0; i < E.n; i++) { if (o) mcpy(o + k, L(i), E.len[i]); k += E.len[i]; if (o) { o[k] = '\r'; o[k + 1] = '\n'; } k += 2; }
	return k;
}

/* Keywords in capitals, outside texts and comments (QBasic does it when the cursor leaves a line). */
static void ed_capitals(int32_t y) {
	char *s = L(y); int n = E.len[y], i = 0, q = 0;
	while (i < n) {
		char c = s[i];
		if (c == '"') { q = !q; i++; continue; }
		if (q) { i++; continue; }
		if (c == '\'') break;
		if (is_alpha(c)) {
			int j = i; while (j < n && is_alnum(s[j])) j++;
			int k = kw_find(s + i, j - i), w = j - i;
			if (j < n && s[j] == '$') { k = kw_find(s + i, j - i + 1); if (k) w++; }       /* name$, line$ are variables */
			else if (j + 1 < n && s[j] == '.' && is_alpha(s[j + 1])) k = 0;                  /* next.room */
			if (k && (i == 0 || s[i - 1] != '.')) {
				for (int m = i; m < i + w; m++) s[m] = (char)up(s[m]);
				if (k == K_REM) break;
				if (k == K_DATA) break;
			}
			i = j; continue;
		}
		if (is_digit(c)) { while (i < n && (is_alnum(s[i]) || s[i] == '.')) i++; continue; }
		i++;
	}
}

/* ---- Drawing: 80x25 cells of letter and colour ---- */
enum { A_MENU = 0x70, A_MENUK = 0x7F, A_EDIT = 0x17, A_SEL = 0x71, A_FRAME = 0x17, A_TITLE = 0x71, A_STATUS = 0x30, A_BOX = 0x70, A_BOXHI = 0x07, A_SHADOW = 0x08 };
static void put(int x, int y, int c, int a) { if (x >= 0 && x < 80 && y >= 0 && y < 25) E.cell[y * 80 + x] = (uint16_t)((uint8_t)c | a << 8); }
static void puts_at(int x, int y, const char *s, int a) { while (*s) put(x++, y, (uint8_t)*s++, a); }
static void fill(int x, int y, int w, int h, int c, int a) { for (int j = 0; j < h; j++) for (int i = 0; i < w; i++) put(x + i, y + j, c, a); }
static void shadow(int x, int y, int w, int h) {
	for (int j = 1; j <= h; j++) for (int i = 0; i < 2; i++) { int p = (y + j) * 80 + x + w + i; if (x + w + i < 80 && y + j < 25) E.cell[p] = (uint16_t)((E.cell[p] & 0xFF) | A_SHADOW << 8); }
	for (int i = 2; i < w + 2; i++) { int p = (y + h) * 80 + x + i; if (x + i < 80 && y + h < 25) E.cell[p] = (uint16_t)((E.cell[p] & 0xFF) | A_SHADOW << 8); }
}
static void frame(int x, int y, int w, int h, int a, const char *title) {
	fill(x, y, w, h, ' ', a);
	put(x, y, 0xDA, a); put(x + w - 1, y, 0xBF, a); put(x, y + h - 1, 0xC0, a); put(x + w - 1, y + h - 1, 0xD9, a);
	for (int i = 1; i < w - 1; i++) { put(x + i, y, 0xC4, a); put(x + i, y + h - 1, 0xC4, a); }
	for (int j = 1; j < h - 1; j++) { put(x, y + j, 0xB3, a); put(x + w - 1, y + j, 0xB3, a); }
	if (title) { int n = slen(title); puts_at(x + (w - n - 2) / 2, y, " ", a); puts_at(x + (w - n - 2) / 2 + 1, y, title, a); puts_at(x + (w - n - 2) / 2 + 1 + n, y, " ", a); }
	shadow(x, y, w, h);
}
static int blink_on;
/* ---- The mouse (2026-12-13): a block of inverted colours on the letter it is over, as QBasic; ide_key gives
 * its clicks as these codes, with the cell in ms_cx, ms_cy ---- */
enum { QM_CLICK = 0x2000, QM_DRAG, QM_MOVE, QM_WUP, QM_WDOWN, QM_UP };
static int ms_cx = -1, ms_cy = -1, ms_b, ms_w0, ms_on, ms_hover;   /* hover: QM_MOVE wanted (menus, lists) */
static int ms_poll(void) {
	if (!IH->mouse) return 0;
	int x = 0, y = 0, w = 0, b = IH->mouse(&x, &y, &w);
	if (b < 0) { ms_on = 0; return 0; }
	if (!ms_on) { ms_on = 1; ms_w0 = w; ms_b = b; }
	if (w != ms_w0) { int upw = w > ms_w0; ms_w0 += upw ? 1 : -1; return upw ? QM_WUP : QM_WDOWN; }
	int cx = x / 8, cy = y / 16; if (cx < 0) cx = 0; if (cx > 79) cx = 79; if (cy < 0) cy = 0; if (cy > 24) cy = 24;
	int moved = cx != ms_cx || cy != ms_cy; ms_cx = cx; ms_cy = cy;
	int was = ms_b; ms_b = b;
	if ((b & 1) && !(was & 1)) return QM_CLICK;
	if (!(b & 1) && (was & 1)) return QM_UP;
	if (moved) return (b & 1) ? QM_DRAG : QM_MOVE;
	return 0;
}
static int in_box(int x, int y, int w, int h) { return ms_cx >= x && ms_cx < x + w && ms_cy >= y && ms_cy < y + h; }
static void ide_show(void) {
	if (!IH->present) return;
	if (!E.rgb) E.rgb = ide_alloc(640 * 400 * 4);
	if (!E.rgb) return;
	const uint8_t *f = IH->font16;
	int cur = (int)((IH->ms() / 270) & 1);
	for (int r = 0; r < 25; r++) for (int c = 0; c < 80; c++) {
		uint16_t v = E.cell[r * 80 + c]; int ch = v & 255, at = v >> 8;
		uint32_t fg = EGA16[at & 15], bg = EGA16[(at >> 4) & 15];
		if (ms_on && !IH->window && r == ms_cy && c == ms_cx) { uint32_t t = fg; fg = bg; bg = t; if (fg == bg) fg = 0xFFFFFF - fg; }
		for (int y = 0; y < 16; y++) {
			uint8_t bits = f ? f[ch * 16 + y] : 0;
			if (blink_on && cur && r == 2 + E.cy - E.top && c == 1 + E.cx - E.left && y >= (E.insert ? 14 : 8)) bits = 0xFF;
			uint32_t *o = E.rgb + (r * 16 + y) * 640 + c * 8;
			for (int x = 0; x < 8; x++) o[x] = bits & (0x80 >> x) ? fg : bg;
		}
	}
	IH->present(E.rgb, 640, 400);
}

/* ---- The editor's screen ---- */
static const char *MENUS[] = {"Archivo", "Edici\xa2n", "Ver", "B\xa3squeda", "Ejecutar", "Ayuda"};
static const int MENU_KEY[] = {0x1E, 0x12, 0x2F, 0x30, 0x24, 0x16};   /* Alt + A E V B J U */
#define NMENU 6
#define ROWS 21
static int menu_x(int m) { int x = 2; for (int i = 0; i < m; i++) x += slen(MENUS[i]) + 2; return x; }
static int menu_at(int cx) { for (int i = 0; i < NMENU; i++) { int x = menu_x(i); if (cx >= x - 1 && cx < x + slen(MENUS[i]) + 1) return i; } return -1; }
static void draw_menubar(int open) {
	fill(0, 0, 80, 1, ' ', A_MENU);
	for (int i = 0; i < NMENU; i++) {
		int x = menu_x(i), a = i == open ? 0x07 : A_MENU;
		put(x - 1, 0, ' ', a); puts_at(x, 0, MENUS[i], a); put(x + slen(MENUS[i]), 0, ' ', a);
		put(x, 0, (uint8_t)MENUS[i][0], i == open ? 0x0F : A_MENUK);
	}
}
static int in_sel(int32_t y, int32_t x) {
	if (!E.sel) return 0;
	int32_t ay = E.sy, ax = E.sx, by = E.cy, bx = E.cx;
	if (ay > by || (ay == by && ax > bx)) { int32_t t = ay; ay = by; by = t; t = ax; ax = bx; bx = t; }
	if (y < ay || y > by) return 0;
	if (ay == by) return x >= ax && x < bx;
	if (y == ay) return x >= ax;
	if (y == by) return x < bx;
	return 1;
}
static void draw_editor(void) {
	draw_menubar(-1);
	char title[130]; int n = 0; const char *s = E.name[0] ? E.name : "Sin t\xa1tulo";
	while (*s && n < 100) title[n++] = *s++;
	if (IH->window && IH->window(QW_COUNT, "") > 1) {      /* "(ventana 2 de 3)" when there are more */
		const char *v = "  (ventana "; while (*v) title[n++] = *v++;
		title[n++] = (char)('0' + IH->window(QW_INDEX, "")); v = " de "; while (*v) title[n++] = *v++;
		title[n++] = (char)('0' + IH->window(QW_COUNT, "")); title[n++] = ')';
	}
	title[n] = 0;
	if (IH->window) IH->window(QW_TITLE, E.name[0] ? E.name : "Sin t\xa1tulo");
	fill(0, 1, 80, 1, 0xC4, A_FRAME); put(0, 1, 0xDA, A_FRAME); put(79, 1, 0xBF, A_FRAME);
	{ int x = (80 - n - 2) / 2; put(x, 1, ' ', A_TITLE); puts_at(x + 1, 1, title, A_TITLE); put(x + 1 + n, 1, ' ', A_TITLE); }
	for (int r = 0; r < ROWS; r++) {
		int32_t y = E.top + r;
		put(0, 2 + r, 0xB3, A_FRAME); put(79, 2 + r, 0xB3, A_FRAME);
		for (int c = 0; c < 78; c++) {
			int32_t x = E.left + c; int ch = ' ';
			if (y < E.n && x < E.len[y]) ch = (uint8_t)L(y)[x];
			put(1 + c, 2 + r, ch, y < E.n && in_sel(y, x) ? A_SEL : A_EDIT);
		}
	}
	/* scroll bar on the right, as QBasic */
	put(79, 2, 0x18, 0x70); put(79, 2 + ROWS - 1, 0x19, 0x70);
	for (int r = 1; r < ROWS - 1; r++) put(79, 2 + r, 0xB0, 0x70);
	{ int r = 1 + (E.n > 1 ? (int)((int64_t)E.cy * (ROWS - 3) / (E.n - 1)) : 0); put(79, 2 + r, 0xDB, 0x70); }
	fill(0, 23, 80, 1, 0xC4, A_FRAME); put(0, 23, 0xC0, A_FRAME); put(79, 23, 0xD9, A_FRAME);
	fill(0, 24, 80, 1, ' ', A_STATUS);
	puts_at(1, 24, "<F1=Ayuda> <F5=Ejecutar> <F4=Pantalla> <Alt=Men\xa3> <Ctrl+Pausa=Parar>", A_STATUS);
	char pos[20]; int k = 0; int32_t a = E.cy + 1, b = E.cx + 1;
	char t[12]; int m = 0; do { t[m++] = (char)('0' + a % 10); a /= 10; } while (a); while (m < 5) t[m++] = '0'; while (m) pos[k++] = t[--m];
	pos[k++] = ':'; m = 0; do { t[m++] = (char)('0' + b % 10); b /= 10; } while (b); while (m < 3) t[m++] = '0'; while (m) pos[k++] = t[--m]; pos[k] = 0;
	put(69, 24, 0xB3, A_STATUS); puts_at(71, 24, pos, A_STATUS);
	if (!E.insert) puts_at(64, 24, "SOB", A_STATUS);
}
static void ed_scroll_to_cursor(void) {
	if (E.cy < E.top) E.top = E.cy;
	if (E.cy >= E.top + ROWS) E.top = E.cy - ROWS + 1;
	if (E.cx < E.left) E.left = E.cx;
	if (E.cx >= E.left + 78) E.left = E.cx - 77;
}

/* ---- Waiting for keys ---- */
static int ide_key(void) {           /* the picture again at most ten times a second while waiting (the cursor blinks) */
	uint64_t last = 0, fase = 0; int first = 1;
	for (;;) {
		int k = IH->key();
		if (k == QK_CLOSE) { E.want_close = 1; return 27; }   /* the window's X: out of any box, then Salir */
		if (k >= 0) return k;
		int e = ms_poll();
		if (e == QM_MOVE && !ms_hover) e = 0;               /* the host moves the pointer: nothing to draw */
		if (e == QK_CLOSE) e = 0;
		if (e) return e;
		uint64_t t = IH->ms();
		if (first || t - last >= 100 || t / 270 != fase) { fase = t / 270;   /* also just when the cursor changes: an even blink */
			 blink_on = 1; ide_show(); blink_on = 0; last = t; first = 0; }
		if (IH->idle) IH->idle();
	}
}

/* A key or a click, with the program's screen left as it is (the editor is not drawn over it) */
static void ide_wait(void) { for (;;) { if (IH->key() >= 0 || ms_poll() == QM_CLICK) return; if (IH->idle) IH->idle(); } }

/* ---- Dialogs ---- */
static void msg_box(const char *title, const char *a, const char *b) {
	int w = 60, n1 = slen(a), n2 = b ? slen(b) : 0; if (n1 + 6 > w) w = n1 + 6 > 78 ? 78 : n1 + 6; if (n2 + 6 > w) w = n2 + 6 > 78 ? 78 : n2 + 6;
	int x = (80 - w) / 2, y = 8;
	frame(x, y, w, 7, A_BOX, title);
	puts_at(x + 3, y + 2, a, A_BOX); if (b) puts_at(x + 3, y + 3, b, A_BOX);
	puts_at(x + w / 2 - 4, y + 5, "< Aceptar >", 0x07);
	ide_show();
	for (;;) { int k = ide_key(); if (k == 13 || k == 27 || k == ' ' || k == QM_CLICK) break; }
}
/* A line of text typed in a box; 1 = Enter, 0 = Esc. */
static int input_box(const char *title, const char *label, char *buf, int cap) {
	int w = 64, x = 8, y = 8, n = slen(buf);
	for (;;) {
		frame(x, y, w, 7, A_BOX, title);
		puts_at(x + 3, y + 2, label, A_BOX);
		fill(x + 3, y + 3, w - 6, 1, ' ', 0x07);
		int st = n > w - 8 ? n - (w - 8) : 0;
		for (int i = st; i < n; i++) put(x + 3 + i - st, y + 3, (uint8_t)buf[i], 0x07);
		put(x + 3 + n - st, y + 3, '_', 0x87);
		puts_at(x + 3, y + 5, "< Aceptar >", A_BOX); puts_at(x + 17, y + 5, "< Cancelar >", A_BOX); puts_at(x + 34, y + 5, "(Intro / Esc)", A_BOX);
		ide_show();
		int k = ide_key();
		if (k == QM_CLICK) { if (in_box(x + 3, y + 5, 11, 1)) return 1; if (in_box(x + 17, y + 5, 12, 1) || !in_box(x, y, w, 7)) return 0; continue; }
		if (k == 13) return 1;
		if (k == 27) return 0;
		if (k == 8) { if (n) buf[--n] = 0; continue; }
		if (k >= 32 && k < 256 && n < cap - 1) { buf[n++] = (char)k; buf[n] = 0; }
	}
}
/* Abrir: the .BAS files on the disk in a list, or a name typed. */
struct FList { char nm[64][40]; int n; };
static void flist_one(void *ctx, const char *name, uint64_t bytes) { (void)bytes; struct FList *f = ctx; if (f->n < 64) { int i = 0; while (name[i] && i < 39) { f->nm[f->n][i] = name[i]; i++; } f->nm[f->n][i] = 0; f->n++; } }
static int open_box(char *out) {
	struct FList *fl = ide_alloc(sizeof(struct FList)); if (!fl) return 0;
	fl->n = 0;
	if (IH->files) { IH->files("*.BAS", flist_one, fl); }
	char name[100]; name[0] = 0; int sel = 0, onlist = fl->n > 0, w = 64, x = 8, y = 4, h = 17, n = 0, r = 0;
	for (;;) {
		frame(x, y, w, h, A_BOX, "Abrir programa");
		puts_at(x + 3, y + 2, "Nombre del archivo:", A_BOX);
		fill(x + 3, y + 3, w - 6, 1, ' ', 0x07); puts_at(x + 3, y + 3, name, 0x07); if (!onlist) put(x + 3 + n, y + 3, '_', 0x87);
		puts_at(x + 3, y + 5, "Programas en el disco (flechas y Intro):", A_BOX);
		for (int i = 0; i < 9 && i < fl->n; i++) {
			int idx = (sel / 9) * 9 + i; if (idx >= fl->n) break;
			fill(x + 3, y + 6 + i, 40, 1, ' ', onlist && idx == sel ? 0x07 : A_BOX);
			puts_at(x + 4, y + 6 + i, fl->nm[idx], onlist && idx == sel ? 0x07 : A_BOX);
		}
		if (!fl->n) puts_at(x + 4, y + 6, "(ninguno)", A_BOX);
		puts_at(x + 3, y + 15, "< Abrir >", A_BOX); puts_at(x + 15, y + 15, "< Cancelar >", A_BOX); puts_at(x + 31, y + 15, "Tab = lista/nombre", A_BOX);
		ide_show();
		int k = ide_key();
		if (k == QM_CLICK) {
			int i = ms_cy - (y + 6), idx = (sel / 9) * 9 + i;
			if (in_box(x + 3, y + 6, 40, 9) && idx < fl->n) { if (onlist && idx == sel) k = 13; else { sel = idx; onlist = 1; continue; } }
			else if (in_box(x + 3, y + 3, w - 6, 1)) { onlist = 0; continue; }
			else if (in_box(x + 3, y + 15, 9, 1)) k = 13;
			else if (in_box(x + 15, y + 15, 12, 1) || !in_box(x, y, w, h)) k = 27;
			else continue;
		}
		if (k == QM_WUP) k = 0x148; else if (k == QM_WDOWN) k = 0x150;
		if (k == 27) { r = 0; break; }
		if (k == 9) { if (fl->n) onlist = !onlist; continue; }
		if (k == 13) {
			if (onlist && fl->n) { int i = 0; while (fl->nm[sel][i]) { out[i] = fl->nm[sel][i]; i++; } out[i] = 0; r = 1; break; }
			if (n) { mcpy(out, name, (uint64_t)n + 1); r = 1; break; }
			continue;
		}
		if (onlist) {
			if (k == 0x148 && sel > 0) sel--; else if (k == 0x150 && sel + 1 < fl->n) sel++;
			else if (k >= 32 && k < 256) { onlist = 0; }
			if (onlist) continue;
		}
		if (k == 8) { if (n) name[--n] = 0; continue; }
		if (k >= 32 && k < 256 && n < 60) { name[n++] = (char)k; name[n] = 0; }
	}
	ide_free(fl, sizeof(struct FList));
	return r;
}

/* ---- Files ---- */
static void with_bas(char *nm) {
	int n = slen(nm), dot = 0;
	for (int i = 0; i < n; i++) if (nm[i] == '.') dot = 1;
	if (!dot && n < 90) { nm[n] = '.'; nm[n + 1] = 'B'; nm[n + 2] = 'A'; nm[n + 3] = 'S'; nm[n + 4] = 0; }
}
static int ide_save_as(int ask) {
	char nm[100]; mcpy(nm, E.name, sizeof nm);
	if (ask || !nm[0]) { if (!input_box("Guardar como", "Nombre del archivo:", nm, 60) || !nm[0]) return 0; with_bas(nm); }
	uint64_t n = ed_text(0); char *t = ide_alloc(n + 1); if (!t) return 0;
	ed_text(t);
	int ok = IH->save && IH->save(nm, (const uint8_t *)t, n);
	ide_free(t, n + 1);
	if (!ok) { msg_box("Guardar", "No se pudo guardar el archivo.", nm); return 0; }
	mcpy(E.name, nm, sizeof nm); E.dirty = 0; return 1;
}
static int ide_load(const char *nm) {
	uint8_t *d; uint64_t n;
	if (!IH->load || !IH->load(nm, &d, &n)) return 0;
	ed_set_text((const char *)d, n);
	IH->free(d, n ? (n + 4095) & ~4095ull : 4096);
	int i = 0; while (nm[i] && i < 99) { E.name[i] = nm[i]; i++; } E.name[i] = 0;
	for (int32_t y = 0; y < E.n; y++) ed_capitals(y);
	E.dirty = 0;
	return 1;
}
static int ask_save(void) {         /* 1 = go on, 0 = cancelled */
	if (!E.dirty) return 1;
	frame(14, 8, 52, 7, A_BOX, "QBASIC");
	puts_at(17, 10, "El programa no se ha guardado. \xa8Guardarlo ahora?", A_BOX);
	puts_at(22, 12, "< S\xa1 >   < No >   < Cancelar >   (S/N/Esc)", A_BOX);
	ide_show();
	for (;;) {
		int k = ide_key();
		if (k == QM_CLICK) { if (in_box(22, 12, 6, 1)) k = 'S'; else if (in_box(31, 12, 6, 1)) k = 'N'; else if (in_box(40, 12, 12, 1) || !in_box(14, 8, 52, 7)) k = 27; else continue; }
		k = up(k); if (k == 'S') return ide_save_as(0); if (k == 'N') return 1; if (k == 27) return 0;
	}
}

/* ---- Running the program ---- */
static const struct QbHost *RH; static struct QbHost run_host;
static void run_present(const uint32_t *rgb, int w, int h) {
	if (E.shot_w != w || E.shot_h != h || !E.shot) { ide_free(E.shot, (uint64_t)E.shot_w * (uint64_t)E.shot_h * 4); E.shot = ide_alloc((uint64_t)w * (uint64_t)h * 4); E.shot_w = w; E.shot_h = h; }
	if (E.shot) mcpy(E.shot, rgb, (uint64_t)w * (uint64_t)h * 4);
	IH->present(rgb, w, h);
}
static void shot_text(const char *s) {       /* "Pulse una tecla para continuar" on the last row of the program's screen */
	if (!E.shot || !IH->font16) return;
	int w = E.shot_w, h = E.shot_h, cw = 8, y0 = h - 16; int n = slen(s);
	for (int y = y0; y < h; y++) for (int x = 0; x < w; x++) E.shot[y * w + x] = 0;
	for (int i = 0; i < n && (i + 1) * cw <= w; i++) for (int y = 0; y < 16; y++) {
		uint8_t bits = IH->font16[(uint8_t)s[i] * 16 + y];
		for (int x = 0; x < 8; x++) if (bits & (0x80 >> x)) E.shot[(y0 + y) * w + i * cw + x] = 0xAAAAAA;
	}
}
static void ide_run(void) {
	ed_capitals(E.cy);
	uint64_t n = ed_text(0); char *t = ide_alloc(n + 1); if (!t) return;
	ed_text(t);
	run_host = *IH; run_host.present = run_present; run_host.input = 0;
	int r = qb_run(&run_host, t, (uint32_t)n);
	ide_free(t, n + 1);
	while (IH->key() >= 0) {}
	if (E.shot) { shot_text("Pulse una tecla para continuar"); IH->present(E.shot, E.shot_w, E.shot_h); ide_wait(); }
	if (r) {
		if (qb_error_line > 0 && qb_error_line <= E.n) { E.cy = qb_error_line - 1; E.cx = 0; ed_scroll_to_cursor(); }
		draw_editor();
		msg_box("Error", qb_message, 0);
	}
}

/* ---- Help ---- */
static const char *help_for(const char *w);        /* qb_ayuda.h */
static void help_index(void);
static void guide_view(void);
static void ide_help(void) {
	char w[42]; int n = 0;
	if (E.cy < E.n) {
		char *s = L(E.cy); int x = E.cx; int ln = E.len[E.cy];
		while (x > 0 && x <= ln && is_alnum(s[x - 1])) x--;
		while (x < ln && (is_alnum(s[x]) || s[x] == '$') && n < 40) w[n++] = (char)up(s[x++]);
	}
	w[n] = 0;
	const char *h = n ? help_for(w) : 0;
	if (!h) { help_index(); return; }
	/* the help text: lines separated by \n, in a box */
	frame(4, 3, 72, 19, A_BOX, w);
	int row = 0, col = 0;
	for (const char *p = h; *p && row < 15; p++) {
		if (*p == '\n') { row++; col = 0; continue; }
		if (col < 66) put(7 + col, 5 + row, (uint8_t)*p, A_BOX);
		col++;
	}
	puts_at(7, 20, "Esc = volver    F1 = \xa1ndice", A_BOX);
	ide_show();
	for (;;) { int k = ide_key(); if (k == 27 || k == 13 || k == QM_CLICK) break; if (k == 0x13B) { help_index(); break; } }
}

/* ---- Menus ---- */
struct Item { const char *t; int cmd; };
enum { C_NEW = 1, C_OPEN, C_SAVE, C_SAVEAS, C_EXIT, C_CUT, C_COPY, C_PASTE, C_CLEAR, C_SCREEN, C_FIND, C_AGAIN, C_CHANGE, C_RUN, C_HELP, C_INDEX, C_ABOUT, C_GOTO, C_WNEW, C_WNEXT, C_GUIDE };
static const struct Item M0[] = {{"Nuevo", C_NEW}, {"Abrir...", C_OPEN}, {"Guardar", C_SAVE}, {"Guardar como...", C_SAVEAS}, {"Ventana nueva", C_WNEW}, {"Salir", C_EXIT}, {0, 0}};
static const struct Item M1[] = {{"Cortar       Mays+Supr", C_CUT}, {"Copiar       Ctrl+Ins", C_COPY}, {"Pegar        Mays+Ins", C_PASTE}, {"Borrar       Supr", C_CLEAR}, {0, 0}};
static const struct Item M2[] = {{"Pantalla de salida  F4", C_SCREEN}, {"Ir a la l\xa1nea...", C_GOTO}, {"Siguiente ventana  Ctrl+Tab", C_WNEXT}, {0, 0}};
static const struct Item M3[] = {{"Buscar...", C_FIND}, {"Repetir      F3", C_AGAIN}, {"Cambiar...", C_CHANGE}, {0, 0}};
static const struct Item M4[] = {{"Iniciar      F5", C_RUN}, {0, 0}};
static const struct Item M5[] = {{"Sobre la palabra  F1", C_HELP}, {"\xa1ndice", C_INDEX}, {"Gu\xa1" "a de QBASIC", C_GUIDE}, {"Acerca de...", C_ABOUT}, {0, 0}};
static const struct Item *const MI[] = {M0, M1, M2, M3, M4, M5};
static int run_menu(int m) {
	int sel = 0, r = 0, moved = 0;
	ms_hover = 1;
	for (;;) {
		draw_editor(); draw_menubar(m);
		const struct Item *it = MI[m]; int n = 0, w = 10; while (it[n].t) { int l = slen(it[n].t); if (l + 4 > w) w = l + 4; n++; }
		int x = menu_x(m) - 1, y = 1;
		frame(x, y, w, n + 2, A_BOX, 0);
		for (int i = 0; i < n; i++) { fill(x + 1, y + 1 + i, w - 2, 1, ' ', i == sel ? 0x07 : A_BOX); puts_at(x + 2, y + 1 + i, it[i].t, i == sel ? 0x07 : A_BOX); put(x + 2, y + 1 + i, (uint8_t)it[i].t[0], i == sel ? 0x0F : A_MENUK); }
		ide_show();
		int k = ide_key();
		if (k == QM_CLICK || k == QM_MOVE || k == QM_DRAG || k == QM_UP) {
			/* a click on an option, or the button let go on it (pressed on the menu's name and dragged down) */
			if (k == QM_DRAG || k == QM_MOVE) moved = 1;
			if (in_box(x + 1, y + 1, w - 2, n)) { sel = ms_cy - y - 1; if (k == QM_CLICK || (k == QM_UP && moved)) { r = it[sel].cmd; break; } continue; }
			int o = ms_cy == 0 ? menu_at(ms_cx) : -1;
			if (o >= 0 && o != m) { m = o; sel = 0; continue; }
			if (k == QM_CLICK) break;
			continue;
		}
		if (k == QM_WUP) k = 0x148; else if (k == QM_WDOWN) k = 0x150;
		if (k == 27) break;
		if (k == 13) { r = it[sel].cmd; break; }
		if (k == 0x148) sel = (sel + n - 1) % n; else if (k == 0x150) sel = (sel + 1) % n;
		else if (k == 0x14B) { m = (m + NMENU - 1) % NMENU; sel = 0; }
		else if (k == 0x14D) { m = (m + 1) % NMENU; sel = 0; }
		else if (k > 0 && k < 256) { int f = 0; for (int i = 0; i < n; i++) if (up(it[i].t[0]) == up(k)) { r = it[i].cmd; f = 1; break; } if (f) break; }
	}
	ms_hover = 0;
	return r;
}

/* ---- Editing ---- */
static void sel_bounds(int32_t *ay, int32_t *ax, int32_t *by, int32_t *bx) {
	*ay = E.sy; *ax = E.sx; *by = E.cy; *bx = E.cx;
	if (*ay > *by || (*ay == *by && *ax > *bx)) { int32_t t = *ay; *ay = *by; *by = t; t = *ax; *ax = *bx; *bx = t; }
}
static void clip_set(const char *s, int32_t n) {
	if (n + 1 > E.clipcap) { ide_free(E.clip, (uint64_t)E.clipcap); E.clipcap = (n + 4096) & ~4095; E.clip = ide_alloc((uint64_t)E.clipcap); if (!E.clip) { E.clipcap = 0; return; } }
	mcpy(E.clip, s, (uint64_t)n); E.clipn = n;
}
static void sel_copy(void) {
	if (!E.sel) return;
	int32_t ay, ax, by, bx; sel_bounds(&ay, &ax, &by, &bx);
	uint64_t cap = (uint64_t)(by - ay + 1) * ED_W + 8; char *t = ide_alloc(cap); if (!t) return;
	int32_t k = 0;
	for (int32_t y = ay; y <= by; y++) {
		int32_t s = y == ay ? ax : 0, e = y == by ? bx : E.len[y];
		if (s > E.len[y]) s = E.len[y]; if (e > E.len[y]) e = E.len[y];
		if (e > s) { mcpy(t + k, L(y) + s, (uint64_t)(e - s)); k += e - s; }
		if (y < by) t[k++] = '\n';
	}
	clip_set(t, k); ide_free(t, cap);
}
static void sel_delete(void) {
	if (!E.sel) return;
	int32_t ay, ax, by, bx; sel_bounds(&ay, &ax, &by, &bx);
	if (ax > E.len[ay]) ax = E.len[ay]; if (bx > E.len[by]) bx = E.len[by];
	int32_t tail = E.len[by] - bx;
	if (ax + tail > ED_W - 1) tail = ED_W - 1 - ax;
	mmove(L(ay) + ax, L(by) + bx, (uint64_t)tail);
	E.len[ay] = (uint16_t)(ax + tail);
	for (int32_t y = by; y > ay; y--) ed_delete_line(ay + 1);
	E.cy = ay; E.cx = ax; E.sel = 0; E.dirty = 1;
}
static void ed_newline(void);
static void ed_char(int c) {
	if (E.cy >= E.n) return;
	char *s = L(E.cy); int n = E.len[E.cy];
	if (E.cx > n) { while (n < E.cx && n < ED_W - 1) s[n++] = ' '; E.len[E.cy] = (uint16_t)n; }
	if (E.insert || E.cx >= n) {
		if (n >= ED_W - 1) return;
		mmove(s + E.cx + 1, s + E.cx, (uint64_t)(n - E.cx)); E.len[E.cy]++;
	}
	s[E.cx++] = (char)c; E.dirty = 1;
}
static void paste(void) {
	if (E.sel) sel_delete();
	for (int32_t i = 0; i < E.clipn; i++) { if (E.clip[i] == '\n') ed_newline(); else { int ins = E.insert; E.insert = 1; ed_char((uint8_t)E.clip[i]); E.insert = ins; } }
}
static void ed_newline(void) {
	char *s = L(E.cy); int n = E.len[E.cy];
	int cut = E.cx < n ? E.cx : n;
	int indent = 0; while (indent < n && s[indent] == ' ') indent++;
	if (indent > cut) indent = cut;
	ed_capitals(E.cy);
	if (!ed_insert_line(E.cy + 1)) return;
	s = L(E.cy);
	char *d = L(E.cy + 1);
	mset(d, ' ', (uint64_t)indent);
	mcpy(d + indent, s + cut, (uint64_t)(n - cut));
	E.len[E.cy + 1] = (uint16_t)(indent + n - cut); E.len[E.cy] = (uint16_t)cut;
	E.cy++; E.cx = indent;
}
static void ed_backspace(void) {
	if (E.sel) { sel_delete(); return; }
	if (E.cx > 0) {
		char *s = L(E.cy); int n = E.len[E.cy];
		if (E.cx <= n) { mmove(s + E.cx - 1, s + E.cx, (uint64_t)(n - E.cx)); E.len[E.cy]--; }
		E.cx--; E.dirty = 1; return;
	}
	if (E.cy == 0) return;
	int32_t p = E.cy - 1; int a = E.len[p], b = E.len[E.cy];
	if (a + b > ED_W - 1) return;
	mcpy(L(p) + a, L(E.cy), (uint64_t)b); E.len[p] = (uint16_t)(a + b);
	ed_delete_line(E.cy); E.cy = p; E.cx = a;
}
static void ed_delete(void) {
	if (E.sel) { sel_delete(); return; }
	char *s = L(E.cy); int n = E.len[E.cy];
	if (E.cx < n) { mmove(s + E.cx, s + E.cx + 1, (uint64_t)(n - E.cx - 1)); E.len[E.cy]--; E.dirty = 1; return; }
	if (E.cy + 1 >= E.n) return;
	int b = E.len[E.cy + 1]; if (E.cx + b > ED_W - 1) return;
	while (n < E.cx) s[n++] = ' ';
	mcpy(s + E.cx, L(E.cy + 1), (uint64_t)b); E.len[E.cy] = (uint16_t)(E.cx + b);
	ed_delete_line(E.cy + 1);
}
static int find_next(int from_here) {
	int fl = slen(E.find); if (!fl) return 0;
	for (int32_t k = 0; k <= E.n; k++) {
		int32_t y = (E.cy + k) % E.n; int32_t st = k == 0 ? E.cx + (from_here ? 0 : 1) : 0;
		char *s = L(y); int n = E.len[y];
		for (int32_t x = st; x + fl <= n; x++) {
			int j = 0; while (j < fl && up(s[x + j]) == up(E.find[j])) j++;
			if (j == fl) { E.cy = y; E.cx = x; E.sel = 1; E.sy = y; E.sx = x + fl; ed_scroll_to_cursor(); return 1; }
		}
	}
	return 0;
}
static void do_cmd(int c) {
	switch (c) {
	case C_NEW: if (ask_save()) { ed_clear(); E.name[0] = 0; } break;
	case C_OPEN: { char nm[100]; if (ask_save() && open_box(nm)) { if (!ide_load(nm)) { with_bas(nm); if (!ide_load(nm)) msg_box("Abrir", "No encuentro el archivo:", nm); } } break; }
	case C_SAVE: ide_save_as(0); break;
	case C_SAVEAS: ide_save_as(1); break;
	case C_EXIT: if (ask_save()) E.quit = 1; break;
	case C_CUT: sel_copy(); sel_delete(); break;
	case C_COPY: sel_copy(); break;
	case C_PASTE: paste(); break;
	case C_CLEAR: sel_delete(); break;
	case C_SCREEN: if (E.shot) { IH->present(E.shot, E.shot_w, E.shot_h); ide_wait(); } break;
	case C_GOTO: { char b[12] = ""; if (input_box("Ir a la l\xa1nea", "N\xa3mero de l\xa1nea:", b, 10)) { int32_t v = 0; for (int i = 0; b[i]; i++) if (is_digit(b[i])) v = v * 10 + b[i] - '0'; if (v >= 1 && v <= E.n) { E.cy = v - 1; E.cx = 0; } } break; }
	case C_FIND: if (input_box("Buscar", "Texto que buscar:", E.find, 70)) { if (!find_next(1)) msg_box("Buscar", "No se encuentra:", E.find); } break;
	case C_AGAIN: if (!find_next(0)) msg_box("Buscar", "No se encuentra:", E.find); break;
	case C_CHANGE: {
		char to[80] = "";
		if (!input_box("Cambiar", "Texto que buscar:", E.find, 70) || !input_box("Cambiar", "Cambiar por:", to, 70)) break;
		int count = 0, fl = slen(E.find), tl = slen(to);
		E.cy = 0; E.cx = 0;
		while (fl && find_next(count == 0)) {
			char *s = L(E.cy); int n = E.len[E.cy];
			if (n - fl + tl > ED_W - 1) break;
			mmove(s + E.cx + tl, s + E.cx + fl, (uint64_t)(n - E.cx - fl)); mcpy(s + E.cx, to, (uint64_t)tl);
			E.len[E.cy] = (uint16_t)(n - fl + tl); E.cx += tl; E.sel = 0; E.dirty = 1; count++;
			if (count > 100000) break;
		}
		char b[40] = "Cambios hechos: "; int k = slen(b), v = count; char t[12]; int m = 0; do { t[m++] = (char)('0' + v % 10); v /= 10; } while (v); while (m) b[k++] = t[--m]; b[k] = 0;
		msg_box("Cambiar", b, 0); break; }
	case C_RUN: ide_run(); break;
	case C_WNEW: if (!IH->window || IH->window(QW_NEW, "") < 0) msg_box("Ventana nueva", "No hay sitio para otra ventana de QBASIC.", 0); break;
	case C_WNEXT: if (IH->window) IH->window(QW_NEXT, ""); break;
	case C_HELP: ide_help(); break;
	case C_INDEX: help_index(); break;
	case C_GUIDE: guide_view(); break;
	case C_ABOUT: msg_box("Acerca de", "QBASIC para Sistema IA \245. Programado por Claude.", "Interprete propio, compatible con QBasic."); break;
	}
}
static void key_editor(int k) {
	int m = mods(), shift = m & 1, ctrl = m & 2;
	int moving = k == 0x148 || k == 0x150 || k == 0x14B || k == 0x14D || k == 0x147 || k == 0x14F || k == 0x149 || k == 0x151 || k == 0x173 || k == 0x174 || k == 0x177 || k == 0x175;
	int32_t oy = E.cy;
	if (moving) {
		if (shift && !E.sel) { E.sel = 1; E.sy = E.cy; E.sx = E.cx; }
		if (!shift) E.sel = 0;
	}
	switch (k) {
	case 0x148: if (E.cy > 0) E.cy--; break;
	case 0x150: if (E.cy + 1 < E.n) E.cy++; break;
	case 0x14B: if (ctrl) goto word_left; if (E.cx > 0) E.cx--; break;
	case 0x14D: if (ctrl) goto word_right; if (E.cx < ED_W - 2) E.cx++; break;
	case 0x173: word_left: { char *s = L(E.cy); if (E.cx > E.len[E.cy]) E.cx = E.len[E.cy]; while (E.cx > 0 && !is_alnum(s[E.cx - 1])) E.cx--; while (E.cx > 0 && is_alnum(s[E.cx - 1])) E.cx--; break; }
	case 0x174: word_right: { char *s = L(E.cy); int n = E.len[E.cy]; while (E.cx < n && is_alnum(s[E.cx])) E.cx++; while (E.cx < n && !is_alnum(s[E.cx])) E.cx++; break; }
	case 0x147: if (ctrl) { E.cy = 0; E.cx = 0; } else { int i = 0; while (i < E.len[E.cy] && L(E.cy)[i] == ' ') i++; E.cx = E.cx == i ? 0 : i; } break;
	case 0x14F: if (ctrl) E.cy = E.n - 1; E.cx = E.len[E.cy]; break;
	case 0x177: E.cy = 0; E.cx = 0; break;
	case 0x175: E.cy = E.n - 1; E.cx = E.len[E.cy]; break;
	case 0x149: E.cy -= ROWS - 1; if (E.cy < 0) E.cy = 0; E.top -= ROWS - 1; if (E.top < 0) E.top = 0; break;
	case 0x151: E.cy += ROWS - 1; if (E.cy >= E.n) E.cy = E.n - 1; E.top += ROWS - 1; if (E.top > E.n - 1) E.top = E.n - 1; break;
	case 0x152: if (shift) paste(); else if (ctrl) sel_copy(); else E.insert = !E.insert; break;
	case 0x153: if (shift) { sel_copy(); sel_delete(); } else ed_delete(); break;
	case 13: if (E.sel) sel_delete(); ed_newline(); break;
	case 8: ed_backspace(); break;
	case 9: { if (E.sel) sel_delete(); int ins = E.insert; E.insert = 1; do ed_char(' '); while (E.cx % 4); E.insert = ins; break; }
	case 25: E.sel = 0; if (E.n > 1) { ed_delete_line(E.cy); if (E.cy >= E.n) E.cy = E.n - 1; } else { E.len[0] = 0; E.dirty = 1; } E.cx = 0; break;  /* Ctrl+Y */
	case 3: sel_copy(); break;                 /* Ctrl+C */
	case 24: sel_copy(); sel_delete(); break;  /* Ctrl+X */
	case 22: paste(); break;                   /* Ctrl+V */
	case 0x13B: do_cmd(C_HELP); break;         /* F1 */
	case 0x13D: do_cmd(C_AGAIN); break;        /* F3 */
	case 0x13E: do_cmd(C_SCREEN); break;       /* F4 */
	case 0x13F: case 0x158: do_cmd(C_RUN); break;  /* F5, Shift+F5 */
	case 0x144: { int c = run_menu(0); if (c) do_cmd(c); break; }    /* F10 */
	case QM_CLICK: {
		static const struct { int x, w, k; } BOT[] = {{1, 10, 0x13B}, {12, 13, 0x13F}, {26, 13, 0x13E}, {40, 10, 0x144}};
		E.drag = 0;
		if (ms_cy == 0) { int m0 = menu_at(ms_cx); if (m0 >= 0) { int c = run_menu(m0); if (c) do_cmd(c); } return; }
		if (ms_cy == 24) { for (int i = 0; i < 4; i++) if (ms_cx >= BOT[i].x && ms_cx < BOT[i].x + BOT[i].w) { key_editor(BOT[i].k); return; } break; }
		if (ms_cx == 79 && ms_cy >= 2 && ms_cy < 2 + ROWS) {      /* the scroll bar */
			if (ms_cy == 2) key_editor(QM_WUP); else if (ms_cy == 1 + ROWS) key_editor(QM_WDOWN);
			else { E.sel = 0; E.cy = E.n > 1 ? (int32_t)((int64_t)(ms_cy - 3) * (E.n - 1) / (ROWS - 3)) : 0; if (E.cy >= E.n) E.cy = E.n - 1; if (E.cy < 0) E.cy = 0; E.cx = 0; }
			break;
		}
		if (ms_cy >= 2 && ms_cy < 2 + ROWS && ms_cx >= 1 && ms_cx <= 78) {
			int32_t y = E.top + ms_cy - 2; if (y >= E.n) y = E.n - 1;
			E.cy = y; E.cx = E.left + ms_cx - 1; E.sel = 0; E.sy = E.cy; E.sx = E.cx; E.drag = 1;
		}
		break; }
	case QM_DRAG: {
		if (!E.drag) break;
		int r = ms_cy - 2; int32_t y = E.top + r; if (r < 0) y = E.top - 1; if (r >= ROWS) y = E.top + ROWS;
		if (y < 0) y = 0; if (y >= E.n) y = E.n - 1;
		int32_t x = E.left + ms_cx - 1; if (x < 0) x = 0; if (x > ED_W - 2) x = ED_W - 2;
		E.cy = y; E.cx = x; E.sel = E.cy != E.sy || E.cx != E.sx;
		break; }
	case QM_WUP: case QM_WDOWN: {
		if (k == QM_WUP) { E.top -= 3; if (E.top < 0) E.top = 0; } else { E.top += 3; if (E.top > E.n - 1) E.top = E.n - 1 > 0 ? E.n - 1 : 0; }
		if (E.cy < E.top) E.cy = E.top; if (E.cy >= E.top + ROWS) E.cy = E.top + ROWS - 1; if (E.cy >= E.n) E.cy = E.n - 1;
		if (E.cy != oy && oy < E.n) ed_capitals(oy);
		return; }
	case QM_MOVE: return;
	default:
		for (int i = 0; i < NMENU; i++) if (k == 0x100 + MENU_KEY[i]) { int c = run_menu(i); if (c) do_cmd(c); return; }
		if (k >= 32 && k < 256 && k != 127) { if (E.sel) sel_delete(); ed_char(k); }
	}
	if (E.cy != oy && oy < E.n) ed_capitals(oy);
	ed_scroll_to_cursor();
}

/* The environment; with a file, it opens it (or starts it with that name if it does not exist yet). */
int qb_ide(const struct QbHost *host, const char *file) {
	IH = host; H = host;
	mset(&E, 0, sizeof E); E.insert = 1;
	ed_clear();
	if (file && file[0]) { if (!ide_load(file)) { int i = 0; while (file[i] && i < 99) { E.name[i] = file[i]; i++; } E.name[i] = 0; } }
	while (!E.quit) {
		draw_editor(); ide_show();
		int k = ide_key();
		key_editor(k);
		if (E.want_close) { E.want_close = 0; do_cmd(C_EXIT); }
	}
	ide_free(E.buf, (uint64_t)E.cap * ED_W); ide_free(E.len, (uint64_t)E.cap * 2);
	ide_free(E.clip, (uint64_t)E.clipcap); ide_free(E.rgb, 640 * 400 * 4);
	ide_free(E.shot, (uint64_t)E.shot_w * (uint64_t)E.shot_h * 4);
	return 0;
}
