/* Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
 * Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
 * Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
 * Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE. */
/* QBASIC: expressions. Operators with QBasic's order and types, names, arrays, fields, calls and the built-in functions. */

static int32_t pc, stmt_pc;
static int32_t *jmp, *jend;            /* from structure(): where blocks continue */
#define TK (T[pc].k)
static int accept(int k) { if (T[pc].k == k) { pc++; return 1; } return 0; }
static void expect(int k) { if (!accept(k)) qerr(E_SYNTAX); }
static int at_end(void) { int k = T[pc].k; return k == ':' || k == TK_EOL || k == TK_END || k == K_ELSE; }

static V eval(void);
/* qb_mas.h: what is ours beyond QBasic, by the name's id (0 = the program's own name) */
static uint8_t *xof; static int mas_any;
static int mas_value_at(const Tok *t); static int mas_here(void) { return mas_any && TK == TK_ID && xof[T[pc].b] && mas_value_at(&T[pc]); } static V mas_call(int x); static int mas_andalso(void), mas_orelse(void);
static double eval_num(void) { V v = eval(); return need_num(&v); }
static int32_t eval_int(void) { double n = eval_num(); return (int32_t)fit(n, T_INT); }
static int32_t eval_lng(void) { double n = eval_num(); return (int32_t)fit(n, T_LNG); }
static QS *eval_str(void) { V v = eval(); if (v.t != T_STR) qerr(E_TYPE); return v.s; }
static V call_function(Proc *p);
static void parse_lv(LV *out);

/* ---- Numbers between operators ---- */
static int num_type(int a, int b) { return a > b ? a : b; }
static V arith(int op, V a, V b) {
	if (a.t == T_STR || b.t == T_STR) {
		if (op == '+' && a.t == T_STR && b.t == T_STR) {
			QS *r = qs_new(0, a.s->len + b.s->len);
			mcpy(r->d, a.s->d, (uint64_t)a.s->len); mcpy(r->d + a.s->len, b.s->d, (uint64_t)b.s->len);
			vfree(&a); vfree(&b); return vstr(r);
		}
		vfree(&a); vfree(&b); qerr(E_TYPE);
	}
	int t = num_type(a.t, b.t); double x = a.n, y = b.n, r = 0;
	switch (op) {
	case '+': r = x + y; break;
	case '-': r = x - y; break;
	case '*': r = x * y; break;
	case '/': if (y == 0) qerr(E_DIV0); r = x / y; t = t == T_DBL ? T_DBL : T_SNG; break;
	case '\\': case K_MOD: {
		int tt = a.t <= T_INT && b.t <= T_INT ? T_INT : T_LNG;
		double p = f_rint(x), q = f_rint(y);
		if (p < -2147483648.0 || p > 2147483647.0 || q < -2147483648.0 || q > 2147483647.0) qerr(E_OVERFLOW);
		if (q == 0) qerr(E_DIV0);
		int64_t pi = (int64_t)p, qi = (int64_t)q;
		r = op == '\\' ? (double)(pi / qi) : (double)(pi % qi); t = tt; break; }
	case '^': {
		t = t == T_DBL ? T_DBL : T_SNG;
		if (y == f_floor(y) && y >= -1024 && y <= 1024) {
			LD acc = 1, base = x; int64_t k = (int64_t)(y < 0 ? -y : y);
			while (k) { if (k & 1) acc *= base; base *= base; k >>= 1; }
			if (y < 0) { if (acc == 0) qerr(E_DIV0); acc = 1 / acc; }
			r = (double)acc;
		} else {
			if (x < 0) qerr(E_ILLEGAL);
			r = x == 0 ? 0 : (double)x_exp2((LD)y * x_log2(x));
		}
		break; }
	}
	/* Whole numbers keep all their figures until they are stored, as in QBasic: 2 ^ 31 - 1 (2026-12-20) */
	if (t == T_SNG && op != '/' && op != '^' && (r > 16777216.0 || r < -16777216.0) && r < 9007199254740992.0 && r > -9007199254740992.0 && x == f_rint(x) && y == f_rint(y)) return vnum(r, t);
	return vnum(fit(r, t), t);
}
static V logic(int op, V a, V b) {
	double x = need_num(&a), y = need_num(&b);
	int t = a.t <= T_INT && b.t <= T_INT ? T_INT : T_LNG;
	int32_t p = (int32_t)fit(x, T_LNG), q = (int32_t)fit(y, T_LNG), r = 0;
	switch (op) {
	case K_AND: r = p & q; break; case K_OR: r = p | q; break; case K_XOR: r = p ^ q; break;
	case K_EQV: r = ~(p ^ q); break; case K_IMP: r = ~p | q; break;
	}
	if (t == T_INT) r = (int16_t)r;
	return vnum(r, t);
}
static int str_cmp(const QS *a, const QS *b) {
	int32_t n = a->len < b->len ? a->len : b->len;
	for (int32_t i = 0; i < n; i++) if (a->d[i] != b->d[i]) return (uint8_t)a->d[i] < (uint8_t)b->d[i] ? -1 : 1;
	return a->len < b->len ? -1 : a->len > b->len;
}
static int compare(V *a, V *b) {      /* -1, 0, 1; frees both */
	int c;
	if (a->t == T_STR && b->t == T_STR) c = str_cmp(a->s, b->s);
	else if (a->t != T_STR && b->t != T_STR) c = a->n < b->n ? -1 : a->n > b->n;
	else { vfree(a); vfree(b); qerr(E_TYPE); return 0; }
	vfree(a); vfree(b); return c;
}
static int rel_true(int op, int c) {
	switch (op) { case '=': return c == 0; case TK_NE: return c != 0; case '<': return c < 0; case '>': return c > 0; case TK_LE: return c <= 0; case TK_GE: return c >= 0; }
	return 0;
}

