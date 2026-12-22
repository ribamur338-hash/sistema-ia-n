/* Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
 * Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
 * Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
 * Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE. */
/* QBASIC: what other languages have and QBasic did not (2026-12-20, user: "cualquier otra funcion de otros lenguajes
 * que veas util"). None of these names is reserved: a program that has a variable, array, SUB or FUNCTION of its own
 * with one of them keeps it, so QBasic's own programs run as before (mas_names).
 * Nothing here has a size of its own: lists and dictionaries grow with the memory there is. */

/* name, kind: N number, S text (written with $), B both ways, C without brackets, O statement or operator */
#define MAS \
 M(MIN,'N') M(MAX,'N') M(ROUND,'N') M(CEIL,'N') M(FLOOR,'N') M(CLAMP,'N') M(ATAN2,'N') M(ASIN,'N') M(ACOS,'N') \
 M(LOG10,'N') M(LOG2,'N') M(HYPOT,'N') M(DEG,'N') M(RAD,'N') M(GCD,'N') M(LCM,'N') M(RANDINT,'N') \
 M(SUM,'N') M(AVG,'N') M(INDEXOF,'N') M(COUNT,'N') M(INSTRREV,'N') M(STARTSWITH,'N') M(ENDSWITH,'N') M(ISNUMERIC,'N') \
 M(SPLIT,'N') M(READLINES,'N') M(FILEEXISTS,'N') M(DICHAS,'N') M(DICCOUNT,'N') M(DICKEYS,'N') \
 M(IIF,'B') M(DICGET,'B') \
 M(TRIM,'S') M(REPLACE,'S') M(JOIN,'S') M(REVERSE,'S') M(REPEAT,'S') M(LPAD,'S') M(RPAD,'S') M(CSTR,'S') M(FORMAT,'S') \
 M(BIN,'S') M(READFILE,'S') M(DATEISO,'D') \
 M(PI,'C') M(TRUE,'C') M(FALSE,'C') M(MILLIS,'C') \
 M(SORT,'O') M(SHUFFLE,'O') M(WRITEFILE,'O') M(DICSET,'O') M(DICDEL,'O') M(CONTINUE,'O') M(EACH,'O') M(IN,'O') \
 M(ANDALSO,'O') M(ORELSE,'O')
enum { X_NONE,
#define M(a, k) X_##a,
	MAS
#undef M
	X_LAST };
static const struct { const char *s; char k; } MASN[] = { {"", 0},
#define M(a, k) {#a, k},
	MAS
#undef M
};

/* Which names of the program are ours: xof, by the name's id without its letter. */
__attribute__((noinline)) static void mas_names(void) {
	xof = qalloc((uint64_t)nnames + 1); mas_any = 0;
	for (int x = 1; x < X_LAST; x++) { int32_t b = name_find(MASN[x].s, 0); if (b >= 0) { xof[b] = (uint8_t)x; mas_any = 1; } }
	if (!mas_any) return;
	for (int32_t i = 0; i < nt; i++) {
		if (T[i].k == K_AS && i && T[i - 1].k == TK_ID) xof[T[i - 1].b] = 0;
		if (!stmt_start_at(i)) continue;
		int k = T[i].k; int32_t j = i;
		if (k == K_LET) { j++; k = T[j].k; }
		if (k == TK_ID) {                       /* name = , name( ) = , name += : its own variable */
			int32_t b = T[j].b; j++;
			if (T[j].k == '(') { int d = 0; for (; T[j].k != TK_EOL; j++) { if (T[j].k == '(') d++; else if (T[j].k == ')' && !--d) { j++; break; } } }
			if (T[j].k == '=' || (T[j + 1].k == '=' && op_eq(T[j].k))) xof[b] = 0;
			continue;
		}
		if (k == K_FOR) { if (T[j + 1].k == TK_ID && T[j + 2].k == '=') xof[T[j + 1].b] = 0; else if (T[j + 1].k == TK_ID && T[j + 2].k == TK_ID) xof[T[j + 2].b] = 0; continue; }
		int all = k == K_SUB || k == K_FUNCTION || k == K_DECLARE || k == K_DEF;
		if (!all && k != K_DIM && k != K_REDIM && k != K_SHARED && k != K_COMMON && k != K_STATIC && k != K_CONST && k != K_READ && k != K_INPUT && k != K_SWAP && k != K_LINE) continue;
		if (k == K_LINE && T[j + 1].k != K_INPUT) continue;
		for (int d = 0; T[j].k != TK_EOL && (all || T[j].k != ':'); j++) {
			if (T[j].k == '(') d++; else if (T[j].k == ')') d--;
			else if (T[j].k == TK_ID && (k == K_CONST ? T[j + 1].k == '=' : all || !d)) xof[T[j].b] = 0;
		}
	}
}
static int mas_word(int x) { return mas_any && TK == TK_ID && xof[T[pc].b] == x; }
/* A name in an expression: 0 = not one of ours here. */
static int mas_value_at(const Tok *t) {
	int x = xof[t->b]; if (!x) return 0;
	int k = MASN[x].k, s = t->t == T_STR;
	if (k == 'C') return t->f || s ? 0 : x;
	if (k == 'D') return s ? x : 0;
	return t->f && (k == 'B' || (k == 'N' && !s) || (k == 'S' && s)) ? x : 0;
}

