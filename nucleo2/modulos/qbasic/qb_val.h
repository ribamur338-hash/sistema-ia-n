/* Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
 * Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
 * Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
 * Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE. */
/* QBASIC: values, variables, arrays, user types (TYPE ... END TYPE), scopes and procedures. */

typedef struct V { uint8_t t; double n; QS *s; } V;      /* t: T_INT..T_DBL, or T_STR (s owned) */
static V vnum(double n, int t) { V v; v.t = (uint8_t)t; v.n = n; v.s = 0; return v; }
static V vstr(QS *s) { V v; v.t = T_STR; v.n = 0; v.s = s; return v; }
static void vfree(V *v) { if (v->t == T_STR) { qfree(v->s); v->s = 0; } }
static int is_num(int t) { return t >= T_INT && t <= T_DBL; }

/* A number made to fit a type, or Overflow. INTEGER and LONG round half to even. */
static double fit(double n, int t) {
	if (t == T_INT) { n = f_rint(n); if (n < -32768 || n > 32767) qerr(E_OVERFLOW); return n; }
	if (t == T_LNG) { n = f_rint(n); if (n < -2147483648.0 || n > 2147483647.0) qerr(E_OVERFLOW); return n; }
	if (t == T_SNG) { if (n > 3.402823466e38 || n < -3.402823466e38) qerr(E_OVERFLOW); return to_sng(n); }
	return n;
}
static double need_num(V *v) { if (v->t == T_STR) { vfree(v); qerr(E_TYPE); } return v->n; }
static QS *need_str(V *v) { if (v->t != T_STR) qerr(E_TYPE); return v->s; }

/* ---- User types ---- */
struct Field { int32_t b; uint8_t t; int16_t rt; int32_t fix, off, size; };
struct RType { int32_t b; int32_t nf; struct Field f[60]; int32_t size; };
static struct RType *rtypes; static int32_t nrtypes;
static int32_t rtype_find(int32_t b) { for (int32_t i = 0; i < nrtypes; i++) if (rtypes[i].b == b) return i; return -1; }
static int32_t type_size(int t, int rt, int fix) {
	return t == T_INT ? 2 : t == T_LNG || t == T_SNG ? 4 : t == T_DBL ? 8 : t == T_FIX ? fix : t == T_REC ? rtypes[rt].size : 0;
}

/* ---- Places a value lives: a variable, an array element, a field, a fixed-length string ---- */
typedef struct LV { uint8_t t; int16_t rt; int32_t fix; double *n; QS **s; uint8_t *b; } LV;
static double bin_get(const uint8_t *b, int t) {
	if (t == T_INT) { int16_t x; mcpy(&x, b, 2); return x; }
	if (t == T_LNG) { int32_t x; mcpy(&x, b, 4); return x; }
	if (t == T_SNG) { float x; mcpy(&x, b, 4); return x; }
	double x; mcpy(&x, b, 8); return x;
}
static void bin_put(uint8_t *b, int t, double n) {
	if (t == T_INT) { int16_t x = (int16_t)n; mcpy(b, &x, 2); }
	else if (t == T_LNG) { int32_t x = (int32_t)n; mcpy(b, &x, 4); }
	else if (t == T_SNG) { float x = (float)n; mcpy(b, &x, 4); }
	else mcpy(b, &n, 8);
}
static V lv_get(const LV *l) {
	if (is_num(l->t)) return vnum(l->n ? *l->n : bin_get(l->b, l->t), l->t);
	if (l->t == T_STR) return vstr(qs_dup(*l->s));
	if (l->t == T_FIX) return vstr(qs_new((const char *)l->b, l->fix));
	qerr(E_TYPE); return vnum(0, T_INT);
}
/* Stores v (taken: freed here). */
static void lv_set(const LV *l, V *v) {
	if (is_num(l->t)) {
		double n = fit(need_num(v), l->t);
		if (l->n) *l->n = n; else bin_put(l->b, l->t, n);
		return;
	}
	if (v->t != T_STR) qerr(E_TYPE);
	if (l->t == T_STR) { qfree(*l->s); *l->s = v->s; v->s = 0; v->t = 0; return; }
	if (l->t == T_FIX) {
		int32_t k = v->s->len < l->fix ? v->s->len : l->fix;
		mcpy(l->b, v->s->d, (uint64_t)k); mset(l->b + k, ' ', (uint64_t)(l->fix - k));
		vfree(v); return;
	}
	vfree(v); qerr(E_TYPE);
}

