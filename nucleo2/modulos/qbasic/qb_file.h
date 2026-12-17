/* Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
 * Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
 * Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
 * Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE. */
/* QBASIC: files. Each open file is kept whole in memory and written back when it is closed (or the program
 * ends): the host only loads and saves whole files. Sequential (INPUT, OUTPUT, APPEND), RANDOM with records and
 * FIELD, and BINARY. */

enum { M_INPUT = 1, M_OUTPUT = 2, M_RANDOM = 4, M_APPEND = 8, M_BINARY = 32 };
struct FieldVar { LV lv; int32_t off, width; };
struct QF {
	int mode; char name[100];
	uint8_t *d; uint64_t len, cap, pos; int dirty;
	int32_t reclen, col, width; int64_t lastrec; int past_end;
	struct FieldVar *fv; int nfv;
	uint8_t *rec;                           /* the FIELD buffer */
};
static struct QF *qf[256];
static void files_reset(void) { mset(qf, 0, sizeof qf); }
static struct QF *fget(int n) { if (n < 1 || n > 255 || !qf[n]) qerr(E_BADFILENUM); return qf[n]; }
static void f_grow(struct QF *f, uint64_t need) {
	if (need <= f->cap) return;
	uint64_t c = f->cap ? f->cap : 4096; while (c < need) c *= 2;
	uint8_t *d = qalloc(c); if (f->d) { mcpy(d, f->d, f->len); qfree(f->d); }
	f->d = d; f->cap = c;
}
static void f_write_at(struct QF *f, uint64_t at, const void *s, uint64_t n) {
	f_grow(f, at + n);
	if (at > f->len) mset(f->d + f->len, 0, at - f->len);
	mcpy(f->d + at, s, n);
	if (at + n > f->len) f->len = at + n;
	f->dirty = 1;
}
static void f_close(int n) {
	struct QF *f = qf[n]; if (!f) return;
	if (f->dirty && H->save) H->save(f->name, f->d ? f->d : (const uint8_t *)"", f->len);
	qfree(f->d); qfree(f->fv); qfree(f->rec); qfree(f); qf[n] = 0;
}
static void files_close_all(void) { for (int i = 1; i < 256; i++) if (qf[i]) f_close(i); }
static int file_free(void) { for (int i = 1; i < 256; i++) if (!qf[i]) return i; qerr(E_TOOMANY); return 0; }
static void qs_to_name(const QS *s, char *o) {
	int32_t n = s->len; while (n && s->d[n - 1] == ' ') n--;
	int32_t i = 0; while (i < n && s->d[i] == ' ') i++;
	if (n - i < 1 || n - i > 98) qerr(E_BADNAME);
	int k = 0; for (; i < n; i++) o[k++] = s->d[i]; o[k] = 0;
}
static void file_open(QS *name, int mode, int n, int32_t reclen) {
	if (n < 1 || n > 255) qerr(E_BADFILENUM);
	if (qf[n]) qerr(E_OPEN);
	char nm[100]; qs_to_name(name, nm);
	struct QF *f = qalloc(sizeof(struct QF));
	mcpy(f->name, nm, sizeof nm); f->mode = mode; f->reclen = reclen > 0 ? reclen : 128; f->width = 0;
	if (mode != M_OUTPUT) {
		uint8_t *d = 0; uint64_t len = 0;
		if (H->load && H->load(nm, &d, &len)) {
			f_grow(f, len + 1); if (len) mcpy(f->d, d, len); f->len = len;
			H->free(d, len ? (len + 4095) & ~4095ull : 4096);
		} else if (mode == M_INPUT) { qfree(f); qerr(E_NOTFOUND); }
		else f->dirty = 1;
	} else f->dirty = 1;
	if (mode == M_APPEND) f->pos = f->len;
	if (mode == M_RANDOM) f->rec = qalloc((uint64_t)f->reclen + 1);
	qf[n] = f;
}
/* PRINT # and WRITE # */
static void file_put(int n, const char *s, int len) {
	if (n < 0) return;                       /* LPRINT */
	struct QF *f = fget(n);
	if (f->mode != M_OUTPUT && f->mode != M_APPEND && f->mode != M_BINARY && f->mode != M_RANDOM) qerr(E_BADMODE);
	for (int i = 0; i < len; i++) {
		if (f->width > 0 && f->col >= f->width && s[i] != '\r' && s[i] != '\n') { f_write_at(f, f->pos, "\r\n", 2); f->pos += 2; f->col = 0; }
		f_write_at(f, f->pos, s + i, 1); f->pos++;
		if (s[i] == '\n' || s[i] == '\r') f->col = 0; else f->col++;
	}
}
static int file_col(int n) { if (n < 0) return 0; return fget(n)->col; }
static int file_width(int n) { if (n < 0) return 80; return fget(n)->width; }
static int file_eof(int n) {
	struct QF *f = fget(n);
	if (f->mode == M_RANDOM || f->mode == M_BINARY) return f->past_end;
	if (f->mode != M_INPUT) return 1;
	return f->pos >= f->len || f->d[f->pos] == 26;
}
static double file_lof(int n) { return (double)fget(n)->len; }
static double file_loc(int n) {
	struct QF *f = fget(n);
	if (f->mode == M_RANDOM) return (double)f->lastrec;
	if (f->mode == M_BINARY) return (double)f->pos;
	return (double)((f->pos + 127) / 128);
}
static double file_seek_pos(int n) { struct QF *f = fget(n); return f->mode == M_RANDOM ? (double)(f->pos / (uint64_t)f->reclen + 1) : (double)(f->pos + 1); }
static int file_attr(int n, int what) { struct QF *f = fget(n); return what == 1 ? f->mode : 0; }
static QS *file_read_chars(int n, int count) {
	struct QF *f = fget(n);
	if (f->pos + (uint64_t)count > f->len) qerr(E_PASTEND);
	QS *r = qs_new((const char *)f->d + f->pos, count); f->pos += (uint64_t)count; return r;
}
/* INPUT #: items split at commas and line ends; numbers also end at a space. LINE INPUT #: a whole line. */
static int f_getc(struct QF *f) { if (f->pos >= f->len || f->d[f->pos] == 26) return -1; return f->d[f->pos++]; }
static int f_peek(struct QF *f) { if (f->pos >= f->len || f->d[f->pos] == 26) return -1; return f->d[f->pos]; }
static QS *f_item(struct QF *f, int numeric) {
	int c;
	while ((c = f_peek(f)) == ' ' || c == '\t' || (numeric && (c == '\r' || c == '\n'))) f->pos++;
	if (!numeric) while ((c = f_peek(f)) == '\r' || c == '\n') f->pos++;
	if (f_peek(f) < 0) qerr(E_PASTEND);
	char buf[4096]; int n = 0;
	if (!numeric && f_peek(f) == '"') {
		f->pos++;
		while ((c = f_getc(f)) >= 0 && c != '"') if (n < 4095) buf[n++] = (char)c;
		while ((c = f_peek(f)) == ' ') f->pos++;
		if (c == ',') f->pos++;
		else if (c == '\r') { f->pos++; if (f_peek(f) == '\n') f->pos++; }
		else if (c == '\n') f->pos++;
		return qs_new(buf, n);
	}
	while ((c = f_peek(f)) >= 0 && c != ',' && c != '\r' && c != '\n' && !(numeric && (c == ' ' || c == '\t'))) { if (n < 4095) buf[n++] = (char)c; f->pos++; }
	if (!numeric) while (n && buf[n - 1] == ' ') n--;
	while ((c = f_peek(f)) == ' ' || c == '\t') f->pos++;
	if (c == ',') f->pos++;
	else if (c == '\r') { f->pos++; if (f_peek(f) == '\n') f->pos++; }
	else if (c == '\n') f->pos++;
	return qs_new(buf, n);
}
static void file_input_items(int n, int line) {
	struct QF *f = fget(n);
	if (f->mode != M_INPUT) qerr(E_BADMODE);
	if (line) {
		LV l; parse_lv(&l);
		if (f_peek(f) < 0) qerr(E_PASTEND);
		char *buf = qalloc(32768); int k = 0, c;
		while ((c = f_getc(f)) >= 0 && c != '\r' && c != '\n') if (k < 32767) buf[k++] = (char)c;
		if (c == '\r' && f_peek(f) == '\n') f->pos++;
		V v = vstr(qs_new(buf, k)); qfree(buf); lv_set(&l, &v); return;
	}
	do {
		LV l; parse_lv(&l);
		int numeric = l.t != T_STR && l.t != T_FIX;
		QS *s = f_item(f, numeric);
		V v;
		if (numeric) { double x = parse_num(s->d, s->len, 0, 0); qfree(s); v = vnum(x, T_DBL); }
		else v = vstr(s);
		lv_set(&l, &v);
	} while (accept(','));
}