/* ---- Names in expressions ---- */
static int32_t read_indexes(int32_t *ix) {
	int n = 0; expect('(');
	if (accept(')')) return 0;
	do { if (n >= 8) qerr(E_SUBSCRIPT); ix[n++] = eval_lng(); } while (accept(','));
	expect(')'); return n;
}
static int option_base;
static Arr *implicit_array(int32_t id, int nd) {
	int32_t lb[8], ub[8];
	for (int i = 0; i < nd; i++) { lb[i] = option_base; ub[i] = 10; }
	Arr *a = arr_make(id, default_type(id), 0, 0, nd, lb, ub);
	a->dyn = 0; return a;
}
/* After the base place, any ".field" parts. */
static void fields(LV *l) {
	while (T[pc].k == '.') {
		if (l->t != T_REC) qerr(E_TYPE);
		pc++;
		if (TK != TK_ID) qerr(E_SYNTAX);
		int32_t b = T[pc].b; pc++;
		const struct RType *r = &rtypes[l->rt]; int k = -1;
		for (int i = 0; i < r->nf; i++) if (r->f[i].b == b) { k = i; break; }
		if (k < 0) qerr(E_TYPE);
		const struct Field *f = &r->f[k];
		uint8_t *base = l->b;
		mset(l, 0, sizeof *l); l->t = f->t; l->rt = f->rt; l->fix = f->fix; l->b = base + f->off;
	}
}
/* A place to store into: a variable, an element, a field. */
static void parse_lv(LV *out) {
	if (TK != TK_ID) qerr(E_SYNTAX);
	int32_t id = T[pc].v;
	if (T[pc].f) {
		Arr *a = arr_find(id);
		if (!a && F != &G && F->p && F->p->isfunc && F->p->id == id) qerr(E_SYNTAX);
		pc++;
		int32_t ix[8]; int n = read_indexes(ix);
		if (!a) a = implicit_array(id, n);
		if (!a->cnt) qerr(E_SUBSCRIPT);
		*out = arr_lv(a, ix, n);
	} else {
		pc++;
		Var *v = var_get(id);
		*out = var_lv(v);
	}
	fields(out);
}
static V name_value(void) {
	Tok *t = &T[pc]; int32_t id = t->v;
	if (isconst[id]) { pc++; V c = consts[id]; if (c.t == T_STR) c.s = qs_dup(c.s); return c; }
	int32_t pi = procof[id];
	if (pi >= 0 && procs[pi].isfunc) {
		Proc *p = &procs[pi];
		/* an array of the same name wins; inside the function its bare name is a call too (recursion) */
		if (!(t->f && arr_find(id))) { pc++; return call_function(p); }
	}
	if (mas_any && xof[t->b]) { int x = mas_value_at(t); if (x) return mas_call(x); }
	LV l; parse_lv(&l); return lv_get(&l);
}

/* ---- Built-in functions (qb_func.h) ---- */
static V builtin(int k);
static int is_builtin(int k);