/* ---- Variables and arrays ---- */
typedef struct Arr { uint8_t t, owned, dyn; int16_t rt; int32_t fix, esz, nd; int32_t lb[8], ub[8]; int64_t cnt; double *n; QS **s; uint8_t *b; } Arr;
typedef struct Var { uint8_t t, byref; int16_t rt; int32_t fix; double n; QS *s; uint8_t *b; LV ref; } Var;

static Var *var_new(int t, int rt, int fix) {
	Var *v = qalloc(sizeof(Var));
	v->t = (uint8_t)t; v->rt = (int16_t)rt; v->fix = fix;
	if (t == T_STR) v->s = qs_new("", 0);
	if (t == T_FIX) { v->b = qalloc((uint64_t)fix + 1); mset(v->b, ' ', (uint64_t)fix); }
	if (t == T_REC) v->b = qalloc((uint64_t)rtypes[rt].size + 1);
	if (t == T_REC) { /* fixed strings inside start as spaces */
		const struct RType *r = &rtypes[rt];
		for (int i = 0; i < r->nf; i++) if (r->f[i].t == T_FIX) mset(v->b + r->f[i].off, ' ', (uint64_t)r->f[i].fix);
	}
	return v;
}
static void var_free(Var *v) { if (!v) return; if (!v->byref) { qfree(v->s); qfree(v->b); } qfree(v); }
static LV var_lv(Var *v) {
	if (v->byref) return v->ref;
	LV l; mset(&l, 0, sizeof l); l.t = v->t; l.rt = v->rt; l.fix = v->fix;
	if (is_num(v->t)) l.n = &v->n; else if (v->t == T_STR) l.s = &v->s; else l.b = v->b;
	return l;
}
static void rec_init(uint8_t *b, int rt) {
	const struct RType *r = &rtypes[rt];
	for (int i = 0; i < r->nf; i++) {
		if (r->f[i].t == T_FIX) mset(b + r->f[i].off, ' ', (uint64_t)r->f[i].fix);
		else if (r->f[i].t == T_REC) rec_init(b + r->f[i].off, r->f[i].rt);
	}
}
static void arr_free(Arr *a) {
	if (!a) return;
	if (a->s) { for (int64_t i = 0; i < a->cnt; i++) qfree(a->s[i]); }
	qfree(a->n); qfree(a->s); qfree(a->b);
	a->n = 0; a->s = 0; a->b = 0; a->cnt = 0;
}
static void arr_alloc(Arr *a) {
	int64_t c = 1;
	for (int i = 0; i < a->nd; i++) { if (a->ub[i] < a->lb[i]) qerr(E_SUBSCRIPT); c *= (int64_t)(a->ub[i] - a->lb[i] + 1); if (c > 50000000) qerr(E_MEMORY); }
	a->cnt = c;
	if (is_num(a->t)) a->n = qalloc((uint64_t)c * 8);
	else if (a->t == T_STR) { a->s = qalloc((uint64_t)c * 8); }
	else {
		a->esz = type_size(a->t, a->rt, a->fix);
		a->b = qalloc((uint64_t)c * (uint64_t)a->esz + 1);
		if (a->t == T_FIX) mset(a->b, ' ', (uint64_t)c * (uint64_t)a->esz);
		else for (int64_t i = 0; i < c; i++) rec_init(a->b + i * a->esz, a->rt);
	}
}
static LV arr_lv(Arr *a, const int32_t *ix, int n) {
	if (n != a->nd) qerr(E_SUBSCRIPT);
	int64_t off = 0;
	for (int i = 0; i < n; i++) {
		if (ix[i] < a->lb[i] || ix[i] > a->ub[i]) qerr(E_SUBSCRIPT);
		off = off * (a->ub[i] - a->lb[i] + 1) + (ix[i] - a->lb[i]);
	}
	LV l; mset(&l, 0, sizeof l); l.t = a->t; l.rt = a->rt; l.fix = a->fix;
	if (is_num(a->t)) l.n = &a->n[off];
	else if (a->t == T_STR) { if (!a->s[off]) a->s[off] = qs_new("", 0); l.s = &a->s[off]; }
	else l.b = a->b + off * a->esz;
	return l;
}