static int mas_andalso(void) { return mas_word(X_ANDALSO); }
static int mas_orelse(void) { return mas_word(X_ORELSE); }
static int mas_each(void) { return mas_word(X_EACH) && T[pc + 1].k == TK_ID; }
static int mas_in(void) { return mas_word(X_IN); }
static int mas_continue(int32_t i) { int k = T[i + 1].k; return mas_any && xof[T[i].b] == X_CONTINUE && (k == K_FOR || k == K_DO || k == K_WHILE); }
static int name_is(int32_t b, const char *s) { const char *a = names[b].s; while (*a && *a == *s) { a++; s++; } return *a == *s; }

/* ---- Arguments ---- */
static void qs_to_name(const QS *s, char *o);         /* qb_file.h */
static QS *as_text(V v) { if (v.t == T_STR) return v.s; char b[48]; int n = fmt_num(b, v.n, v.t); return qs_new(b, n); }   /* a number without its space */
static QS *eval_text(void) { return as_text(eval()); }
static int32_t arr_here(void) { return TK == TK_ID && T[pc + 1].k == '(' && T[pc + 2].k == ')' ? T[pc].v : -1; }   /* "name()" */
static Arr *arr_arg(void) {
	int32_t id = arr_here(); if (id < 0) qerr(E_SYNTAX);
	Arr *a = arr_find(id); if (!a || !a->cnt) qerr(E_SUBSCRIPT);
	pc += 3; return a;
}
static V arr_at(Arr *a, int64_t i) {
	if (is_num(a->t)) return vnum(a->n[i], a->t);
	if (a->t == T_STR) return vstr(qs_dup(a->s[i]));
	if (a->t == T_FIX) return vstr(qs_new((const char *)a->b + i * a->esz, a->fix));
	qerr(E_TYPE); return vnum(0, T_INT);
}
/* The text array of a SPLIT, READLINES or DICKEYS made again with n places, from 1 */
static Arr *arr_fill(int32_t id, int64_t n) {
	if (default_type(id) != T_STR) { Arr *o = arr_find(id); if (!o || o->t != T_STR) qerr(E_TYPE); }
	if (n > 50000000) qerr(E_MEMORY);
	Arr *o = arr_find(id); if (o) { if (o->t != T_STR) qerr(E_TYPE); o->dyn = 1; }
	int32_t lb[1] = {1}, ub[1] = {(int32_t)(n < 1 ? 1 : n)};
	Arr *a = arr_make(id, T_STR, 0, 0, 1, lb, ub); a->dyn = 1; return a;
}
static int32_t find_in(const QS *h, const QS *n, int32_t from) {
	for (int32_t i = from; i + n->len <= h->len; i++) { int32_t j = 0; while (j < n->len && h->d[i + j] == n->d[j]) j++; if (j == n->len) return i; }
	return -1;
}
static V truth(int c) { return vnum(c ? -1 : 0, T_INT); }
static V whole(double n, int t) {           /* a result at least as wide as t, wider if it needs it */
	if (t <= T_INT && n >= -32768 && n <= 32767) return vnum(n, T_INT);
	if (t <= T_LNG && n >= -2147483648.0 && n <= 2147483647.0) return vnum(n, T_LNG);
	return vnum(t == T_SNG ? fit(n, T_SNG) : n, t == T_SNG ? T_SNG : T_DBL);
}
static void skip_expr(void) {               /* past an expression, without doing it */
	int d = 0;
	for (; TK != TK_EOL && TK != TK_END; pc++) { if (TK == '(') d++; else if (TK == ')') { if (!d) return; d--; } else if (TK == ',' && !d) return; }
}

