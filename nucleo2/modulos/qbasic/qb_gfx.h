/* Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
 * Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
 * Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
 * Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE. */
/* QBASIC: graphics. SCREEN 1 2 7 8 9 10 11 12 13 with their sizes, colours, letters and pages; PSET PRESET LINE
 * CIRCLE PAINT DRAW GET PUT POINT PMAP VIEW WINDOW PALETTE PCOPY COLOR; OUT to the VGA palette ports. */

struct GX {
	int vx1, vy1, vx2, vy2, vrel;            /* VIEW: the clip rectangle; vrel = coordinates relative to it */
	int win, wscreen; double wx1, wy1, wx2, wy2;
	double lx, ly;                            /* last point, logical */
	int apage, vpage, npages; uint8_t *page[8];
	int dac_index, dac_part; uint8_t dac[3];
	int retrace;
	int scrn1_pal, scrn1_bg;
} GX;
static void gfx_reset(void) { mset(&GX, 0, sizeof GX); }
/* Letters of 8 rows out of the 16-row font (2026-12-20: one row of every two was left out, and the bars of B, E or A
 * went with them). The rows that go are those most like the next one; the letters keep their common line (row 6) and
 * what hangs under it is row 7. Frames and blocks (176-223) and the signs under 32 as before. */
static uint8_t f8[256][8], f8_ok[256];
static int bits_of(int v) { int n = 0; while (v) { n += v & 1; v >>= 1; } return n; }
static const uint8_t *font8(const uint8_t *f, int c) {
	uint8_t *o = f8[c]; if (f8_ok[c]) return o;
	const uint8_t *g = f + c * 16;
	if (c < 32 || (c >= 176 && c < 224)) { for (int r = 0; r < 8; r++) o[r] = g[r * 2 + 1]; f8_ok[c] = 1; return o; }
	o[0] = g[2] ? g[2] : g[1]; o[1] = g[3] != o[0] && g[3] ? g[3] : g[4];
	int best = 1 << 20, ba = 5, bb8 = 6;                       /* of rows 5 to 11, two go */
	for (int a = 5; a < 11; a++) for (int b = a + 1; b < 11; b++) {
		int ka = a - 1, kb8 = b + 1, ca, cb;
		if (b == a + 1) { ca = bits_of(g[a] ^ g[ka]); cb = bits_of(g[b] ^ g[kb8]); }
		else { int u = bits_of(g[a] ^ g[a - 1]), v = bits_of(g[a] ^ g[a + 1]); ca = u < v ? u : v; u = bits_of(g[b] ^ g[b - 1]); v = bits_of(g[b] ^ g[b + 1]); cb = u < v ? u : v; }
		if (ca * ca + cb * cb < best) { best = ca * ca + cb * cb; ba = a; bb8 = b; }
	}
	int n = 2; for (int r = 5; r < 12; r++) if (r != ba && r != bb8) o[n++] = g[r];
	o[7] = g[14] ? g[14] : g[13] ? g[13] : g[12];
	f8_ok[c] = 1; return o;
}
static const uint8_t *font_of(int h, int c, int row) {          /* a row of letter c at height h (8, 14 or 16) */
	static uint8_t zero;
	const uint8_t *f = H->font16; if (!f) return &zero;
	if (h == 16) return f + c * 16 + row;
	if (h == 14) return f + c * 16 + row + 1;
	return font8(f, c) + row;
}
static uint32_t rgb63(int r, int g, int b) { return (uint32_t)(r * 255 / 63) << 16 | (uint32_t)(g * 255 / 63) << 8 | (uint32_t)(b * 255 / 63); }
static void vga256(void) {
	for (int i = 0; i < 16; i++) S.pal[i] = EGA16[i];
	static const uint8_t gray[16] = {0, 5, 8, 11, 14, 17, 20, 24, 28, 32, 36, 40, 45, 50, 56, 63};
	for (int i = 0; i < 16; i++) S.pal[16 + i] = rgb63(gray[i], gray[i], gray[i]);
	int at = 32;
	static const uint8_t bright[3] = {63, 28, 16};
	for (int v = 0; v < 3; v++) for (int s = 0; s < 3; s++) {
		int hi = bright[v], lo = s == 0 ? 0 : s == 1 ? hi / 2 : hi * 45 / 63;
		int st[5]; for (int k = 0; k < 5; k++) st[k] = lo + (hi - lo) * k / 4;
		/* 24 hues: blue, magenta, red, yellow, green, cyan, back to blue */
		for (int h = 0; h < 24; h++) {
			int r, g, b, q = h % 4, seg = h / 4;
			switch (seg) {
			case 0: r = st[q]; g = st[0]; b = st[4]; break;
			case 1: r = st[4]; g = st[0]; b = st[4 - q]; break;
			case 2: r = st[4]; g = st[q]; b = st[0]; break;
			case 3: r = st[4 - q]; g = st[4]; b = st[0]; break;
			case 4: r = st[0]; g = st[4]; b = st[q]; break;
			default: r = st[0]; g = st[4 - q]; b = st[4]; break;
			}
			S.pal[at++] = rgb63(r, g, b);
		}
	}
	while (at < 256) S.pal[at++] = 0;
}
static void pal_default(void) {
	if (S.mode == 13) { vga256(); return; }
	if (S.mode == 1) {           /* palette 1: cyan, magenta, white; palette 0: green, red, yellow */
		static const uint32_t p0[4] = {0, 0x55FF55, 0xFF5555, 0xFFFF55}, p1[4] = {0, 0x55FFFF, 0xFF55FF, 0xFFFFFF};
		for (int i = 1; i < 4; i++) S.pal[i] = GX.scrn1_pal ? p0[i] : p1[i];
		S.pal[0] = EGA16[GX.scrn1_bg & 15];
		return;
	}
	if (S.mode == 2 || S.mode == 11) { S.pal[0] = 0; S.pal[1] = 0xFFFFFF; return; }
	if (S.mode == 10) { S.pal[0] = 0; S.pal[1] = 0xAAAAAA; S.pal[2] = 0x555555; S.pal[3] = 0xFFFFFF; return; }
	for (int i = 0; i < 16; i++) S.pal[i] = EGA16[i];
}
static void gfx_view_reset(void) { GX.vx1 = 0; GX.vy1 = 0; GX.vx2 = S.w - 1; GX.vy2 = S.h - 1; GX.vrel = 0; }
static void gfx_mode_init(int mode) {
	int w, h, ch, nc, pages;
	switch (mode) {
	case 1: w = 320; h = 200; ch = 8; nc = 4; pages = 1; break;
	case 2: w = 640; h = 200; ch = 8; nc = 2; pages = 1; break;
	case 7: w = 320; h = 200; ch = 8; nc = 16; pages = 8; break;
	case 8: w = 640; h = 200; ch = 8; nc = 16; pages = 4; break;
	case 9: w = 640; h = 350; ch = 14; nc = 16; pages = 2; break;
	case 10: w = 640; h = 350; ch = 14; nc = 4; pages = 2; break;
	case 11: w = 640; h = 480; ch = 16; nc = 2; pages = 1; break;
	case 12: w = 640; h = 480; ch = 16; nc = 16; pages = 1; break;
	case 13: w = 320; h = 200; ch = 8; nc = 256; pages = 1; break;
	default: qerr(E_ILLEGAL); return;
	}
	gfx_free_pages();
	S.w = w; S.h = h; S.cw = 8; S.ch = ch; S.cols = w / 8; S.rows = h / ch; S.ncol = nc;
	for (int i = 0; i < pages; i++) GX.page[i] = qalloc((uint64_t)w * (uint64_t)h);
	GX.npages = pages; GX.apage = 0; GX.vpage = 0; S.pix = GX.page[0];
	S.fg = nc > 16 ? 15 : nc - 1; if (mode == 1) S.fg = 3; S.bg = 0;      /* 2026-12-20: 255 is black in SCREEN 13 */
	GX.win = 0; gfx_view_reset(); GX.lx = w / 2; GX.ly = h / 2;
	qfree(S.ch8); qfree(S.at8); S.ch8 = 0; S.at8 = 0;
	pal_default();
}
static uint8_t *view_page(void) { return GX.page[GX.vpage] ? GX.page[GX.vpage] : S.pix; }
static void gfx_free_pages(void) { for (int i = 0; i < 8; i++) { qfree(GX.page[i]); GX.page[i] = 0; } S.pix = 0; GX.npages = 0; }
static void gfx_clear(int what);
static void gfx_view_cls(void) { gfx_clear(GX.vx1 == 0 && GX.vy1 == 0 && GX.vx2 == S.w - 1 && GX.vy2 == S.h - 1 ? 0 : 1); }