/* GET / PUT on a file */
static uint64_t rec_pos(struct QF *f, int has, double rec) {
	if (f->mode == M_RANDOM) {
		if (has) { if (rec < 1 || rec > 2147483647.0) qerr(E_BADRECNUM); f->lastrec = (int64_t)rec; }
		else f->lastrec = (int64_t)(f->pos / (uint64_t)f->reclen) + 1;
		return (uint64_t)(f->lastrec - 1) * (uint64_t)f->reclen;
	}
	if (has) { if (rec < 1) qerr(E_BADRECNUM); return (uint64_t)rec - 1; }
	return f->pos;
}
static void lv_bytes(const LV *l, uint8_t **p, int32_t *n, uint8_t *tmp) {
	if (l->t == T_REC || l->t == T_FIX) { *p = l->b; *n = type_size(l->t, l->rt, l->fix); return; }
	if (l->t == T_STR) { *p = (uint8_t *)(*l->s)->d; *n = (*l->s)->len; return; }
	double v = l->n ? *l->n : bin_get(l->b, l->t); bin_put(tmp, l->t, v); *p = tmp; *n = type_size(l->t, 0, 0);
}
static void file_getput(int put) {
	accept('#'); int n = eval_int(); struct QF *f = fget(n);
	if (f->mode != M_RANDOM && f->mode != M_BINARY) qerr(E_BADMODE);
	int has = 0; double rec = 0; int hasvar = 0; LV l;
	if (accept(',')) {
		if (TK != ',') { rec = eval_num(); has = 1; }
		if (accept(',')) { parse_lv(&l); hasvar = 1; }
	}
	uint64_t at = rec_pos(f, has, rec);
	if (!hasvar) {                           /* the FIELD buffer */
		if (f->mode != M_RANDOM) qerr(E_BADMODE);
		if (put) {
			for (int i = 0; i < f->nfv; i++) {
				struct FieldVar *v = &f->fv[i]; QS *s = *v->lv.s; int32_t k = s->len < v->width ? s->len : v->width;
				mcpy(f->rec + v->off, s->d, (uint64_t)k); mset(f->rec + v->off + k, ' ', (uint64_t)(v->width - k));
			}
			f_write_at(f, at, f->rec, (uint64_t)f->reclen);
		} else {
			f->past_end = at >= f->len;
			mset(f->rec, 0, (uint64_t)f->reclen);
			if (at < f->len) mcpy(f->rec, f->d + at, at + (uint64_t)f->reclen <= f->len ? (uint64_t)f->reclen : f->len - at);
			for (int i = 0; i < f->nfv; i++) { struct FieldVar *v = &f->fv[i]; V s = vstr(qs_new((const char *)f->rec + v->off, v->width)); qfree(*v->lv.s); *v->lv.s = s.s; }
		}
		f->pos = at + (uint64_t)f->reclen;
		return;
	}
	uint8_t tmp[8], *p; int32_t len;
	if (put) {
		if (l.t == T_STR && f->mode == M_RANDOM) {      /* a variable-length string: its length first, then it */
			lv_bytes(&l, &p, &len, tmp);
			uint8_t *b = qalloc((uint64_t)f->reclen + 1); int16_t ln = (int16_t)len; mcpy(b, &ln, 2);
			mcpy(b + 2, p, (uint64_t)(len < f->reclen - 2 ? len : f->reclen - 2));
			f_write_at(f, at, b, (uint64_t)f->reclen); qfree(b); f->pos = at + (uint64_t)f->reclen; return;
		}
		lv_bytes(&l, &p, &len, tmp);
		if (f->mode == M_RANDOM && len > f->reclen) qerr(E_BADRECNUM);
		f_write_at(f, at, p, (uint64_t)len);
		f->pos = at + (uint64_t)(f->mode == M_RANDOM ? f->reclen : len);
	} else {
		if (l.t == T_STR) {
			int32_t want;
			if (f->mode == M_RANDOM) { int16_t ln = 0; if (at + 2 <= f->len) mcpy(&ln, f->d + at, 2); want = ln; at += 2; }
			else want = (*l.s)->len;
			if (want < 0) want = 0;
			QS *s = qs_new(0, want); mset(s->d, 0, (uint64_t)want);
			if (at < f->len) mcpy(s->d, f->d + at, at + (uint64_t)want <= f->len ? (uint64_t)want : f->len - at);
			f->past_end = at + (uint64_t)want > f->len;
			qfree(*l.s); *l.s = s;
			f->pos = f->mode == M_RANDOM ? at - 2 + (uint64_t)f->reclen : at + (uint64_t)want;
			return;
		}
		len = is_num(l.t) ? type_size(l.t, 0, 0) : type_size(l.t, l.rt, l.fix);
		uint8_t *b = qalloc((uint64_t)len + 8); mset(b, 0, (uint64_t)len);
		if (at < f->len) mcpy(b, f->d + at, at + (uint64_t)len <= f->len ? (uint64_t)len : f->len - at);
		f->past_end = at + (uint64_t)len > f->len;
		if (is_num(l.t)) { double v = bin_get(b, l.t); if (l.n) *l.n = v; else bin_put(l.b, l.t, v); }
		else mcpy(l.b, b, (uint64_t)len);
		qfree(b);
		f->pos = at + (uint64_t)(f->mode == M_RANDOM ? f->reclen : len);
	}
}
static void stmt_field(void) {
	accept('#'); int n = eval_int(); struct QF *f = fget(n);
	if (f->mode != M_RANDOM) qerr(E_BADMODE);
	int32_t off = 0;
	while (accept(',')) {
		int32_t w = eval_lng(); expect(K_AS);
		LV l; parse_lv(&l); if (l.t != T_STR) qerr(E_TYPE);
		if (off + w > f->reclen) qerr(E_BADRECNUM);
		if (f->nfv % 16 == 0) { struct FieldVar *v = qalloc(sizeof(struct FieldVar) * (uint64_t)(f->nfv + 16)); if (f->fv) { mcpy(v, f->fv, sizeof(struct FieldVar) * (uint64_t)f->nfv); qfree(f->fv); } f->fv = v; }
		f->fv[f->nfv].lv = l; f->fv[f->nfv].off = off; f->fv[f->nfv].width = w; f->nfv++;
		QS *s = qs_new(0, w); mset(s->d, ' ', (uint64_t)w); qfree(*l.s); *l.s = s;
		off += w;
	}
}
struct FilesCtx { int col; };
static void files_one(void *ctx, const char *name, uint64_t bytes) {
	(void)bytes; struct FilesCtx *c = ctx; int n = slen(name);
	if (c->col + 18 > S.cols) { pr_nl(); c->col = 0; }
	pr_out(name, n); pr_spaces(18 - n); c->col += 18;
}
static int stmt_file(int k) {
	switch (k) {
	case K_OPEN: {
		V a = eval();
		if (TK == ',') {                    /* OPEN "O", #1, "name" [, reclen] */
			QS *m = need_str(&a); int mode = m->len ? up(m->d[0]) : 'R'; qfree(m);
			pc++; accept('#'); int n = eval_int(); expect(','); QS *name = eval_str(); int32_t rl = 0;
			if (accept(',')) rl = eval_lng();
			int md = mode == 'I' ? M_INPUT : mode == 'O' ? M_OUTPUT : mode == 'A' ? M_APPEND : mode == 'B' ? M_BINARY : M_RANDOM;
			file_open(name, md, n, rl); qfree(name); return 1;
		}
		QS *name = need_str(&a); int mode = M_RANDOM;
		if (accept(K_FOR)) {
			if (accept(K_INPUT)) mode = M_INPUT; else if (accept(K_OUTPUT)) mode = M_OUTPUT; else if (accept(K_APPEND)) mode = M_APPEND;
			else if (accept(K_RANDOM)) mode = M_RANDOM; else if (accept(K_BINARY)) mode = M_BINARY; else { qfree(name); qerr(E_SYNTAX); }
		}
		if (accept(K_ACCESS)) { while (TK == K_READ || TK == K_WRITE) pc++; }
		while (TK == K_SHARED || TK == K_LOCK || TK == K_READ || TK == K_WRITE) pc++;
		expect(K_AS); accept('#'); int n = eval_int(); int32_t rl = 0;
		if (accept(K_LEN)) { expect('='); rl = eval_lng(); }
		file_open(name, mode, n, rl); qfree(name); return 1; }
	case K_CLOSE: case K_RESET:
		if (k == K_RESET || at_end()) { files_close_all(); return 1; }
		do { accept('#'); f_close(eval_int()); } while (accept(','));
		return 1;
	case K_GET: case K_PUT:
		if (TK != '#' && TK != TK_NUM && TK != TK_ID) return 0;
		if (TK == TK_ID && T[pc + 1].k != ',' && !at_end()) return 0;
		file_getput(k == K_PUT); return 1;
	case K_SEEK: { accept('#'); struct QF *f = fget(eval_int()); expect(','); double p = eval_num(); if (p < 1) qerr(E_BADRECNUM);
		f->pos = f->mode == M_RANDOM ? (uint64_t)(p - 1) * (uint64_t)f->reclen : (uint64_t)p - 1; return 1; }
	case K_FIELD: stmt_field(); return 1;
	case K_KILL: { QS *s = eval_str(); char nm[100]; qs_to_name(s, nm); qfree(s); if (!H->kill || !H->kill(nm)) qerr(E_NOTFOUND); return 1; }
	case K_NAME: { QS *a = eval_str(); expect(K_AS); QS *b = eval_str(); char x[100], y[100]; qs_to_name(a, x); qs_to_name(b, y); qfree(a); qfree(b);
		if (!H->rename || !H->rename(x, y)) qerr(E_NOTFOUND); return 1; }
	case K_MKDIR: case K_RMDIR: case K_CHDIR: { QS *s = eval_str(); qfree(s); return 1; }
	case K_FILES: {
		char pat[100] = "*"; if (!at_end()) { QS *s = eval_str(); if (s->len) qs_to_name(s, pat); qfree(s); }
		struct FilesCtx c = {0};
		if (S.cx) pr_nl();
		if (H->files) H->files(pat, files_one, &c);
		pr_nl(); return 1; }
	case K_LOCK: case K_UNLOCK: to_stmt_end(); return 1;
	case K_WIDTH:
		if (TK == '#') { pc++; struct QF *f = fget(eval_int()); expect(','); f->width = eval_int(); return 1; }
		if (TK == TK_STR) { to_stmt_end(); return 1; }
		return 0;
	case K_BLOAD: case K_BSAVE: to_stmt_end(); return 1;
	}
	return 0;
}