/* ---- Dictionaries: DICSET name$, key$, value. Kept by name, in the order the keys came ---- */
struct DicE { QS *k; V v; uint32_t h; struct DicE *hn, *prev, *next; };
struct Dic { QS *name; struct DicE **tab; uint32_t cap; int32_t n; struct DicE *first, *last; struct Dic *next; };
static struct Dic *dics;
static uint32_t dic_hash(const QS *s) { uint32_t h = 2166136261u; for (int32_t i = 0; i < s->len; i++) h = (h ^ (uint8_t)s->d[i]) * 16777619u; return h; }
static struct Dic *dic_of(const QS *name, int make) {
	for (struct Dic *d = dics; d; d = d->next) if (!str_cmp(d->name, name)) return d;
	if (!make) return 0;
	struct Dic *d = qalloc(sizeof *d); d->name = qs_dup(name); d->cap = 64; d->tab = qalloc(sizeof(void *) * 64); d->next = dics; dics = d; return d;
}
static struct DicE *dic_find(struct Dic *d, const QS *k) {
	if (!d) return 0;
	uint32_t h = dic_hash(k);
	for (struct DicE *e = d->tab[h & (d->cap - 1)]; e; e = e->hn) if (e->h == h && !str_cmp(e->k, k)) return e;
	return 0;
}
static void dic_set(struct Dic *d, QS *k, V v) {     /* k and v taken */
	struct DicE *e = dic_find(d, k);
	if (e) { vfree(&e->v); e->v = v; qfree(k); return; }
	if ((uint32_t)d->n >= d->cap) {
		uint32_t c = d->cap * 2; struct DicE **t = qalloc(sizeof(void *) * (uint64_t)c);
		for (struct DicE *x = d->first; x; x = x->next) { x->hn = t[x->h & (c - 1)]; t[x->h & (c - 1)] = x; }
		qfree(d->tab); d->tab = t; d->cap = c;
	}
	e = qalloc(sizeof *e); e->k = k; e->v = v; e->h = dic_hash(k);
	e->hn = d->tab[e->h & (d->cap - 1)]; d->tab[e->h & (d->cap - 1)] = e;
	e->prev = d->last; if (d->last) d->last->next = e; else d->first = e; d->last = e; d->n++;
}
static void dic_del(struct Dic *d, struct DicE *e) {
	struct DicE **p = &d->tab[e->h & (d->cap - 1)]; while (*p != e) p = &(*p)->hn; *p = e->hn;
	if (e->prev) e->prev->next = e->next; else d->first = e->next;
	if (e->next) e->next->prev = e->prev; else d->last = e->prev;
	qfree(e->k); vfree(&e->v); qfree(e); d->n--;
}

/* ---- Whole files ---- */
static uint8_t *file_all(uint64_t *n, uint64_t *room) {     /* reads the name; 0 = not there */
	QS *s = eval_str(); char nm[100]; qs_to_name(s, nm); qfree(s);
	uint8_t *d = 0; *n = 0;
	if (!H->load || !H->load(nm, &d, n)) return 0;
	*room = *n ? (*n + 4095) & ~4095ull : 4096; return d;
}

