/* Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
 * Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
 * Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
 * Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE. */
/* El lector de libros: de cada formato, el texto en UTF-8, un párrafo por línea (lb_extract).
 * TXT (UTF-8, UTF-16, Windows-1252/1251), Markdown, SAI (el editor de Sistema IA Ñ), HTML/XHTML, RTF, EPUB, DOCX,
 * ODT/FODT, FB2/FB2.zip, MOBI/AZW/AZW3/PRC/PDB (PalmDOC y HUFF/CDIC, sin DRM), DOC (Word 97-2003) y PDF (pdf.h). */
#ifndef LIBRO_FORMATOS_H
#define LIBRO_FORMATOS_H
#include "zip.h"

/* ---- El texto que sale ---- */
struct LbOut { char *o; lb_u64 n, cap; int sp, par, oom; };
static void out_raw(struct LbOut *t, char c) {
	if (t->n + 2 > t->cap) {
		if (t->oom) return;
		lb_u64 nc = t->cap ? t->cap * 2 : 1u << 16; char *o = lb_alloc(nc);
		if (!o) { t->oom = 1; return; }
		if (t->o) { lb_cpy(o, t->o, t->n); lb_free(t->o, t->cap); }
		t->o = o; t->cap = nc;
	}
	t->o[t->n++] = c; t->o[t->n] = 0;
}
static void out_par(struct LbOut *t) { if (t->n) t->par = 1; t->sp = 0; }
static void out_space(struct LbOut *t) { if (t->n && !t->par) t->sp = 1; }
static void out_cp(struct LbOut *t, lb_u32 c) {
	if (c == 0xa0 || c == 0x3000 || c == 0x2002 || c == 0x2003 || c == 0x2009) c = ' ';
	if (c == ' ' || c == '\t' || c == '\r' || c == '\n' || c == 0x0b || c == 0x0c || c == 0x2028) { out_space(t); return; }
	if (c == 0x2029) { out_par(t); return; }
	if (c < 0x20 || (c >= 0x7f && c < 0xa0) || c == 0xad || c == 0xfeff || c == 0x200b || c == 0xfffd || c > 0x10ffff || (c >= 0xd800 && c < 0xe000)) return;
	if (t->par) { out_raw(t, '\n'); t->par = 0; t->sp = 0; }
	else if (t->sp) { out_raw(t, ' '); t->sp = 0; }
	if (c < 0x80) out_raw(t, (char)c);
	else if (c < 0x800) { out_raw(t, (char)(0xc0 | c >> 6)); out_raw(t, (char)(0x80 | (c & 63))); }
	else if (c < 0x10000) { out_raw(t, (char)(0xe0 | c >> 12)); out_raw(t, (char)(0x80 | (c >> 6 & 63))); out_raw(t, (char)(0x80 | (c & 63))); }
	else { out_raw(t, (char)(0xf0 | c >> 18)); out_raw(t, (char)(0x80 | (c >> 12 & 63))); out_raw(t, (char)(0x80 | (c >> 6 & 63))); out_raw(t, (char)(0x80 | (c & 63))); }
}
static void out_str(struct LbOut *t, const char *s) { while (*s) out_cp(t, (lb_u8)*s++); }

/* ---- Codificaciones ---- */
enum { LB_UTF8, LB_1252, LB_1251, LB_LATIN1, LB_U16LE, LB_U16BE };
static const lb_u16 CP1252[32] = {0x20ac,0,0x201a,0x192,0x201e,0x2026,0x2020,0x2021,0x2c6,0x2030,0x160,0x2039,0x152,0,0x17d,0,
	0,0x2018,0x2019,0x201c,0x201d,0x2022,0x2013,0x2014,0x2dc,0x2122,0x161,0x203a,0x153,0,0x17e,0x178};
static const lb_u16 CP1251[64] = {0x402,0x403,0x201a,0x453,0x201e,0x2026,0x2020,0x2021,0x20ac,0x2030,0x409,0x2039,0x40a,0x40c,0x40b,0x40f,
	0x452,0x2018,0x2019,0x201c,0x201d,0x2022,0x2013,0x2014,0,0x2122,0x459,0x203a,0x45a,0x45c,0x45b,0x45f,
	0xa0,0x40e,0x45e,0x408,0xa4,0x490,0xa6,0xa7,0x401,0xa9,0x404,0xab,0xac,0xad,0xae,0x407,
	0xb0,0xb1,0x406,0x456,0x491,0xb5,0xb6,0xb7,0x451,0x2116,0x454,0xbb,0x458,0x405,0x455,0x457};
