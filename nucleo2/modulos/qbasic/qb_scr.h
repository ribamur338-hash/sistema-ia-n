/* Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
 * Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
 * Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
 * Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE. */
/* QBASIC: the screen. SCREEN 0 is 80 (or 40) columns of text; the graphics modes keep a picture of colour
 * numbers and draw the text into it. Everything is turned into one RGB picture for the host when it is shown. */

static const uint32_t EGA16[16] = {
	0x000000, 0x0000AA, 0x00AA00, 0x00AAAA, 0xAA0000, 0xAA00AA, 0xAA5500, 0xAAAAAA,
	0x555555, 0x5555FF, 0x55FF55, 0x55FFFF, 0xFF5555, 0xFF55FF, 0xFFFF55, 0xFFFFFF };
static const uint8_t EGA64[16] = {0, 1, 2, 3, 4, 5, 20, 7, 56, 57, 58, 59, 60, 61, 62, 63};
static uint32_t ega64_rgb(int c) {      /* EGA colour numbers 0..63: rgbRGB bits */
	int r = ((c >> 2) & 1) * 2 + ((c >> 5) & 1), g = ((c >> 1) & 1) * 2 + ((c >> 4) & 1), b = (c & 1) * 2 + ((c >> 3) & 1);
	return (uint32_t)(r * 85) << 16 | (uint32_t)(g * 85) << 8 | (uint32_t)(b * 85);
}

struct Scr {
	int mode, cols, rows, cw, ch;          /* text: columns, rows, letter cell in pixels */
	int w, h;                              /* graphics picture (0 in SCREEN 0) */
	int cx, cy;                            /* cursor, 0-based */
	int fg, bg, top, bot;                  /* VIEW PRINT: rows top..bot */
	int cursor_on;
	uint8_t *ch8, *at8;                    /* SCREEN 0: letters and colours */
	uint8_t *pix;                          /* graphics: colour numbers */
	uint32_t pal[256];                     /* colour number -> RGB */
	int ncol;                              /* colours the mode has */
	uint32_t *rgb; int rw, rh;             /* what the host is given */
	int dirty; uint64_t shown;
	int lastchar_lf;                       /* the transcript ended a line */
} S;

static void scr_alloc_text(void) {
	qfree(S.ch8); qfree(S.at8);
	S.ch8 = qalloc((uint64_t)S.cols * (uint64_t)S.rows);
	S.at8 = qalloc((uint64_t)S.cols * (uint64_t)S.rows);
	for (int i = 0; i < S.cols * S.rows; i++) { S.ch8[i] = ' '; S.at8[i] = (uint8_t)(S.fg | S.bg << 4); }
}
static void gfx_mode_init(int mode);     /* qb_gfx.h */
static void gfx_clear(int color);
static void gfx_glyph(int col, int row, int c);
static void gfx_scroll_text(void);
static void gfx_free_pages(void);
static uint8_t *view_page(void);
static void scr_mode(int mode, int cols) {
	S.mode = mode; S.cx = 0; S.cy = 0;
	if (mode == 0) {
		gfx_free_pages();
		S.cols = cols == 40 ? 40 : 80; S.rows = 25; S.cw = 8; S.ch = 16; S.w = 0; S.h = 0;
		S.fg = 7; S.bg = 0; S.ncol = 16;
		for (int i = 0; i < 16; i++) S.pal[i] = EGA16[i];
		scr_alloc_text();
	} else gfx_mode_init(mode);
	S.top = 0; S.bot = S.rows - 1;
	S.dirty = 1;
}
static void transcript(const char *s, int n) { if (H->out && n > 0) H->out(s, n); }