/* ---- Sorting: the order first (merge, so equal ones stay as they were), then everything moved ---- */
static int el_cmp(const Arr *a, int32_t x, int32_t y) {
	if (is_num(a->t)) return a->n[x] < a->n[y] ? -1 : a->n[x] > a->n[y];
	if (a->t == T_STR) { const QS *p = a->s[x], *q = a->s[y]; if (!p || !q) return (p && p->len) - (q && q->len); return str_cmp(p, q); }
	const uint8_t *p = a->b + (int64_t)x * a->esz, *q = a->b + (int64_t)y * a->esz;
	for (int32_t i = 0; i < a->fix; i++) if (p[i] != q[i]) return p[i] < q[i] ? -1 : 1;
	return 0;
}
static void arr_order(Arr *a, const int32_t *o) {
	uint64_t z = is_num(a->t) || a->t == T_STR ? 8 : (uint64_t)a->esz;
	uint8_t *src = is_num(a->t) ? (uint8_t *)a->n : a->t == T_STR ? (uint8_t *)a->s : a->b, *t = qalloc((uint64_t)a->cnt * z + 1);
	for (int64_t i = 0; i < a->cnt; i++) mcpy(t + (uint64_t)i * z, src + (uint64_t)o[i] * z, z);
	mcpy(src, t, (uint64_t)a->cnt * z); qfree(t);
}
static void stmt_sort(void) {               /* SORT a() [, other()]... [, DESC or -1] */
	Arr *a = arr_arg(), *more[16]; int nm = 0, desc = 0;
	if (a->t == T_REC || a->nd != 1) qerr(E_TYPE);
	while (accept(',')) {
		if (arr_here() >= 0) { Arr *b = arr_arg(); if (b->cnt != a->cnt || b->nd != 1) qerr(E_SUBSCRIPT); if (nm >= 16) qerr(E_ARGS); more[nm++] = b; }
		else if (TK == TK_ID && name_is(T[pc].b, "DESC")) { pc++; desc = 1; }
		else if (TK == TK_ID && name_is(T[pc].b, "ASC")) pc++;
				else desc = eval_num() < 0;
	}
	int64_t n = a->cnt; int32_t *o = qalloc((uint64_t)n * 4 + 4), *t = qalloc((uint64_t)n * 4 + 4);
	for (int64_t i = 0; i < n; i++) o[i] = (int32_t)i;
	for (int64_t w = 1; w < n; w *= 2) {
		for (int64_t l = 0; l < n; l += 2 * w) {
			int64_t m = l + w < n ? l + w : n, r = l + 2 * w < n ? l + 2 * w : n, i = l, j = m;
			for (int64_t k = l; k < r; k++) {
				int take = i < m && (j >= r || (desc ? el_cmp(a, o[i], o[j]) >= 0 : el_cmp(a, o[i], o[j]) <= 0));
				t[k] = take ? o[i++] : o[j++];
			}
		}
		int32_t *x = o; o = t; t = x;
	}
	arr_order(a, o); for (int i = 0; i < nm; i++) arr_order(more[i], o);
	qfree(o); qfree(t);
}

/* ---- Statements of ours: 1 = it was one ---- */
__attribute__((noinline)) static int mas_stmt(void) {
	int x = xof[T[pc].b];
	switch (x) {
	case X_SORT: pc++; stmt_sort(); return 1;
	case X_SHUFFLE: {
		pc++; Arr *a = arr_arg(); int64_t n = a->cnt; int32_t *o = qalloc((uint64_t)n * 4 + 4);
		for (int64_t i = 0; i < n; i++) o[i] = (int32_t)i;
		for (int64_t i = n - 1; i > 0; i--) { int64_t j = (int64_t)(rnd_next(1, 0) * (double)(i + 1)); int32_t v = o[i]; o[i] = o[j]; o[j] = v; }
		arr_order(a, o); qfree(o); return 1; }
	case X_WRITEFILE: {
		pc++; QS *s = eval_str(); char nm[100]; qs_to_name(s, nm); qfree(s); expect(',');
		QS *t = eval_text(); int ok = H->save && H->save(nm, (const uint8_t *)t->d, (uint64_t)t->len); qfree(t);
		if (!ok) qerr(61);
		return 1; }
	case X_DICSET: {
		pc++; QS *d = eval_text(); expect(','); QS *k = eval_text(); expect(','); V v = eval();
		dic_set(dic_of(d, 1), k, v); qfree(d); return 1; }
	case X_DICDEL: {                          /* a key, or the whole dictionary */
		pc++; QS *n = eval_text(); struct Dic *d = dic_of(n, 0); qfree(n);
		if (accept(',')) { QS *k = eval_text(); struct DicE *e = dic_find(d, k); if (e) dic_del(d, e); qfree(k); }
		else if (d) while (d->first) dic_del(d, d->first);
		return 1; }
	case X_CONTINUE: {
		int w = T[pc + 1].k; if (w != K_FOR && w != K_DO && w != K_WHILE) return 0;
		sel_drop(jend[stmt_pc]); go_to(jmp[stmt_pc]); return 1; }
	}
	return 0;
}