static lb_u32 lb_byte(lb_u8 b, int enc) {
	if (b < 0x80) return b;
	if (enc == LB_1251) return b >= 0xc0 ? 0x410 + (b - 0xc0) : CP1251[b - 0x80];
	if (enc == LB_1252 && b < 0xa0) return CP1252[b - 0x80];
	return b;
}
/* The next letter of d at *i. A broken UTF-8 byte is read as Windows-1252. */
static lb_u32 lb_next(const lb_u8 *d, lb_u64 n, lb_u64 *i, int enc) {
	lb_u64 p = *i;
	if (enc == LB_U16LE || enc == LB_U16BE) {
		if (p + 1 >= n) { *i = n; return 0; }
		lb_u32 c = enc == LB_U16LE ? lb_le16(d + p) : lb_be16(d + p); p += 2;
		if (c >= 0xd800 && c < 0xdc00 && p + 1 < n) { lb_u32 c2 = enc == LB_U16LE ? lb_le16(d + p) : lb_be16(d + p); if (c2 >= 0xdc00 && c2 < 0xe000) { p += 2; c = 0x10000 + ((c - 0xd800) << 10) + (c2 - 0xdc00); } }
		*i = p; return c;
	}
	lb_u8 b = d[p++];
	if (enc != LB_UTF8 || b < 0x80) { *i = p; return lb_byte(b, enc); }
	int k = b >= 0xf0 && b < 0xf8 ? 3 : b >= 0xe0 ? 2 : b >= 0xc2 && b < 0xe0 ? 1 : 0;
	lb_u32 c = b & (k == 3 ? 7 : k == 2 ? 15 : 31);
	if (!k || p + (lb_u64)k > n) { *i = p; return lb_byte(b, LB_1252); }
	for (int j = 0; j < k; j++) { if ((d[p + j] & 0xc0) != 0x80) { *i = p; return lb_byte(b, LB_1252); } c = c << 6 | (d[p + j] & 63); }
	*i = p + (lb_u64)k; return c;
}
static int lb_valid_utf8(const lb_u8 *d, lb_u64 n) {
	for (lb_u64 i = 0; i < n;) {
		lb_u8 b = d[i]; if (b < 0x80) { i++; continue; }
		int k = b >= 0xf0 && b < 0xf5 ? 3 : b >= 0xe0 && b < 0xf0 ? 2 : b >= 0xc2 && b < 0xe0 ? 1 : -1;
		if (k < 0) return 0;
		if (i + (lb_u64)k >= n) return 1;   /* cut at the end: fine */
		for (int j = 1; j <= k; j++) if ((d[i + j] & 0xc0) != 0x80) return 0;
		i += (lb_u64)k + 1;
	}
	return 1;
}
static int lb_lower(int c) { return c >= 'A' && c <= 'Z' ? c + 32 : c; }
/* Whether s (lower case) is at d, letters in any case. */
static int lb_at(const lb_u8 *d, lb_u64 n, lb_u64 i, const char *s) { while (*s) { if (i >= n || lb_lower(d[i]) != *s) return 0; i++; s++; } return 1; }
static lb_u64 lb_find(const lb_u8 *d, lb_u64 n, lb_u64 from, const char *s) { for (lb_u64 i = from; i < n; i++) if (lb_at(d, n, i, s)) return i; return n; }
/* The encoding a markup file declares (<?xml encoding=...?>, <meta charset=...>), else def. */
static int lb_declared(const lb_u8 *d, lb_u64 n, int def) {
	lb_u64 m = n < 4096 ? n : 4096;
	for (lb_u64 i = 0; i + 8 < m; i++) {
		lb_u64 j;
		if (lb_at(d, m, i, "encoding=")) j = i + 9; else if (lb_at(d, m, i, "charset=")) j = i + 8; else continue;
		while (j < m && (d[j] == '"' || d[j] == '\'' || d[j] == ' ')) j++;
		if (lb_at(d, m, j, "utf-8") || lb_at(d, m, j, "utf8")) return LB_UTF8;
		if (lb_at(d, m, j, "windows-1251") || lb_at(d, m, j, "cp1251")) return LB_1251;
		if (lb_at(d, m, j, "windows-1252") || lb_at(d, m, j, "cp1252")) return LB_1252;
		if (lb_at(d, m, j, "iso-8859-1") || lb_at(d, m, j, "latin")) return LB_1252;
		if (lb_at(d, m, j, "utf-16")) return d[0] == 0xfe ? LB_U16BE : LB_U16LE;
	}
	return def;
}
/* Byte-order mark: the encoding and how many bytes to skip. */
static int lb_bom(const lb_u8 *d, lb_u64 n, lb_u64 *skip) {
	*skip = 0;
	if (n >= 3 && d[0] == 0xef && d[1] == 0xbb && d[2] == 0xbf) { *skip = 3; return LB_UTF8; }
	if (n >= 2 && d[0] == 0xff && d[1] == 0xfe) { *skip = 2; return LB_U16LE; }
	if (n >= 2 && d[0] == 0xfe && d[1] == 0xff) { *skip = 2; return LB_U16BE; }
	lb_u64 m = n < 4096 ? n : 4096, z0 = 0, z1 = 0;
	for (lb_u64 i = 0; i + 1 < m; i += 2) { z0 += !d[i]; z1 += !d[i + 1]; }
	if (m >= 8 && z1 * 3 > m / 2 && z0 * 20 < m / 2) return LB_U16LE;
	if (m >= 8 && z0 * 3 > m / 2 && z1 * 20 < m / 2) return LB_U16BE;
	return -1;
}
static int lb_text_enc(const lb_u8 *d, lb_u64 n, lb_u64 *skip) { int e = lb_bom(d, n, skip); if (e >= 0) return e; return lb_valid_utf8(d, n) ? LB_UTF8 : LB_1252; }

