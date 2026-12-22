/* Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
 * Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
 * Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
 * Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE. */
/* El lector de libros: el texto de un PDF (lo incluye formatos.h). Los objetos se encuentran recorriendo el archivo
 * ("N G obj", y los que van dentro de los /ObjStm), sin fiarse de la tabla xref (las actualizaciones la rompen a
 * menudo). Las páginas en su orden (/Pages, /Kids, con /Resources heredados); de cada una, sus órdenes de texto
 * (Tj TJ ' " Td TD Tm T* y los formularios Do), con la tabla de letras de cada fuente (ToUnicode, WinAnsi, MacRoman,
 * Standard, /Differences). Las líneas se juntan en párrafos; un guion a final de línea une la palabra; los números de
 * página solos se quitan. Sin texto (escaneado) o cifrado: se dice, no se inventa. */
#ifndef LIBRO_PDF_H
#define LIBRO_PDF_H

struct PdBuf { const lb_u8 *b; lb_u64 n; };
struct PdFont { lb_u32 num, cap; int two; lb_u16 map[256]; lb_u32 nr; lb_u32 *lo, *hi, *dst; lb_u8 *dn; };   /* dn: letters in dst (1..3) */
#define PD_FONTS 512
struct LbPdf {
	const lb_u8 *d; lb_u64 n; lb_u32 max; lb_u64 *at; lb_u32 *stm, *sidx;
	lb_u8 **sbuf; lb_u64 *slen, *scap; lb_u32 nsb, nsbcap;            /* the object streams, decoded */
	struct PdFont font[PD_FONTS]; lb_u32 nfont;
	/* the line being made */
	lb_u32 line[4096]; lb_u32 ll; double ly, lx_end, gap, maxx; int has_line, last_sent, newpage; lb_u32 pages;
	struct LbOut *t; lb_u64 chars;
};
static int pd_ws(lb_u8 c) { return c == ' ' || c == '\n' || c == '\r' || c == '\t' || c == '\f' || c == 0; }
static int pd_delim(lb_u8 c) { return pd_ws(c) || c == '/' || c == '[' || c == ']' || c == '<' || c == '>' || c == '(' || c == ')' || c == '{' || c == '}' || c == '%'; }
static void pd_skipws(struct PdBuf b, lb_u64 *i) { while (*i < b.n) { if (b.b[*i] == '%') { while (*i < b.n && b.b[*i] != '\n' && b.b[*i] != '\r') (*i)++; } else if (pd_ws(b.b[*i])) (*i)++; else break; } }
static int pd_isnum(lb_u8 c) { return (c >= '0' && c <= '9') || c == '-' || c == '+' || c == '.'; }
static double pd_num(struct PdBuf b, lb_u64 *i) {
	double v = 0, f = 0.1; int neg = 0, dot = 0;
	if (*i < b.n && (b.b[*i] == '-' || b.b[*i] == '+')) { neg = b.b[*i] == '-'; (*i)++; }
	while (*i < b.n) { lb_u8 c = b.b[*i]; if (c == '.' && !dot) dot = 1; else if (c >= '0' && c <= '9') { if (dot) { v += (c - '0') * f; f /= 10; } else v = v * 10 + (c - '0'); } else break; (*i)++; }
	return neg ? -v : v;
}
/* "N G R" at i: N, and i past it; 0 if not a reference. */
static lb_u32 pd_ref(struct PdBuf b, lb_u64 *i) {
	lb_u64 p = *i; if (p >= b.n || b.b[p] < '0' || b.b[p] > '9') return 0;
	lb_u64 v = 0; while (p < b.n && b.b[p] >= '0' && b.b[p] <= '9') v = v * 10 + (b.b[p++] - '0');
	if (p >= b.n || !pd_ws(b.b[p])) return 0; pd_skipws(b, &p);
	if (p >= b.n || b.b[p] < '0' || b.b[p] > '9') return 0; while (p < b.n && b.b[p] >= '0' && b.b[p] <= '9') p++;
	if (p >= b.n || !pd_ws(b.b[p])) return 0; pd_skipws(b, &p);
	if (p >= b.n || b.b[p] != 'R' || (p + 1 < b.n && !pd_delim(b.b[p + 1]))) return 0;
	*i = p + 1; return v > 0xffffff ? 0 : (lb_u32)v;
}
static void pd_skipval(struct PdBuf b, lb_u64 *i) {
	pd_skipws(b, i); if (*i >= b.n) return;
	lb_u8 c = b.b[*i];
	if (c == '<' && *i + 1 < b.n && b.b[*i + 1] == '<') { *i += 2; for (int g = 0; g < 100000; g++) { pd_skipws(b, i); if (*i >= b.n) return; if (b.b[*i] == '>' && *i + 1 < b.n && b.b[*i + 1] == '>') { *i += 2; return; } pd_skipval(b, i); } return; }
	if (c == '[') { (*i)++; for (int g = 0; g < 1000000; g++) { pd_skipws(b, i); if (*i >= b.n) return; if (b.b[*i] == ']') { (*i)++; return; } pd_skipval(b, i); } return; }
	if (c == '(') { int depth = 0; while (*i < b.n) { lb_u8 x = b.b[(*i)++]; if (x == '\\') (*i)++; else if (x == '(') depth++; else if (x == ')' && !--depth) return; } return; }
	if (c == '<') { while (*i < b.n && b.b[*i] != '>') (*i)++; (*i)++; return; }
	if (c == '/') { (*i)++; while (*i < b.n && !pd_delim(b.b[*i])) (*i)++; return; }
	if (pd_isnum(c)) { if (pd_ref(b, i)) return; (*i)++; while (*i < b.n && !pd_delim(b.b[*i])) (*i)++; return; }
	(*i)++; while (*i < b.n && !pd_delim(b.b[*i])) (*i)++;
}
/* In the dictionary at i, the value of /key: its place. */
static int pd_get(struct PdBuf b, lb_u64 i, const char *key, lb_u64 *v) {
	pd_skipws(b, &i); if (i + 1 >= b.n || b.b[i] != '<' || b.b[i + 1] != '<') return 0; i += 2;
	lb_u64 kl = 0; while (key[kl]) kl++;
	for (int g = 0; g < 100000; g++) {
		pd_skipws(b, &i); if (i >= b.n || b.b[i] != '/') return 0;
		lb_u64 s = ++i; while (i < b.n && !pd_delim(b.b[i])) i++;
		int hit = i - s == kl; for (lb_u64 j = 0; hit && j < kl; j++) if (b.b[s + j] != (lb_u8)key[j]) hit = 0;
		pd_skipws(b, &i); if (hit) { *v = i; return 1; }
		pd_skipval(b, &i);
	}
	return 0;
}
static int pd_name_is(struct PdBuf b, lb_u64 i, const char *nm) { pd_skipws(b, &i); if (i >= b.n || b.b[i] != '/') return 0; i++; while (*nm) { if (i >= b.n || b.b[i] != (lb_u8)*nm) return 0; i++; nm++; } return i >= b.n || pd_delim(b.b[i]); }
/* Object N: where its value starts. */
static int pd_obj(struct LbPdf *p, lb_u32 num, struct PdBuf *b, lb_u64 *i) {
	if (num > p->max || !p->at[num]) return 0;
	if (p->stm[num]) { lb_u32 s = p->stm[num] - 1; b->b = p->sbuf[s]; b->n = p->slen[s]; *i = p->at[num]; return 1; }
	b->b = p->d; b->n = p->n; *i = p->at[num]; return 1;
}
/* A value that may be a reference: followed to its object (a few times at most). */
static void pd_follow(struct LbPdf *p, struct PdBuf *b, lb_u64 *i) {
	for (int k = 0; k < 8; k++) { lb_u64 j = *i; pd_skipws(*b, &j); lb_u32 r = pd_ref(*b, &j); if (!r) { *i = j; return; } struct PdBuf nb; lb_u64 ni; if (!pd_obj(p, r, &nb, &ni)) return; *b = nb; *i = ni; }
}
static int pd_getf(struct LbPdf *p, struct PdBuf *b, lb_u64 i, const char *key, lb_u64 *v) { if (!pd_get(*b, i, key, v)) return 0; pd_follow(p, b, v); return 1; }
static double pd_numval(struct LbPdf *p, struct PdBuf b, lb_u64 i, const char *key, double def) { lb_u64 v; if (!pd_getf(p, &b, i, key, &v)) return def; pd_skipws(b, &v); return v < b.n && pd_isnum(b.b[v]) ? pd_num(b, &v) : def; }

