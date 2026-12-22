/* Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
 * Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
 * Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
 * Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE. */
/* QBASIC: the built-in functions. */

/* From the other parts */
static int file_eof(int n); static double file_lof(int n); static double file_loc(int n); static double file_seek_pos(int n);
static int file_free(void); static QS *file_read_chars(int n, int count); static int file_attr(int n, int what);
static QS *key_inkey(void); static QS *key_chars(int count);
static int gfx_point(double x, double y); static double gfx_point_info(int what); static double gfx_pmap(double v, int what);
static int scr_char_at(int row, int col, int color);
static int snd_left(void); static int gfx_inp(int32_t port);

/* QBasic's own generator: 24 bits, x = x * 0xFD43FD + 0xC39EC3. */
static uint32_t rnd_seed = 0x50000; static double rnd_last;
static double rnd_next(double arg, int has) {
	if (has && arg == 0) return rnd_last;
	if (has && arg < 0) { float f = (float)arg; uint32_t u; mcpy(&u, &f, 4); rnd_seed = (u + (u >> 24)) & 0xFFFFFF; }
	rnd_seed = (rnd_seed * 0xFD43FDu + 0xC39EC3u) & 0xFFFFFF;
	rnd_last = (double)rnd_seed / 16777216.0;
	return rnd_last;
}
/* TIMER: seconds since midnight, from the clock once and the millisecond counter after (smooth, as QBasic's). */
static double timer_base; static uint64_t timer_base_ms; static int timer_set;
static double timer_now(void) {
	if (!timer_set) { int y, mo, d, h, mi, s; H->clock(&y, &mo, &d, &h, &mi, &s); timer_base = h * 3600.0 + mi * 60 + s; timer_base_ms = H->ms(); timer_set = 1; }
	double t = timer_base + (double)(H->ms() - timer_base_ms) / 1000.0;
	while (t >= 86400) t -= 86400;
	return t;
}
static int err_num, err_line_num; static int32_t err_label_line;

static int is_builtin(int k) {
	switch (k) {
	case K_ABS: case K_ASC: case K_ATN: case K_CDBL: case K_CHRS: case K_CINT: case K_CLNG: case K_COS: case K_CSNG:
	case K_CSRLIN: case K_CVD: case K_CVI: case K_CVL: case K_CVS: case K_CVSMBF: case K_CVDMBF: case K_DATES:
	case K_ENVIRONS: case K_EOF: case K_ERL: case K_ERR: case K_EXP: case K_FIX: case K_FRE: case K_FREEFILE:
	case K_HEXS: case K_INKEYS: case K_INP: case K_INPUTS: case K_INSTR: case K_INT: case K_LBOUND: case K_LCASES:
	case K_LEFTS: case K_LEN: case K_LOC: case K_LOF: case K_LOG: case K_LPOS: case K_LTRIMS: case K_MIDS: case K_MKDS:
	case K_MKIS: case K_MKLS: case K_MKSS: case K_MKSMBFS: case K_MKDMBFS: case K_OCTS: case K_PEEK: case K_PEN:
	case K_PLAY: case K_POINT: case K_PMAP: case K_POS: case K_RIGHTS: case K_RND: case K_RTRIMS: case K_SADD:
	case K_SCREEN: case K_SEEK: case K_SETMEM: case K_SGN: case K_SIN: case K_SPACES: case K_SQR: case K_STICK:
	case K_STRS: case K_STRIG: case K_STRINGS: case K_TAN: case K_TIMES: case K_TIMER: case K_UBOUND: case K_UCASES:
	case K_VAL: case K_VARPTR: case K_VARPTRS: case K_VARSEG: case K_COMMAND: case K_ERDEV: case K_ERDEVS:
	case K_FILEATTR: case K_IOCTLS:
		return 1;
	}
	return 0;
}
static QS *num_to_str(double n, int t) {       /* STR$: a space before positive numbers */
	char b[40]; b[0] = ' '; int k = fmt_num(b + (n >= 0), n, t);
	return qs_new(b, k + (n >= 0));
}
static QS *radix(uint32_t u, int base) {
	char b[40]; int n = 0; do { b[n++] = "0123456789ABCDEF"[u % (uint32_t)base]; u /= (uint32_t)base; } while (u);
	QS *r = qs_new(0, n); for (int i = 0; i < n; i++) r->d[i] = b[n - 1 - i]; return r;
}
/* Microsoft Binary Format, for CVSMBF and friends: exponent byte first, bias 129. */
static double mbf_to(const uint8_t *b, int bytes) {
	int e = b[bytes - 1]; if (!e) return 0;
	int neg = b[bytes - 2] & 0x80;
	uint64_t m = 0; for (int i = bytes - 2; i >= 0; i--) m = m << 8 | (i == bytes - 2 ? (b[i] | 0x80) : b[i]);
	LD v = (LD)m / p10(0);
	v = (LD)m; int bits = (bytes - 1) * 8;
	v = v * x_exp2((LD)(e - 128 - bits));
	return (double)(neg ? -v : v);
}
static QS *mbf_from(double d, int bytes) {
	QS *r = qs_new(0, bytes); mset(r->d, 0, (uint64_t)bytes);
	if (d == 0) return r;
	int neg = d < 0; LD v = neg ? -(LD)d : d;
	int e = (int)(x_log2(v)); while (x_exp2((LD)e) > v) e--; while (x_exp2((LD)(e + 1)) <= v) e++;
	int bits = (bytes - 1) * 8;
	LD m = v / x_exp2((LD)(e + 1 - bits)); LD rr; __asm__("frndint" : "=t"(rr) : "0"(m));
	uint64_t u = (uint64_t)rr; if (u >> bits) { u >>= 1; e++; }
	for (int i = 0; i < bytes - 1; i++) r->d[i] = (char)(u >> (8 * i));
	r->d[bytes - 2] = (char)((r->d[bytes - 2] & 0x7F) | (neg ? 0x80 : 0));
	r->d[bytes - 1] = (char)(e + 129);
	return r;
}
static QS *qs_bytes(const void *p, int n) { return qs_new((const char *)p, n); }