/* ---- TXT, Markdown y SAI: línea a línea ---- */
#define LB_LINE 16384
static lb_u32 lb_line[LB_LINE];
/* The next line as letters (without its end); -1 at the end of the text. */
static long lb_getline(const lb_u8 *d, lb_u64 n, lb_u64 *i, int enc) {
	if (*i >= n) return -1;
	long k = 0;
	while (*i < n) { lb_u32 c = lb_next(d, n, i, enc); if (c == '\n') break; if (c == '\r') { lb_u64 j = *i; if (j < n && lb_next(d, n, &j, enc) == '\n') *i = j; break; } if (k < LB_LINE) lb_line[k++] = c; }
	return k;
}
static int lb_blank(long k) { for (long j = 0; j < k; j++) if (lb_line[j] != ' ' && lb_line[j] != '\t' && lb_line[j] != 0xa0 && lb_line[j] != 0xfeff) return 0; return 1; }
/* Plain text. Lines cut by hand (paragraphs between blank lines) or a paragraph a line: what most lines do. */
static void lb_plain(struct LbOut *t, const lb_u8 *d, lb_u64 n, int enc, lb_u64 i0) {
	lb_u64 i = i0, lines = 0, blanks = 0; long k;
	while ((k = lb_getline(d, n, &i, enc)) >= 0) { lines++; blanks += (lb_u64)lb_blank(k); }
	int cut = blanks * 9 >= lines;   /* hard-wrapped (Gutenberg): a blank line every few lines */
	i = i0;
	while ((k = lb_getline(d, n, &i, enc)) >= 0) {
		if (lb_blank(k)) { out_par(t); continue; }
		for (long j = 0; j < k; j++) out_cp(t, lb_line[j]);
		if (cut) out_space(t); else out_par(t);
	}
}
static int lb_alnum(lb_u32 c) { return (c >= '0' && c <= '9') || (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || c >= 0xc0; }
static void lb_markdown(struct LbOut *t, const lb_u8 *d, lb_u64 n, int enc, lb_u64 i0) {
	lb_u64 i = i0; long k; int fence = 0;
	while ((k = lb_getline(d, n, &i, enc)) >= 0) {
		long j = 0; while (j < k && (lb_line[j] == ' ' || lb_line[j] == '\t')) j++;
		if (k - j >= 3 && ((lb_line[j] == '`' && lb_line[j + 1] == '`' && lb_line[j + 2] == '`') || (lb_line[j] == '~' && lb_line[j + 1] == '~' && lb_line[j + 2] == '~'))) { fence = !fence; out_par(t); continue; }
		if (fence) continue;   /* code is not read aloud */
		if (j == k) { out_par(t); continue; }
		int own = 0;
		if (lb_line[j] == '#') { while (j < k && lb_line[j] == '#') j++; own = 1; }
		else if (lb_line[j] == '>') { while (j < k && (lb_line[j] == '>' || lb_line[j] == ' ')) j++; }
		else if ((lb_line[j] == '-' || lb_line[j] == '*' || lb_line[j] == '+') && j + 1 < k && lb_line[j + 1] == ' ') { j += 2; own = 1; }
		else { long q = j; while (q < k && lb_line[q] >= '0' && lb_line[q] <= '9') q++; if (q > j && q + 1 < k && (lb_line[q] == '.' || lb_line[q] == ')') && lb_line[q + 1] == ' ') { j = q + 2; own = 1; } }
		{ long q = j; int only = 1; while (q < k) { if (lb_line[q] != '-' && lb_line[q] != '=' && lb_line[q] != '*' && lb_line[q] != '_' && lb_line[q] != ' ') only = 0; q++; } if (only) { out_par(t); continue; } }   /* rules, underlines */
		if (lb_line[j] == '|') own = 1;
		if (own) out_par(t);
		for (; j < k; j++) {
			lb_u32 c = lb_line[j];
			if (c == '!' && j + 1 < k && lb_line[j + 1] == '[') { long q = j + 2; while (q < k && lb_line[q] != ']') q++; if (q + 1 < k && lb_line[q + 1] == '(') { while (q < k && lb_line[q] != ')') q++; j = q; continue; } }
			if (c == '[') { long q = j + 1; while (q < k && lb_line[q] != ']') q++; if (q + 1 < k && lb_line[q + 1] == '(') { for (long r = j + 1; r < q; r++) if (lb_line[r] != '*' && lb_line[r] != '`') out_cp(t, lb_line[r]); q += 2; while (q < k && lb_line[q] != ')') q++; j = q; continue; } }
			if (c == '*' || c == '`' || c == '#') continue;
			if (c == '_' && (j == 0 || !lb_alnum(lb_line[j - 1]) || j + 1 >= k || !lb_alnum(lb_line[j + 1]))) continue;
			if (c == '|') { out_space(t); continue; }
			out_cp(t, c);
		}
		if (own) out_par(t); else out_space(t);
	}
}
static int lb_sai(struct LbOut *t, const lb_u8 *d, lb_u64 n) {
	if (n < 16) return 0;
	lb_u64 o = 8; lb_u32 nst = lb_le16(d + o); o += 2;
	for (lb_u32 s = 0; s < nst; s++) { if (o + 2 > n) return 0; o += 2 + (lb_u64)d[o + 1] + 6; }
	if (o + 4 > n) return 0;
	lb_u64 len = lb_le32(d + o); o += 4; if (o + len > n) return 0;
	for (lb_u64 i = o; i < o + len; i++) { if (d[i] == '\n') out_par(t); else out_cp(t, d[i]); }   /* Latin-1, a paragraph a line */
	return 1;
}

/* ---- HTML y XML ---- */
static const struct { const char *n; lb_u16 c; } LB_ENT[] = {
	{"amp",'&'},{"lt",'<'},{"gt",'>'},{"quot",'"'},{"apos",'\''},{"nbsp",0xa0},{"shy",0xad},{"iexcl",0xa1},{"iquest",0xbf},{"laquo",0xab},{"raquo",0xbb},
	{"ordf",0xaa},{"ordm",0xba},{"deg",0xb0},{"middot",0xb7},{"copy",0xa9},{"reg",0xae},{"euro",0x20ac},{"pound",0xa3},{"sect",0xa7},{"para",0xb6},
	{"aacute",0xe1},{"eacute",0xe9},{"iacute",0xed},{"oacute",0xf3},{"uacute",0xfa},{"Aacute",0xc1},{"Eacute",0xc9},{"Iacute",0xcd},{"Oacute",0xd3},{"Uacute",0xda},
	{"ntilde",0xf1},{"Ntilde",0xd1},{"uuml",0xfc},{"Uuml",0xdc},{"auml",0xe4},{"ouml",0xf6},{"euml",0xeb},{"iuml",0xef},{"Auml",0xc4},{"Ouml",0xd6},{"szlig",0xdf},
	{"agrave",0xe0},{"egrave",0xe8},{"igrave",0xec},{"ograve",0xf2},{"ugrave",0xf9},{"Agrave",0xc0},{"Egrave",0xc8},{"acirc",0xe2},{"ecirc",0xea},{"icirc",0xee},
	{"ocirc",0xf4},{"ucirc",0xfb},{"ccedil",0xe7},{"Ccedil",0xc7},{"atilde",0xe3},{"otilde",0xf5},{"aring",0xe5},{"aelig",0xe6},{"oslash",0xf8},{"oelig",0x153},
	{"ndash",0x2013},{"mdash",0x2014},{"lsquo",0x2018},{"rsquo",0x2019},{"sbquo",0x201a},{"ldquo",0x201c},{"rdquo",0x201d},{"bdquo",0x201e},{"hellip",0x2026},
	{"bull",0x2022},{"prime",0x2032},{"times",0xd7},{"divide",0xf7},{"thinsp",0x2009},{"ensp",0x2002},{"emsp",0x2003},{"zwnj",0},{"zwj",0},{"lrm",0},{"rlm",0},{0,0}};
/* &...; at d+i: the letter, and *i past it. */
static lb_u32 lb_entity(const lb_u8 *d, lb_u64 n, lb_u64 *i) {
	lb_u64 p = *i + 1, e = p; while (e < n && e - p < 12 && d[e] != ';' && d[e] != '<' && d[e] != ' ' && d[e] != '&') e++;
	if (e >= n || d[e] != ';') { (*i)++; return '&'; }
	lb_u32 c = 0;
	if (d[p] == '#') {
		if (p + 1 < e && (d[p + 1] == 'x' || d[p + 1] == 'X')) for (lb_u64 j = p + 2; j < e; j++) { int h = lb_lower(d[j]); c = c * 16 + (lb_u32)(h >= 'a' ? h - 'a' + 10 : h - '0'); }
		else for (lb_u64 j = p + 1; j < e; j++) c = c * 10 + (lb_u32)(d[j] - '0');
		if (c >= 0x80 && c < 0xa0) c = CP1252[c - 0x80];
	} else {
		lb_u64 l = e - p; c = '?';
		for (int k = 0; LB_ENT[k].n; k++) { lb_u64 j = 0; while (j < l && LB_ENT[k].n[j] == (char)d[p + j]) j++; if (j == l && !LB_ENT[k].n[l]) { c = LB_ENT[k].c; break; } }
		if (c == '?') { *i = e + 1; return 0; }
	}
	*i = e + 1; return c;
}
enum { MK_HTML, MK_DOCX, MK_ODT, MK_FB2 };
static int lb_tagis(const lb_u8 *nm, lb_u32 l, const char *s) { lb_u32 j = 0; while (j < l && s[j] && lb_lower(nm[j]) == s[j]) j++; return j == l && !s[j]; }
static int lb_tag_in(const lb_u8 *nm, lb_u32 l, const char *const *list) { for (; *list; list++) if (lb_tagis(nm, l, *list)) return 1; return 0; }
static const char *const HT_SKIP[] = {"script","style","head","svg","template","noscript","rt","rp","object","math",0};
static const char *const HT_BLOCK[] = {"p","div","br","h1","h2","h3","h4","h5","h6","li","ul","ol","tr","table","blockquote","section","article","header",
	"footer","aside","pre","hr","dt","dd","dl","figure","figcaption","caption","title","body","nav","main","address","center","mbp:pagebreak","legend","fieldset","option",0};
static const char *const FB_SKIP[] = {"binary","description","stylesheet",0};
static const char *const FB_BLOCK[] = {"p","title","subtitle","v","stanza","poem","epigraph","text-author","section","empty-line","cite","table","tr","body",0};
static const char *const OD_SKIP[] = {"office:annotation","text:note","text:tracked-changes","office:forms","text:sequence-decls","office:scripts",0};
static const char *const OD_BLOCK[] = {"text:p","text:h","text:list-item","table:table-row",0};
static void lb_markup(struct LbOut *t, const lb_u8 *d, lb_u64 n, int enc, int mode) {
	const char *const *skip = mode == MK_FB2 ? FB_SKIP : mode == MK_ODT ? OD_SKIP : mode == MK_HTML ? HT_SKIP : 0;
	const char *const *block = mode == MK_FB2 ? FB_BLOCK : mode == MK_ODT ? OD_BLOCK : mode == MK_HTML ? HT_BLOCK : 0;
	const lb_u8 *sk = 0; lb_u32 skl = 0, skd = 0; int in_t = 0;
	for (lb_u64 i = 0; i < n;) {
		lb_u8 b = d[i];
		if (b == '<') {
			if (lb_at(d, n, i, "<!--")) { lb_u64 e = lb_find(d, n, i + 4, "-->"); i = e + 3; continue; }
			if (lb_at(d, n, i, "<![cdata[")) { lb_u64 e = lb_find(d, n, i + 9, "]]>"); if (!sk && (mode != MK_DOCX || in_t)) for (lb_u64 j = i + 9; j < e;) out_cp(t, lb_next(d, e, &j, enc)); i = e + 3; continue; }
			lb_u64 j = i + 1; int close = 0; if (j < n && d[j] == '/') { close = 1; j++; }
			const lb_u8 *nm = d + j; lb_u32 nl = 0; while (j < n && d[j] != ' ' && d[j] != '>' && d[j] != '/' && d[j] != '\t' && d[j] != '\n' && d[j] != '\r') { j++; nl++; }
			lb_u8 q = 0; while (j < n && (q || d[j] != '>')) { if (q && d[j] == q) q = 0; else if (!q && (d[j] == '"' || d[j] == '\'')) q = d[j]; j++; }
			int self = j > 0 && d[j - 1] == '/'; i = j + 1;
			if (!nl || nm[0] == '!' || nm[0] == '?') continue;
			if (sk) { if (nl == skl) { lb_u32 k = 0; while (k < nl && lb_lower(nm[k]) == lb_lower(sk[k])) k++; if (k == nl) { if (close) { if (!--skd) sk = 0; } else if (!self) skd++; } } continue; }
			if (skip && !close && !self && lb_tag_in(nm, nl, skip)) { sk = nm; skl = nl; skd = 1; continue; }
			if (mode == MK_DOCX) {
				if (lb_tagis(nm, nl, "w:t")) in_t = !close && !self;
				else if (lb_tagis(nm, nl, "w:p") && close) out_par(t);
				else if (lb_tagis(nm, nl, "w:tab") || lb_tagis(nm, nl, "w:br") || lb_tagis(nm, nl, "w:cr")) out_space(t);
				else if (lb_tagis(nm, nl, "w:noBreakHyphen")) out_cp(t, '-');
				continue;
			}
			if (mode == MK_ODT && (lb_tagis(nm, nl, "text:s") || lb_tagis(nm, nl, "text:tab") || lb_tagis(nm, nl, "text:line-break"))) { out_space(t); continue; }
			if (mode == MK_HTML && (lb_tagis(nm, nl, "td") || lb_tagis(nm, nl, "th"))) { out_space(t); continue; }
			if (block && lb_tag_in(nm, nl, block)) out_par(t);
			continue;
		}
		if (sk || (mode == MK_DOCX && !in_t)) { i++; continue; }
		if (b == '&') { lb_u32 c = lb_entity(d, n, &i); if (c) out_cp(t, c); continue; }
		out_cp(t, lb_next(d, n, &i, enc));
	}
	out_par(t);
}

/* ---- RTF ---- */
static const char *const RTF_SKIP[] = {"fonttbl","colortbl","stylesheet","info","pict","object","header","headerl","headerr","headerf","footer","footerl",
	"footerr","footerf","footnote","fldinst","xmlnstbl","listtable","listoverridetable","rsidtbl","generator","themedata","colorschememapping",
	"datastore","latentstyles","pgdsctbl","filetbl","revtbl","private","mmathpr","annotation","atnid","atnauthor","shppict","nonshppict","bkmkstart","bkmkend",0};
static void lb_rtf(struct LbOut *t, const lb_u8 *d, lb_u64 n) {
	int skip[64], uc[64], depth = 0, cp = LB_1252, pend = 0; skip[0] = 0; uc[0] = 1;
	for (lb_u64 i = 0; i < n;) {
		lb_u8 b = d[i];
		if (b == '{') { if (depth < 63) { depth++; skip[depth] = skip[depth - 1]; uc[depth] = uc[depth - 1]; } i++; continue; }
		if (b == '}') { if (depth) depth--; pend = 0; i++; continue; }
		if (b == '\r' || b == '\n') { i++; continue; }
		if (b != '\\') { if (pend) pend--; else if (!skip[depth]) out_cp(t, lb_byte(b, cp)); i++; continue; }
		i++; if (i >= n) break;
		lb_u8 c = d[i];
		if (c == '\'') { lb_u32 v = 0; for (int k = 0; k < 2 && i + 1 < n; k++) { int h = lb_lower(d[++i]); v = v * 16 + (lb_u32)(h >= 'a' ? h - 'a' + 10 : h - '0'); } i++; if (pend) pend--; else if (!skip[depth]) out_cp(t, lb_byte((lb_u8)v, cp)); continue; }
		if (!((c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z'))) {
			i++;
			if (c == '*') { skip[depth] = 1; continue; }
			if (skip[depth]) continue;
			if (c == '\\' || c == '{' || c == '}') out_cp(t, c); else if (c == '~') out_cp(t, 0xa0); else if (c == '_') out_cp(t, '-');
			else if (c == '\n' || c == '\r') out_par(t);
			continue;
		}
		const lb_u8 *w = d + i; lb_u32 wl = 0; while (i < n && ((d[i] >= 'a' && d[i] <= 'z') || (d[i] >= 'A' && d[i] <= 'Z'))) { i++; wl++; }
		long v = 0; int neg = 0, has = 0; if (i < n && d[i] == '-') { neg = 1; i++; }
		while (i < n && d[i] >= '0' && d[i] <= '9') { v = v * 10 + (d[i] - '0'); i++; has = 1; } if (neg) v = -v;
		if (i < n && d[i] == ' ') i++;
		if (lb_tag_in(w, wl, RTF_SKIP)) { skip[depth] = 1; continue; }
		if (lb_tagis(w, wl, "ansicpg")) { cp = v == 1251 ? LB_1251 : LB_1252; continue; }
		if (lb_tagis(w, wl, "uc")) { uc[depth] = (int)v; continue; }
		if (skip[depth]) continue;
		if (lb_tagis(w, wl, "u") && has) { out_cp(t, (lb_u32)(v < 0 ? v + 65536 : v)); pend = uc[depth]; continue; }
		if (lb_tagis(w, wl, "par") || lb_tagis(w, wl, "sect") || lb_tagis(w, wl, "page") || lb_tagis(w, wl, "line") || lb_tagis(w, wl, "row")) out_par(t);
		else if (lb_tagis(w, wl, "tab") || lb_tagis(w, wl, "cell")) out_space(t);
		else if (lb_tagis(w, wl, "emdash")) out_cp(t, 0x2014); else if (lb_tagis(w, wl, "endash")) out_cp(t, 0x2013);
		else if (lb_tagis(w, wl, "lquote")) out_cp(t, 0x2018); else if (lb_tagis(w, wl, "rquote")) out_cp(t, 0x2019);
		else if (lb_tagis(w, wl, "ldblquote")) out_cp(t, 0x201c); else if (lb_tagis(w, wl, "rdblquote")) out_cp(t, 0x201d);
		else if (lb_tagis(w, wl, "bullet")) out_cp(t, 0x2022);
	}
	out_par(t);
}

/* ---- EPUB, DOCX, ODT, FB2 en ZIP ---- */
static void lb_member(struct LbOut *t, const struct LbZip *z, const char *name, lb_u64 nl, int mode) {
	lb_u64 sz; lb_u8 *m = lb_zip_get(z, name, nl, &sz); if (!m) return;
	lb_u64 sk = 0; int e = lb_bom(m, sz, &sk); if (e < 0) e = lb_declared(m, sz, mode == MK_HTML ? (lb_valid_utf8(m, sz) ? LB_UTF8 : LB_1252) : LB_UTF8);
	lb_markup(t, m + sk, sz - sk, e, mode); lb_free(m, sz + 1);
}
/* The value of attribute a="..." inside the tag that starts at d+i (up to its '>'). */
static int lb_attr(const lb_u8 *d, lb_u64 n, lb_u64 i, const char *a, lb_u64 *at, lb_u64 *len) {
	lb_u64 e = i; while (e < n && d[e] != '>') e++;
	lb_u64 al = 0; while (a[al]) al++;
	for (lb_u64 j = i; j + al + 2 < e; j++) {
		if ((d[j - 1] != ' ' && d[j - 1] != '\t' && d[j - 1] != '\n' && d[j - 1] != '\r') || !lb_at(d, e, j, a) || d[j + al] != '=') continue;
		lb_u8 q = d[j + al + 1]; if (q != '"' && q != '\'') continue;
		lb_u64 s = j + al + 2, f = s; while (f < e && d[f] != q) f++;
		*at = s; *len = f - s; return 1;
	}
	return 0;
}
#define LB_PATH 512
/* dir + href, with ../ and %XX undone. */
static lb_u64 lb_join(char *o, const lb_u8 *dir, lb_u64 dl, const lb_u8 *h, lb_u64 hl) {
	lb_u64 k = 0;
	for (lb_u64 j = 0; j < dl && k < LB_PATH - 1; j++) o[k++] = (char)dir[j];
	for (lb_u64 j = 0; j < hl && k < LB_PATH - 1; j++) {
		if (h[j] == '#') break;
		if (h[j] == '.' && j + 2 < hl && h[j + 1] == '.' && h[j + 2] == '/' && (j == 0 || h[j - 1] == '/')) { if (k) k--; while (k && o[k - 1] != '/') k--; j += 2; continue; }
		if (h[j] == '.' && j + 1 < hl && h[j + 1] == '/' && (j == 0 || h[j - 1] == '/')) { j++; continue; }
		if (h[j] == '%' && j + 2 < hl) { int a = lb_lower(h[j + 1]), b = lb_lower(h[j + 2]); o[k++] = (char)(((a >= 'a' ? a - 'a' + 10 : a - '0') << 4) | (b >= 'a' ? b - 'a' + 10 : b - '0')); j += 2; continue; }
		o[k++] = (char)h[j];
	}
	o[k] = 0; return k;
}
static int lb_epub(struct LbOut *t, const struct LbZip *z, char *err) {
	lb_u64 cs; lb_u8 *c = lb_zip_get(z, "META-INF/container.xml", 22, &cs);
	lb_u64 at = 0, al = 0; char opf[LB_PATH]; lb_u64 ol = 0;
	if (c) { for (lb_u64 r = lb_find(c, cs, 0, "<rootfile"); r < cs && !ol; r = lb_find(c, cs, r + 1, "<rootfile")) if (lb_attr(c, cs, r, "full-path", &at, &al)) ol = lb_join(opf, 0, 0, c + at, al); lb_free(c, cs + 1); }
	if (!ol) { lb_cpy(err, "EPUB sin indice (container.xml)", 32); return 0; }
	lb_u64 os; lb_u8 *o = lb_zip_get(z, opf, ol, &os);
	if (!o) { lb_cpy(err, "EPUB sin su lista de capitulos (OPF)", 37); return 0; }
	lb_u64 dl = ol; while (dl && opf[dl - 1] != '/') dl--;
	#define LB_ITEMS 4096
	static lb_u64 id_at[LB_ITEMS], id_len[LB_ITEMS], hr_at[LB_ITEMS], hr_len[LB_ITEMS]; lb_u32 ni = 0, read = 0;
	for (lb_u64 i = lb_find(o, os, 0, "<manifest"); i < os && ni < LB_ITEMS; i = lb_find(o, os, i + 1, "<item ")) {
		if (lb_at(o, os, i, "<manifest")) continue;
		if (lb_attr(o, os, i, "id", &id_at[ni], &id_len[ni]) && lb_attr(o, os, i, "href", &hr_at[ni], &hr_len[ni])) ni++;
	}
	for (lb_u64 i = lb_find(o, os, 0, "<itemref"); i < os; i = lb_find(o, os, i + 1, "<itemref")) {
		lb_u64 ia, il; if (!lb_attr(o, os, i, "idref", &ia, &il)) continue;
		for (lb_u32 k = 0; k < ni; k++) if (id_len[k] == il) { lb_u64 j = 0; while (j < il && o[id_at[k] + j] == o[ia + j]) j++; if (j < il) continue;
			char p[LB_PATH]; lb_u64 pl = lb_join(p, (const lb_u8 *)opf, dl, o + hr_at[k], hr_len[k]); lb_member(t, z, p, pl, MK_HTML); out_par(t); read++; break; }
	}
	lb_free(o, os + 1);
	if (!read) { lb_cpy(err, "EPUB sin capitulos en su lista", 31); return 0; }
	return 1;
}
static int lb_ends(const char *s, lb_u64 l, const char *e) { lb_u64 k = 0; while (e[k]) k++; if (l < k) return 0; for (lb_u64 j = 0; j < k; j++) if (lb_lower((lb_u8)s[l - k + j]) != e[j]) return 0; return 1; }
static int lb_zipbook(struct LbOut *t, const lb_u8 *d, lb_u64 n, char *err) {
	struct LbZip z; if (!lb_zip_open(&z, d, n)) { lb_cpy(err, "ZIP roto", 9); return 0; }
	lb_u64 pos = z.cd; struct LbZipEnt e; int epub = 0, docx = 0, odt = 0; char fb[LB_PATH]; lb_u64 fl = 0;
	for (lb_u32 i = 0; i < z.count && lb_zip_ent(&z, &pos, &e); i++) {
		if (e.nl == 22 && lb_ends(e.name, e.nl, "meta-inf/container.xml")) epub = 1;
		else if (e.nl == 17 && lb_ends(e.name, e.nl, "word/document.xml")) docx = 1;
		else if (e.nl == 11 && lb_ends(e.name, e.nl, "content.xml")) odt = 1;
		else if (lb_ends(e.name, e.nl, ".fb2") && e.nl < LB_PATH) { lb_cpy(fb, e.name, e.nl); fl = e.nl; }
	}
	if (epub) return lb_epub(t, &z, err);
	if (docx) { lb_member(t, &z, "word/document.xml", 17, MK_DOCX); return 1; }
	if (odt) { lb_member(t, &z, "content.xml", 11, MK_ODT); return 1; }
	if (fl) { lb_member(t, &z, fb, fl, MK_FB2); return 1; }
	lb_cpy(err, "ZIP sin libro dentro (EPUB, DOCX, ODT o FB2)", 45); return 0;
}

/* ---- MOBI, AZW, AZW3, PRC, PDB (Kindle y PalmDOC) ---- */
static lb_u64 lb_palmdoc(const lb_u8 *in, lb_u64 n, lb_u8 *out, lb_u64 cap) {
	lb_u64 o = 0;
	for (lb_u64 i = 0; i < n && o < cap;) {
		lb_u8 c = in[i++];
		if (c == 0 || (c >= 9 && c <= 0x7f)) out[o++] = c;
		else if (c <= 8) { while (c-- && i < n && o < cap) out[o++] = in[i++]; }
		else if (c >= 0xc0) { out[o++] = ' '; if (o < cap) out[o++] = c ^ 0x80; }
		else { if (i >= n) break; lb_u32 v = ((lb_u32)c << 8 | in[i++]) & 0x3fff, dist = v >> 3, len = (v & 7) + 3; if (!dist || dist > o) break; while (len-- && o < cap) { out[o] = out[o - dist]; o++; } }
	}
	return o;
}
struct LbHuff { lb_u32 d1[256][3]; lb_u64 minc[33], maxc[33]; const lb_u8 *cdic[32]; lb_u64 cdn[32]; lb_u32 bits[32], ncd; };
static lb_u32 lb_huff_trail(const lb_u8 *p, lb_u64 n, lb_u32 flags) {
	lb_u64 num = 0;
	for (lb_u32 f = flags >> 1; f; f >>= 1) if (f & 1) {
		lb_u64 sz = n - num, res = 0; int bp = 0;
		while (sz) { lb_u8 v = p[sz - 1]; res |= (lb_u64)(v & 0x7f) << bp; bp += 7; sz--; if ((v & 0x80) || bp >= 28) break; }
		num += res; if (num > n) return (lb_u32)n;
	}
	if ((flags & 1) && num < n) num += (lb_u64)(p[n - num - 1] & 3) + 1;
	return num > n ? (lb_u32)n : (lb_u32)num;
}
static void lb_huff_unpack(const struct LbHuff *h, const lb_u8 *d, lb_u64 n, struct LbOut *o, int depth) {
	if (depth > 32) return;
	long long bitsleft = (long long)n * 8; lb_u64 pos = 0; int nb = 32;
	#define HB(p) ((p) < n ? (lb_u64)d[p] : 0)
	lb_u64 x = HB(0) << 56 | HB(1) << 48 | HB(2) << 40 | HB(3) << 32 | HB(4) << 24 | HB(5) << 16 | HB(6) << 8 | HB(7);
	for (;;) {
		if (nb <= 0) { pos += 4; x = HB(pos) << 56 | HB(pos + 1) << 48 | HB(pos + 2) << 40 | HB(pos + 3) << 32 | HB(pos + 4) << 24 | HB(pos + 5) << 16 | HB(pos + 6) << 8 | HB(pos + 7); nb += 32; }
		lb_u64 code = (x >> nb) & 0xffffffffu;
		lb_u32 cl = h->d1[code >> 24][0], term = h->d1[code >> 24][1]; lb_u64 maxc = h->d1[code >> 24][2];
		if (!cl) return;
		if (!term) { while (cl < 32 && code < h->minc[cl]) cl++; maxc = h->maxc[cl]; }
		nb -= (int)cl; bitsleft -= cl; if (bitsleft < 0) break;
		lb_u64 r = (maxc - code) >> (32 - cl);
		/* phrase r: in the CDIC records, each with 1<<bits entries */
		lb_u32 rec = 0; lb_u64 base = 0; while (rec < h->ncd && r - base >= (1ull << h->bits[rec])) { base += 1ull << h->bits[rec]; rec++; }
		if (rec >= h->ncd) return;
		const lb_u8 *c = h->cdic[rec]; lb_u64 cn = h->cdn[rec], idx = r - base;
		if (16 + idx * 2 + 2 > cn) return;
		lb_u64 off = lb_be16(c + 16 + idx * 2); if (18 + off > cn) return;
		lb_u32 bl = lb_be16(c + 16 + off); lb_u64 sl = bl & 0x7fff; if (18 + off + sl > cn) return;
		if (bl & 0x8000) for (lb_u64 j = 0; j < sl; j++) out_raw(o, (char)c[18 + off + j]);
		else lb_huff_unpack(h, c + 18 + off, sl, o, depth + 1);
	}
	#undef HB
}
static int lb_mobi(struct LbOut *t, const lb_u8 *d, lb_u64 n, char *err) {
	if (n < 78 + 8) return 0;
	lb_u32 nrec = lb_be16(d + 76);
	#define REC(i) ((i) < nrec ? (lb_u64)lb_be32(d + 78 + 8 * (lb_u64)(i)) : n)
	if (78 + 8ull * nrec > n) { lb_cpy(err, "Kindle/PalmDOC roto", 20); return 0; }
	lb_u64 r0 = REC(0), r0e = REC(1); if (r0 + 16 > n || r0e > n || r0e < r0) return 0;
	const lb_u8 *h = d + r0; lb_u32 comp = lb_be16(h), count = lb_be16(h + 8), enc = lb_be16(h + 12);
	if (enc) { lb_cpy(err, "Libro protegido con DRM: no se puede leer", 42); return 0; }
	int mobi = r0e - r0 >= 32 && h[16] == 'M' && h[17] == 'O' && h[18] == 'B' && h[19] == 'I';
	lb_u32 hl = mobi ? lb_be32(h + 20) : 0, text_enc = mobi ? lb_be32(h + 28) : 1252, flags = 0, first = 1;
	if (mobi && hl >= 0xe4 && r0 + 16 + 0xe4 <= r0e) flags = lb_be16(h + 16 + 0xe2);
	struct LbHuff *hf = 0;
	if (comp == 17480) {
		if (!mobi || r0 + 0x88 > r0e) return 0;
		lb_u32 hr = lb_be32(h + 0x70), hc = lb_be32(h + 0x74);
		hf = lb_alloc(sizeof *hf); if (!hf) return 0; lb_set(hf, 0, sizeof *hf);
		lb_u64 a = REC(hr), b = REC(hr + 1); const lb_u8 *H = d + a;
		if (b > n || b < a + 24 || H[0] != 'H' || H[1] != 'U' || H[2] != 'F' || H[3] != 'F') { lb_free(hf, sizeof *hf); lb_cpy(err, "MOBI: falta su diccionario", 27); return 0; }
		lb_u32 o1 = lb_be32(H + 8), o2 = lb_be32(H + 12);
		if (a + o1 + 1024 > b || a + o2 + 256 > b) { lb_free(hf, sizeof *hf); return 0; }
		for (int i = 0; i < 256; i++) { lb_u32 v = lb_be32(H + o1 + 4 * i); lb_u32 cl = v & 0x1f; hf->d1[i][0] = cl; hf->d1[i][1] = v & 0x80; hf->d1[i][2] = cl ? (lb_u32)((((lb_u64)(v >> 8) + 1) << (32 - cl)) - 1) : 0; }
		for (int cl = 1; cl <= 32; cl++) { lb_u64 mn = lb_be32(H + o2 + 8 * (cl - 1)), mx = lb_be32(H + o2 + 8 * (cl - 1) + 4); hf->minc[cl] = mn << (32 - cl); hf->maxc[cl] = ((mx + 1) << (32 - cl)) - 1; }
		for (lb_u32 k = 1; k < hc && hf->ncd < 32; k++) { lb_u64 ca = REC(hr + k), cb = REC(hr + k + 1); if (cb > n || cb < ca + 16 || d[ca] != 'C' || d[ca + 1] != 'D') continue;
			hf->cdic[hf->ncd] = d + ca; hf->cdn[hf->ncd] = cb - ca; hf->bits[hf->ncd] = lb_be32(d + ca + 12); hf->ncd++; }
	} else if (comp != 1 && comp != 2) { lb_cpy(err, "Kindle con una compresion desconocida", 38); return 0; }
	struct LbOut raw; lb_set(&raw, 0, sizeof raw);
	static lb_u8 buf[8192];
	for (lb_u32 r = first; r < first + count && r < nrec; r++) {
		lb_u64 a = REC(r), b = REC(r + 1); if (b > n || b < a) break;
		lb_u64 len = b - a; len -= lb_huff_trail(d + a, len, flags);
		if (comp == 1) for (lb_u64 j = 0; j < len; j++) out_raw(&raw, (char)d[a + j]);
		else if (comp == 2) { lb_u64 m = lb_palmdoc(d + a, len, buf, sizeof buf); for (lb_u64 j = 0; j < m; j++) out_raw(&raw, (char)buf[j]); }
		else lb_huff_unpack(hf, d + a, len, &raw, 0);
	}
	if (hf) lb_free(hf, sizeof *hf);
	if (!raw.n) { lb_cpy(err, "Kindle sin texto", 17); return 0; }
	int e = text_enc == 65001 ? LB_UTF8 : LB_1252;
	if (mobi) lb_markup(t, (const lb_u8 *)raw.o, raw.n, e, MK_HTML); else lb_plain(t, (const lb_u8 *)raw.o, raw.n, e, 0);
	lb_free(raw.o, raw.cap);
	return 1;
	#undef REC
}

/* ---- DOC (Word 97-2003): el archivo compuesto OLE2, la tabla de trozos ---- */
struct LbOle { const lb_u8 *d; lb_u64 n; lb_u32 ss, mss, cut, *fat, nfat, *mfat, nmfat; lb_u8 *mini; lb_u64 minin; };
static const lb_u8 *ole_sec(const struct LbOle *o, lb_u32 s) { lb_u64 a = ((lb_u64)s + 1) << o->ss; return a + (1ull << o->ss) <= o->n ? o->d + a : 0; }
/* A chain of sectors (big or mini) into one alloc'd block of size bytes. */
static lb_u8 *ole_read(const struct LbOle *o, lb_u32 start, lb_u64 size, int mini) {
	lb_u8 *b = lb_alloc(size + 1); if (!b) return 0;
	lb_u64 got = 0; lb_u32 s = start, step = mini ? 1u << o->mss : 1u << o->ss, guard = 0;
	while (got < size && s < 0xfffffffa && guard++ < 4000000) {
		lb_u64 k = size - got < step ? size - got : step;
		if (mini) { lb_u64 a = (lb_u64)s << o->mss; if (!o->mini || a + k > o->minin || s >= o->nmfat) break; lb_cpy(b + got, o->mini + a, k); s = o->mfat[s]; }
		else { const lb_u8 *p = ole_sec(o, s); if (!p || s >= o->nfat) break; lb_cpy(b + got, p, k); s = o->fat[s]; }
		got += k;
	}
	if (got < size) { lb_free(b, size + 1); return 0; }
	b[size] = 0; return b;
}
static int lb_doc(struct LbOut *t, const lb_u8 *d, lb_u64 n, char *err) {
	struct LbOle o; lb_set(&o, 0, sizeof o); o.d = d; o.n = n;
	o.ss = lb_le16(d + 0x1e); o.mss = lb_le16(d + 0x20); o.cut = lb_le32(d + 0x38);
	if (o.ss < 7 || o.ss > 16 || o.mss > o.ss) { lb_cpy(err, "DOC roto", 9); return 0; }
	lb_u32 nf = lb_le32(d + 0x2c), dir0 = lb_le32(d + 0x30), mf0 = lb_le32(d + 0x3c), nmf = lb_le32(d + 0x40), dif0 = lb_le32(d + 0x44), ndif = lb_le32(d + 0x48);
	lb_u32 per = (1u << o.ss) / 4; if (nf > (n >> o.ss) + 1) return 0;
	o.nfat = nf * per; o.fat = lb_alloc((lb_u64)o.nfat * 4 + 4); if (!o.fat) return 0;
	lb_u32 have = 0, ds = dif0;
	for (lb_u32 i = 0; i < 109 && have < nf; i++) { lb_u32 s = lb_le32(d + 0x4c + 4 * i); const lb_u8 *p = ole_sec(&o, s); if (!p) break; lb_cpy(o.fat + (lb_u64)have * per, p, 1u << o.ss); have++; }
	for (lb_u32 k = 0; k < ndif && have < nf; k++) { const lb_u8 *q = ole_sec(&o, ds); if (!q) break;
		for (lb_u32 i = 0; i + 1 < per && have < nf; i++) { const lb_u8 *p = ole_sec(&o, lb_le32(q + 4 * i)); if (!p) break; lb_cpy(o.fat + (lb_u64)have * per, p, 1u << o.ss); have++; }
		ds = lb_le32(q + 4 * (per - 1)); }
	for (lb_u32 i = 0; i < o.nfat; i++) o.fat[i] = lb_le32((const lb_u8 *)&o.fat[i]);
	/* the directory: its chain read sector by sector */
	lb_u32 wd_s = 0, t0_s = 0, t1_s = 0, root_s = 0; lb_u64 wd_n = 0, t0_n = 0, t1_n = 0, root_n = 0; int wd = 0, t0 = 0, t1 = 0;
	for (lb_u32 s = dir0, g = 0; s < 0xfffffffa && g < 100000; g++) {
		const lb_u8 *p = ole_sec(&o, s); if (!p) break;
		for (lb_u32 e = 0; e < (1u << o.ss) / 128; e++) {
			const lb_u8 *x = p + e * 128; lb_u32 nl = lb_le16(x + 64), ty = x[66]; char nm[32]; lb_u32 k = 0;
			for (lb_u32 j = 0; j + 1 < nl && j < 62 && k < 31; j += 2) nm[k++] = (char)x[j]; nm[k] = 0;
			lb_u32 st = lb_le32(x + 116); lb_u64 sz = lb_le32(x + 120);
			if (ty == 5) { root_s = st; root_n = sz; }
			else if (ty == 2) {
				int a = 1; const char *w = "WordDocument"; for (lb_u32 j = 0; w[j] || nm[j]; j++) if (w[j] != nm[j]) { a = 0; break; }
				if (a) { wd = 1; wd_s = st; wd_n = sz; }
				if (nm[0] == '0' && nm[1] == 'T' && nm[2] == 'a' && nm[6] == 0) { t0 = 1; t0_s = st; t0_n = sz; }
				if (nm[0] == '1' && nm[1] == 'T' && nm[2] == 'a' && nm[6] == 0) { t1 = 1; t1_s = st; t1_n = sz; }
			}
		}
		if (s >= o.nfat) break; s = o.fat[s];
	}
	if (!wd) { lb_free(o.fat, (lb_u64)o.nfat * 4 + 4); lb_cpy(err, "No es un documento de Word", 27); return 0; }
	if (nmf && root_n) {
		o.nmfat = nmf * per; o.mfat = lb_alloc((lb_u64)o.nmfat * 4 + 4);
		lb_u8 *m = o.mfat ? ole_read(&o, mf0, (lb_u64)o.nmfat * 4, 0) : 0;
		if (m) { for (lb_u32 i = 0; i < o.nmfat; i++) o.mfat[i] = lb_le32(m + 4 * i); lb_free(m, (lb_u64)o.nmfat * 4 + 1); }
		o.mini = ole_read(&o, root_s, root_n, 0); o.minin = root_n;
	}
	int ok = 0;
	lb_u8 *w = ole_read(&o, wd_s, wd_n, wd_n < o.cut);
	if (w && wd_n > 0x200 && lb_le16(w) == 0xa5ec) {
		lb_u32 fl = lb_le16(w + 0x0a);
		if (fl & 0x0100) lb_cpy(err, "Documento de Word protegido con contrase\xc3\xb1" "a", 42);
		else {
			int which = (fl & 0x0200) != 0; lb_u32 ts = which ? t1_s : t0_s; lb_u64 tn = which ? t1_n : t0_n;
			lb_u8 *tb = (which ? t1 : t0) ? ole_read(&o, ts, tn, tn < o.cut) : 0;
			lb_u32 csw = lb_le16(w + 32); lb_u64 lw = 34 + 2ull * csw; lb_u32 cslw = lb_le16(w + lw);
			lb_u64 ccp_text = lb_le32(w + lw + 2 + 12), blob = lw + 2 + 4ull * cslw + 2;
			lb_u64 fc_clx = lb_le32(w + blob + 33 * 8), lcb_clx = lb_le32(w + blob + 33 * 8 + 4);
			if (tb && fc_clx + lcb_clx <= tn) {
				const lb_u8 *c = tb + fc_clx, *ce = c + lcb_clx;
				while (c < ce && *c == 1) c += 3 + lb_le16(c + 1);
				if (c + 5 <= ce && *c == 2) {
					lb_u64 lcb = lb_le32(c + 1); const lb_u8 *pl = c + 5; lb_u64 np = (lcb - 4) / 12;
					if (pl + lcb <= ce + 1) {
						lb_u64 cp_done = 0; int field = 0;
						for (lb_u64 k = 0; k < np && cp_done < ccp_text; k++) {
							lb_u64 c0 = lb_le32(pl + 4 * k), c1 = lb_le32(pl + 4 * (k + 1)); const lb_u8 *pcd = pl + 4 * (np + 1) + 8 * k;
							lb_u32 fc = lb_le32(pcd + 2); int comp = (fc & 0x40000000) != 0; lb_u64 at = comp ? (fc & 0x3fffffff) / 2 : fc;
							for (lb_u64 j = 0; j < c1 - c0 && cp_done < ccp_text; j++, cp_done++) {
								lb_u64 p = at + (comp ? j : 2 * j); if (p + (comp ? 1 : 2) > wd_n) break;
								lb_u32 ch = comp ? lb_byte(w[p], LB_1252) : lb_le16(w + p);
								if (ch == 0x13) { field = 1; continue; } if (ch == 0x14) { field = 0; continue; } if (ch == 0x15) { field = 0; continue; }
								if (field) continue;
								if (ch == 0x0d || ch == 0x0c) out_par(t); else if (ch == 0x07) out_par(t); else if (ch == 0x0b || ch == 0x09) out_space(t);
								else if (ch == 0x1e) out_cp(t, '-'); else if (ch >= 0x20) out_cp(t, ch);
							}
						}
						ok = 1;
					}
				}
			}
			if (!ok) lb_cpy(err, "DOC sin su tabla de texto", 26);
			if (tb) lb_free(tb, tn + 1);
		}
	} else lb_cpy(err, "DOC sin texto de Word", 22);
	if (w) lb_free(w, wd_n + 1);
	if (o.mini) lb_free(o.mini, o.minin + 1);
	if (o.mfat) lb_free(o.mfat, (lb_u64)o.nmfat * 4 + 4);
	lb_free(o.fat, (lb_u64)o.nfat * 4 + 4);
	return ok;
}

#include "pdf.h"

/* ---- Cuál es: por lo que lleva dentro y, si no se sabe, por la extensión ---- */
static int lb_extract(const char *name, const lb_u8 *d, lb_u64 n, struct LbOut *t, char *err) {
	lb_u64 nl = 0; while (name[nl]) nl++;
	err[0] = 0; int ok = 1;
	if (n >= 4 && d[0] == 'P' && d[1] == 'K' && d[2] == 3 && d[3] == 4) ok = lb_zipbook(t, d, n, err);
	else if (n >= 5 && d[0] == '%' && d[1] == 'P' && d[2] == 'D' && d[3] == 'F') ok = lb_pdf(t, d, n, err);
	else if (n >= 512 && d[0] == 0xd0 && d[1] == 0xcf && d[2] == 0x11 && d[3] == 0xe0) ok = lb_doc(t, d, n, err);
	else if (n >= 5 && d[0] == '{' && d[1] == '\\' && d[2] == 'r' && d[3] == 't' && d[4] == 'f') lb_rtf(t, d, n);
	else if (n >= 8 && d[0] == 'S' && d[1] == 'A' && d[2] == 'I' && d[3] == 'D' && d[4] == 'O' && d[5] == 'C') ok = lb_sai(t, d, n);
	else if (n >= 86 && ((d[60] == 'B' && d[61] == 'O' && d[62] == 'O' && d[63] == 'K' && d[64] == 'M' && d[65] == 'O' && d[66] == 'B' && d[67] == 'I') ||
		(d[60] == 'T' && d[61] == 'E' && d[62] == 'X' && d[63] == 't' && d[64] == 'R' && d[65] == 'E' && d[66] == 'A' && d[67] == 'd'))) ok = lb_mobi(t, d, n, err);
	else {
		lb_u64 sk = 0; int e = lb_text_enc(d, n, &sk);
		lb_u64 probe = lb_find(d, n < 2048 ? n : 2048, 0, "<fictionbook");
		if (lb_ends(name, nl, ".fb2") || probe < (n < 2048 ? n : 2048)) lb_markup(t, d + sk, n - sk, lb_declared(d, n, LB_UTF8), MK_FB2);
		else if (lb_ends(name, nl, ".fodt")) lb_markup(t, d + sk, n - sk, lb_declared(d, n, LB_UTF8), MK_ODT);
		else if (lb_ends(name, nl, ".html") || lb_ends(name, nl, ".htm") || lb_ends(name, nl, ".xhtml") || lb_find(d, n < 1024 ? n : 1024, 0, "<html") < (n < 1024 ? n : 1024))
			lb_markup(t, d + sk, n - sk, lb_declared(d, n, e), MK_HTML);
		else if (lb_ends(name, nl, ".md") || lb_ends(name, nl, ".markdown")) lb_markdown(t, d, n, e, sk);
		else {
			lb_u64 z = 0, m = n < 8192 ? n : 8192; if (e != LB_U16LE && e != LB_U16BE) for (lb_u64 i = 0; i < m; i++) z += !d[i];
			if (z * 50 > m) { lb_cpy(err, "No es un formato de texto conocido", 35); return 0; }
			lb_plain(t, d, n, e, sk);
		}
	}
	if (t->oom) { lb_cpy(err, "El libro no cabe en la memoria", 31); return 0; }
	if (ok && !t->n && !err[0]) { lb_cpy(err, "El libro no tiene texto", 24); return 0; }
	return ok && t->n;
}
#endif