static V atom(void) {
	Tok *t = &T[pc];
	switch (t->k) {
	case TK_NUM: pc++; return vnum(t->d, t->t);
	case TK_STR: pc++; return vstr(qs_dup(strs[t->v]));
	case '(': { pc++; V v = eval(); expect(')'); return v; }
	case TK_ID: return name_value();
	}
	if (is_builtin(t->k)) return builtin(t->k);
	qerr(E_SYNTAX); return vnum(0, T_INT);
}
static V e_neg(void);
static V e_pow(void) {
	V a = atom();
	while (TK == '^') {
		pc++;
		V b;
		if (TK == '-') { pc++; b = e_pow(); if (b.t == T_STR) qerr(E_TYPE); b.n = -b.n; }
		else if (TK == '+') { pc++; b = e_pow(); }
		else b = atom();
		a = arith('^', a, b);
	}
	return a;
}
static V e_neg(void) {
	if (TK == '-') { pc++; V v = e_neg(); if (v.t == T_STR) qerr(E_TYPE); return vnum(fit(-v.n, v.t), v.t); }
	if (TK == '+') { pc++; return e_neg(); }
	return e_pow();
}
static V e_mul(void) { V a = e_neg(); while (TK == '*' || TK == '/') { int op = TK; pc++; a = arith(op, a, e_neg()); } return a; }
static V e_idiv(void) { V a = e_mul(); while (TK == '\\') { pc++; a = arith('\\', a, e_mul()); } return a; }
static V e_mod(void) { V a = e_idiv(); while (TK == K_MOD) { pc++; a = arith(K_MOD, a, e_idiv()); } return a; }
static V e_add(void) { V a = e_mod(); while (TK == '+' || TK == '-') { int op = TK; pc++; a = arith(op, a, e_mod()); } return a; }
static V e_rel(void) {
	V a = e_add();
	while (TK == '=' || TK == TK_NE || TK == '<' || TK == '>' || TK == TK_LE || TK == TK_GE) {
		int op = TK; pc++;
		V b = e_add();
		a = vnum(rel_true(op, compare(&a, &b)) ? -1 : 0, T_INT);
	}
	return a;
}
static V e_not(void) {
	if (TK == K_NOT) {
		pc++; V v = e_not(); double n = need_num(&v);
		int t = v.t <= T_INT ? T_INT : T_LNG; int32_t r = ~(int32_t)fit(n, T_LNG);
		return vnum(t == T_INT ? (int16_t)r : r, t);
	}
	return e_rel();
}
/* ANDALSO, ORELSE: the right side is only looked at when it counts */
__attribute__((noinline)) static void skip_operand(int orelse) {
	int d = 0;
	for (; TK != TK_EOL && TK != TK_END; pc++) {
		int k = TK;
		if (k == '(') { d++; continue; } if (k == ')') { if (!d) return; d--; continue; }
		if (d) continue;
		if (k == ',' || k == ';' || k == ':' || k == K_THEN || k == K_GOTO || k == K_ELSE || k == K_TO || k == K_STEP || k == K_OR || k == K_XOR || k == K_EQV || k == K_IMP || mas_orelse()) return;
		if (!orelse && (k == K_AND || mas_andalso())) return;
	}
}
/* apart, so the usual expression stays as fast as it was */
__attribute__((noinline)) static V and_more(V a) {
	for (;;) {
		if (TK == K_AND) { pc++; a = logic(K_AND, a, e_not()); }
		else if (mas_any && mas_andalso()) { pc++; int c = need_num(&a) != 0; if (c) { V b = e_not(); c = need_num(&b) != 0; } else skip_operand(0); a = vnum(c ? -1 : 0, T_INT); }
		else return a;
	}
}
static V e_and(void) { V a = e_not(); return TK == K_AND || (mas_any && TK == TK_ID) ? and_more(a) : a; }
__attribute__((noinline)) static V or_more(V a) {
	for (;;) {
		if (TK == K_OR) { pc++; a = logic(K_OR, a, e_and()); }
		else if (mas_any && mas_orelse()) { pc++; int c = need_num(&a) != 0; if (!c) { V b = e_and(); c = need_num(&b) != 0; } else skip_operand(1); a = vnum(c ? -1 : 0, T_INT); }
		else return a;
	}
}
static V e_or(void) { V a = e_and(); return TK == K_OR || (mas_any && TK == TK_ID) ? or_more(a) : a; }
static V e_xor(void) { V a = e_or(); while (TK == K_XOR) { pc++; a = logic(K_XOR, a, e_or()); } return a; }
static V e_eqv(void) { V a = e_xor(); while (TK == K_EQV) { pc++; a = logic(K_EQV, a, e_xor()); } return a; }
static V eval(void) { V a = e_eqv(); while (TK == K_IMP) { pc++; a = logic(K_IMP, a, e_eqv()); } return a; }
