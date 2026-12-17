/* Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
 * Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
 * Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
 * Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE. */
/* The language service of INTERFAZ.MOD (include/idioma.h). The translations of the language in use are kept in
 * memory, with a hash table of the Spanish texts; tr() finds a text as it is, or with its numbers written '#'. */
#include "../../include/kapi.h"
#include "../../include/disco.h"
#include "../../include/idioma.h"
#include "../../include/fuentes.h"

static const struct Kapi *K;
static struct Idioma I;
static const char CODE[IDIOMAS][3] = {"es", "en", "fr", "de", "it", "pt", "ru", "zh"};
static struct Fuentes *FU;   /* the interface's fonts: the language's extra letters go in their ext_ fields */
#define NW 1024u                 /* texts with a piece of any text in them (written \x15, '�' in idiomas.py) */
#define WILD 0x15
#define NH 8192u                 /* hash slots: a power of two, well over the number of texts */
struct Cat { char *text; u64 pages; char *fnt; u64 fnt_pages; char *f16; u64 f16_pages; char *han; u64 han_pages; char *pin; u64 pin_pages; u32 nwild; u32 wild[NW]; u32 slot[NH]; };   /* f16: the same letters for the windows' 8x16 font */   /* slot: offset + 1 of a Spanish text in text[], 0 empty; fnt: its extra letters */
static struct Cat *volatile cat;
static u64 cat_pages;

static u32 hash(const char *s) { u32 h = 2166136261u; while (*s) { h ^= (u8)*s++; h *= 16777619u; } return h; }
static int same(const char *a, const char *b) { while (*a && *a == *b) { a++; b++; } return *a == *b; }
static int same8(const char *a, const char *b) { for (int i = 0; i < 8; i++) if (a[i] != b[i]) return 0; return 1; }
static u32 slen(const char *s) { u32 n = 0; while (s[n]) n++; return n; }
static const char *find(const struct Cat *c, const char *s) {
	for (u32 h = hash(s) & (NH - 1), n = 0; n < NH && c->slot[h]; h = (h + 1) & (NH - 1), n++) {
		const char *k = c->text + c->slot[h] - 1;
		if (same(k, s)) return k + slen(k) + 1;
	}
	return 0;
}
static int is_digit(char c) { return c >= '0' && c <= '9'; }
/* Translations with numbers are made in a ring of buffers: a few texts drawn one after the other all stay good. */
static char ring[8][256];
static u32 ring_at;
/* s against a text with '#' (a run of digits) and WILD (one or more of anything) in it; the pieces in cs/cn. */
static int wmatch(const char *s, const char *k, const char **cs, u32 *cn, u32 nc, u32 *ncap) {
	while (*k) {
		if (*k == '#') {
			if (!is_digit(*s)) return 0;
			const char *b = s; while (is_digit(*s)) s++;
			if (nc < 16) { cs[nc] = b; cn[nc] = (u32)(s - b); }
			nc++; k++; continue;
		}
		if (*k == WILD) {
			if (!*s) return 0;
			for (const char *e = s + 1; ; e++) {
				if (nc < 16) { cs[nc] = s; cn[nc] = (u32)(e - s); }
				if (wmatch(e, k + 1, cs, cn, nc + 1, ncap)) return 1;
				if (!*e) return 0;
			}
		}
		if (*s != *k) return 0;
		s++; k++;
	}
	if (*s) return 0;
	*ncap = nc;
	return 1;
}
/* Texts put together from pieces: "El ordenador ha jugado \x15. Tu turno." finds any card; a piece that is itself a
 * text of the file is translated too. */