/* ---- Scopes: the module's, and one for each call. A name in a procedure is its own unless SHARED (here or by
 * DIM SHARED / COMMON SHARED), or STATIC (kept in the procedure between calls). DEF FN sees the module's names
 * except its parameters. ---- */
struct Proc;
typedef struct Frame { Var **vars; Arr **arrs; uint8_t *where; struct Proc *p; int deffn; } Frame;
enum { W_LOCAL = 0, W_GLOBAL = 1, W_STATIC = 2, W_PARAM = 3 };
static Frame G, *F;
static uint8_t *gshared;                 /* by name id: DIM SHARED, COMMON SHARED */
static V *consts; static uint8_t *isconst;

static void frame_init(Frame *f) {
	f->vars = qalloc(sizeof(Var *) * (uint64_t)nnames);
	f->arrs = qalloc(sizeof(Arr *) * (uint64_t)nnames);
	f->where = qalloc((uint64_t)nnames);
}
static void frame_free(Frame *f) {
	for (int32_t i = 0; i < nnames; i++) {
		if (f->vars[i]) var_free(f->vars[i]);
		if (f->arrs[i] && f->arrs[i]->owned) { arr_free(f->arrs[i]); qfree(f->arrs[i]); }
	}
	qfree(f->vars); qfree(f->arrs); qfree(f->where);
}

struct Param { int32_t id; uint8_t arr, byval, t; int16_t rt; int32_t fix; };
typedef struct Proc {
	int32_t id, b; uint8_t isfunc, isstatic, deffn, t; int16_t rt;
	int32_t np; struct Param pa[40];
	int32_t body, end;            /* first token of the body; the END SUB / END FUNCTION / END DEF (or the line's end) */
	int32_t expr;                 /* single-line DEF FN: its expression */
	Frame sf; int sf_ready;       /* STATIC: the frame kept between calls */
} Proc;
static Proc *procs; static int32_t nprocs;
static int32_t *procof;            /* by name id: the procedure, -1 */

static Frame *scope_for(int32_t id) {
	if (F == &G) return &G;
	if (F->deffn) return F->where[id] == W_PARAM ? F : &G;
	uint8_t w = F->where[id];
	if (w == W_GLOBAL || gshared[id]) return &G;
	if (w == W_STATIC) return &F->p->sf;
	return F;
}
static int default_type(int32_t id) { int s = names[id].suf; return s ? s : T_SNG; }
static Var *var_get(int32_t id) {
	Frame *f = scope_for(id);
	if (!f->vars[id]) f->vars[id] = var_new(default_type(id), 0, 0);
	return f->vars[id];
}
static Arr *arr_find(int32_t id) { return scope_for(id)->arrs[id]; }
static Arr *arr_make(int32_t id, int t, int rt, int fix, int nd, const int32_t *lb, const int32_t *ub) {
	Frame *f = scope_for(id);
	Arr *a = f->arrs[id];
	if (a) { if (!a->dyn) qerr(E_DUPDEF); arr_free(a); }
	else { a = qalloc(sizeof(Arr)); a->owned = 1; f->arrs[id] = a; }
	a->t = (uint8_t)t; a->rt = (int16_t)rt; a->fix = fix; a->nd = nd;
	for (int i = 0; i < nd; i++) { a->lb[i] = lb[i]; a->ub[i] = ub[i]; }
	arr_alloc(a);
	return a;
}