/* ---- Pixels ---- */
static int to_phys_x(double x) {
	double p = x;
	if (GX.win) p = (x - GX.wx1) / (GX.wx2 - GX.wx1) * (GX.vx2 - GX.vx1);
	p = f_rint(p);
	return (int)p + (GX.win || GX.vrel ? GX.vx1 : 0);
}
static int to_phys_y(double y) {
	double p = y;
	if (GX.win) p = GX.wscreen ? (y - GX.wy1) / (GX.wy2 - GX.wy1) * (GX.vy2 - GX.vy1) : (GX.wy2 - y) / (GX.wy2 - GX.wy1) * (GX.vy2 - GX.vy1);
	p = f_rint(p);
	return (int)p + (GX.win || GX.vrel ? GX.vy1 : 0);
}
static double to_log_x(int px) {
	double p = px - (GX.win || GX.vrel ? GX.vx1 : 0);
	if (GX.win) return GX.wx1 + p * (GX.wx2 - GX.wx1) / (GX.vx2 - GX.vx1);
	return p;
}
static double to_log_y(int py) {
	double p = py - (GX.win || GX.vrel ? GX.vy1 : 0);
	if (GX.win) return GX.wscreen ? GX.wy1 + p * (GX.wy2 - GX.wy1) / (GX.vy2 - GX.vy1) : GX.wy2 - p * (GX.wy2 - GX.wy1) / (GX.vy2 - GX.vy1);
	return p;
}
static void pset_phys(int x, int y, int c) {
	if (x < GX.vx1 || x > GX.vx2 || y < GX.vy1 || y > GX.vy2) return;
	S.pix[y * S.w + x] = (uint8_t)(c & (S.ncol - 1));
	S.dirty = 1;
}
static int get_phys(int x, int y) { if (x < 0 || y < 0 || x >= S.w || y >= S.h) return -1; return S.pix[y * S.w + x]; }
static void need_gfx(void) { if (S.mode == 0) qerr(E_ILLEGAL); }