static const char *wild(const struct Cat *c, const char *s) {
	const char *cs[16]; u32 cn[16], nc = 0;
	for (u32 w = 0; w < c->nwild; w++) {
		const char *k = c->text + c->wild[w];
		if (!wmatch(s, k, cs, cn, 0, &nc) || nc > 16) continue;
		const char *t = k + slen(k) + 1;
		char *o = ring[ring_at++ & 7]; u32 n = 0, i = 0;
		for (; *t && n < 255; t++) {
			if ((*t == '#' || *t == WILD) && i < nc) {
				const char *piece = cs[i]; u32 len = cn[i];
				if (*t == WILD && len < 120) {
					char b[128]; for (u32 j = 0; j < len; j++) b[j] = cs[i][j];
					b[len] = 0;
					const char *tp = find(c, b);
					if (tp) { piece = tp; len = slen(tp); }
				}
				for (u32 j = 0; j < len && n < 255; j++) o[n++] = piece[j];
				i++;
			}
			else o[n++] = *t;
		}
		o[n] = 0;
		return o;
	}
	return s;
}
static const char *tr(const char *s) {
	const struct Cat *c = cat;
	if (!I.actual || !c || !s || !*s) return s;
	const char *t = find(c, s);
	if (t) return t;
	/* the same text with each run of digits written '#' */
	char key[256]; const char *num[16]; u32 nlen[16], nn = 0, k = 0, any = 0;
	for (const char *p = s; *p; ) {
		if (k >= sizeof key - 2) return s;
		if (is_digit(*p)) { if (nn < 16) { num[nn] = p; nlen[nn] = 0; } while (is_digit(*p)) { p++; if (nn < 16) nlen[nn]++; } nn++; key[k++] = '#'; any = 1; }
		else key[k++] = *p++;
	}
	key[k] = 0;
	if (!any || nn > 16 || !(t = find(c, key))) return wild(c, s);
	char *o = ring[ring_at++ & 7]; u32 n = 0, i = 0;
	for (; *t && n < 255; t++) {
		if (*t == '#' && i < nn) { for (u32 j = 0; j < nlen[i] && n < 255; j++) o[n++] = num[i][j]; i++; }
		else o[n++] = *t;
	}
	o[n] = 0;
	return o;
}
static struct Disco *disco(void) {
	struct Disco *d = (struct Disco *)K->find("disco");
	if (!d) { K->run("disco", ""); d = (struct Disco *)K->find("disco"); }
	return d && d->magic == DISCO_MAGIC ? d : 0;
}
/* Reads a whole file of the data disk into new pages, with a 0 after it; 0 if it is not there. */
static char *read_file(const char *name, u64 *pages_out, u64 *bytes_out) {
	struct Disco *d = disco();
	if (!d || !d->abrir()) return 0;
	char *buf = 0;
	for (u32 i = 0; i < MAX_FILES; i++) {
		const struct Entry *e = &d->dir[i];
		if (!e->used || !same(e->name, name)) continue;
		u64 sectors = (e->bytes + 511) / 512, pages = (sectors * 512 + 1 + 4095) / 4096;
		if (e->bytes > (4ull << 20)) break;
		buf = K->alloc(pages);
		if (!buf) break;
		for (u64 s = 0; s < sectors; s += 64) {
			u32 n = sectors - s > 64 ? 64 : (u32)(sectors - s);
			if (!d->leer(e->lba + s, buf + s * 512, n)) { K->free(buf, pages); buf = 0; break; }
		}
		if (buf) { buf[e->bytes] = 0; *pages_out = pages; *bytes_out = e->bytes; }
		break;
	}
	d->cerrar();
	return buf;
}
static void save_choice(u32 l) {
	struct Disco *d = disco();
	if (!d || !d->abrir()) return;
	d->escribir("Sistema/Idiomas/elegido.txt", (const u8 *)CODE[l], 2);
	d->cerrar();
}
/* Loads Sistema/Idiomas/<code>.txt: "spanish\ttranslation" lines; the first, starting with ';', is a note. */
static struct Cat *load(u32 l, u64 *pages_out) {
	char name[40] = "Sistema/Idiomas/xx.txt"; name[16] = CODE[l][0]; name[17] = CODE[l][1];
	u64 fpages, bytes;
	char *f = read_file(name, &fpages, &bytes);
	if (!f) return 0;
	u64 pages = (sizeof(struct Cat) + bytes + 1 + 4095) / 4096;
	struct Cat *c = K->alloc(pages);
	if (!c) { K->free(f, fpages); return 0; }
	c->text = (char *)(c + 1); c->pages = pages;
	for (u64 i = 0; i <= bytes; i++) c->text[i] = f[i];
	K->free(f, fpages);
	char *p = c->text, *end = c->text + bytes;
	while (p < end) {
		char *line = p; while (p < end && *p != '\n') p++;
		char *next = p < end ? p + 1 : p; *p = 0;
		if (p > line && p[-1] == '\r') p[-1] = 0;
		char *tab = line; while (*tab && *tab != '\t') tab++;
		if (!(line == c->text && *line == ';') && *tab && tab > line) {   /* the first line is a note */
			*tab = 0;
			u32 h = hash(line) & (NH - 1), n = 0;
			while (c->slot[h] && n < NH) { h = (h + 1) & (NH - 1); n++; }
			if (n < NH) c->slot[h] = (u32)(line - c->text) + 1;
			for (char *q = line; *q; q++) if (*q == WILD) { if (c->nwild < NW) c->wild[c->nwild++] = (u32)(line - c->text); break; }
		}
		p = next;
	}
	/* its extra letters (Sistema/Idiomas/<code>.fnt): "SAIFNT1", count, alpha bytes, Glyph82 [5][count], alpha */
	name[19] = 'f'; name[20] = 'n'; name[21] = 't';
	u64 np, nb; char *g = read_file(name, &np, &nb);
	if (g) {
		u32 n = *(u32 *)(g + 8), ab = *(u32 *)(g + 12);
		if (same8(g, "SAIFNT1") && n && n <= 8 * 224 && 16 + (u64)n * 5 * sizeof(struct Glyph82) + ab <= nb) { c->fnt = g; c->fnt_pages = np; }
		else K->free(g, np);
	}
	/* and for the windows (Sistema/Idiomas/<code>.f16): "SAIF16", count, pad, IdiomaLetra16 [count] */
	name[19] = 'f'; name[20] = '1'; name[21] = '6';
	g = read_file(name, &np, &nb);
	if (g) {
		u32 n = *(u32 *)(g + 8);
		if (same8(g, "SAIF16\0\0") && n && n <= 8 * 224 && 16 + (u64)n * sizeof(struct IdiomaLetra16) <= nb) { c->f16 = g; c->f16_pages = np; }
		else K->free(g, np);
	}
	/* Chinese: its 6,763 characters and their pinyin, to type it (include/teclado.h, nucleo2/idiomas/chino.py):
	 * zh.han "SAIHAN1", count, pad, u16 code points [count], u16 rows [count][16];
	 * zh.pin "SAIPIN1", count, pad, {char[8]; u32 first; u32 n} [count], u16 candidates */
	if (l == 7) {
		g = read_file("Sistema/Idiomas/zh.han", &np, &nb);
		if (g) {
			u32 n = *(u32 *)(g + 8);
			if (same8(g, "SAIHAN1\0") && n && n <= 50000 && 16 + (u64)n * 34 <= nb) { c->han = g; c->han_pages = np; }
			else K->free(g, np);
		}
		g = c->han ? read_file("Sistema/Idiomas/zh.pin", &np, &nb) : 0;
		if (g) {
			u32 n = *(u32 *)(g + 8), total = 0;
			int ok = same8(g, "SAIPIN1\0") && n && n <= 2000 && 16 + (u64)n * 16 <= nb;
			for (u32 i = 0; ok && i < n; i++) { const u32 *r = (const u32 *)(g + 16 + i * 16 + 8); if (r[0] != total) ok = 0; total += r[1]; }
			if (ok && 16 + (u64)n * 16 + (u64)total * 2 <= nb) {
				const u16 *cand = (const u16 *)(g + 16 + n * 16);
				for (u32 i = 0; i < total; i++) if (cand[i] >= *(u32 *)(c->han + 8)) ok = 0;
			} else ok = 0;
			if (ok) { c->pin = g; c->pin_pages = np; } else K->free(g, np);
		}
	}
	*pages_out = pages;
	return c;
}
static void fonts_point(struct Cat *c) {   /* the interface's fonts lend the language's letters */
	I.ext16_count = 0;
	I.ext16 = c && c->f16 ? (const struct IdiomaLetra16 *)(c->f16 + 16) : 0;
	I.ext16_count = c && c->f16 ? *(u32 *)(c->f16 + 8) : 0;
	I.han_count = 0; I.pin_count = 0;
	if (c && c->han && c->pin) {
		u32 n = *(u32 *)(c->han + 8);
		I.han_cp = (const u16 *)(c->han + 16); I.han_rows = (const u16 *)(c->han + 16 + n * 2); I.pin = (const u8 *)(c->pin + 16);
		I.pin_count = *(u32 *)(c->pin + 8); I.han_count = n;
	} else { I.han_cp = 0; I.han_rows = 0; I.pin = 0; }
	if (!FU) return;
	FU->ext_count = 0;
	if (!c || !c->fnt) { FU->ext_glyph = 0; FU->ext_alpha = 0; return; }
	u32 n = *(u32 *)(c->fnt + 8);
	FU->ext_glyph = (const struct Glyph82 *)(c->fnt + 16);
	FU->ext_alpha = (const u8 *)(c->fnt + 16 + (u64)n * 5 * sizeof(struct Glyph82));
	FU->ext_count = n;
}
static void cat_free(struct Cat *c) { if (!c) return; if (c->han) K->free(c->han, c->han_pages); if (c->pin) K->free(c->pin, c->pin_pages); if (c->f16) K->free(c->f16, c->f16_pages); if (c->fnt) K->free(c->fnt, c->fnt_pages); K->free(c, c->pages); }
static int poner_quiet(u32 l, u32 remember) {
	if (l >= IDIOMAS) return 0;
	struct Cat *old = cat; u64 old_pages = cat_pages;
	(void)old_pages;
	if (!l) { I.actual = 0; cat = 0; fonts_point(0); }
	else {
		u64 pages; struct Cat *c = load(l, &pages);
		if (!c) return 0;
		I.actual = 0; fonts_point(c); cat = c; cat_pages = pages; I.actual = l;
	}
	if (remember) save_choice(l);
	if (old && old != cat) { K->dormir(50); cat_free(old); }   /* nobody is still reading it */
	return 1;
}
static int poner(u32 l) { return poner_quiet(l, 1); }