/* ---- Streams ---- */
static lb_u8 *pd_lzw(const lb_u8 *in, lb_u64 n, lb_u64 *on, lb_u64 *ac) {
	lb_u64 cap = n * 4 + 4096; *ac = cap; lb_u8 *o = lb_alloc(cap); if (!o) return 0;
	static lb_u32 pre[4096], len[4096]; static lb_u8 last[4096], first[4096];
	lb_u64 bitpos = 0, out = 0; lb_u32 next = 258, w = 9; long old = -1;
	for (lb_u32 k = 0; k < 256; k++) { len[k] = 1; first[k] = last[k] = (lb_u8)k; }
	while ((bitpos + w) <= n * 8) {
		lb_u32 c = 0; for (lb_u32 k = 0; k < w; k++, bitpos++) c = c << 1 | ((in[bitpos >> 3] >> (7 - (bitpos & 7))) & 1);
		if (c == 256) { next = 258; w = 9; old = -1; continue; }
		if (c == 257) break;
		lb_u32 e = c;
		if (c >= next) { if (old < 0) break; e = (lb_u32)old; }
		if (e >= next && e > 255) break;
		lb_u32 l = len[e] + (c >= next); if (out + l > cap) break;
		lb_u32 x = e; for (lb_u32 k = len[e]; k-- > 0;) { o[out + k] = last[x]; x = pre[x]; }
		if (c >= next) o[out + l - 1] = first[old];
		if (old >= 0 && next < 4096) { pre[next] = (lb_u32)old; last[next] = o[out]; first[next] = first[old]; len[next] = len[old] + 1; next++; }
		out += l; old = (long)c;
		if (next + 1 >= (1u << w) && w < 12) w++;
	}
	*on = out; return o;
}
static lb_u8 *pd_unhex(const lb_u8 *in, lb_u64 n, lb_u64 *on, lb_u64 *ac) {
	*ac = n / 2 + 2; lb_u8 *o = lb_alloc(*ac); if (!o) return 0; lb_u64 k = 0; int h = -1;
	for (lb_u64 j = 0; j < n && in[j] != '>'; j++) { int c = lb_lower(in[j]); int v = c >= '0' && c <= '9' ? c - '0' : c >= 'a' && c <= 'f' ? c - 'a' + 10 : -1; if (v < 0) continue; if (h < 0) h = v; else { o[k++] = (lb_u8)(h << 4 | v); h = -1; } }
	if (h >= 0) o[k++] = (lb_u8)(h << 4); *on = k; return o;
}
static lb_u8 *pd_un85(const lb_u8 *in, lb_u64 n, lb_u64 *on, lb_u64 *ac) {
	*ac = n + 8; lb_u8 *o = lb_alloc(*ac); if (!o) return 0; lb_u64 k = 0; lb_u32 v = 0; int c = 0;
	for (lb_u64 j = 0; j < n; j++) {
		lb_u8 x = in[j]; if (x == '~') break; if (pd_ws(x)) continue;
		if (x == 'z' && !c) { o[k++] = 0; o[k++] = 0; o[k++] = 0; o[k++] = 0; continue; }
		if (x < '!' || x > 'u') continue; v = v * 85 + (x - '!'); if (++c == 5) { o[k++] = (lb_u8)(v >> 24); o[k++] = (lb_u8)(v >> 16); o[k++] = (lb_u8)(v >> 8); o[k++] = (lb_u8)v; v = 0; c = 0; }
	}
	if (c > 1) { for (int r = c; r < 5; r++) v = v * 85 + 84; for (int r = 0; r < c - 1; r++) o[k++] = (lb_u8)(v >> (24 - 8 * r)); }
	*on = k; return o;
}
static lb_u8 *pd_flate(const lb_u8 *in, lb_u64 n, lb_u64 *on, lb_u64 *ac) {
	for (lb_u64 cap = n * 6 + 8192; cap < (512ull << 20); cap *= 4) {
		lb_u8 *o = lb_alloc(cap); if (!o) return 0; int ok;
		lb_u64 got = lb_zlib(in, n, o, cap, &ok);
		if (ok || got < cap) { *on = got; *ac = cap; return o; }
		lb_free(o, cap);
	}
	return 0;
}
/* PNG predictors (xref and object streams): rows of columns bytes, each with its filter byte. */
static lb_u64 pd_png(lb_u8 *d, lb_u64 n, lb_u32 cols) {
	if (!cols) return n; lb_u64 rows = n / (cols + 1), o = 0; static lb_u8 prev[8192]; if (cols > sizeof prev) return n;
	lb_set(prev, 0, cols);
	for (lb_u64 r = 0; r < rows; r++) {
		lb_u8 f = d[r * (cols + 1)]; lb_u8 *s = d + r * (cols + 1) + 1;
		for (lb_u32 c = 0; c < cols; c++) {
			lb_u8 a = c ? d[o + c - 1] : 0, up = prev[c], ul = c ? prev[c - 1] : 0, x = s[c];
			if (f == 1) x += a; else if (f == 2) x += up; else if (f == 3) x += (lb_u8)((a + up) / 2);
			else if (f == 4) { int pp = a + up - ul, pa = pp > a ? pp - a : a - pp, pb = pp > up ? pp - up : up - pp, pc = pp > ul ? pp - ul : ul - pp; x += (pa <= pb && pa <= pc) ? a : pb <= pc ? up : ul; }
			d[o + c] = x;
		}
		lb_cpy(prev, d + o, cols); o += cols;
	}
	return o;
}
/* The data of the stream whose dictionary is at i, its filters undone: alloc'd (*cap bytes, to free), or 0. */
static lb_u8 *pd_stream(struct LbPdf *p, struct PdBuf b, lb_u64 i, lb_u64 *on, lb_u64 *cap) {
	lb_u64 j = i; pd_skipval(b, &j); pd_skipws(b, &j);
	if (j + 6 > b.n || !lb_at(b.b, b.n, j, "stream")) return 0;
	j += 6; if (j < b.n && b.b[j] == '\r') j++; if (j < b.n && b.b[j] == '\n') j++;
	double dl = pd_numval(p, b, i, "Length", -1); lb_u64 len = dl < 0 ? b.n : (lb_u64)dl;
	int good = 0; if (j + len <= b.n) { lb_u64 q = j + len; pd_skipws(b, &q); good = lb_at(b.b, b.n, q, "endstream"); }
	if (!good) len = lb_find(b.b, b.n, j, "endstream") - j;
	const lb_u8 *raw = b.b + j; lb_u64 rn = len;
	/* the filters: a name or an array of names */
	char kind[8]; int nf = 0; lb_u64 f; struct PdBuf fb = b;
	if (pd_getf(p, &fb, i, "Filter", &f)) {
		pd_skipws(fb, &f); lb_u64 q = f, e = f; int arr = f < fb.n && fb.b[f] == '[';
		if (arr) { pd_skipval(fb, &e); q = f + 1; } else e = f + 1;
		while (nf < 8) {
			pd_skipws(fb, &q); if (q >= fb.n || fb.b[q] != '/' || (arr && q >= e)) break;
			if (pd_name_is(fb, q, "FlateDecode") || pd_name_is(fb, q, "Fl")) kind[nf++] = 'F';
			else if (pd_name_is(fb, q, "LZWDecode") || pd_name_is(fb, q, "LZW")) kind[nf++] = 'L';
			else if (pd_name_is(fb, q, "ASCIIHexDecode") || pd_name_is(fb, q, "AHx")) kind[nf++] = 'H';
			else if (pd_name_is(fb, q, "ASCII85Decode") || pd_name_is(fb, q, "A85")) kind[nf++] = '8';
			else return 0;   /* images (DCT, JBIG2, CCITT...): no text here */
			pd_skipval(fb, &q); if (!arr) break;
		}
	}
	lb_u32 pred = 0, cols = 1; lb_u64 dp; struct PdBuf db = b;
	if (pd_getf(p, &db, i, "DecodeParms", &dp)) { pd_skipws(db, &dp); if (dp < db.n && db.b[dp] == '[') { dp++; pd_skipws(db, &dp); } if (dp + 1 < db.n && db.b[dp] == '<') { pred = (lb_u32)pd_numval(p, db, dp, "Predictor", 0); cols = (lb_u32)pd_numval(p, db, dp, "Columns", 1); } }
	lb_u8 *cur = 0; lb_u64 cn = 0, cc = 0;
	for (int k = 0; k < nf; k++) {
		const lb_u8 *src = cur ? cur : raw; lb_u64 sn = cur ? cn : rn, nn = 0, na = 0; lb_u8 *nx;
		if (kind[k] == 'F') nx = pd_flate(src, sn, &nn, &na); else if (kind[k] == 'L') nx = pd_lzw(src, sn, &nn, &na);
		else if (kind[k] == 'H') nx = pd_unhex(src, sn, &nn, &na); else nx = pd_un85(src, sn, &nn, &na);
		if (cur) lb_free(cur, cc);
		if (!nx) return 0;
		cur = nx; cn = nn; cc = na;
		if (pred >= 10 && (kind[k] == 'F' || kind[k] == 'L')) cn = pd_png(cur, cn, cols);
	}
	if (!cur) { cc = rn + 1; cur = lb_alloc(cc); if (!cur) return 0; lb_cpy(cur, raw, rn); cn = rn; }
	*on = cn; *cap = cc; return cur;
}