static void gfx_clear(int what) {
	if (what == 0) { mset(S.pix, 0, (uint64_t)S.w * (uint64_t)S.h); S.cy = S.top; S.cx = 0; GX.lx = to_log_x((GX.vx1 + GX.vx2) / 2); GX.ly = to_log_y((GX.vy1 + GX.vy2) / 2); }
	else if (what == 1) { for (int y = GX.vy1; y <= GX.vy2; y++) mset(S.pix + y * S.w + GX.vx1, 0, (uint64_t)(GX.vx2 - GX.vx1 + 1)); }
	else { for (int y = S.top * S.ch; y < (S.bot + 1) * S.ch && y < S.h; y++) mset(S.pix + y * S.w, 0, (uint64_t)S.w); }
	S.dirty = 1;
}
static void gfx_glyph(int col, int row, int c) {
	int fg = S.fg & (S.ncol - 1);
	for (int y = 0; y < S.ch; y++) {
		uint8_t bits = *font_of(S.ch, c, y);
		int py = row * S.ch + y; if (py >= S.h) break;
		uint8_t *o = S.pix + py * S.w + col * 8;
		for (int x = 0; x < 8; x++) o[x] = bits & (0x80 >> x) ? (uint8_t)fg : 0;
	}
}
static void gfx_scroll_text(void) {
	int y0 = S.top * S.ch, y1 = (S.bot + 1) * S.ch; if (y1 > S.h) y1 = S.h;
	mmove(S.pix + y0 * S.w, S.pix + (y0 + S.ch) * S.w, (uint64_t)(y1 - y0 - S.ch) * (uint64_t)S.w);
	mset(S.pix + (y1 - S.ch) * S.w, 0, (uint64_t)S.ch * (uint64_t)S.w);
}
static int scr_char_at(int row, int col, int color) {
	if (row < 1 || row > S.rows || col < 1 || col > S.cols) qerr(E_ILLEGAL);
	if (S.mode == 0) { int i = (row - 1) * S.cols + col - 1; return color ? S.at8[i] : S.ch8[i]; }
	if (color) return 0;
	/* graphics: find the letter whose shape matches the cell */
	for (int c = 0; c < 256; c++) {
		int ok = 1;
		for (int y = 0; y < S.ch && ok; y++) {
			uint8_t bits = *font_of(S.ch, c, y);
			for (int x = 0; x < 8; x++) { int p = get_phys((col - 1) * 8 + x, (row - 1) * S.ch + y); if ((p != 0) != ((bits & (0x80 >> x)) != 0)) { ok = 0; break; } }
		}
		if (ok) return c;
	}
	return 0;
}
static int gfx_point(double x, double y) {
	need_gfx();
	int px = to_phys_x(x), py = to_phys_y(y);
	if (px < GX.vx1 || px > GX.vx2 || py < GX.vy1 || py > GX.vy2) return -1;
	return get_phys(px, py);
}
static double gfx_point_info(int w) {
	switch (w) {
	case 0: return to_phys_x(GX.lx) - (GX.vrel || GX.win ? GX.vx1 : 0);
	case 1: return to_phys_y(GX.ly) - (GX.vrel || GX.win ? GX.vy1 : 0);
	case 2: return GX.lx;
	case 3: return GX.ly;
	}
	qerr(E_ILLEGAL); return 0;
}
static double gfx_pmap(double v, int w) {
	switch (w) {
	case 0: return to_phys_x(v) - (GX.vrel || GX.win ? GX.vx1 : 0);
	case 1: return to_phys_y(v) - (GX.vrel || GX.win ? GX.vy1 : 0);
	case 2: return to_log_x((int)v + (GX.vrel || GX.win ? GX.vx1 : 0));
	case 3: return to_log_y((int)v + (GX.vrel || GX.win ? GX.vy1 : 0));
	}
	qerr(E_ILLEGAL); return 0;
}