static V builtin(int k) {
	pc++;
	V r;
	switch (k) {
	/* no arguments */
	case K_CSRLIN: return vnum(S.cy + 1, T_INT);
	case K_DATES: { int y, mo, d, h, mi, s; H->clock(&y, &mo, &d, &h, &mi, &s); char b[11]; b[0] = (char)('0' + mo / 10); b[1] = (char)('0' + mo % 10); b[2] = '-'; b[3] = (char)('0' + d / 10); b[4] = (char)('0' + d % 10); b[5] = '-'; b[6] = (char)('0' + y / 1000); b[7] = (char)('0' + y / 100 % 10); b[8] = (char)('0' + y / 10 % 10); b[9] = (char)('0' + y % 10); return vstr(qs_new(b, 10)); }
	case K_TIMES: { int y, mo, d, h, mi, s; H->clock(&y, &mo, &d, &h, &mi, &s); char b[8]; b[0] = (char)('0' + h / 10); b[1] = (char)('0' + h % 10); b[2] = ':'; b[3] = (char)('0' + mi / 10); b[4] = (char)('0' + mi % 10); b[5] = ':'; b[6] = (char)('0' + s / 10); b[7] = (char)('0' + s % 10); return vstr(qs_new(b, 8)); }
	case K_TIMER: return vnum(to_sng(timer_now()), T_SNG);
	case K_INKEYS: return vstr(key_inkey());
	case K_ERL: return vnum(err_label_line, T_LNG);
	case K_ERR: return vnum(err_num, T_INT);
	case K_FREEFILE: return vnum(file_free(), T_INT);
	case K_COMMAND: return vstr(qs_new("", 0));
	case K_ERDEV: return vnum(0, T_INT);
	case K_ERDEVS: return vstr(qs_new("", 0));
	case K_RND: {
		double a = 1; int has = 0;
		if (accept('(')) { a = eval_num(); has = 1; expect(')'); }
		return vnum(to_sng(rnd_next(a, has)), T_SNG); }
	case K_LEN: {
		expect('(');
		/* a variable: its size in bytes (records, fixed strings, numbers) */
		if (TK == TK_ID && !mas_here() && !isconst[T[pc].v] && !(procof[T[pc].v] >= 0 && procs[procof[T[pc].v]].isfunc)) {
			int32_t save = pc; LV l; parse_lv(&l);
			if (TK == ')') {
				pc++;
				if (l.t == T_STR) return vnum((*l.s)->len, T_LNG);
				return vnum(type_size(l.t, l.rt, l.fix), T_LNG);
			}
			pc = save;
		}
		QS *s = eval_str(); expect(')'); r = vnum(s->len, T_LNG); qfree(s); return r; }
	case K_LBOUND: case K_UBOUND: {
		expect('('); if (TK != TK_ID) qerr(E_SYNTAX);
		Arr *a = arr_find(T[pc].v); pc++;
		if (accept('(')) expect(')');
		int d = 1; if (accept(',')) d = eval_int();
		expect(')');
		if (!a || !a->cnt) qerr(E_SUBSCRIPT);
		if (d < 1 || d > a->nd) qerr(E_SUBSCRIPT);
		return vnum(k == K_LBOUND ? a->lb[d - 1] : a->ub[d - 1], T_INT); }
	case K_VARPTR: case K_VARSEG: case K_SADD: { expect('('); LV l; parse_lv(&l); expect(')'); return vnum(0, T_INT); }
	case K_VARPTRS: { expect('('); LV l; parse_lv(&l); expect(')'); return vstr(qs_new("", 0)); }
	case K_INSTR: {
		expect('(');
		V a = eval(); int32_t start = 1; QS *h, *n;
		if (a.t != T_STR) { start = (int32_t)fit(a.n, T_LNG); if (start < 1) qerr(E_ILLEGAL); expect(','); h = eval_str(); }
		else h = a.s;
		expect(','); n = eval_str(); expect(')');
		int32_t pos = 0;
		if (start <= h->len + (n->len == 0)) {
			if (n->len == 0) pos = start <= h->len ? start : 0;
			else for (int32_t i = start - 1; i + n->len <= h->len; i++) {
				int32_t j = 0; while (j < n->len && h->d[i + j] == n->d[j]) j++;
				if (j == n->len) { pos = i + 1; break; }
			}
		}
		qfree(h); qfree(n); return vnum(pos, pos > 32767 ? T_LNG : T_INT); }
	case K_MIDS: {
		expect('('); QS *s = eval_str(); expect(','); int32_t st = eval_lng(), len = 0x7fffffff;
		if (accept(',')) len = eval_lng();
		expect(')');
		if (st < 1 || len < 0) { qfree(s); qerr(E_ILLEGAL); }
		QS *o;
		if (st > s->len) o = qs_new("", 0);
		else { if (len > s->len - st + 1) len = s->len - st + 1; o = qs_new(s->d + st - 1, len); }
		qfree(s); return vstr(o); }
	case K_STRINGS: {
		expect('('); int32_t n = eval_lng(); expect(','); V c = eval(); expect(')');
		int ch = c.t == T_STR ? (c.s->len ? (uint8_t)c.s->d[0] : -1) : (int)fit(c.n, T_INT);
		vfree(&c);
		if (n < 0 || ch < 0 || ch > 255) qerr(E_ILLEGAL);
		QS *o = qs_new(0, n); mset(o->d, ch, (uint64_t)n); return vstr(o); }
	case K_INPUTS: {
		expect('('); int32_t n = eval_lng(); int f = 0;
		if (accept(',')) { accept('#'); f = eval_int(); }
		expect(')');
		if (n < 1) qerr(E_ILLEGAL);
		return vstr(f ? file_read_chars(f, n) : key_chars(n)); }
	case K_SCREEN: {
		expect('('); int row = eval_int(); expect(','); int col = eval_int(); int c = 0;
		if (accept(',')) c = eval_int();
		expect(')'); return vnum(scr_char_at(row, col, c), T_INT); }
	case K_POINT: {
		expect('('); double x = eval_num();
		if (accept(',')) { double y = eval_num(); expect(')'); return vnum(gfx_point(x, y), T_INT); }
		expect(')'); return vnum(gfx_point_info((int)x), T_SNG); }
	case K_PMAP: { expect('('); double v = eval_num(); expect(','); int w = eval_int(); expect(')'); return vnum(to_sng(gfx_pmap(v, w)), T_SNG); }
	case K_FILEATTR: { expect('('); int n = eval_int(); expect(','); int w = eval_int(); expect(')'); return vnum(file_attr(n, w), T_LNG); }
	case K_IOCTLS: { expect('('); accept('#'); eval_int(); expect(')'); return vstr(qs_new("", 0)); }
	}
	/* one argument */
	expect('(');
	if (k == K_EOF || k == K_LOC || k == K_LOF || k == K_SEEK) accept('#');
	V a = eval();
	if (k == K_LEFTS || k == K_RIGHTS) {
		expect(','); int32_t n = eval_lng(); expect(')');
		QS *s = need_str(&a); if (n < 0) { qfree(s); qerr(E_ILLEGAL); }
		if (n > s->len) n = s->len;
		QS *o = qs_new(k == K_LEFTS ? s->d : s->d + s->len - n, n); qfree(s); return vstr(o);
	}
	if (k == K_PEN || k == K_STICK || k == K_STRIG || k == K_INP || k == K_PEEK || k == K_LPOS || k == K_FRE || k == K_SETMEM) {
		expect(')'); vfree(&a);
		if (k == K_FRE) return vnum(k == K_FRE ? 524288 : 0, T_LNG);
		if (k == K_PEEK) return vnum(0, T_INT);
		if (k == K_INP) return vnum(gfx_inp((int32_t)a.n), T_INT);
		return vnum(0, T_INT);
	}
	expect(')');
	if (k == K_ENVIRONS) { vfree(&a); return vstr(qs_new("", 0)); }
	if (k == K_PLAY) { vfree(&a); return vnum(snd_left(), T_INT); }
	if (k == K_POS) { vfree(&a); return vnum(S.cx + 1, T_INT); }
	/* string argument */
	if (k == K_ASC || k == K_VAL || k == K_LCASES || k == K_UCASES || k == K_LTRIMS || k == K_RTRIMS ||
	    k == K_CVI || k == K_CVL || k == K_CVS || k == K_CVD || k == K_CVSMBF || k == K_CVDMBF) {
		QS *s = need_str(&a);
		switch (k) {
		case K_ASC: { if (!s->len) { qfree(s); qerr(E_ILLEGAL); } int c = (uint8_t)s->d[0]; qfree(s); return vnum(c, T_INT); }
		case K_VAL: { int ty; double v = parse_num(s->d, s->len, 0, &ty); qfree(s); return vnum(v, T_DBL); }
		case K_LCASES: case K_UCASES:
			for (int32_t i = 0; i < s->len; i++) { char c = s->d[i]; if (k == K_UCASES && c >= 'a' && c <= 'z') s->d[i] = (char)(c - 32); if (k == K_LCASES && c >= 'A' && c <= 'Z') s->d[i] = (char)(c + 32); }
			return vstr(s);
		case K_LTRIMS: { int32_t i = 0; while (i < s->len && s->d[i] == ' ') i++; QS *o = qs_new(s->d + i, s->len - i); qfree(s); return vstr(o); }
		case K_RTRIMS: { int32_t n = s->len; while (n > 0 && s->d[n - 1] == ' ') n--; QS *o = qs_new(s->d, n); qfree(s); return vstr(o); }
		case K_CVI: { if (s->len < 2) { qfree(s); qerr(E_ILLEGAL); } double v = bin_get((uint8_t *)s->d, T_INT); qfree(s); return vnum(v, T_INT); }
		case K_CVL: { if (s->len < 4) { qfree(s); qerr(E_ILLEGAL); } double v = bin_get((uint8_t *)s->d, T_LNG); qfree(s); return vnum(v, T_LNG); }
		case K_CVS: { if (s->len < 4) { qfree(s); qerr(E_ILLEGAL); } double v = bin_get((uint8_t *)s->d, T_SNG); qfree(s); return vnum(v, T_SNG); }
		case K_CVD: { if (s->len < 8) { qfree(s); qerr(E_ILLEGAL); } double v = bin_get((uint8_t *)s->d, T_DBL); qfree(s); return vnum(v, T_DBL); }
		case K_CVSMBF: { if (s->len < 4) { qfree(s); qerr(E_ILLEGAL); } double v = mbf_to((uint8_t *)s->d, 4); qfree(s); return vnum(to_sng(v), T_SNG); }
		case K_CVDMBF: { if (s->len < 8) { qfree(s); qerr(E_ILLEGAL); } double v = mbf_to((uint8_t *)s->d, 8); qfree(s); return vnum(v, T_DBL); }
		}
	}
	/* numeric argument */
	double x = need_num(&a); int t = a.t;
	switch (k) {
	case K_ABS: return vnum(fit(x < 0 ? -x : x, t), t);
	case K_SGN: return vnum(x > 0 ? 1 : x < 0 ? -1 : 0, T_INT);
	case K_INT: return vnum(f_floor(x), t);
	case K_FIX: return vnum(f_trunc(x), t);
	case K_CINT: return vnum(fit(x, T_INT), T_INT);
	case K_CLNG: return vnum(fit(x, T_LNG), T_LNG);
	case K_CSNG: return vnum(fit(x, T_SNG), T_SNG);
	case K_CDBL: return vnum(x, T_DBL);
	case K_SQR: if (x < 0) qerr(E_ILLEGAL); return vnum(t == T_DBL ? f_sqrt(x) : to_sng(f_sqrt(x)), t == T_DBL ? T_DBL : T_SNG);
	case K_SIN: case K_COS: case K_TAN: case K_ATN: case K_EXP: case K_LOG: {
		LD v = x, rr = 0;
		if (k == K_SIN) rr = x_sin(reduce(v));
		else if (k == K_COS) rr = x_cos(reduce(v));
		else if (k == K_TAN) { LD c = x_cos(reduce(v)); if (c == 0) qerr(E_OVERFLOW); rr = x_sin(reduce(v)) / c; }
		else if (k == K_ATN) rr = x_atan2(v, 1);
		else if (k == K_EXP) { if (x > 709.78) qerr(E_OVERFLOW); rr = x_exp(v); }
		else { if (x <= 0) qerr(E_ILLEGAL); rr = x_log(v); }
		int rt = t == T_DBL ? T_DBL : T_SNG;
		return vnum(fit((double)rr, rt), rt); }
	case K_CHRS: { int32_t c = (int32_t)fit(x, T_INT); if (c < 0 || c > 255) qerr(E_ILLEGAL); char ch = (char)c; return vstr(qs_new(&ch, 1)); }
	case K_SPACES: { int32_t n = (int32_t)fit(x, T_LNG); if (n < 0) qerr(E_ILLEGAL); QS *o = qs_new(0, n); mset(o->d, ' ', (uint64_t)n); return vstr(o); }
	case K_STRS: return vstr(num_to_str(x, t));
	case K_HEXS: case K_OCTS: { int32_t v = (int32_t)fit(x, T_LNG); uint32_t u = t <= T_INT ? (uint16_t)v : (uint32_t)v; return vstr(radix(u, k == K_HEXS ? 16 : 8)); }
	case K_MKIS: { int16_t v = (int16_t)fit(x, T_INT); return vstr(qs_bytes(&v, 2)); }
	case K_MKLS: { int32_t v = (int32_t)fit(x, T_LNG); return vstr(qs_bytes(&v, 4)); }
	case K_MKSS: { float v = (float)x; return vstr(qs_bytes(&v, 4)); }
	case K_MKDS: return vstr(qs_bytes(&x, 8));
	case K_MKSMBFS: return vstr(mbf_from(x, 4));
	case K_MKDMBFS: return vstr(mbf_from(x, 8));
	case K_EOF: return vnum(file_eof((int)x) ? -1 : 0, T_INT);
	case K_LOF: return vnum(file_lof((int)x), T_LNG);
	case K_LOC: return vnum(file_loc((int)x), T_LNG);
	case K_SEEK: return vnum(file_seek_pos((int)x), T_LNG);
	}
	qerr(E_SYNTAX); return vnum(0, T_INT);
}