/* ---- Fonts ---- */
static const lb_u16 MACROMAN[128] = {0xc4,0xc5,0xc7,0xc9,0xd1,0xd6,0xdc,0xe1,0xe0,0xe2,0xe4,0xe3,0xe5,0xe7,0xe9,0xe8,0xea,0xeb,0xed,0xec,0xee,0xef,0xf1,0xf3,0xf2,0xf4,0xf6,0xf5,0xfa,0xf9,0xfb,0xfc,
	0x2020,0xb0,0xa2,0xa3,0xa7,0x2022,0xb6,0xdf,0xae,0xa9,0x2122,0xb4,0xa8,0x2260,0xc6,0xd8,0x221e,0xb1,0x2264,0x2265,0xa5,0xb5,0x2202,0x2211,0x220f,0x3c0,0x222b,0xaa,0xba,0x3a9,0xe6,0xf8,
	0xbf,0xa1,0xac,0x221a,0x192,0x2248,0x2206,0xab,0xbb,0x2026,0xa0,0xc0,0xc3,0xd5,0x152,0x153,0x2013,0x2014,0x201c,0x201d,0x2018,0x2019,0xf7,0x25ca,0xff,0x178,0x2044,0x20ac,0x2039,0x203a,0xfb01,0xfb02,
	0x2021,0xb7,0x201a,0x201e,0x2030,0xc2,0xca,0xc1,0xcb,0xc8,0xcd,0xce,0xcf,0xcc,0xd3,0xd4,0xf8ff,0xd2,0xda,0xdb,0xd9,0x131,0x2c6,0x2dc,0xaf,0x2d8,0x2d9,0x2da,0xb8,0x2dd,0x2db,0x2c7};
static const struct { const char *n; lb_u16 c; } GLYPHS[] = {
	{"space",' '},{"exclam",'!'},{"quotedbl",'"'},{"numbersign",'#'},{"dollar",'$'},{"percent",'%'},{"ampersand",'&'},{"quotesingle",'\''},{"parenleft",'('},
	{"parenright",')'},{"asterisk",'*'},{"plus",'+'},{"comma",','},{"hyphen",'-'},{"period",'.'},{"slash",'/'},{"zero",'0'},{"one",'1'},{"two",'2'},{"three",'3'},
	{"four",'4'},{"five",'5'},{"six",'6'},{"seven",'7'},{"eight",'8'},{"nine",'9'},{"colon",':'},{"semicolon",';'},{"less",'<'},{"equal",'='},{"greater",'>'},
	{"question",'?'},{"at",'@'},{"bracketleft",'['},{"backslash",'\\'},{"bracketright",']'},{"asciicircum",'^'},{"underscore",'_'},{"grave",'`'},{"braceleft",'{'},
	{"bar",'|'},{"braceright",'}'},{"asciitilde",'~'},{"quoteleft",0x2018},{"quoteright",0x2019},{"quotedblleft",0x201c},{"quotedblright",0x201d},{"quotesinglbase",0x201a},
	{"quotedblbase",0x201e},{"endash",0x2013},{"emdash",0x2014},{"bullet",0x2022},{"ellipsis",0x2026},{"exclamdown",0xa1},{"questiondown",0xbf},{"guillemotleft",0xab},
	{"guillemotright",0xbb},{"guilsinglleft",0x2039},{"guilsinglright",0x203a},{"periodcentered",0xb7},{"fi",0xfb01},{"fl",0xfb02},{"ff",0xfb00},{"ffi",0xfb03},{"ffl",0xfb04},
	{"ordfeminine",0xaa},{"ordmasculine",0xba},{"degree",0xb0},{"germandbls",0xdf},{"ae",0xe6},{"AE",0xc6},{"oe",0x153},{"OE",0x152},{"oslash",0xf8},{"Oslash",0xd8},
	{"copyright",0xa9},{"registered",0xae},{"trademark",0x2122},{"section",0xa7},{"paragraph",0xb6},{"dagger",0x2020},{"daggerdbl",0x2021},{"Euro",0x20ac},{"sterling",0xa3},
	{"minus",0x2212},{"multiply",0xd7},{"divide",0xf7},{"nbspace",0xa0},{"sfthyphen",0xad},{"dotlessi",0x131},{"florin",0x192},{"perthousand",0x2030},{"cent",0xa2},{"yen",0xa5},{0,0}};