/* ---- Lines, boxes, circles ---- */
static void line_phys(int x0, int y0, int x1, int y1, int c, uint16_t style, int *bit) {
	int dx = x1 > x0 ? x1 - x0 : x0 - x1, dy = y1 > y0 ? y1 - y0 : y0 - y1;
	int sx = x0 < x1 ? 1 : -1, sy = y0 < y1 ? 1 : -1, err = dx - dy;
	for (;;) {
		if (style == 0xFFFF || (style & (0x8000 >> (*bit & 15)))) pset_phys(x0, y0, c);
		(*bit)++;
		if (x0 == x1 && y0 == y1) break;
		int e2 = 2 * err;
		if (e2 > -dy) { err -= dy; x0 += sx; }
		if (e2 < dx) { err += dx; y0 += sy; }
	}
}
static void read_point(double *x, double *y) {
	int step = accept(K_STEP);
	expect('('); *x = eval_num(); expect(','); *y = eval_num(); expect(')');
	if (step) { *x += GX.lx; *y += GX.ly; }
}
static int opt_color(int dflt) { if (accept(',')) { if (TK != ',' && !at_end()) return eval_int(); } return dflt; }
static void stmt_pset(int preset) {
	need_gfx();
	double x, y; read_point(&x, &y);
	int c = preset ? 0 : S.fg;
	if (accept(',')) c = eval_int();
	pset_phys(to_phys_x(x), to_phys_y(y), c);
	GX.lx = x; GX.ly = y;
}
static void stmt_line(void) {
	need_gfx();
	double x1 = GX.lx, y1 = GX.ly, x2, y2;
	if (TK != '-') read_point(&x1, &y1);
	expect('-');
	{ int step = accept(K_STEP); expect('('); x2 = eval_num(); expect(','); y2 = eval_num(); expect(')'); if (step) { x2 += x1; y2 += y1; } }
	int c = S.fg, box = 0; uint16_t style = 0xFFFF;
	if (accept(',')) {
		if (TK != ',' && !at_end()) c = eval_int();
		if (accept(',')) {
			if (TK == TK_ID && (scmp(names[T[pc].b].s, "B") == 0 || scmp(names[T[pc].b].s, "BF") == 0)) { box = names[T[pc].b].s[1] ? 2 : 1; pc++; }
			if (accept(',')) style = (uint16_t)eval_lng();
		}
	}
	int px1 = to_phys_x(x1), py1 = to_phys_y(y1), px2 = to_phys_x(x2), py2 = to_phys_y(y2), bit = 0;
	if (box == 2) {
		int a = px1 < px2 ? px1 : px2, b = px1 < px2 ? px2 : px1, t = py1 < py2 ? py1 : py2, u = py1 < py2 ? py2 : py1;
		for (int y = t; y <= u; y++) for (int x = a; x <= b; x++) pset_phys(x, y, c);
	} else if (box == 1) {
		line_phys(px1, py1, px2, py1, c, style, &bit); line_phys(px2, py1, px2, py2, c, style, &bit);
		line_phys(px2, py2, px1, py2, c, style, &bit); line_phys(px1, py2, px1, py1, c, style, &bit);
	} else line_phys(px1, py1, px2, py2, c, style, &bit);
	GX.lx = x2; GX.ly = y2;
}
static double default_aspect(void) { return 4.0 / 3.0 * (double)S.h / (double)S.w; }
static void circle_phys(int cx, int cy, double rx, double ry, int c, double a0, double a1, int arc, int l0, int l1) {
	const double TWO_PI = 6.283185307179586;
	double r = rx > ry ? rx : ry; if (r < 0.5) r = 0.5;
	double stepa = 0.5 / r; if (stepa > 0.1) stepa = 0.1;
	if (a1 < a0) a1 += TWO_PI;
	if (!arc) { a0 = 0; a1 = TWO_PI; }
	int lx = 1 << 30, ly = 0;
	for (double a = a0; ; a += stepa) {
		if (a > a1) a = a1;
		int x = cx + (int)f_rint(rx * (double)x_cos(a)), y = cy - (int)f_rint(ry * (double)x_sin(a));
		if (x != lx || y != ly) pset_phys(x, y, c);
		lx = x; ly = y;
		if (a >= a1) break;
	}
	int bit = 0;
	if (l0) line_phys(cx, cy, cx + (int)f_rint(rx * (double)x_cos(a0)), cy - (int)f_rint(ry * (double)x_sin(a0)), c, 0xFFFF, &bit);
	if (l1) line_phys(cx, cy, cx + (int)f_rint(rx * (double)x_cos(a1)), cy - (int)f_rint(ry * (double)x_sin(a1)), c, 0xFFFF, &bit);
}
static void stmt_circle(void) {
	need_gfx();
	double x, y; read_point(&x, &y);
	expect(','); double r = eval_num();
	int c = S.fg, arc = 0, l0 = 0, l1 = 0; double a0 = 0, a1 = 0, asp = default_aspect();
	if (accept(',')) {
		if (TK != ',' && !at_end()) c = eval_int();
		if (accept(',')) {
			if (TK != ',' && !at_end()) { a0 = eval_num(); arc = 1; }
			if (accept(',')) {
				if (TK != ',' && !at_end()) { a1 = eval_num(); arc = 1; }
				if (accept(',')) asp = eval_num();
			} else if (arc) a1 = 6.283185307179586;
		}
	}
	if (arc) {
		if (a0 < 0) { l0 = 1; a0 = -a0; } if (a1 < 0) { l1 = 1; a1 = -a1; }
		if (!a1 && !l1) a1 = 6.283185307179586;
	}
	double sx = 1; if (GX.win) sx = (double)(GX.vx2 - GX.vx1) / (GX.wx2 - GX.wx1); if (sx < 0) sx = -sx;
	double pr = r * sx, rx = pr, ry = pr;
	if (asp < 1) ry = pr * asp; else rx = pr / asp;
	circle_phys(to_phys_x(x), to_phys_y(y), rx, ry, c, a0, a1, arc, l0, l1);
	GX.lx = x; GX.ly = y;
}

/* ---- PAINT: a fill up to the border colour; a tile string gives a pattern ---- */
static int tile_color(const QS *t, int x, int y) {
	int rows;
	if (S.mode == 13) { rows = t->len / 8; if (!rows) return S.fg; return (uint8_t)t->d[(y % rows) * 8 + (x & 7)]; }
	if (S.ncol == 16) { rows = t->len / 4; if (!rows) return S.fg;
		int c = 0; for (int p = 0; p < 4; p++) if ((uint8_t)t->d[(y % rows) * 4 + p] & (0x80 >> (x & 7))) c |= 1 << p; return c; }
	if (S.ncol == 4) { rows = t->len; if (!rows) return S.fg; uint8_t b = (uint8_t)t->d[y % rows]; return (b >> (6 - 2 * (x & 3))) & 3; }
	rows = t->len; if (!rows) return S.fg;
	return ((uint8_t)t->d[y % rows] >> (7 - (x & 7))) & 1;
}
static void paint(int x0, int y0, int fill, const QS *tile, int border) {
	if (x0 < GX.vx1 || x0 > GX.vx2 || y0 < GX.vy1 || y0 > GX.vy2) return;
	int W = S.w;
	uint8_t *seen = qalloc((uint64_t)W * (uint64_t)S.h / 8 + 8);
	int cap = 4096, n = 0; int32_t *stk = qalloc(sizeof(int32_t) * 2 * (uint64_t)cap);
	stk[n * 2] = x0; stk[n * 2 + 1] = y0; n++;
	#define SEEN(x, y) (seen[((y) * W + (x)) >> 3] & (1 << (((y) * W + (x)) & 7)))
	#define MARK(x, y) (seen[((y) * W + (x)) >> 3] |= (uint8_t)(1 << (((y) * W + (x)) & 7)))
	while (n) {
		n--; int x = stk[n * 2], y = stk[n * 2 + 1];
		if (SEEN(x, y) || get_phys(x, y) == border) continue;
		int l = x, r = x;
		while (l > GX.vx1 && !SEEN(l - 1, y) && get_phys(l - 1, y) != border) l--;
		while (r < GX.vx2 && !SEEN(r + 1, y) && get_phys(r + 1, y) != border) r++;
		for (int i = l; i <= r; i++) { MARK(i, y); pset_phys(i, y, tile ? tile_color(tile, i, y) : fill); }
		for (int d = -1; d <= 1; d += 2) {
			int yy = y + d; if (yy < GX.vy1 || yy > GX.vy2) continue;
			for (int i = l; i <= r; i++) {
				if (SEEN(i, yy) || get_phys(i, yy) == border) continue;
				if (n + 1 >= cap) { int32_t *s2 = qalloc(sizeof(int32_t) * 4 * (uint64_t)cap); mcpy(s2, stk, sizeof(int32_t) * 2 * (uint64_t)n); qfree(stk); stk = s2; cap *= 2; }
				stk[n * 2] = i; stk[n * 2 + 1] = yy; n++;
				while (i < r && !SEEN(i + 1, yy) && get_phys(i + 1, yy) != border) i++;
			}
		}
	}
	#undef SEEN
	#undef MARK
	qfree(stk); qfree(seen);
}
static void stmt_paint(void) {
	need_gfx();
	double x, y; read_point(&x, &y);
	int fill = S.fg, border = -1; QS *tile = 0;
	if (accept(',')) {
		if (TK != ',' && !at_end()) { V v = eval(); if (v.t == T_STR) tile = v.s; else fill = (int)fit(v.n, T_INT); }
		if (accept(',')) { if (TK != ',' && !at_end()) border = eval_int(); if (accept(',')) { QS *bg = eval_str(); qfree(bg); } }
	}
	if (border < 0) border = tile ? S.fg : fill;
	paint(to_phys_x(x), to_phys_y(y), fill & (S.ncol - 1), tile, border & (S.ncol - 1));
	qfree(tile);
	GX.lx = x; GX.ly = y;
}