/* The console in the language too (user, 2026-12-05: "termina todo"): while Inicio is up, the link table's print
 * goes through here. Each line is looked up without its spaces at both ends (numbers as '#', idiomas/ventanas/
 * consola.py). The console draws with the kernel's font, code page 437 only: an accented extra letter goes as its
 * plain one, and a text with other extra letters stays as it was (the catalog gives Russian and Chinese English). */
static void (*orig_print)(const char *s);
static void con_out(const char *s, u32 n) {
	char b[128];
	while (n) { u32 m = n > 127 ? 127 : n; for (u32 i = 0; i < m; i++) b[i] = s[i]; b[m] = 0; orig_print(b); s += m; n -= m; }
}
static void print_tr(const char *s) {
	if (!s) return;
	if (!I.actual || !cat) { orig_print(s); return; }
	while (*s) {
		const char *e = s; while (*e && *e != '\n') e++;
		const char *a = s; while (a < e && *a == ' ') a++;
		const char *z = e; while (z > a && z[-1] == ' ') z--;
		con_out(s, (u32)(a - s));
		u32 n = (u32)(z - a);
		if (n && n < 200) {
			char k[200], o[256]; u32 m = 0; int ok = 1;
			for (u32 i = 0; i < n; i++) k[i] = a[i];
			k[n] = 0;
			const char *t = tr(k);
			if (t == k) ok = 0;
			while (ok && *t && m < 255) {
				u8 c = (u8)*t++;
				if (c >= 1 && c <= 8) {
					u8 d = (u8)*t; if (d) t++;
					u32 x = (u32)(c - 1) * 224 + (d >= 32 ? d - 32u : 0);
					if (I.ext16 && x < I.ext16_count && I.ext16[x].kind == 1) c = I.ext16[x].base; else ok = 0;
				}
				o[m++] = (char)c;
			}
			o[m] = 0;
			if (ok) orig_print(o); else con_out(a, n);
		} else con_out(a, n);
		con_out(z, (u32)(e - z));
		if (*e == '\n') { orig_print("\n"); e++; }
		s = e;
	}
}
/* Called by INTERFAZ.MOD at start: the language chosen last time. */
void idioma_inicio(const struct Kapi *k, struct Fuentes *fu) {
	K = k; FU = fu;
	I.magic = IDIOMA_MAGIC; I.version = 3; I.tr = tr; I.poner = poner;
	if (!cat) {
		u64 pages, bytes; char *f = read_file("Sistema/Idiomas/elegido.txt", &pages, &bytes);
		if (f) { for (u32 l = 1; l < IDIOMAS; l++) if (bytes >= 2 && f[0] == CODE[l][0] && f[1] == CODE[l][1]) poner_quiet(l, 0); K->free(f, pages); }
	}
	k->publish("idioma", (u64)&I);
	struct Kapi *w = (struct Kapi *)k;
	if (w->print != print_tr) { orig_print = w->print; w->print = print_tr; }
}
void idioma_fin(void) {
	K->publish("idioma", 0);
	if (K->print == print_tr) { ((struct Kapi *)K)->print = orig_print; K->dormir(20); }   /* nobody is still in print_tr */
	if (cat) { struct Cat *c = cat; cat = 0; I.actual = 0; fonts_point(0); cat_free(c); }
}
u32 idioma_actual(void) { return I.actual; }
int idioma_poner(u32 l) { return poner(l); }
const char *idioma_texto(const char *s) { return tr(s); }