/* ---- Functions ---- */
static double gcd_of(double a, double b) { if (a < 0) a = -a; if (b < 0) b = -b; while (b) { double r = (double)((uint64_t)a % (uint64_t)b); a = b; b = r; } return a; }
__attribute__((noinline)) static V mas_call(int x) {
	pc++;
	if (x == X_PI) return vnum(3.141592653589793, T_DBL);
	if (x == X_TRUE) return vnum(-1, T_INT);
	if (x == X_FALSE) return vnum(0, T_INT);
	if (x == X_MILLIS) return vnum((double)H->ms(), T_DBL);
	if (x == X_DATEISO) {
		int f[6]; H->clock(&f[0], &f[1], &f[2], &f[3], &f[4], &f[5]); if (accept('(')) expect(')');
		char b[10]; b[0] = (char)('0' + f[0] / 1000 % 10); b[1] = (char)('0' + f[0] / 100 % 10); b[2] = (char)('0' + f[0] / 10 % 10); b[3] = (char)('0' + f[0] % 10);
		b[4] = b[7] = '-'; b[5] = (char)('0' + f[1] / 10); b[6] = (char)('0' + f[1] % 10); b[8] = (char)('0' + f[2] / 10); b[9] = (char)('0' + f[2] % 10);
		return vstr(qs_new(b, 10));
	}
	expect('(');
	V r = vnum(0, T_INT);
	switch (x) {
	/* numbers */
	case X_MIN: case X_MAX: {
		int got = 0;
		do {
			if (arr_here() >= 0 && arr_find(arr_here())) {
				Arr *a = arr_arg(); if (!is_num(a->t)) qerr(E_TYPE);
				for (int64_t i = 0; i < a->cnt; i++) if (!got || (x == X_MIN ? a->n[i] < r.n : a->n[i] > r.n)) { int t = got ? num_type(r.t, a->t) : a->t; r = vnum(a->n[i], t); got = 1; }
			} else {
				V v = eval(); double n = need_num(&v); int t = got ? num_type(r.t, v.t) : v.t;
				if (!got || (x == X_MIN ? n < r.n : n > r.n)) r.n = n;
				r.t = (uint8_t)t; got = 1;
			}
		} while (accept(','));
		break; }
	case X_ROUND: {
		V v = eval(); double n = need_num(&v); int32_t d = 0; if (accept(',')) d = eval_int();
		if (d < -15 || d > 15) qerr(E_ILLEGAL);
		if (v.t <= T_LNG && d >= 0) { r = v; break; }
		double p = (double)p10(d < 0 ? -d : d), a = n < 0 ? -n : n, m = d < 0 ? a / p : a * p;
		if (v.t == T_SNG) m = to_sng(m);
		if (m < 9007199254740992.0) { m = f_floor(m + 0.5); a = d < 0 ? m * p : m / p; }
		r = v.t <= T_LNG ? whole(n < 0 ? -a : a, v.t) : vnum(fit(n < 0 ? -a : a, v.t), v.t); break; }
	case X_CEIL: { V v = eval(); double n = need_num(&v); r = vnum(-f_floor(-n), v.t); break; }
	case X_FLOOR: { V v = eval(); double n = need_num(&v); r = vnum(f_floor(n), v.t); break; }
	case X_CLAMP: { V v = eval(); double n = need_num(&v); expect(','); V a = eval(); double lo = need_num(&a); expect(','); V b = eval(); double hi = need_num(&b);
		r = vnum(n < lo ? lo : n > hi ? hi : n, num_type(v.t, num_type(a.t, b.t))); break; }
	case X_ATAN2: case X_HYPOT: { V a = eval(); LD p = need_num(&a); expect(','); V b = eval(); LD q = need_num(&b); int t = num_type(a.t, b.t) == T_DBL ? T_DBL : T_SNG;
		r = vnum(fit((double)(x == X_ATAN2 ? x_atan2(p, q) : (LD)f_sqrt((double)(p * p + q * q))), t), t); break; }
	case X_ASIN: case X_ACOS: case X_LOG10: case X_LOG2: case X_DEG: case X_RAD: {
		V v = eval(); LD n = need_num(&v), o = 0; int t = v.t == T_DBL ? T_DBL : T_SNG;
		if (x == X_ASIN || x == X_ACOS) { if (n < -1 || n > 1) qerr(E_ILLEGAL); LD c = f_sqrt((double)((1 - n) * (1 + n))); o = x == X_ASIN ? x_atan2(n, c) : x_atan2(c, n); }
		else if (x == X_LOG10 || x == X_LOG2) { if (n <= 0) qerr(E_ILLEGAL); o = x_log2(n); if (x == X_LOG10) o /= x_log2(10); }
		else o = x == X_DEG ? n * 180 / 3.14159265358979323846L : n * 3.14159265358979323846L / 180;
		r = vnum(fit((double)o, t), t); break; }
	case X_GCD: case X_LCM: { double a = f_rint(eval_num()); expect(','); double b = f_rint(eval_num());
		if (a > 9e15 || a < -9e15 || b > 9e15 || b < -9e15) qerr(E_OVERFLOW);
		double g = gcd_of(a, b), v = x == X_GCD ? g : g ? a / g * b : 0; r = whole(v < 0 ? -v : v, T_INT); break; }
	case X_RANDINT: { double a = f_rint(eval_num()); expect(','); double b = f_rint(eval_num()); if (b < a) qerr(E_ILLEGAL);
		r = whole(a + f_floor(rnd_next(1, 0) * (b - a + 1)), T_INT); break; }
	/* lists */
	case X_SUM: case X_AVG: { Arr *a = arr_arg(); if (!is_num(a->t)) qerr(E_TYPE); double s = 0; for (int64_t i = 0; i < a->cnt; i++) s += a->n[i];
		r = x == X_SUM ? whole(s, a->t) : vnum(a->t == T_DBL ? s / (double)a->cnt : to_sng(s / (double)a->cnt), a->t == T_DBL ? T_DBL : T_SNG); break; }
	case X_INDEXOF: { Arr *a = arr_arg(); expect(','); V v = eval(); int64_t at = -1; if (a->nd != 1) qerr(E_SUBSCRIPT);
		if ((v.t == T_STR) == !!is_num(a->t)) { vfree(&v); qerr(E_TYPE); }
		for (int64_t i = 0; i < a->cnt && at < 0; i++) {
			if (is_num(a->t)) { if (a->n[i] == v.n) at = i; }
			else { V e = arr_at(a, i); if (a->t == T_FIX) while (e.s->len > v.s->len && e.s->d[e.s->len - 1] == ' ') e.s->len--; if (!str_cmp(e.s, v.s)) at = i; vfree(&e); }
		}
		vfree(&v); r = whole((double)(a->lb[0] + at), T_INT); break; }
	case X_SPLIT: {                             /* SPLIT(text, separator, a$()): how many */
		QS *s = eval_str(); expect(','); QS *p = eval_str(); expect(','); int32_t id = arr_here(); if (id < 0) qerr(E_SYNTAX); pc += 3;
		int64_t n = 0; Arr *a = 0;
		for (int pass = 0; pass < 2; pass++) {
			if (pass) a = arr_fill(id, n);
			n = 0;
			if (!p->len) { for (int32_t i = 0; i < s->len; i++, n++) if (pass) { qfree(a->s[n]); a->s[n] = qs_new(s->d + i, 1); } }
			else for (int32_t i = 0;;) {
				int32_t f = find_in(s, p, i), e = f < 0 ? s->len : f;
				if (pass) { qfree(a->s[n]); a->s[n] = qs_new(s->d + i, e - i); }
				n++; if (f < 0) break; i = f + p->len;
			}
		}
		qfree(s); qfree(p); r = whole((double)n, T_INT); break; }
	case X_READLINES: {                         /* READLINES(file, a$()): how many */
		uint64_t n, room; uint8_t *d = file_all(&n, &room); if (!d) qerr(E_NOTFOUND);
		expect(','); int32_t id = arr_here(); if (id < 0) qerr(E_SYNTAX); pc += 3;
		int64_t c = 0; Arr *a = 0;
		for (int pass = 0; pass < 2; pass++) {
			if (pass) a = arr_fill(id, c);
			c = 0;
			for (uint64_t i = 0; i < n; c++) { uint64_t e = i; while (e < n && d[e] != '\n') e++; uint64_t z = e; if (z > i && d[z - 1] == '\r') z--; if (pass) { qfree(a->s[c]); a->s[c] = qs_new((char *)d + i, (int32_t)(z - i)); } i = e + 1; }
		}
		H->free(d, room); r = whole((double)c, T_INT); break; }
	case X_FILEEXISTS: { uint64_t n, room; uint8_t *d = file_all(&n, &room); if (d) H->free(d, room); r = truth(d != 0); break; }
	/* texts */
	case X_COUNT: { QS *s = eval_str(); expect(','); QS *p = eval_str(); int32_t n = 0; if (p->len) for (int32_t i = find_in(s, p, 0); i >= 0; i = find_in(s, p, i + p->len)) n++; qfree(s); qfree(p); r = whole(n, T_INT); break; }
	case X_INSTRREV: { QS *s = eval_str(); expect(','); QS *p = eval_str(); int32_t at = 0; if (p->len) for (int32_t i = s->len - p->len; i >= 0 && !at; i--) { int32_t j = 0; while (j < p->len && s->d[i + j] == p->d[j]) j++; if (j == p->len) at = i + 1; } qfree(s); qfree(p); r = whole(at, T_INT); break; }
	case X_STARTSWITH: case X_ENDSWITH: { QS *s = eval_str(); expect(','); QS *p = eval_str(); int ok = p->len <= s->len; int32_t o = x == X_ENDSWITH ? s->len - p->len : 0; for (int32_t i = 0; ok && i < p->len; i++) if (s->d[o + i] != p->d[i]) ok = 0; qfree(s); qfree(p); r = truth(ok); break; }
	case X_ISNUMERIC: { QS *s = eval_str(); int32_t a = 0, b = s->len; while (a < b && s->d[a] == ' ') a++; while (b > a && s->d[b - 1] == ' ') b--;
		int dig = 0, dot = 0, ok = b > a, ex = 0;
		for (int32_t i = a; ok && i < b; i++) { char c = s->d[i]; if (is_digit(c)) dig = 1; else if (c == '.' && !dot && !ex) dot = 1; else if ((c == '-' || c == '+') && (i == a || up(s->d[i - 1]) == 'E')) {} else if (up(c) == 'E' && dig && !ex) { ex = 1; dig = 0; } else ok = 0; }
		qfree(s); r = truth(ok && dig); break; }
	case X_TRIM: { QS *s = eval_text(); int32_t a = 0, b = s->len; while (a < b && (s->d[a] == ' ' || s->d[a] == '\t' || s->d[a] == '\r' || s->d[a] == '\n')) a++; while (b > a && (s->d[b - 1] == ' ' || s->d[b - 1] == '\t' || s->d[b - 1] == '\r' || s->d[b - 1] == '\n')) b--; r = vstr(qs_new(s->d + a, b - a)); qfree(s); break; }
	case X_REPLACE: {
		QS *s = eval_str(); expect(','); QS *p = eval_str(); expect(','); QS *q = eval_text(); int32_t n = 0;
		if (p->len) for (int32_t i = find_in(s, p, 0); i >= 0; i = find_in(s, p, i + p->len)) n++;
		int64_t len = (int64_t)s->len + (int64_t)n * (q->len - p->len); if (len > QS_MAX) qerr(E_STRSPACE);
		QS *o = qs_new(0, (int32_t)len); int32_t w = 0, i = 0;
		for (int32_t f; n && (f = find_in(s, p, i)) >= 0; i = f + p->len) { mcpy(o->d + w, s->d + i, (uint64_t)(f - i)); w += f - i; mcpy(o->d + w, q->d, (uint64_t)q->len); w += q->len; }
		mcpy(o->d + w, s->d + i, (uint64_t)(s->len - i)); qfree(s); qfree(p); qfree(q); r = vstr(o); break; }
	case X_JOIN: {
		Arr *a = arr_arg(); QS *p = accept(',') ? eval_str() : qs_new("", 0); int64_t len = 0; QS *o = 0;
		for (int pass = 0; pass < 2; pass++) {
			if (pass) { if (len > QS_MAX) qerr(E_STRSPACE); o = qs_new(0, (int32_t)len); }
			len = 0;
			for (int64_t i = 0; i < a->cnt; i++) { QS *e = as_text(arr_at(a, i)); if (i) { if (pass) mcpy(o->d + len, p->d, (uint64_t)p->len); len += p->len; } if (pass) mcpy(o->d + len, e->d, (uint64_t)e->len); len += e->len; qfree(e); }
		}
		qfree(p); r = vstr(o); break; }
	case X_REVERSE: { QS *s = eval_text(); for (int32_t i = 0, j = s->len - 1; i < j; i++, j--) { char c = s->d[i]; s->d[i] = s->d[j]; s->d[j] = c; } r = vstr(s); break; }
	case X_REPEAT: { QS *s = eval_text(); expect(','); int32_t n = eval_lng(); if (n < 0) qerr(E_ILLEGAL); if ((int64_t)n * s->len > QS_MAX) qerr(E_STRSPACE);
		QS *o = qs_new(0, n * s->len); for (int32_t i = 0; i < n && s->len; i++) mcpy(o->d + i * s->len, s->d, (uint64_t)s->len); qfree(s); r = vstr(o); break; }
	case X_LPAD: case X_RPAD: { QS *s = eval_text(); expect(','); int32_t n = eval_lng(); char c = ' '; if (accept(',')) { QS *f = eval_text(); if (f->len) c = f->d[0]; qfree(f); }
		if (n <= s->len) { r = vstr(s); break; }
		QS *o = qs_new(0, n); mset(o->d, c, (uint64_t)n); mcpy(o->d + (x == X_LPAD ? n - s->len : 0), s->d, (uint64_t)s->len); qfree(s); r = vstr(o); break; }
	case X_CSTR: r = vstr(eval_text()); break;
	case X_FORMAT: {                            /* FORMAT$(value, mask): what PRINT USING writes */
		V v = eval(); expect(','); QS *f = eval_str(); int32_t i = 0, len;
		struct Cap me = {0, 0, 0}, *was = pr_cap; pr_cap = &me;
		using_literal(f, &i);
		if (i < f->len) {
			int kind = using_field(f, i, &len);
			if (kind == 1) { QS *s = need_str(&v); char c = f->d[i]; if (c == '!') pr_out(s->len ? s->d : " ", 1); else if (c == '&') pr_out(s->d, s->len); else { int32_t k = s->len < len ? s->len : len; pr_out(s->d, k); pr_spaces(len - k); } }
			else { double n = need_num(&v); using_number(f->d + i, len, v.t == T_SNG ? to_sng(n) : n); }
			i += len; using_literal(f, &i);
		}
		pr_cap = was; vfree(&v); qfree(f); r = vstr(qs_new(me.d, me.n)); qfree(me.d); break; }
	case X_BIN: { double n = eval_num(); if (n < -2147483648.0 || n > 4294967295.0) qerr(E_OVERFLOW); r = vstr(radix(n < 0 ? (uint32_t)(int32_t)f_rint(n) : (uint32_t)f_rint(n), 2));
		if (accept(',')) { int32_t w = eval_int(); if (w > 64) w = 64; if (w > r.s->len) { QS *o = qs_new(0, w); mset(o->d, '0', (uint64_t)w); mcpy(o->d + w - r.s->len, r.s->d, (uint64_t)r.s->len); qfree(r.s); r.s = o; } }
		break; }
	case X_READFILE: { uint64_t n, room; uint8_t *d = file_all(&n, &room); if (!d) qerr(E_NOTFOUND); if (n > QS_MAX) { H->free(d, room); qerr(E_STRSPACE); } r = vstr(qs_new((char *)d, (int32_t)n)); H->free(d, room); break; }
	/* either way */
	case X_IIF: { int c = eval_num() != 0; expect(','); if (c) { r = eval(); expect(','); skip_expr(); } else { skip_expr(); expect(','); r = eval(); } break; }   /* only the one it gives is worked out */
	case X_DICGET: {
		int text = T[pc - 2].t == T_STR;
		QS *n = eval_text(); expect(','); QS *k = eval_text(); struct DicE *e = dic_find(dic_of(n, 0), k); qfree(n); qfree(k);
		if (accept(',')) { if (e) skip_expr(); else { r = eval(); e = 0; if (text && r.t != T_STR) r = vstr(as_text(r)); break; } }
		if (!e) { r = text ? vstr(qs_new("", 0)) : vnum(0, T_INT); break; }
		r = e->v; if (r.t == T_STR) r.s = qs_dup(r.s);
		if (text) r = vstr(as_text(r));
		else if (r.t == T_STR) { int ty; double v = parse_num(r.s->d, r.s->len, 0, &ty); qfree(r.s); r = vnum(v, T_DBL); }
		break; }
	case X_DICHAS: { QS *n = eval_text(); expect(','); QS *k = eval_text(); r = truth(dic_find(dic_of(n, 0), k) != 0); qfree(n); qfree(k); break; }
	case X_DICCOUNT: { QS *n = eval_text(); struct Dic *d = dic_of(n, 0); qfree(n); r = whole(d ? d->n : 0, T_INT); break; }
	case X_DICKEYS: {
		QS *n = eval_text(); struct Dic *d = dic_of(n, 0); qfree(n); expect(','); int32_t id = arr_here(); if (id < 0) qerr(E_SYNTAX); pc += 3;
		Arr *a = arr_fill(id, d ? d->n : 0); int64_t i = 0; if (d) for (struct DicE *e = d->first; e; e = e->next) { qfree(a->s[i]); a->s[i++] = qs_dup(e->k); }
		r = whole((double)i, T_INT); break; }
	default: qerr(E_SYNTAX);
	}
	expect(')');
	return r;
}