/* ---- DRAW: the graphics macro language ---- */
static int draw_angle, draw_ta, draw_scale = 4, draw_color = -1;
static void draw_run(const char *s, int n) {
	int i = 0;
	while (i < n) {
		int c = up(s[i++]);
		if (c == ' ' || c == ';') continue;
		int blank = 0, back = 0;
		while (c == 'B' || c == 'N') { if (c == 'B') blank = 1; else back = 1; while (i < n && s[i] == ' ') i++; if (i >= n) return; c = up(s[i++]); }
		/* a number, possibly signed, possibly =variable; (not supported: VARPTR$) */
		#define NUM(dflt, out) do { while (i < n && s[i] == ' ') i++; int sg = 1, any = 0; double v = 0; \
			if (i < n && (s[i] == '+' || s[i] == '-')) { if (s[i] == '-') sg = -1; i++; } \
			while (i < n && is_digit(s[i])) { v = v * 10 + (s[i++] - '0'); any = 1; } \
			out = any ? sg * v : (dflt); } while (0)
		double dx = 0, dy = 0, k;
		switch (c) {
		case 'U': NUM(1, k); dy = -k; break;
		case 'D': NUM(1, k); dy = k; break;
		case 'L': NUM(1, k); dx = -k; break;
		case 'R': NUM(1, k); dx = k; break;
		case 'E': NUM(1, k); dx = k; dy = -k; break;
		case 'F': NUM(1, k); dx = k; dy = k; break;
		case 'G': NUM(1, k); dx = -k; dy = k; break;
		case 'H': NUM(1, k); dx = -k; dy = -k; break;
		case 'M': {
			while (i < n && s[i] == ' ') i++;
			int rel = i < n && (s[i] == '+' || s[i] == '-');
			double mx, my; NUM(0, mx); while (i < n && (s[i] == ' ' || s[i] == ',')) i++; NUM(0, my);
			double ox = GX.lx, oy = GX.ly, nx, ny;
			if (rel) {
				double ax = mx * draw_scale / 4, ay = my * draw_scale / 4;
				double ang = (draw_ta ? draw_ta : draw_angle * 90) * 3.141592653589793 / 180;
				nx = ox + ax * (double)x_cos(ang) + ay * (double)x_sin(ang); ny = oy - ax * (double)x_sin(ang) + ay * (double)x_cos(ang);
			} else { nx = mx; ny = my; }
			if (!blank) { int bit = 0; line_phys(to_phys_x(ox), to_phys_y(oy), to_phys_x(nx), to_phys_y(ny), draw_color < 0 ? S.fg : draw_color, 0xFFFF, &bit); }
			if (!back) { GX.lx = nx; GX.ly = ny; }
			continue; }
		case 'A': NUM(0, k); draw_angle = ((int)k) & 3; draw_ta = 0; continue;
		case 'T': if (i < n && up(s[i]) == 'A') i++; NUM(0, k); draw_ta = (int)k; continue;
		case 'C': NUM(S.fg, k); draw_color = (int)k; continue;
		case 'S': NUM(4, k); draw_scale = (int)k; continue;
		case 'P': { double pcol, bcol; NUM(S.fg, pcol); while (i < n && (s[i] == ' ' || s[i] == ',')) i++; NUM(S.fg, bcol);
			paint(to_phys_x(GX.lx), to_phys_y(GX.ly), (int)pcol, 0, (int)bcol); continue; }
		case 'X': continue;
		default: qerr(E_ILLEGAL);
		}
		#undef NUM
		dx = dx * draw_scale / 4; dy = dy * draw_scale / 4;
		double ang = (draw_ta ? draw_ta : draw_angle * 90) * 3.141592653589793 / 180;
		double rx = dx * (double)x_cos(ang) + dy * (double)x_sin(ang), ry = -dx * (double)x_sin(ang) + dy * (double)x_cos(ang);
		double nx = GX.lx + rx, ny = GX.ly + ry;
		if (!blank) { int bit = 0; line_phys(to_phys_x(GX.lx), to_phys_y(GX.ly), to_phys_x(nx), to_phys_y(ny), draw_color < 0 ? S.fg : draw_color, 0xFFFF, &bit); }
		if (!back) { GX.lx = nx; GX.ly = ny; }
	}
}