/* Scrolls the VIEW PRINT rows up by one. */
static void scr_scroll(void) {
	if (S.mode == 0) {
		int c = S.cols;
		mmove(S.ch8 + S.top * c, S.ch8 + (S.top + 1) * c, (uint64_t)((S.bot - S.top) * c));
		mmove(S.at8 + S.top * c, S.at8 + (S.top + 1) * c, (uint64_t)((S.bot - S.top) * c));
		for (int i = 0; i < c; i++) { S.ch8[S.bot * c + i] = ' '; S.at8[S.bot * c + i] = (uint8_t)(S.fg | S.bg << 4); }
	} else gfx_scroll_text();
	S.dirty = 1;
}
static void scr_newline(void) {
	S.cx = 0;
	if (S.cy < S.bot) S.cy++; else scr_scroll();
}
static void scr_put(int c) {
	if (S.mode == 0) {
		int i = S.cy * S.cols + S.cx;
		S.ch8[i] = (uint8_t)c; S.at8[i] = (uint8_t)((S.fg & 15) | (S.bg & 7) << 4 | (S.fg & 16 ? 128 : 0));
	} else gfx_glyph(S.cx, S.cy, c);
	S.dirty = 1;
}
/* A character printed at the cursor, with the control characters QBasic obeys. */
static void scr_char(int c) {
	char tc = (char)c;
	if (c == 13 || c == 10) { scr_newline(); transcript("\n", 1); S.lastchar_lf = 1; return; }
	if (c == 7) return;
	if (S.cx >= S.cols) { scr_newline(); transcript("\n", 1); }
	scr_put(c); S.cx++;
	transcript(&tc, 1); S.lastchar_lf = 0;
}
/* CLS: 0 everything; 1 the graphics viewport; 2 the text viewport (VIEW PRINT); -1 (no number) the text viewport
 * in SCREEN 0, the graphics viewport in the others. */
static void gfx_view_cls(void);
static void scr_cls(int what) {
	if (S.mode == 0) {
		int from = what == 0 ? 0 : S.top, to = what == 0 ? S.rows - 1 : S.bot;
		for (int r = from; r <= to; r++) for (int i = 0; i < S.cols; i++) { S.ch8[r * S.cols + i] = ' '; S.at8[r * S.cols + i] = (uint8_t)(S.fg | S.bg << 4); }
		S.cx = 0; S.cy = S.top;
	} else {
		if (what == -1) gfx_view_cls(); else gfx_clear(what);
		if (what != 1) { S.cx = 0; S.cy = S.top; }
	}
	S.dirty = 1;
	if (!S.lastchar_lf) transcript("\n", 1);
	S.lastchar_lf = 1;
}

/* The RGB picture for the host: SCREEN 0 is 640x400 (8x16 letters), the graphics modes their own size (the host
 * scales it to its window). The cursor blinks in text modes. */
static void scr_render(void) {
	int w = S.mode == 0 ? S.cols * 8 : S.w, h = S.mode == 0 ? S.rows * 16 : S.h;
	if (!S.rgb || S.rw != w || S.rh != h) { qfree(S.rgb); S.rgb = qalloc((uint64_t)w * (uint64_t)h * 4); S.rw = w; S.rh = h; }
	if (S.mode == 0) {
		const uint8_t *font = H->font16;
		int blink = (int)((H->ms() / 270) & 1);
		for (int r = 0; r < S.rows; r++) for (int c = 0; c < S.cols; c++) {
			int ch = S.ch8[r * S.cols + c], at = S.at8[r * S.cols + c];
			uint32_t fg = S.pal[at & 15], bg = S.pal[(at >> 4) & 7];
			if ((at & 128) && blink) fg = bg;
			for (int y = 0; y < 16; y++) {
				uint8_t bits = font ? font[ch * 16 + y] : 0;
				if (S.cursor_on && r == S.cy && c == S.cx && y >= 14 && blink) bits = 0xFF;
				uint32_t *o = S.rgb + (r * 16 + y) * w + c * 8;
				for (int x = 0; x < 8; x++) o[x] = bits & (0x80 >> x) ? fg : bg;
			}
		}
	} else {
		const uint8_t *src = view_page();
		for (int i = 0; i < w * h; i++) S.rgb[i] = S.pal[src[i]];
		if (S.cursor_on && (int)((H->ms() / 270) & 1)) {
			int x0 = S.cx * S.cw, y0 = S.cy * S.ch + S.ch - 2;
			uint32_t c = S.pal[S.fg & (S.ncol - 1)];
			for (int y = y0; y < y0 + 2 && y < h; y++) for (int x = x0; x < x0 + S.cw && x < w; x++) S.rgb[y * w + x] = c;
		}
	}
}
static void scr_show(int force) {
	if (!H->present) return;
	uint64_t now = H->ms();
	if (!force && now - S.shown < 33) return;
	scr_render(); H->present(S.rgb, S.rw, S.rh);
	S.shown = now; S.dirty = 0;
}
