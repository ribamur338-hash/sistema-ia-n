/* Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
 * Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
 * Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
 * Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE. */
/* El lector de libros (2026-12-22, usuario: "tenemos que poner un lector de libros en voz alta", "todos los formatos de
 * texto conocidos"). zip.h: inflate (RFC 1951) y lectura de archivos ZIP, para EPUB, DOCX, ODT, FB2.zip y los PDF.
 * Sin biblioteca: lo de fuera llega por lb_alloc/lb_free (libro.h los da del anfitrión). */
#ifndef LIBRO_ZIP_H
#define LIBRO_ZIP_H
#ifndef LB_NO_STDINT
#include <stdint.h>
#endif
typedef uint8_t lb_u8; typedef uint16_t lb_u16; typedef uint32_t lb_u32; typedef uint64_t lb_u64;
static void *lb_alloc(lb_u64 n);
static void lb_free(void *p, lb_u64 n);
static void lb_cpy(void *d, const void *s, lb_u64 n) { lb_u8 *a = d; const lb_u8 *b = s; while (n--) *a++ = *b++; }
static void lb_set(void *d, int c, lb_u64 n) { lb_u8 *a = d; while (n--) *a++ = (lb_u8)c; }
static lb_u32 lb_le16(const lb_u8 *p) { return (lb_u32)p[0] | (lb_u32)p[1] << 8; }
static lb_u32 lb_le32(const lb_u8 *p) { return (lb_u32)p[0] | (lb_u32)p[1] << 8 | (lb_u32)p[2] << 16 | (lb_u32)p[3] << 24; }
static lb_u32 lb_be16(const lb_u8 *p) { return (lb_u32)p[0] << 8 | p[1]; }
static lb_u32 lb_be32(const lb_u8 *p) { return (lb_u32)p[0] << 24 | (lb_u32)p[1] << 16 | (lb_u32)p[2] << 8 | p[3]; }