/* ---- GET / PUT of pictures, in QBasic's own layout inside an INTEGER (or LONG) array ---- */
static int bits_per_pixel(void) { return S.ncol == 256 ? 8 : S.ncol == 4 ? 2 : 1; }
static int planes(void) { return S.ncol == 16 ? 4 : 1; }
static int64_t arr_bytes(Arr *a) { int e = a->t == T_INT ? 2 : a->t == T_LNG ? 4 : 0; if (!e) qerr(E_TYPE); return a->cnt * e; }
static int arr_getb(Arr *a, int64_t i) {
	int e = a->t == T_INT ? 2 : 4; int64_t k = i / e; int sh = (int)(i % e) * 8;
	uint32_t v = (uint32_t)(int32_t)a->n[k]; return (int)(v >> sh) & 255;
}
static void arr_setb(Arr *a, int64_t i, int b) {
	int e = a->t == T_INT ? 2 : 4; int64_t k = i / e; int sh = (int)(i % e) * 8;
	uint32_t v = (uint32_t)(int32_t)a->n[k]; v = (v & ~(255u << sh)) | (uint32_t)b << sh;
	a->n[k] = e == 2 ? (double)(int16_t)v : (double)(int32_t)v;
}
static Arr *pic_array(int64_t *start) {
	if (TK != TK_ID) qerr(E_SYNTAX);
	int32_t id = T[pc].v; Arr *a = arr_find(id); pc++;
	if (!a) qerr(E_ILLEGAL);
	*start = 0;
	if (accept('(')) {
		int32_t ix[8]; int n = 0;
		if (!accept(')')) { do ix[n++] = eval_lng(); while (accept(',')); expect(')'); }
		if (n) {
			LV l = arr_lv(a, ix, n);
			*start = (int64_t)(l.n - a->n) * (a->t == T_INT ? 2 : 4);
		}
	}
	return a;
}
static void stmt_gfx_get(void) {
	need_gfx();
	double x1, y1, x2, y2; read_point(&x1, &y1); expect('-'); read_point(&x2, &y2); expect(',');
	int64_t at; Arr *a = pic_array(&at);
	int px1 = to_phys_x(x1), py1 = to_phys_y(y1), px2 = to_phys_x(x2), py2 = to_phys_y(y2);
	if (px1 > px2) { int t = px1; px1 = px2; px2 = t; } if (py1 > py2) { int t = py1; py1 = py2; py2 = t; }
	if (px1 < 0 || py1 < 0 || px2 >= S.w || py2 >= S.h) qerr(E_ILLEGAL);
	int w = px2 - px1 + 1, h = py2 - py1 + 1, bpp = bits_per_pixel(), np = planes();
	int rowbytes = (w * bpp + 7) / 8;
	int64_t need = 4 + (int64_t)rowbytes * np * h;
	if (at + need > arr_bytes(a)) qerr(E_ILLEGAL);
	int64_t i = at;
	int wb = w * (S.mode == 13 ? 8 : bpp);
	if (S.mode == 13) { arr_setb(a, i, (wb) & 255); arr_setb(a, i + 1, wb >> 8); } else { arr_setb(a, i, wb & 255); arr_setb(a, i + 1, wb >> 8); }
	arr_setb(a, i + 2, h & 255); arr_setb(a, i + 3, h >> 8); i += 4;
	for (int y = 0; y < h; y++) for (int p = 0; p < np; p++) for (int b = 0; b < rowbytes; b++) {
		int v = 0;
		if (bpp == 8) v = get_phys(px1 + b, py1 + y);
		else for (int k = 0; k < 8 / bpp; k++) {
			int x = b * (8 / bpp) + k; if (x >= w) break;
			int c = get_phys(px1 + x, py1 + y);
			if (np == 4) c = (c >> p) & 1;
			v |= (c & ((1 << bpp) - 1)) << (8 - bpp - k * bpp);
		}
		arr_setb(a, i++, v);
	}
}
static void stmt_gfx_put(void) {
	need_gfx();
	double x, y; read_point(&x, &y); expect(',');
	int64_t at; Arr *a = pic_array(&at);
	int act = K_XOR;
	if (accept(',')) { act = TK; if (act != K_PSET && act != K_PRESET && act != K_AND && act != K_OR && act != K_XOR) qerr(E_SYNTAX); pc++; }
	int px = to_phys_x(x), py = to_phys_y(y), bpp = bits_per_pixel(), np = planes();
	int wb = arr_getb(a, at) | arr_getb(a, at + 1) << 8, h = arr_getb(a, at + 2) | arr_getb(a, at + 3) << 8;
	int w = S.mode == 13 ? wb / 8 : wb / bpp;
	int rowbytes = (w * bpp + 7) / 8;
	if (px < 0 || py < 0 || px + w > S.w || py + h > S.h) qerr(E_ILLEGAL);
	if (at + 4 + (int64_t)rowbytes * np * h > arr_bytes(a)) qerr(E_ILLEGAL);
	int64_t i = at + 4;
	for (int yy = 0; yy < h; yy++) {
		int row[2048]; for (int k = 0; k < w && k < 2048; k++) row[k] = 0;
		for (int p = 0; p < np; p++) for (int b = 0; b < rowbytes; b++) {
			int v = arr_getb(a, i++);
			if (bpp == 8) { if (b < w) row[b] = v; continue; }
			for (int k = 0; k < 8 / bpp; k++) {
				int xx = b * (8 / bpp) + k; if (xx >= w) break;
				int c = (v >> (8 - bpp - k * bpp)) & ((1 << bpp) - 1);
				if (np == 4) row[xx] |= c << p; else row[xx] = c;
			}
		}
		for (int k = 0; k < w; k++) {
			int o = get_phys(px + k, py + yy), c = row[k], r;
			switch (act) {
			case K_PSET: r = c; break; case K_PRESET: r = ~c; break; case K_AND: r = o & c; break; case K_OR: r = o | c; break; default: r = o ^ c;
			}
			S.pix[(py + yy) * S.w + px + k] = (uint8_t)(r & (S.ncol - 1));
		}
	}
	S.dirty = 1;
	GX.lx = x; GX.ly = y;
}