static lb_u32 pd_glyph(const lb_u8 *s, lb_u64 l) {
	if (l == 1) return s[0];
	for (int k = 0; GLYPHS[k].n; k++) { lb_u64 j = 0; while (j < l && GLYPHS[k].n[j] == (char)s[j]) j++; if (j == l && !GLYPHS[k].n[l]) return GLYPHS[k].c; }
	if ((l == 7 && s[0] == 'u' && s[1] == 'n' && s[2] == 'i') || (l >= 5 && l <= 7 && s[0] == 'u' && s[1] != 'n')) {
		lb_u32 v = 0; for (lb_u64 j = s[1] == 'n' ? 3 : 1; j < l; j++) { int c = lb_lower(s[j]); if (!((c >= '0' && c <= '9') || (c >= 'a' && c <= 'f'))) return 0; v = v * 16 + (lb_u32)(c >= 'a' ? c - 'a' + 10 : c - '0'); }
		return v;
	}
	/* a letter with its accent: aacute, Ntilde, udieresis... */
	static const char *const acc[] = {"acute","grave","circumflex","dieresis","tilde","ring","cedilla",0};
	static const char base[] = "AEIOUaeiouNnCcYy";
	static const lb_u16 tab[7][16] = {{0xc1,0xc9,0xcd,0xd3,0xda,0xe1,0xe9,0xed,0xf3,0xfa,0,0,0,0,0xdd,0xfd},{0xc0,0xc8,0xcc,0xd2,0xd9,0xe0,0xe8,0xec,0xf2,0xf9,0,0,0,0,0,0},
		{0xc2,0xca,0xce,0xd4,0xdb,0xe2,0xea,0xee,0xf4,0xfb,0,0,0,0,0,0},{0xc4,0xcb,0xcf,0xd6,0xdc,0xe4,0xeb,0xef,0xf6,0xfc,0,0,0,0,0x178,0xff},
		{0xc3,0,0,0xd5,0,0xe3,0,0,0xf5,0,0xd1,0xf1,0,0,0,0},{0xc5,0,0,0,0,0xe5,0,0,0,0,0,0,0,0,0,0},{0,0,0,0,0,0,0,0,0,0,0,0,0xc7,0xe7,0,0}};
	for (int a = 0; acc[a]; a++) { lb_u64 al = 0; while (acc[a][al]) al++; if (l != al + 1) continue; lb_u64 j = 0; while (j < al && s[1 + j] == (lb_u8)acc[a][j]) j++; if (j < al) continue;
		for (int b = 0; base[b]; b++) if ((lb_u8)base[b] == s[0]) return tab[a][b]; }
	return 0;
}
static void pd_base(struct PdFont *f, int which) {   /* 0 WinAnsi, 1 MacRoman, 2 Standard */
	for (lb_u32 c = 0; c < 256; c++) f->map[c] = (lb_u16)(c < 0x80 ? c : which == 1 ? MACROMAN[c - 0x80] : lb_byte((lb_u8)c, LB_1252));
	if (which == 2) { f->map[0x27] = 0x2019; f->map[0x60] = 0x2018; }
}
static lb_u32 pd_hexval(struct PdBuf b, lb_u64 *i, int *digits) {
	lb_u32 v = 0; *digits = 0; (*i)++;
	while (*i < b.n && b.b[*i] != '>') { int c = lb_lower(b.b[*i]); if ((c >= '0' && c <= '9') || (c >= 'a' && c <= 'f')) { v = v << 4 | (lb_u32)(c >= 'a' ? c - 'a' + 10 : c - '0'); (*digits)++; } (*i)++; }
	(*i)++; return v;
}
/* A destination string <...> of UTF-16BE: up to three letters into d. */
static lb_u8 pd_dst(struct PdBuf b, lb_u64 *i, lb_u32 *d) {
	lb_u16 u[8]; lb_u32 nu = 0, v = 0; int k = 0; (*i)++;
	while (*i < b.n && b.b[*i] != '>') { int c = lb_lower(b.b[*i]); if ((c >= '0' && c <= '9') || (c >= 'a' && c <= 'f')) { v = v << 4 | (lb_u32)(c >= 'a' ? c - 'a' + 10 : c - '0'); if (++k == 4) { if (nu < 8) u[nu++] = (lb_u16)v; v = 0; k = 0; } } (*i)++; }
	(*i)++; if (k == 2 && nu < 8) u[nu++] = (lb_u16)v;
	lb_u8 n = 0; for (lb_u32 j = 0; j < nu && n < 3; j++) { lb_u32 c = u[j]; if (c >= 0xd800 && c < 0xdc00 && j + 1 < nu) { c = 0x10000 + ((c - 0xd800) << 10) + (u[j + 1] - 0xdc00); j++; } d[n++] = c; }
	return n;
}
static void pd_cmap(struct PdFont *f, const lb_u8 *s, lb_u64 n) {
	struct PdBuf b = {s, n}; lb_u32 cap = 0;
	for (lb_u64 i = 0; i < n; i++) if (s[i] == '<' && (i + 1 >= n || s[i + 1] != '<')) cap++;
	cap = cap / 2 + 8; f->cap = cap; f->lo = lb_alloc(cap * 4ull); f->hi = lb_alloc(cap * 4ull); f->dst = lb_alloc(cap * 12ull); f->dn = lb_alloc(cap); f->nr = 0;
	if (!f->lo || !f->hi || !f->dst || !f->dn) return;
	int mode = 0;
	for (lb_u64 i = 0; i < n;) {
		pd_skipws(b, &i); if (i >= n) break;
		if (lb_at(s, n, i, "begincodespacerange")) { i += 19; pd_skipws(b, &i); if (i < n && s[i] == '<') { int dg; lb_u64 j = i; pd_hexval(b, &j, &dg); f->two = dg >= 4; } continue; }
		if (lb_at(s, n, i, "beginbfchar")) { mode = 1; i += 11; continue; }
		if (lb_at(s, n, i, "beginbfrange")) { mode = 2; i += 12; continue; }
		if (lb_at(s, n, i, "endbf")) { mode = 0; i += 5; continue; }
		if (mode && s[i] == '<' && f->nr < cap) {
			int dg; lb_u32 lo = pd_hexval(b, &i, &dg), hi = lo; if (dg >= 4) f->two = 1;
			if (mode == 2) { pd_skipws(b, &i); if (i >= n || s[i] != '<') continue; hi = pd_hexval(b, &i, &dg); }
			pd_skipws(b, &i); if (i >= n) break;
			if (s[i] == '<') { lb_u32 r = f->nr; f->lo[r] = lo; f->hi[r] = hi; f->dn[r] = pd_dst(b, &i, f->dst + 3 * r); if (f->dn[r]) f->nr++; }
			else if (s[i] == '[') {
				i++; for (lb_u32 c = lo; c <= hi && f->nr < cap; c++) { pd_skipws(b, &i); if (i >= n || s[i] != '<') break; lb_u32 r = f->nr; f->lo[r] = f->hi[r] = c; f->dn[r] = pd_dst(b, &i, f->dst + 3 * r); if (f->dn[r]) f->nr++; }
				while (i < n && s[i] != ']') i++; i++;
			} else pd_skipval(b, &i);
			continue;
		}
		pd_skipval(b, &i);
	}
}
static struct PdFont *pd_font(struct LbPdf *p, lb_u32 num) {
	for (lb_u32 k = 0; k < p->nfont; k++) if (p->font[k].num == num) return &p->font[k];
	if (p->nfont >= PD_FONTS) return &p->font[PD_FONTS - 1];
	struct PdFont *f = &p->font[p->nfont++]; lb_set(f, 0, sizeof *f); f->num = num; pd_base(f, 0);
	struct PdBuf b; lb_u64 i; if (!pd_obj(p, num, &b, &i)) return f;
	lb_u64 v; struct PdBuf vb = b;
	if (pd_getf(p, &vb, i, "Subtype", &v) && pd_name_is(vb, v, "Type0")) f->two = 1;
	vb = b;
	if (pd_getf(p, &vb, i, "Encoding", &v)) {
		pd_skipws(vb, &v);
		if (pd_name_is(vb, v, "MacRomanEncoding")) pd_base(f, 1); else if (pd_name_is(vb, v, "StandardEncoding")) pd_base(f, 2);
		else if (pd_name_is(vb, v, "Identity-H") || pd_name_is(vb, v, "Identity-V")) f->two = 1;
		else if (v + 1 < vb.n && vb.b[v] == '<') {
			lb_u64 be; struct PdBuf bb = vb; if (pd_getf(p, &bb, v, "BaseEncoding", &be) && pd_name_is(bb, be, "MacRomanEncoding")) pd_base(f, 1);
			lb_u64 dfi; struct PdBuf db = vb;
			if (pd_getf(p, &db, v, "Differences", &dfi)) {
				pd_skipws(db, &dfi); lb_u64 e = dfi; pd_skipval(db, &e); lb_u32 code = 0;
				for (lb_u64 q = dfi + 1; q < e;) {
					pd_skipws(db, &q); if (q >= e || db.b[q] == ']') break;
					if (pd_isnum(db.b[q])) { code = (lb_u32)pd_num(db, &q); continue; }
					if (db.b[q] == '/') { lb_u64 s = ++q; while (q < db.n && !pd_delim(db.b[q])) q++; lb_u32 u = pd_glyph(db.b + s, q - s); if (code < 256) f->map[code] = (lb_u16)u; code++; continue; }
					pd_skipval(db, &q);
				}
			}
		}
	}
	vb = b;
	if (pd_get(vb, i, "ToUnicode", &v)) { lb_u64 j = v; pd_skipws(vb, &j); lb_u32 r = pd_ref(vb, &j); struct PdBuf sb; lb_u64 si;
		if (r && pd_obj(p, r, &sb, &si)) { lb_u64 sn, sc; lb_u8 *s = pd_stream(p, sb, si, &sn, &sc); if (s) { pd_cmap(f, s, sn); lb_free(s, sc); } } }
	return f;
}
/* ---- The text and its lines ---- */
static void pd_flush(struct LbPdf *p, int para) {
	if (!p->ll) return;
	lb_u32 digits = 0, other = 0; for (lb_u32 k = 0; k < p->ll; k++) { lb_u32 c = p->line[k]; if (c >= '0' && c <= '9') digits++; else if (c != ' ') other++; }
	if (!other && digits && digits <= 4) { p->ll = 0; return; }   /* a page number alone */
	struct LbOut *t = p->t;
	if (para) out_par(t);
	else if (t->n && !t->par) {
		/* a word cut with a hyphen at the end of the line goes back together */
		int joined = 0;
		if (t->n >= 2 && t->o[t->n - 1] == '-' && (((lb_u8)t->o[t->n - 2] >= 'a' && (lb_u8)t->o[t->n - 2] <= 'z') || (lb_u8)t->o[t->n - 2] >= 0x80) && p->line[0] >= 'a' && p->line[0] <= 'z' + 0x200) { t->n--; t->o[t->n] = 0; joined = 1; }
		if (!joined) out_space(t);
	}
	lb_u32 last = 0; for (lb_u32 k = 0; k < p->ll; k++) { out_cp(t, p->line[k]); if (p->line[k] != ' ') last = p->line[k]; }
	p->chars += p->ll; p->ll = 0;
	p->last_sent = last == '.' || last == '?' || last == '!' || last == ':' || last == 0xbb || last == '"' || last == 0x201d;
}
static void pd_put(struct LbPdf *p, lb_u32 c) {
	if (c == ' ' && (!p->ll || p->line[p->ll - 1] == ' ')) return;
	if (c >= 0xfb00 && c <= 0xfb04) { static const char *const lig[5] = {"ff","fi","fl","ffi","ffl"}; for (const char *s = lig[c - 0xfb00]; *s; s++) pd_put(p, (lb_u8)*s); return; }
	if (p->ll < 4096) p->line[p->ll++] = c;
}
/* A new place for the text: a new line if it moved down (or up) more than half a letter. */
static void pd_moveto(struct LbPdf *p, double x, double y, double size) {
	if (size < 1) size = 1;
	if (!p->has_line) { p->has_line = 1; p->ly = y; if (p->newpage) { p->newpage = 0; if (p->last_sent) out_par(p->t); } return; }
	double dy = y > p->ly ? y - p->ly : p->ly - y;
	if (dy < size * 0.5) { if (x > p->lx_end + size * 0.15 && p->ll) pd_put(p, ' '); return; }
	int para = 0;
	if (p->gap > 0 && dy > p->gap * 1.45) para = 1;
	if (p->last_sent && p->maxx > 0 && p->lx_end < p->maxx * 0.85) para = 1;
	if (!para) p->gap = p->gap > 0 ? (p->gap * 3 + dy) / 4 : dy;
	pd_flush(p, 0); if (para) out_par(p->t);
	p->ly = y;
}
struct PdState { double a, b, c, d, e, f; double le, lf; double size, lead, tc, tw, scale; struct PdFont *font; };
static void pd_show(struct LbPdf *p, struct PdState *s, const lb_u8 *str, lb_u64 n) {
	double sz = s->size * (s->d > 0 ? s->d : s->d < 0 ? -s->d : 1); if (sz < 0) sz = -sz;
	pd_moveto(p, s->e, s->f, sz);
	struct PdFont *f = s->font; lb_u32 count = 0;
	for (lb_u64 i = 0; i < n;) {
		lb_u32 code; int two = f && f->two;
		if (two) { if (i + 1 >= n) break; code = (lb_u32)str[i] << 8 | str[i + 1]; i += 2; } else code = str[i++];
		count++;
		lb_u32 u = 0, got = 0;
		if (f && f->nr) { for (lb_u32 r = 0; r < f->nr; r++) if (code >= f->lo[r] && code <= f->hi[r]) { const lb_u32 *dd = f->dst + 3 * r; lb_u8 dn = f->dn[r]; for (lb_u8 k = 0; k + 1 < dn; k++) pd_put(p, dd[k]); u = dd[dn - 1] + (code - f->lo[r]); got = 1; break; } }
		if (!got) { if (two) continue; u = f ? f->map[code & 255] : code; }
		if (u) pd_put(p, u);
	}
	double w = count * sz * (f && f->two ? 0.9 : 0.5);
	s->e += w; p->lx_end = s->e; if (s->e > p->maxx) p->maxx = s->e;
}
/* A PDF string at i (literal or hex): into o, its length. */
static lb_u64 pd_string(struct PdBuf b, lb_u64 *i, lb_u8 *o, lb_u64 cap) {
	lb_u64 k = 0;
	if (b.b[*i] == '<') { (*i)++; int h = -1; while (*i < b.n && b.b[*i] != '>') { int c = lb_lower(b.b[*i]); int v = c >= '0' && c <= '9' ? c - '0' : c >= 'a' && c <= 'f' ? c - 'a' + 10 : -1; if (v >= 0) { if (h < 0) h = v; else { if (k < cap) o[k++] = (lb_u8)(h << 4 | v); h = -1; } } (*i)++; } if (h >= 0 && k < cap) o[k++] = (lb_u8)(h << 4); (*i)++; return k; }
	(*i)++; int depth = 1;
	while (*i < b.n) {
		lb_u8 c = b.b[(*i)++];
		if (c == '(') depth++; else if (c == ')' && !--depth) break;
		if (c == '\\' && *i < b.n) {
			c = b.b[(*i)++];
			if (c == 'n') c = '\n'; else if (c == 'r') c = '\r'; else if (c == 't') c = '\t'; else if (c == 'b') c = 8; else if (c == 'f') c = 12;
			else if (c >= '0' && c <= '7') { lb_u32 v = c - '0'; for (int r = 0; r < 2 && *i < b.n && b.b[*i] >= '0' && b.b[*i] <= '7'; r++) v = v * 8 + (b.b[(*i)++] - '0'); c = (lb_u8)v; }
			else if (c == '\r') { if (*i < b.n && b.b[*i] == '\n') (*i)++; continue; } else if (c == '\n') continue;
		}
		if (k < cap) o[k++] = c;
	}
	return k;
}
static void pd_content(struct LbPdf *p, const lb_u8 *s, lb_u64 n, struct PdBuf rb, lb_u64 ri, int depth);
/* The font called /name in the resources. */
static struct PdFont *pd_resfont(struct LbPdf *p, struct PdBuf rb, lb_u64 ri, const lb_u8 *nm, lb_u64 nl) {
	lb_u64 fd; if (!ri || !pd_getf(p, &rb, ri, "Font", &fd)) return 0;
	char key[64]; if (nl > 63) return 0; lb_cpy(key, nm, nl); key[nl] = 0;
	lb_u64 v; if (!pd_get(rb, fd, key, &v)) return 0;
	pd_skipws(rb, &v); lb_u32 r = pd_ref(rb, &v); return r ? pd_font(p, r) : 0;
}
static void pd_do(struct LbPdf *p, struct PdBuf rb, lb_u64 ri, const lb_u8 *nm, lb_u64 nl, int depth) {
	lb_u64 xd; if (depth > 6 || !ri || !pd_getf(p, &rb, ri, "XObject", &xd)) return;
	char key[64]; if (nl > 63) return; lb_cpy(key, nm, nl); key[nl] = 0;
	lb_u64 v; if (!pd_get(rb, xd, key, &v)) return;
	pd_skipws(rb, &v); lb_u32 r = pd_ref(rb, &v); struct PdBuf ob; lb_u64 oi; if (!r || !pd_obj(p, r, &ob, &oi)) return;
	lb_u64 st; struct PdBuf sb = ob; if (!pd_getf(p, &sb, oi, "Subtype", &st) || !pd_name_is(sb, st, "Form")) return;
	lb_u64 sn, sc; lb_u8 *s = pd_stream(p, ob, oi, &sn, &sc); if (!s) return;
	struct PdBuf nb = ob; lb_u64 nr; if (pd_getf(p, &nb, oi, "Resources", &nr)) pd_content(p, s, sn, nb, nr, depth + 1); else pd_content(p, s, sn, rb, ri, depth + 1);
	lb_free(s, sc);
}
static void pd_content(struct LbPdf *p, const lb_u8 *s, lb_u64 n, struct PdBuf rb, lb_u64 ri, int depth) {
	struct PdBuf b = {s, n}; struct PdState st; lb_set(&st, 0, sizeof st); st.a = st.d = 1; st.size = 12; st.scale = 1;
	double num[8]; int nn = 0; lb_u64 sa[2] = {0, 0}; int ns = 0; lb_u64 arr = 0; int has_arr = 0; const lb_u8 *nm = 0; lb_u64 nl = 0;
	static lb_u8 sbuf[8192];
	for (lb_u64 i = 0; i < n;) {
		pd_skipws(b, &i); if (i >= n) break;
		lb_u8 c = s[i];
		if (pd_isnum(c)) { double v = pd_num(b, &i); if (nn < 8) num[nn++] = v; else { for (int k = 1; k < 8; k++) num[k - 1] = num[k]; num[7] = v; } continue; }
		if (c == '(' || (c == '<' && i + 1 < n && s[i + 1] != '<')) { if (ns < 2) sa[ns++] = i; pd_skipval(b, &i); continue; }
		if (c == '[') { arr = i; has_arr = 1; pd_skipval(b, &i); continue; }
		if (c == '/') { nm = s + i + 1; lb_u64 j = i + 1; while (j < n && !pd_delim(s[j])) j++; nl = j - i - 1; i = j; continue; }
		if (c == '<' || c == '>' || c == ']' || c == ')' || c == '{' || c == '}') { pd_skipval(b, &i); continue; }
		lb_u64 o = i; while (i < n && !pd_delim(s[i])) i++; lb_u64 ol = i - o; const lb_u8 *op = s + o;
		#define OP(x) (ol == sizeof(x) - 1 && lb_at(op, ol, 0, x))
		if (ol == 2 && op[0] == 'B' && op[1] == 'I') { lb_u64 e = i; while (e + 2 < n && !(pd_ws(s[e]) && s[e + 1] == 'E' && s[e + 2] == 'I' && (e + 3 >= n || pd_delim(s[e + 3])))) e++; i = e + 3; }
		else if (ol == 2 && op[0] == 'B' && op[1] == 'T') { st.a = st.d = 1; st.b = st.c = st.e = st.f = 0; st.le = st.lf = 0; }
		else if (ol == 2 && op[0] == 'T' && op[1] == 'f') { if (nn >= 1) st.size = num[nn - 1]; if (nm) st.font = pd_resfont(p, rb, ri, nm, nl); }
		else if (ol == 2 && op[0] == 'T' && (op[1] == 'd' || op[1] == 'D')) { if (nn >= 2) { double tx = num[nn - 2], ty = num[nn - 1]; st.le += tx * st.a + ty * st.c; st.lf += tx * st.b + ty * st.d; st.e = st.le; st.f = st.lf; if (op[1] == 'D') st.lead = -ty; } }
		else if (ol == 2 && op[0] == 'T' && op[1] == 'm') { if (nn >= 6) { st.a = num[nn - 6]; st.b = num[nn - 5]; st.c = num[nn - 4]; st.d = num[nn - 3]; st.e = st.le = num[nn - 2]; st.f = st.lf = num[nn - 1]; } }
		else if (ol == 2 && op[0] == 'T' && op[1] == 'L') { if (nn >= 1) st.lead = num[nn - 1]; }
		else if (ol == 2 && op[0] == 'T' && op[1] == '*') { st.lf -= st.lead * st.d; st.le -= st.lead * st.c; st.e = st.le; st.f = st.lf; }
		else if ((ol == 2 && op[0] == 'T' && op[1] == 'j') || (ol == 1 && (op[0] == '\'' || op[0] == '"'))) {
			if (op[0] != 'T') { st.lf -= st.lead * st.d; st.le -= st.lead * st.c; st.e = st.le; st.f = st.lf; }
			if (ns) { lb_u64 q = sa[ns - 1]; lb_u64 k = pd_string(b, &q, sbuf, sizeof sbuf); pd_show(p, &st, sbuf, k); }
		}
		else if (ol == 2 && op[0] == 'T' && op[1] == 'J' && has_arr) {
			lb_u64 q = arr + 1, e = arr; pd_skipval(b, &e);
			while (q < e) { pd_skipws(b, &q); if (q >= e || s[q] == ']') break;
				if (s[q] == '(' || s[q] == '<') { lb_u64 k = pd_string(b, &q, sbuf, sizeof sbuf); pd_show(p, &st, sbuf, k); }
				else if (pd_isnum(s[q])) { double v = pd_num(b, &q); if (v < -180) pd_put(p, ' '); st.e -= v / 1000 * st.size; }
				else q++; }
		}
		else if (ol == 2 && op[0] == 'D' && op[1] == 'o' && nm) pd_do(p, rb, ri, nm, nl, depth);
		#undef OP
		nn = 0; ns = 0; has_arr = 0; nm = 0;
	}
}
static void pd_pages(struct LbPdf *p, struct PdBuf b, lb_u64 i, struct PdBuf rb, lb_u64 ri, int depth) {
	if (depth > 64 || p->t->oom) return;
	struct PdBuf nb = b; lb_u64 r; if (pd_getf(p, &nb, i, "Resources", &r)) { rb = nb; ri = r; }
	lb_u64 k; struct PdBuf kb = b;
	if (pd_getf(p, &kb, i, "Kids", &k)) {
		pd_skipws(kb, &k); if (k >= kb.n || kb.b[k] != '[') return;
		lb_u64 e = k; pd_skipval(kb, &e);
		for (lb_u64 q = k + 1; q < e;) { pd_skipws(kb, &q); if (q >= e || kb.b[q] == ']') break; lb_u32 ref = pd_ref(kb, &q); if (!ref) { pd_skipval(kb, &q); continue; }
			struct PdBuf cb; lb_u64 ci; if (pd_obj(p, ref, &cb, &ci)) pd_pages(p, cb, ci, rb, ri, depth + 1); }
		return;
	}
	lb_u64 c; struct PdBuf cb = b;
	if (!pd_get(cb, i, "Contents", &c)) return;
	p->pages++; pd_skipws(cb, &c);
	/* a new page: what the last one left is flushed; its first line goes on with the sentence unless that ended */
	pd_flush(p, 0); p->has_line = 0; p->newpage = 1;
	lb_u64 list[256]; int nl = 0;
	if (cb.b[c] == '[') { lb_u64 e = c; pd_skipval(cb, &e); for (lb_u64 q = c + 1; q < e && nl < 256;) { pd_skipws(cb, &q); lb_u32 ref = pd_ref(cb, &q); if (!ref) break; list[nl++] = ref; } }
	else { lb_u64 q = c; lb_u32 ref = pd_ref(cb, &q); if (ref) { struct PdBuf ab; lb_u64 ai; if (pd_obj(p, ref, &ab, &ai)) { pd_skipws(ab, &ai); if (ai < ab.n && ab.b[ai] == '[') { lb_u64 e = ai; pd_skipval(ab, &e); for (lb_u64 q2 = ai + 1; q2 < e && nl < 256;) { pd_skipws(ab, &q2); lb_u32 r2 = pd_ref(ab, &q2); if (!r2) break; list[nl++] = r2; } } else list[nl++] = ref; } } }
	/* the content may be cut in several streams anywhere: joined before reading */
	lb_u8 *all = 0; lb_u64 an = 0, acap = 0;
	for (int k2 = 0; k2 < nl; k2++) {
		struct PdBuf sb; lb_u64 si; if (!pd_obj(p, (lb_u32)list[k2], &sb, &si)) continue;
		lb_u64 sn, sc; lb_u8 *s = pd_stream(p, sb, si, &sn, &sc); if (!s) continue;
		if (an + sn + 2 > acap) { lb_u64 nc = (an + sn + 2) * 2; lb_u8 *x = lb_alloc(nc); if (!x) { lb_free(s, sc); break; } if (all) { lb_cpy(x, all, an); lb_free(all, acap); } all = x; acap = nc; }
		lb_cpy(all + an, s, sn); an += sn; all[an++] = '\n'; lb_free(s, sc);
	}
	if (all) { pd_content(p, all, an, rb, ri, 0); lb_free(all, acap); }
}
static void pd_done(struct LbPdf *p) {
	lb_u64 m = p->max + 1ull;
	for (lb_u32 k = 0; k < p->nsb; k++) lb_free(p->sbuf[k], p->scap[k]);
	if (p->sbuf) lb_free(p->sbuf, p->nsbcap * 8ull); if (p->slen) lb_free(p->slen, p->nsbcap * 8ull); if (p->scap) lb_free(p->scap, p->nsbcap * 8ull);
	for (lb_u32 k = 0; k < p->nfont; k++) { struct PdFont *f = &p->font[k]; if (f->lo) lb_free(f->lo, f->cap * 4ull); if (f->hi) lb_free(f->hi, f->cap * 4ull); if (f->dst) lb_free(f->dst, f->cap * 12ull); if (f->dn) lb_free(f->dn, f->cap); }
	if (p->at) lb_free(p->at, m * 8); if (p->stm) lb_free(p->stm, m * 4); if (p->sidx) lb_free(p->sidx, m * 4);
	p->sbuf = 0; p->slen = p->scap = 0; p->at = 0; p->stm = p->sidx = 0; p->nsb = p->nfont = 0;
}
static int lb_pdf(struct LbOut *t, const lb_u8 *d, lb_u64 n, char *err) {
	static struct LbPdf P; struct LbPdf *p = &P; lb_set(p, 0, sizeof *p); p->d = d; p->n = n; p->t = t;
	struct PdBuf b = {d, n};
	/* the objects: "N G obj", skipping the stream data */
	for (lb_u64 i = 0; i + 3 < n; i++) {
		if (d[i] != 'o' || d[i + 1] != 'b' || d[i + 2] != 'j' || !pd_delim(d[i + 3]) || !i || !pd_ws(d[i - 1])) continue;
		lb_u64 j = i - 1; while (j && pd_ws(d[j])) j--; while (j && d[j] >= '0' && d[j] <= '9') j--; if (!pd_ws(d[j])) continue; while (j && pd_ws(d[j])) j--;
		lb_u64 e = j + 1; while (j && d[j] >= '0' && d[j] <= '9') j--; if (d[j] < '0' || d[j] > '9') j++;
		lb_u64 v = 0; for (lb_u64 q = j; q < e; q++) v = v * 10 + (d[q] - '0');
		if (v < 0xffffff && v > p->max) p->max = (lb_u32)v;
		lb_u64 s = lb_find(d, n, i + 3, "stream"), o = lb_find(d, n, i + 3, "endobj");
		if (s < o) i = lb_find(d, n, s + 6, "endstream");
	}
	if (!p->max) { lb_cpy(err, "PDF roto: sin objetos", 22); return 0; }
	p->at = lb_alloc((p->max + 1ull) * 8); p->stm = lb_alloc((p->max + 1ull) * 4); p->sidx = lb_alloc((p->max + 1ull) * 4);
	if (!p->at || !p->stm || !p->sidx) { pd_done(p); lb_cpy(err, "PDF: sin memoria", 17); return 0; }
	lb_set(p->at, 0, (p->max + 1ull) * 8); lb_set(p->stm, 0, (p->max + 1ull) * 4);
	for (lb_u64 i = 0; i + 3 < n; i++) {
		if (d[i] != 'o' || d[i + 1] != 'b' || d[i + 2] != 'j' || !pd_delim(d[i + 3]) || !i || !pd_ws(d[i - 1])) continue;
		lb_u64 j = i - 1; while (j && pd_ws(d[j])) j--; while (j && d[j] >= '0' && d[j] <= '9') j--; if (!pd_ws(d[j])) continue; while (j && pd_ws(d[j])) j--;
		lb_u64 e = j + 1; while (j && d[j] >= '0' && d[j] <= '9') j--; if (d[j] < '0' || d[j] > '9') j++;
		lb_u64 v = 0; for (lb_u64 q = j; q < e; q++) v = v * 10 + (d[q] - '0');
		if (v <= p->max) p->at[v] = i + 3;
		lb_u64 s = lb_find(d, n, i + 3, "stream"), o = lb_find(d, n, i + 3, "endobj");
		if (s < o) i = lb_find(d, n, s + 6, "endstream");
	}
	if (lb_find(d, n, 0, "/encrypt") < n) { pd_done(p); lb_cpy(err, "PDF protegido (cifrado): no se puede leer", 42); return 0; }
	/* the object streams */
	lb_u32 nsm = 0; for (lb_u32 k = 0; k <= p->max; k++) if (p->at[k]) { lb_u64 v; struct PdBuf ob = b; if (pd_getf(p, &ob, p->at[k], "Type", &v) && pd_name_is(ob, v, "ObjStm")) nsm++; }
	if (nsm) { p->sbuf = lb_alloc(nsm * 8ull); p->slen = lb_alloc(nsm * 8ull); p->scap = lb_alloc(nsm * 8ull); p->nsbcap = nsm; }
	for (lb_u32 k = 0; k <= p->max && p->sbuf && p->slen && p->scap && p->nsb < nsm; k++) {
		if (!p->at[k] || p->stm[k]) continue;
		lb_u64 v; struct PdBuf ob = b; if (!pd_getf(p, &ob, p->at[k], "Type", &v) || !pd_name_is(ob, v, "ObjStm")) continue;
		lb_u32 cnt = (lb_u32)pd_numval(p, b, p->at[k], "N", 0); lb_u64 first = (lb_u64)pd_numval(p, b, p->at[k], "First", 0);
		lb_u64 sn, sc; lb_u8 *s = pd_stream(p, b, p->at[k], &sn, &sc); if (!s) continue;
		lb_u32 me = p->nsb++; p->sbuf[me] = s; p->slen[me] = sn; p->scap[me] = sc;
		struct PdBuf hb = {s, sn}; lb_u64 q = 0;
		for (lb_u32 c = 0; c < cnt; c++) { pd_skipws(hb, &q); lb_u32 on = (lb_u32)pd_num(hb, &q); pd_skipws(hb, &q); lb_u64 off = (lb_u64)pd_num(hb, &q);
			if (on <= p->max && !p->at[on] && first + off < sn) { p->at[on] = first + off; p->stm[on] = me + 1; } }
	}
	/* the catalog, its pages */
	int found = 0;
	for (lb_u32 k = 0; k <= p->max && !found; k++) {
		struct PdBuf ob; lb_u64 oi; if (!pd_obj(p, k, &ob, &oi)) continue;
		lb_u64 v; struct PdBuf tb = ob; if (!pd_getf(p, &tb, oi, "Type", &v) || !pd_name_is(tb, v, "Catalog")) continue;
		lb_u64 pg; struct PdBuf pb = ob; if (!pd_getf(p, &pb, oi, "Pages", &pg)) continue;
		found = 1; struct PdBuf none = {0, 0}; pd_pages(p, pb, pg, none, 0, 0);
	}
	pd_flush(p, 0);
	pd_done(p);
	if (!found) { lb_cpy(err, "PDF sin lista de paginas", 25); return 0; }
	if (!t->n) { lb_cpy(err, p->pages ? "PDF sin texto: parece escaneado (solo imagenes)" : "PDF sin paginas", p->pages ? 48 : 16); return 0; }
	return 1;
}
#endif