/* ---- inflate ---- */
struct LbHuf { lb_u16 count[16], sym[320]; };
struct LbInf { const lb_u8 *in; lb_u64 n, pos; lb_u32 bit, bits; lb_u8 *out; lb_u64 cap, len; int err; };
static lb_u32 inf_bit(struct LbInf *s, int k) {
	lb_u32 v = s->bit;
	while ((int)s->bits < k) { if (s->pos >= s->n) { s->err = 1; return 0; } v |= (lb_u32)s->in[s->pos++] << s->bits; s->bits += 8; }
	s->bit = v >> k; s->bits -= (lb_u32)k; return v & ((1u << k) - 1);
}
static void inf_build(struct LbHuf *h, const lb_u8 *len, int n) {
	lb_u16 off[16]; lb_set(h->count, 0, sizeof h->count);
	for (int i = 0; i < n; i++) h->count[len[i]]++;
	h->count[0] = 0; off[1] = 0; for (int i = 1; i < 15; i++) off[i + 1] = (lb_u16)(off[i] + h->count[i]);
	for (int i = 0; i < n; i++) if (len[i]) h->sym[off[len[i]]++] = (lb_u16)i;
}
static int inf_dec(struct LbInf *s, const struct LbHuf *h) {
	int code = 0, first = 0, index = 0;
	for (int l = 1; l < 16; l++) {
		code |= (int)inf_bit(s, 1); if (s->err) return -1;
		int c = h->count[l]; if (code - c < first) return h->sym[index + (code - first)];
		index += c; first += c; first <<= 1; code <<= 1;
	}
	s->err = 1; return -1;
}
static int inf_put(struct LbInf *s, lb_u8 c) { if (s->len >= s->cap) { s->err = 2; return 0; } s->out[s->len++] = c; return 1; }
static const lb_u16 LB_LB[29] = {3,4,5,6,7,8,9,10,11,13,15,17,19,23,27,31,35,43,51,59,67,83,99,115,131,163,195,227,258};
static const lb_u8 LB_LE[29] = {0,0,0,0,0,0,0,0,1,1,1,1,2,2,2,2,3,3,3,3,4,4,4,4,5,5,5,5,0};
static const lb_u16 LB_DB[30] = {1,2,3,4,5,7,9,13,17,25,33,49,65,97,129,193,257,385,513,769,1025,1537,2049,3073,4097,6145,8193,12289,16385,24577};
static const lb_u8 LB_DE[30] = {0,0,0,0,1,1,2,2,3,3,4,4,5,5,6,6,7,7,8,8,9,9,10,10,11,11,12,12,13,13};
static int inf_block(struct LbInf *s, const struct LbHuf *lt, const struct LbHuf *dt) {
	for (;;) {
		int sym = inf_dec(s, lt); if (sym < 0) return 0;
		if (sym < 256) { if (!inf_put(s, (lb_u8)sym)) return 0; continue; }
		if (sym == 256) return 1;
		sym -= 257; if (sym >= 29) { s->err = 1; return 0; }
		lb_u32 len = LB_LB[sym] + inf_bit(s, LB_LE[sym]);
		int ds = inf_dec(s, dt); if (ds < 0 || ds >= 30) { s->err = 1; return 0; }
		lb_u32 d = LB_DB[ds] + inf_bit(s, LB_DE[ds]);
		if (s->err || d > s->len) { s->err = 1; return 0; }
		for (lb_u32 i = 0; i < len; i++) if (!inf_put(s, s->out[s->len - d])) return 0;
	}
}
/* Inflates raw deflate data into out (cap bytes). Returns the bytes made; *ok = 0 if broken (what was made stays). */
static lb_u64 lb_inflate(const lb_u8 *in, lb_u64 n, lb_u8 *out, lb_u64 cap, int *ok) {
	struct LbInf s; lb_set(&s, 0, sizeof s); s.in = in; s.n = n; s.out = out; s.cap = cap;
	static struct LbHuf lt, dt; lb_u8 len[320];
	int last = 0;
	while (!last && !s.err) {
		last = (int)inf_bit(&s, 1); int type = (int)inf_bit(&s, 2);
		if (type == 0) {
			s.bit = 0; s.bits = 0;
			if (s.pos + 4 > s.n) { s.err = 1; break; }
			lb_u32 l = lb_le16(in + s.pos); s.pos += 4;
			if (s.pos + l > s.n) { s.err = 1; break; }
			for (lb_u32 i = 0; i < l; i++) if (!inf_put(&s, in[s.pos + i])) break;
			s.pos += l;
		} else if (type == 1) {
			for (int i = 0; i < 144; i++) len[i] = 8; for (int i = 144; i < 256; i++) len[i] = 9; for (int i = 256; i < 280; i++) len[i] = 7; for (int i = 280; i < 288; i++) len[i] = 8;
			inf_build(&lt, len, 288); for (int i = 0; i < 30; i++) len[i] = 5; inf_build(&dt, len, 30);
			inf_block(&s, &lt, &dt);
		} else if (type == 2) {
			static const lb_u8 ord[19] = {16,17,18,0,8,7,9,6,10,5,11,4,12,3,13,2,14,1,15};
			int hl = (int)inf_bit(&s, 5) + 257, hd = (int)inf_bit(&s, 5) + 1, hc = (int)inf_bit(&s, 4) + 4;
			lb_set(len, 0, sizeof len); for (int i = 0; i < hc; i++) len[ord[i]] = (lb_u8)inf_bit(&s, 3);
			struct LbHuf ct; inf_build(&ct, len, 19);
			lb_set(len, 0, sizeof len);
			for (int i = 0; i < hl + hd && !s.err;) {
				int sym = inf_dec(&s, &ct); if (sym < 0) break;
				if (sym < 16) { len[i++] = (lb_u8)sym; continue; }
				int r, v = 0;
				if (sym == 16) { if (!i) { s.err = 1; break; } v = len[i - 1]; r = 3 + (int)inf_bit(&s, 2); }
				else if (sym == 17) r = 3 + (int)inf_bit(&s, 3); else r = 11 + (int)inf_bit(&s, 7);
				while (r-- && i < hl + hd) len[i++] = (lb_u8)v;
			}
			if (s.err) break;
			inf_build(&lt, len, hl); inf_build(&dt, len + hl, hd);
			inf_block(&s, &lt, &dt);
		} else s.err = 1;
	}
	*ok = !s.err; return s.len;
}
/* zlib (2 bytes of head, then deflate), as in the PDF streams. */
static lb_u64 lb_zlib(const lb_u8 *in, lb_u64 n, lb_u8 *out, lb_u64 cap, int *ok) {
	if (n >= 2 && (in[0] & 15) == 8 && ((lb_u32)in[0] << 8 | in[1]) % 31 == 0) { in += 2; n -= 2; }
	return lb_inflate(in, n, out, cap, ok);
}