/* ---- COLOR, SCREEN, WIDTH, VIEW, WINDOW, PALETTE, PCOPY, OUT ---- */
static void set_pal(int attr, int32_t col) {
	if (attr < 0 || attr >= S.ncol) qerr(E_ILLEGAL);
	if (col < 0) { S.pal[attr] = 0; return; }
	if (S.mode == 12 || S.mode == 13) S.pal[attr] = rgb63(col & 63, (col >> 8) & 63, (col >> 16) & 63);
	else if (S.mode == 9 || S.mode == 0) S.pal[attr] = S.mode == 0 ? EGA16[col & 15] : ega64_rgb(col & 63);
	else S.pal[attr] = EGA16[col & 15];
	S.dirty = 1;
}
static int stmt_gfx(int k) {
	switch (k) {
	case K_COLOR: {
		int a = -1, b = -1, c = -1;
		if (!at_end() && TK != ',') a = eval_int();
		if (accept(',')) { if (!at_end() && TK != ',') b = eval_int(); if (accept(',')) c = eval_int(); }
		(void)c;
		if (S.mode == 0) {
			if (a != -1) { if (a < 0 || a > 31) qerr(E_ILLEGAL); S.fg = a; }
			if (b != -1) { if (b < 0 || b > 15) qerr(E_ILLEGAL); S.bg = b & 7; }
		} else if (S.mode == 1) {
			if (a != -1) { GX.scrn1_bg = a; }
			if (b != -1) GX.scrn1_pal = (b & 1) == 0;
			pal_default();
		} else if (S.mode == 2 || S.mode == 11) { if (a != -1 && (a < 0 || a > 1)) qerr(E_ILLEGAL); if (b != -1) qerr(E_ILLEGAL); if (a != -1) S.fg = a; }
		else {
			if (a != -1) { if (a < 0 || a >= S.ncol) qerr(E_ILLEGAL); S.fg = a; }
			if (b != -1) { if (S.mode == 12 || S.mode == 13) qerr(E_ILLEGAL); set_pal(0, S.mode == 9 ? EGA64[b & 15] : b); }
		}
		S.dirty = 1;
		return 1; }
	case K_SCREEN: {
		int m = -1, ap = -1, vp = -1;
		if (!at_end() && TK != ',') m = eval_int();
		if (accept(',')) { if (!at_end() && TK != ',') eval_int(); if (accept(',')) { if (!at_end() && TK != ',') ap = eval_int(); if (accept(',')) vp = eval_int(); } }
		if (m != -1 && m != S.mode) {
			if (m == 0) scr_mode(0, 80);
			else scr_mode(m, 0);
		} else if (m != -1 && m == S.mode && ap == -1 && vp == -1) { }
		if (ap != -1) { if (S.mode == 0) { if (ap) qerr(E_ILLEGAL); } else { if (ap < 0 || ap >= GX.npages) qerr(E_ILLEGAL); GX.apage = ap; S.pix = GX.page[ap]; if (vp == -1) vp = ap; } }
		if (vp != -1) { if (S.mode == 0) { if (vp) qerr(E_ILLEGAL); } else { if (vp < 0 || vp >= GX.npages) qerr(E_ILLEGAL); GX.vpage = vp; } }
		S.dirty = 1;
		return 1; }
	case K_WIDTH: {
		if (TK == '#' || TK == TK_STR) return 0;
		int c = -1, r = -1;
		if (!at_end() && TK != ',') c = eval_int();
		if (accept(',')) r = eval_int();
		if (S.mode == 0) {
			if (c != -1 && c != 40 && c != 80) qerr(E_ILLEGAL);
			if (r != -1 && r != 25 && r != 43 && r != 50) qerr(E_ILLEGAL);
			int nc = c != -1 ? c : S.cols, nr = r != -1 ? r : S.rows;
			if (nc != S.cols || nr != S.rows) {
				scr_mode(0, nc);
				if (nr != 25) { S.rows = nr; S.ch = 8; scr_alloc_text(); S.top = 0; S.bot = nr - 1; }
			}
		} else {
			if (c != -1 && c != 40 && c != 80) qerr(E_ILLEGAL);
			if (r != -1) {
				if (S.mode == 12 || S.mode == 11) { if (r != 30 && r != 60) qerr(E_ILLEGAL); S.ch = r == 60 ? 8 : 16; }
				else if (S.mode == 9 || S.mode == 10) { if (r != 25 && r != 43) qerr(E_ILLEGAL); S.ch = r == 43 ? 8 : 14; }
				else if (r != 25) qerr(E_ILLEGAL);
				S.rows = S.h / S.ch; S.top = 0; S.bot = S.rows - 1; S.cx = 0; S.cy = 0;
			}
		}
		return 1; }
	case K_VIEW:
		if (accept(K_PRINT)) {
			if (at_end()) { S.top = 0; S.bot = S.rows - 1; return 1; }
			int a = eval_int(); expect(K_TO); int b = eval_int();
			if (a < 1 || b > S.rows || a > b) qerr(E_ILLEGAL);
			S.top = a - 1; S.bot = b - 1; S.cx = 0; S.cy = S.top; return 1;
		}
		need_gfx();
		if (at_end()) { gfx_view_reset(); return 1; }
		{
			int scr = accept(K_SCREEN);
			double x1, y1, x2, y2;
			expect('('); x1 = eval_num(); expect(','); y1 = eval_num(); expect(')'); expect('-');
			expect('('); x2 = eval_num(); expect(','); y2 = eval_num(); expect(')');
			int a = (int)f_rint(x1 < x2 ? x1 : x2), b = (int)f_rint(x1 < x2 ? x2 : x1), c = (int)f_rint(y1 < y2 ? y1 : y2), d = (int)f_rint(y1 < y2 ? y2 : y1);
			if (a < 0 || c < 0 || b >= S.w || d >= S.h) qerr(E_ILLEGAL);
			int fill = -1, border = -1;
			if (accept(',')) { if (TK != ',' && !at_end()) fill = eval_int(); if (accept(',')) border = eval_int(); }
			if (border >= 0) {
				gfx_view_reset(); int bit = 0;
				line_phys(a - 1, c - 1, b + 1, c - 1, border, 0xFFFF, &bit); line_phys(b + 1, c - 1, b + 1, d + 1, border, 0xFFFF, &bit);
				line_phys(b + 1, d + 1, a - 1, d + 1, border, 0xFFFF, &bit); line_phys(a - 1, d + 1, a - 1, c - 1, border, 0xFFFF, &bit);
			}
			GX.vx1 = a; GX.vx2 = b; GX.vy1 = c; GX.vy2 = d; GX.vrel = !scr;
			if (fill >= 0) for (int y = c; y <= d; y++) for (int x = a; x <= b; x++) pset_phys(x, y, fill);
			GX.lx = to_log_x((a + b) / 2); GX.ly = to_log_y((c + d) / 2);
		}
		return 1;
	case K_WINDOW:
		need_gfx();
		if (at_end()) { GX.win = 0; return 1; }
		GX.wscreen = accept(K_SCREEN);
		expect('('); GX.wx1 = eval_num(); expect(','); GX.wy1 = eval_num(); expect(')'); expect('-');
		expect('('); GX.wx2 = eval_num(); expect(','); GX.wy2 = eval_num(); expect(')');
		if (GX.wx1 == GX.wx2 || GX.wy1 == GX.wy2) qerr(E_ILLEGAL);
		if (GX.wx1 > GX.wx2) { double t = GX.wx1; GX.wx1 = GX.wx2; GX.wx2 = t; }
		if (GX.wy1 > GX.wy2) { double t = GX.wy1; GX.wy1 = GX.wy2; GX.wy2 = t; }
		GX.win = 1; GX.lx = (GX.wx1 + GX.wx2) / 2; GX.ly = (GX.wy1 + GX.wy2) / 2;
		return 1;
	case K_PALETTE:
		if (at_end()) { pal_default(); S.dirty = 1; return 1; }
		if (accept(K_USING)) {
			int64_t at; Arr *a = pic_array(&at);
			int64_t first = at / (a->t == T_INT ? 2 : 4);
			for (int i = 0; i < S.ncol && i < 16 && first + i < a->cnt; i++) { int32_t c = (int32_t)a->n[first + i]; if (c >= 0) set_pal(i, c); }
			return 1;
		}
		{ int at = eval_int(); expect(','); int32_t c = eval_lng(); if (S.mode == 0 && (at > 15)) qerr(E_ILLEGAL); set_pal(at, c); }
		return 1;
	case K_PCOPY: {
		int a = eval_int(); expect(','); int b = eval_int();
		if (S.mode == 0) { if (a || b) qerr(E_ILLEGAL); return 1; }
		if (a < 0 || b < 0 || a >= GX.npages || b >= GX.npages) qerr(E_ILLEGAL);
		mcpy(GX.page[b], GX.page[a], (uint64_t)S.w * (uint64_t)S.h); S.dirty = 1;
		return 1; }
	case K_PSET: stmt_pset(0); return 1;
	case K_PRESET: stmt_pset(1); return 1;
	case K_LINE: stmt_line(); return 1;
	case K_CIRCLE: stmt_circle(); return 1;
	case K_PAINT: stmt_paint(); return 1;
	case K_DRAW: { need_gfx(); QS *s = eval_str(); draw_run(s->d, s->len); qfree(s); S.dirty = 1; return 1; }
	case K_GET: if (TK == '#' || TK == TK_NUM) return 0; if (TK == TK_ID && T[pc + 1].k == ',') return 0; stmt_gfx_get(); return 1;
	case K_PUT: if (TK == '#' || TK == TK_NUM) return 0; if (TK == TK_ID && T[pc + 1].k == ',') return 0; stmt_gfx_put(); return 1;
	case K_OUT: {
		int32_t port = eval_lng(); expect(','); int v = eval_int() & 255;
		if (port == 0x3C8) { GX.dac_index = v; GX.dac_part = 0; }
		else if (port == 0x3C9) {
			GX.dac[GX.dac_part++] = (uint8_t)(v & 63);
			if (GX.dac_part == 3) { GX.dac_part = 0; if (S.ncol == 256 || S.mode == 12) S.pal[GX.dac_index & 255] = rgb63(GX.dac[0], GX.dac[1], GX.dac[2]); GX.dac_index = (GX.dac_index + 1) & 255; S.dirty = 1; }
		}
		return 1; }
	case K_WAIT: { int32_t port = eval_lng(); while (accept(',')) eval_int(); if (port == 0x3DA) { scr_show(0); } return 1; }
	}
	return 0;
}
static int gfx_inp(int32_t port) {
	if (port == 0x3DA) { GX.retrace ^= 8; if (GX.retrace) scr_show(0); return GX.retrace; }
	if (port == 0x60) return 0;
	return 0;
}