/* ---- ZIP ---- */
struct LbZip { const lb_u8 *d; lb_u64 n; lb_u64 cd; lb_u32 count; };
static int lb_zip_open(struct LbZip *z, const lb_u8 *d, lb_u64 n) {
	z->d = d; z->n = n; if (n < 22) return 0;
	lb_u64 lo = n > 65557 ? n - 65557 : 0;
	for (lb_u64 i = n - 22 + 1; i-- > lo;) if (d[i] == 'P' && d[i + 1] == 'K' && d[i + 2] == 5 && d[i + 3] == 6) {
		z->count = lb_le16(d + i + 10); z->cd = lb_le32(d + i + 16); return z->cd < n;
	}
	return 0;
}
/* Entry number i: its name (not ended by 0: *nl) and where its data and sizes are. 0 if broken. */
struct LbZipEnt { const char *name; lb_u32 nl, method; lb_u64 at, csize, size; };
static int lb_zip_ent(const struct LbZip *z, lb_u64 *pos, struct LbZipEnt *e) {
	lb_u64 p = *pos; const lb_u8 *d = z->d;
	if (p + 46 > z->n || lb_le32(d + p) != 0x02014b50) return 0;
	e->method = lb_le16(d + p + 10); e->csize = lb_le32(d + p + 20); e->size = lb_le32(d + p + 24);
	e->nl = lb_le16(d + p + 28); lb_u32 xl = lb_le16(d + p + 30), cl = lb_le16(d + p + 32); lb_u64 lh = lb_le32(d + p + 42);
	e->name = (const char *)d + p + 46; *pos = p + 46 + e->nl + xl + cl;
	if (*pos > z->n || lh + 30 > z->n || lb_le32(d + lh) != 0x04034b50) return 0;
	e->at = lh + 30 + lb_le16(d + lh + 26) + lb_le16(d + lh + 28);
	return e->at + e->csize <= z->n;
}
static int lb_ieq(int a, int b) { if (a >= 'A' && a <= 'Z') a += 32; if (b >= 'A' && b <= 'Z') b += 32; return a == b; }
/* Finds a member by its exact path (letters in any case) and unpacks it: alloc'd, with a 0 after it. */
static lb_u8 *lb_zip_get(const struct LbZip *z, const char *name, lb_u64 nl, lb_u64 *size) {
	lb_u64 pos = z->cd; struct LbZipEnt e;
	for (lb_u32 i = 0; i < z->count && lb_zip_ent(z, &pos, &e); i++) {
		if (e.nl != nl) continue;
		lb_u32 j = 0; while (j < nl && lb_ieq(e.name[j], name[j])) j++;
		if (j < nl) continue;
		if (e.size > (64ull << 20)) return 0;
		lb_u8 *o = lb_alloc(e.size + 1); if (!o) return 0;
		int ok = 1; lb_u64 got;
		if (e.method == 0) { lb_cpy(o, z->d + e.at, e.size); got = e.size; }
		else if (e.method == 8) got = lb_inflate(z->d + e.at, e.csize, o, e.size, &ok);
		else { lb_free(o, e.size + 1); return 0; }
		o[got] = 0; *size = got; (void)ok; return o;
	}
	return 0;
}
#endif
