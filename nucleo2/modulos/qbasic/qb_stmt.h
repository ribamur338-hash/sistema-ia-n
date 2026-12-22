/* Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
 * Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
 * Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
 * Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE. */
/* QBASIC: the statements, the blocks (found once before running), calls and errors. */

static int stmt_file(int k);              /* qb_file.h: OPEN CLOSE GET PUT ... 1 = it was one */
static int stmt_gfx(int k);               /* qb_gfx.h: SCREEN PSET LINE ... */
static int stmt_snd(int k);               /* qb_snd.h: BEEP SOUND PLAY */
static void file_input_items(int n, int line); static void files_close_all(void);
static void stmt_on_event(void);              /* qb_run.h: ON TIMER / ON KEY ... GOSUB */

struct ForF { LV lv; double lim, step; int32_t body, skip; Frame *f; Arr *each; int64_t at; };   /* each: FOR EACH x IN a() */
static struct ForF fors[256]; static int nfor;
struct GosF { int32_t ret; Frame *f; };
static struct GosF gos[512]; static int ngos;
static V selv[64]; static int nsel;
static int returning, jumped, call_depth;
static int32_t on_error = -1, err_resume; static int in_handler, err_fatal; static Frame *err_frame;
static int32_t data_next;                 /* next DATA item READ takes */
static int32_t *line_label;               /* by token: the number of the last numbered line (ERL) */

static void to_stmt_end(void) { while (!at_end()) pc++; }
static void to_eol(void) { while (T[pc].k != TK_EOL && T[pc].k != TK_END) pc++; }
static int32_t label_target(void) {
	int32_t id;
	if (TK == TK_NUM) { char b[24]; int n = fmt_num(b, T[pc].d, T_LNG); b[n] = 0; id = name_find(b, 0); if (id < 0) qerr(E_LABEL); }
	else if (TK == TK_ID) id = T[pc].b;
	else { qerr(E_SYNTAX); return 0; }
	pc++;
	int32_t t = find_label(id);
	if (t < 0) qerr(E_LABEL);
	return t;
}
static void go_to(int32_t t) { pc = t; jumped = 1; }

/* ---- Types in declarations ---- */
static void parse_as(int *t, int *rt, int *fix) {
	*rt = 0; *fix = 0;
	switch (TK) {
	case K_INTEGER: *t = T_INT; pc++; return;
	case K_LONG: *t = T_LNG; pc++; return;
	case K_SINGLE: *t = T_SNG; pc++; return;
	case K_DOUBLE: *t = T_DBL; pc++; return;
	case K_ANY: *t = T_SNG; pc++; return;
	case K_STRING: pc++;
		if (accept('*')) {
			int32_t n;
			if (TK == TK_NUM) { n = (int32_t)T[pc].d; pc++; }
			else if (TK == TK_ID && isconst[T[pc].v]) { n = (int32_t)consts[T[pc].v].n; pc++; }
			else { qerr(E_SYNTAX); return; }
			if (n < 1 || n > 32767) qerr(E_ILLEGAL);
			*t = T_FIX; *fix = n;
		} else *t = T_STR;
		return;
	case TK_ID: { int32_t r = rtype_find(T[pc].b); if (r < 0) qerr(E_TYPE); *t = T_REC; *rt = r; pc++; return; }
	}
	qerr(E_SYNTAX);
}

/* ---- The blocks, once, before running ---- */
enum { B_IF = 1, B_FOR, B_WHILE, B_DO, B_SELECT, B_SUB, B_FUNC, B_DEF, B_TYPE };
struct Blk { int kind; int32_t tok, last, ex; };      /* ex: the last of its EXIT, ELSEIF, CASE..., chained by link (0 none) */
static int mas_continue(int32_t i), mas_each(void), mas_in(void); static V arr_at(Arr *a, int64_t i); static Arr *arr_arg(void);   /* qb_mas.h */
static void sel_drop(int32_t n) { for (int32_t k = n & 0xffff; k-- > 0 && nsel; ) vfree(&selv[--nsel]); for (n >>= 16; n-- > 0 && nfor && fors[nfor - 1].f == F; ) nfor--; }
static int stmt_start_at(int32_t i) {
	if (i == 0) return 1;
	int k = T[i - 1].k;
	return k == TK_EOL || k == ':' || k == K_THEN || k == K_ELSE;
}
static void make_type(int32_t at, int32_t end) {
	if (nrtypes % 16 == 0) { struct RType *n = qalloc(sizeof(struct RType) * (uint64_t)(nrtypes + 16)); if (rtypes) { mcpy(n, rtypes, sizeof(struct RType) * (uint64_t)nrtypes); qfree(rtypes); } rtypes = n; }
	struct RType *r = &rtypes[nrtypes];
	r->b = T[at + 1].b; r->nf = 0; r->size = 0;
	int32_t save = pc;
	for (pc = at + 2; pc < end; ) {
		if (TK == TK_EOL || TK == ':') { pc++; continue; }
		if (TK != TK_ID || r->nf >= 60) { pc = save; qerr(E_SYNTAX); }
		struct Field *f = &r->f[r->nf]; f->b = T[pc].b; pc++;
		expect(K_AS);
		int t, rt, fix; parse_as(&t, &rt, &fix);
		if (t == T_STR) qerr(E_SYNTAX);
		f->t = (uint8_t)t; f->rt = (int16_t)rt; f->fix = fix; f->off = r->size; f->size = type_size(t, rt, fix);
		r->size += f->size; r->nf++;
	}
	nrtypes++;
	pc = save;
}
static void make_proc(int32_t at, int kind) {
	if (nprocs % 32 == 0) { Proc *n = qalloc(sizeof(Proc) * (uint64_t)(nprocs + 32)); if (procs) { mcpy(n, procs, sizeof(Proc) * (uint64_t)nprocs); qfree(procs); } procs = n; }
	Proc *p = &procs[nprocs];
	int32_t save = pc;
	pc = at + 1;
	if (kind == B_DEF && TK != TK_ID) { pc = save; return; }      /* DEF SEG */
	if (TK != TK_ID) qerr(E_SYNTAX);
	p->id = T[pc].v; p->b = T[pc].b; p->isfunc = kind != B_SUB; p->deffn = kind == B_DEF;
	p->t = (uint8_t)default_type(p->id); pc++;
	if (accept('(')) {
		while (!accept(')')) {
			if (p->np >= 40) qerr(E_SYNTAX);
			struct Param *a = &p->pa[p->np];
			if (accept(K_BYVAL)) a->byval = 1;
			if (TK != TK_ID) qerr(E_SYNTAX);
			a->id = T[pc].v; pc++;
			if (TK == '(') { pc++; expect(')'); a->arr = 1; }
			a->t = (uint8_t)default_type(a->id);
			if (accept(K_AS)) { int t, rt, fix; parse_as(&t, &rt, &fix); a->t = (uint8_t)t; a->rt = (int16_t)rt; a->fix = fix; if (t == T_FIX) a->t = T_STR; }
			p->np++;
			if (!accept(',')) { expect(')'); break; }
		}
	}
	if (kind == B_DEF && accept('=')) { p->expr = pc; p->body = -1; }
	else { if (accept(K_STATIC)) p->isstatic = 1; if (!accept(':')) to_eol(); p->body = pc; }   /* 2026-12-13: SUB X: ...: END SUB on one line */
	if (procof[p->id] >= 0) qerr(E_DUPDEF);
	procof[p->id] = nprocs++;
	pc = save;
}
static void structure(void) {
	jmp = qalloc(sizeof(int32_t) * (uint64_t)nt); jend = qalloc(sizeof(int32_t) * (uint64_t)nt);
	line_label = qalloc(sizeof(int32_t) * (uint64_t)nt);
	struct Blk *st = qalloc(sizeof(struct Blk) * 256); int n = 0; int32_t *link = qalloc(sizeof(int32_t) * (uint64_t)nt);
	int sl_if = 0;                     /* a single-line IF on this line: its ELSE is not a block's */
	int32_t numbered = 0;
	for (int32_t i = 0; i < nt; i++) {
		for (int32_t l = 0; l < nlabels; l++) if (labels[l].tok == i && is_digit(names[labels[l].id].s[0])) { const char *s = names[labels[l].id].s; numbered = 0; while (*s) numbered = numbered * 10 + (*s++ - '0'); }
		line_label[i] = numbered;
		int k = T[i].k;
		if (k == TK_EOL) { sl_if = 0; continue; }
		if (!stmt_start_at(i)) continue;
		stmt_pc = i;
		#define NEED(kd) do { if (!n || st[n - 1].kind != (kd)) { pc = i; qerr(E_BLOCK); } } while (0)
		switch (k) {
		case K_IF: {
			int32_t j = i; while (T[j].k != K_THEN && T[j].k != K_GOTO && T[j].k != TK_EOL) j++;
			if (T[j].k == K_THEN && T[j + 1].k == TK_EOL) { if (n >= 256) qerr(E_BLOCK); st[n].kind = B_IF; st[n].tok = i; st[n].last = i; st[n].ex = 0; n++; }
			else sl_if = 1;
			break; }
		case K_ELSEIF: NEED(B_IF); jmp[st[n - 1].last] = i; st[n - 1].last = i; link[i] = st[n - 1].ex; st[n - 1].ex = i; break;
		case K_ELSE:
			if (sl_if || T[i - 1].k == K_THEN || T[i - 1].k == K_ELSE) break;
			if (T[i - 1].k != TK_EOL && T[i - 1].k != ':') break;
			NEED(B_IF); jmp[st[n - 1].last] = i; st[n - 1].last = i; link[i] = st[n - 1].ex; st[n - 1].ex = i; break;
		case K_FOR: case K_WHILE: case K_DO:
			if (n >= 256) qerr(E_BLOCK);
			st[n].kind = k == K_FOR ? B_FOR : k == K_WHILE ? B_WHILE : B_DO; st[n].tok = i; st[n].ex = 0; n++; break;
		case K_NEXT: {
			int32_t j = i + 1;
			if (T[j].k != TK_ID) { NEED(B_FOR); n--; jmp[st[n].tok] = j; for (int32_t e = st[n].ex; e; e = link[e]) jmp[e] = T[e].k == TK_ID ? i : j; break; }
			for (;;) {
				NEED(B_FOR); n--; jmp[st[n].tok] = j + 1; for (int32_t e = st[n].ex; e; e = link[e]) { if (T[e].k == TK_ID && j != i + 1) { pc = e; qerr(E_BLOCK); } jmp[e] = T[e].k == TK_ID ? i : j + 1; }
				if (T[j + 1].k == ',' && T[j + 2].k == TK_ID) j += 2; else break;
			}
			break; }
		case K_WEND: NEED(B_WHILE); n--; jmp[st[n].tok] = i; jmp[i] = st[n].tok; for (int32_t e = st[n].ex; e; e = link[e]) jmp[e] = T[e].k == TK_ID ? i : i + 1; break;
		case K_LOOP: NEED(B_DO); n--; jmp[st[n].tok] = i; jmp[i] = st[n].tok; for (int32_t e = st[n].ex; e; e = link[e]) jmp[e] = i; break;
		case K_SELECT: if (n >= 256) qerr(E_BLOCK); st[n].kind = B_SELECT; st[n].tok = i; st[n].last = i; st[n].ex = 0; n++; break;
		case K_CASE: NEED(B_SELECT); jmp[st[n - 1].last] = i; st[n - 1].last = i; link[i] = st[n - 1].ex; st[n - 1].ex = i; break;
		case TK_ID: if (!mas_continue(i)) break;       /* CONTINUE FOR, DO, WHILE */
			/* fall through */
		case K_EXIT: {
			int want = T[i + 1].k == K_FOR ? B_FOR : T[i + 1].k == K_DO ? B_DO : T[i + 1].k == K_WHILE ? B_WHILE : 0;
			if (!want) break;
			int b = n - 1; while (b >= 0 && st[b].kind != want) b--;
			if (b < 0) { pc = i; qerr(E_BLOCK); }
			link[i] = st[b].ex; st[b].ex = i; for (int q = b + 1; q < n; q++) { if (st[q].kind == B_SELECT) jend[i]++; else if (st[q].kind == B_FOR) jend[i] += 0x10000; }   /* the SELECT CASE and FOR it leaves open */
			break; }
		case K_SUB: case K_FUNCTION:
			if (i && (T[i - 1].k == K_DECLARE || T[i - 1].k == K_EXIT || T[i - 1].k == K_END)) break;
			if (n) { pc = i; qerr(E_BLOCK); }
			make_proc(i, k == K_SUB ? B_SUB : B_FUNC);
			st[n].kind = k == K_SUB ? B_SUB : B_FUNC; st[n].tok = i; st[n].ex = 0; n++; break;
		case K_DEF:
			if (T[i + 1].k != TK_ID) break;
			make_proc(i, B_DEF);
			if (procs[nprocs - 1].body < 0) { int32_t j = i; while (T[j].k != TK_EOL && T[j].k != TK_END) j++; jmp[i] = j; procs[nprocs - 1].end = j; }
			else { st[n].kind = B_DEF; st[n].tok = i; st[n].ex = 0; n++; }
			break;
		case K_TYPE: if (n >= 256) qerr(E_BLOCK); st[n].kind = B_TYPE; st[n].tok = i; st[n].ex = 0; n++; break;
		case K_END: {
			int w = T[i + 1].k;
			if (w == K_IF) { NEED(B_IF); n--; jmp[st[n].last] = i; jend[st[n].tok] = i; for (int32_t e = st[n].ex; e; e = link[e]) jend[e] = i; }
			else if (w == K_SELECT) { NEED(B_SELECT); n--; jmp[st[n].last] = i; jend[st[n].tok] = i; for (int32_t e = st[n].ex; e; e = link[e]) jend[e] = i; }
			else if (w == K_SUB || w == K_FUNCTION || w == K_DEF) {
				NEED(w == K_SUB ? B_SUB : w == K_FUNCTION ? B_FUNC : B_DEF); n--;
				jmp[st[n].tok] = i;
				procs[nprocs - 1].end = i;
			} else if (w == K_TYPE) { NEED(B_TYPE); n--; jmp[st[n].tok] = i; make_type(st[n].tok, i); }
			break; }
		}
		#undef NEED
	}
	if (n) { pc = st[n - 1].tok; stmt_pc = pc; qfree(st); qerr(st[n - 1].kind == B_FOR ? E_FOR_SIN_NEXT : st[n - 1].kind == B_WHILE ? E_WHILE : E_BLOCK); }
	qfree(st); qfree(link);
}

/* ---- Calls ---- */
struct Arg { LV lv; int byref; V val; Arr *arr; };
static void run_loop(void);
static void read_args(Proc *p, struct Arg *a, int paren) {
	int i = 0;
	if (paren) { if (!accept('(')) { if (p->np) qerr(E_ARGS); return; } if (accept(')')) { if (p->np) qerr(E_ARGS); return; } }
	else if (at_end()) { if (p->np) qerr(E_ARGS); return; }
	for (;;) {
		if (i >= p->np) qerr(E_ARGS);
		struct Arg *g = &a[i]; mset(g, 0, sizeof *g);
		if (p->pa[i].arr) {
			if (TK != TK_ID) qerr(E_TYPE);
			int32_t id = T[pc].v; pc++;
			if (accept('(')) expect(')');
			Arr *ar = arr_find(id);
			if (!ar) { int32_t lb[1] = {option_base}, ub[1] = {10}; ar = arr_make(id, default_type(id), 0, 0, 1, lb, ub); }
			g->arr = ar;
		} else if (TK == TK_ID && !mas_here() && !isconst[T[pc].v] && !p->pa[i].byval && !(procof[T[pc].v] >= 0 && procs[procof[T[pc].v]].isfunc && !arr_find(T[pc].v))) {
			int32_t save = pc; LV l; parse_lv(&l);
			if (TK == ',' || TK == ')' || (!paren && at_end())) { g->lv = l; g->byref = 1; }
			else { pc = save; g->val = eval(); }
		} else g->val = eval();
		i++;
		if (accept(',')) continue;
		break;
	}
	if (paren) expect(')');
	if (i != p->np) qerr(E_ARGS);
}
static int same_kind(const LV *l, const struct Param *pa) {
	int t = l->t == T_FIX ? T_STR : l->t;
	return t == pa->t && (t != T_REC || l->rt == pa->rt) && l->t != T_FIX;
}
static void bind(Proc *p, Frame *nf, struct Arg *a) {
	for (int i = 0; i < p->np; i++) {
		struct Param *pa = &p->pa[i];
		if (p->deffn) nf->where[pa->id] = W_PARAM;
		if (pa->arr) { if (nf->arrs[pa->id] && nf->arrs[pa->id]->owned) { arr_free(nf->arrs[pa->id]); qfree(nf->arrs[pa->id]); } nf->arrs[pa->id] = a[i].arr; continue; }
		if (nf->vars[pa->id]) { var_free(nf->vars[pa->id]); nf->vars[pa->id] = 0; }
		if (a[i].byref && same_kind(&a[i].lv, pa)) {
			Var *v = qalloc(sizeof(Var)); v->byref = 1; v->ref = a[i].lv; v->t = a[i].lv.t; nf->vars[pa->id] = v;
		} else {
			Var *v = var_new(pa->t, pa->rt, pa->fix);
			V val = a[i].byref ? lv_get(&a[i].lv) : a[i].val;
			LV l = var_lv(v); lv_set(&l, &val);
			nf->vars[pa->id] = v;
		}
	}
}
static V call_proc(Proc *p, int paren) {
	struct Arg a[40];
	if (p->deffn && p->body < 0) {
		read_args(p, a, 1 && p->np);
		Frame nf; frame_init(&nf); nf.p = p; nf.deffn = 1;
		Frame *of = F; F = &nf;
		bind(p, &nf, a);
		int32_t save = pc; pc = p->expr;
		V r = eval();
		pc = save; F = of; frame_free(&nf);
		if (r.t == T_STR ? p->t != T_STR : p->t == T_STR) { vfree(&r); qerr(E_TYPE); }
		if (r.t != T_STR) r = vnum(fit(r.n, p->t), p->t);
		return r;
	}
	read_args(p, a, paren);
	if (++call_depth > 600) { call_depth = 0; qerr(E_STACK); }
	Frame nfl, *nf = &nfl;
	if (p->isstatic) { if (!p->sf_ready) { frame_init(&p->sf); p->sf.p = p; p->sf_ready = 1; } nf = &p->sf; }
	else { frame_init(nf); nf->p = p; }
	nf->deffn = p->deffn;
	Frame *of = F;
	bind(p, nf, a);
	if (p->isfunc) { if (nf->vars[p->id]) var_free(nf->vars[p->id]); nf->vars[p->id] = var_new(p->t, 0, 0); }
	int32_t save = pc, ssave = stmt_pc; int fsave = nfor, gsave = ngos, ssel = nsel;
	F = nf; pc = p->body;
	run_loop();
	V r = vnum(0, T_INT);
	if (p->isfunc) { LV l = var_lv(nf->vars[p->id]); r = lv_get(&l); }
	F = of; pc = save; stmt_pc = ssave; nfor = fsave; ngos = gsave;
	while (nsel > ssel) { nsel--; vfree(&selv[nsel]); }
	/* 2026-12-13: an array parameter is the caller's: it must not be freed with this frame (it was, and a
	 * recursive SUB with a() crashed on the second free) */
	for (int i = 0; i < p->np; i++) if (p->pa[i].arr) nf->arrs[p->pa[i].id] = 0;
	if (!p->isstatic) frame_free(nf);
	else for (int i = 0; i < p->np; i++) { Var **v = &nf->vars[p->pa[i].id]; if (*v) { var_free(*v); *v = 0; } if (p->pa[i].arr) nf->arrs[p->pa[i].id] = 0; }
	call_depth--;
	return r;
}
static V call_function(Proc *p) { return call_proc(p, 1); }

/* ---- Assignment and the simple statements ---- */
static int op_eq(int k) { return k == '+' || k == '-' || k == '*' || k == '/' || k == '\\' || k == '^'; }
static void stmt_assign(void) {
	LV l; parse_lv(&l);
	int op = 0; if (op_eq(TK) && T[pc + 1].k == '=') { op = TK; pc++; }     /* += -= *= /= \= ^= (2026-12-20) */
	expect('=');
	if (l.t == T_REC) {          /* a whole record from another of the same type (2026-12-20: gave an error) */
		LV o; parse_lv(&o); if (op || o.t != T_REC || o.rt != l.rt) qerr(E_TYPE);
		mmove(l.b, o.b, (uint64_t)rtypes[l.rt].size); return;
	}
	V v = eval();
	if (op) v = arith(op, lv_get(&l), v);
	lv_set(&l, &v);
}
static void stmt_mid_assign(void) {
	expect('('); LV l; parse_lv(&l); expect(','); int32_t st = eval_lng(), len = -1;
	if (accept(',')) len = eval_lng();
	expect(')'); expect('=');
	QS *r = eval_str();
	if (l.t != T_STR && l.t != T_FIX) { qfree(r); qerr(E_TYPE); }
	char *d = l.t == T_STR ? (*l.s)->d : (char *)l.b; int32_t n = l.t == T_STR ? (*l.s)->len : l.fix;
	if (st < 1 || st > n) { qfree(r); qerr(E_ILLEGAL); }
	if (len < 0 || len > r->len) len = r->len;
	if (len > n - st + 1) len = n - st + 1;
	mcpy(d + st - 1, r->d, (uint64_t)len); qfree(r);
}
static void stmt_lrset(int right) {
	LV l; parse_lv(&l); expect('='); V v = eval();
	if (l.t == T_REC) { qerr(E_TYPE); }
	QS *s = need_str(&v);
	char *d; int32_t n;
	if (l.t == T_FIX) { d = (char *)l.b; n = l.fix; }
	else if (l.t == T_STR) { d = (*l.s)->d; n = (*l.s)->len; }
	else { qfree(s); qerr(E_TYPE); return; }
	int32_t k = s->len < n ? s->len : n;
	mset(d, ' ', (uint64_t)n);
	mcpy(right ? d + n - k : d, s->d, (uint64_t)k);
	qfree(s);
}
static void dim_one(int redim, int shared) {
	if (TK != TK_ID) qerr(E_SYNTAX);
	int32_t id = T[pc].v; int is_arr = T[pc].f; pc++;
	int32_t lb[8], ub[8]; int nd = 0;
	if (is_arr) {
		expect('(');
		if (!accept(')')) {
			do {
				if (nd >= 8) qerr(E_SUBSCRIPT);
				int32_t a = eval_lng();
				if (accept(K_TO)) { lb[nd] = a; ub[nd] = eval_lng(); } else { lb[nd] = option_base; ub[nd] = a; }
				nd++;
			} while (accept(','));
			expect(')');
		}
	}
	int t = default_type(id), rt = 0, fix = 0;
	if (accept(K_AS)) parse_as(&t, &rt, &fix);
	if (shared && F == &G) gshared[id] = 1;
	if (is_arr) {
		if (!nd) return;          /* DIM a() : declared, sized later by REDIM */
		Arr *a = arr_make(id, t, rt, fix, nd, lb, ub);
		a->dyn = redim || 1;
		(void)a;
	} else {
		Frame *f = scope_for(id);
		if (f->vars[id] && !redim) {
			Var *v = f->vars[id];
			if (v->t != t || v->rt != rt || v->fix != fix) qerr(E_DUPDEF);
			return;
		}
		if (f->vars[id]) var_free(f->vars[id]);
		f->vars[id] = var_new(t, rt, fix);
	}
}
static void stmt_dim(int redim) {
	int shared = 0;
	if (accept(K_SHARED)) shared = 1;
	if (redim && accept(K_SHARED)) shared = 1;
	do dim_one(redim, shared); while (accept(','));
}
static void stmt_erase(void) {
	do {
		if (TK != TK_ID) qerr(E_SYNTAX);
		Arr *a = arr_find(T[pc].v); pc++;
		if (!a) qerr(E_ILLEGAL);
		if (a->dyn) arr_free(a);
		else if (is_num(a->t)) mset(a->n, 0, (uint64_t)a->cnt * 8);
		else if (a->t == T_STR) { for (int64_t i = 0; i < a->cnt; i++) { qfree(a->s[i]); a->s[i] = 0; } }
		else { mset(a->b, 0, (uint64_t)a->cnt * (uint64_t)a->esz); if (a->t == T_FIX) mset(a->b, ' ', (uint64_t)a->cnt * (uint64_t)a->esz); else for (int64_t i = 0; i < a->cnt; i++) rec_init(a->b + i * a->esz, a->rt); }
	} while (accept(','));
}
static void stmt_shared_static(int stat) {
	do {
		if (TK != TK_ID) qerr(E_SYNTAX);
		int32_t id = T[pc].v; int arr = T[pc].f; pc++;
		if (arr) { expect('('); expect(')'); }
		int t = default_type(id), rt = 0, fix = 0, has_as = 0;
		if (accept(K_AS)) { parse_as(&t, &rt, &fix); has_as = 1; }
		if (F == &G) continue;
		F->where[id] = (uint8_t)(stat ? W_STATIC : W_GLOBAL);
		if (stat && !arr && !F->p->sf_ready) { frame_init(&F->p->sf); F->p->sf.p = F->p; F->p->sf_ready = 1; }
		if (stat && !arr && !F->p->sf.vars[id]) F->p->sf.vars[id] = var_new(t, rt, fix);
		(void)has_as;
	} while (accept(','));
}
static void stmt_const(void) {
	do {
		if (TK != TK_ID) qerr(E_SYNTAX);
		int32_t id = T[pc].v; pc++;
		expect('=');
		V v = eval();
		int t = names[id].suf;
		if (t && t != T_STR) v = vnum(fit(need_num(&v), t), t);
		if (t == T_STR && v.t != T_STR) qerr(E_TYPE);
		if (isconst[id]) vfree(&consts[id]);
		consts[id] = v; isconst[id] = 1;
	} while (accept(','));
}
static void stmt_swap(void) {
	LV a, b; parse_lv(&a); expect(','); parse_lv(&b);
	if ((a.t == T_STR) != (b.t == T_STR) || (is_num(a.t) && a.t != b.t)) qerr(E_TYPE);
	if (a.t == T_STR && b.t == T_STR) { QS *t = *a.s; *a.s = *b.s; *b.s = t; return; }
	if (a.t == T_REC || a.t == T_FIX) {
		int n = type_size(a.t, a.rt, a.fix); if (n != type_size(b.t, b.rt, b.fix)) qerr(E_TYPE);
		uint8_t tmp[256]; for (int o = 0; o < n; o += 256) { int k = n - o < 256 ? n - o : 256; mcpy(tmp, a.b + o, (uint64_t)k); mcpy(a.b + o, b.b + o, (uint64_t)k); mcpy(b.b + o, tmp, (uint64_t)k); }
		return;
	}
	V x = lv_get(&a), y = lv_get(&b); lv_set(&a, &y); lv_set(&b, &x);
}
/* READ: the DATA item as the variable's type wants it. */
static void stmt_read(void) {
	do {
		LV l; parse_lv(&l);
		if (data_next >= ndata) qerr(E_DATA);
		QS *d = datas[data_next];
		V v;
		if (l.t == T_STR || l.t == T_FIX) v = vstr(qs_dup(d));
		else {
			if (dataq[data_next]) qerr(E_SYNTAX);
			int used, ty; double n = parse_num(d->d, d->len, &used, &ty);
			for (int32_t i = used; i < d->len; i++) if (d->d[i] != ' ') qerr(E_SYNTAX);
			v = vnum(n, T_DBL);
		}
		data_next++;
		lv_set(&l, &v);
	} while (accept(','));
}
static void stmt_restore(void) {
	if (at_end()) { data_next = 0; return; }
	int32_t t = label_target();
	for (int32_t i = t; i < nt; i++) if (T[i].k == K_DATA) { data_next = T[i].v; return; }
	data_next = ndata;
}

/* INPUT [;] ["prompt" ;|,] var, var... : a line split at commas; a wrong number asks again. */
static int split_input(const QS *line, int want, QS **parts, uint8_t *quoted) {
	int n = 0; int32_t i = 0;
	for (;;) {
		while (i < line->len && line->d[i] == ' ') i++;
		int32_t s, e;
		if (i < line->len && line->d[i] == '"') {
			s = ++i; while (i < line->len && line->d[i] != '"') i++; e = i;
			if (i < line->len) i++;
			while (i < line->len && line->d[i] == ' ') i++;
			if (n < want) quoted[n] = 1;
		} else {
			s = i; while (i < line->len && line->d[i] != ',') i++; e = i;
			while (e > s && line->d[e - 1] == ' ') e--;
			if (n < want) quoted[n] = 0;
		}
		if (n < want) parts[n] = qs_new(line->d + s, e - s);
		n++;
		if (i < line->len && line->d[i] == ',') { i++; continue; }
		if (i < line->len) return -1;
		break;
	}
	return n;
}
static void stmt_input(void) {
	if (accept('#')) { int n = eval_int(); expect(','); file_input_items(n, 0); return; }
	int keep_line = accept(';');
	QS *prompt = 0; int qmark = 1;
	if (TK == TK_STR) {
		prompt = qs_dup(strs[T[pc].v]); pc++;
		if (accept(',')) qmark = 0; else expect(';');
	}
	int32_t vars_at = pc;
	LV lv[64]; int nv = 0;
	do { if (nv >= 64) qerr(E_SYNTAX); parse_lv(&lv[nv++]); } while (accept(','));
	int32_t after = pc;
	for (;;) {
		if (prompt) pr_out(prompt->d, prompt->len);
		if (qmark) pr_out("? ", 2);
		int cx0 = S.cx, cy0 = S.cy;
		QS *line = read_line();
		if (keep_line && !runner()) { S.cy = cy0; S.cx = cx0 + line->len; }
		QS *parts[64]; uint8_t q[64];
		int got = split_input(line, nv, parts, q);
		int ok = got == nv;
		V vals[64];
		for (int i = 0; i < nv && i < got; i++) {
			if (lv[i].t == T_STR || lv[i].t == T_FIX) { vals[i] = vstr(parts[i]); parts[i] = 0; }
			else {
				int used, ty; double x = parse_num(parts[i]->d, parts[i]->len, &used, &ty);
				for (int32_t j = used; j < parts[i]->len; j++) if (parts[i]->d[j] != ' ') ok = 0;
				if (q[i]) ok = 0;
				if (ok) {
					int t = lv[i].t; double lim = t == T_INT ? 32767 : t == T_LNG ? 2147483647.0 : 1e308;
					if (x > lim + 0.5 || x < -lim - 1.5) ok = 0;
				}
				vals[i] = vnum(x, T_DBL);
			}
		}
		for (int i = 0; i < got && i < nv; i++) qfree(parts[i]);
		qfree(line);
		if (!ok) {
			for (int i = 0; i < nv && i < got; i++) vfree(&vals[i]);
			pr_out("Redo from start", 15); pr_nl();
			continue;
		}
		for (int i = 0; i < nv; i++) lv_set(&lv[i], &vals[i]);
		break;
	}
	(void)vars_at; (void)after;
	qfree(prompt);
}
static void stmt_line_input(void) {
	if (accept('#')) { int n = eval_int(); expect(','); file_input_items(n, 1); return; }
	int keep_line = accept(';');
	if (TK == TK_STR) { QS *p = strs[T[pc].v]; pr_out(p->d, p->len); pc++; if (!accept(';')) expect(','); }
	LV l; parse_lv(&l);
	if (l.t != T_STR && l.t != T_FIX) qerr(E_TYPE);
	int cx0 = S.cx, cy0 = S.cy;
	QS *line = read_line();
	if (keep_line && !runner()) { S.cy = cy0; S.cx = cx0 + line->len; }
	V v = vstr(line); lv_set(&l, &v);
}

/* ---- Flow ---- */
static void do_next(void);
static void after_skip(void) { if (TK == ',') { pc++; do_next(); } }
static void for_push(const LV *l, double lim, double step, Arr *each) {
	/* a FOR on the same variable already open (a GOTO back into the loop) is replaced */
	for (int i = nfor - 1; i >= 0 && fors[i].f == F; i--) if (fors[i].lv.n == l->n && fors[i].lv.b == l->b && fors[i].lv.s == l->s) { nfor = i; break; }
	if (nfor >= 256) qerr(E_STACK);
	struct ForF *f = &fors[nfor++];
	f->lv = *l; f->lim = lim; f->step = step; f->body = pc; f->skip = jmp[stmt_pc]; f->f = F; f->each = each; f->at = 0;
}
static void stmt_for(void) {
	int each = mas_any && mas_each(); if (each) pc++;
	LV l; parse_lv(&l);
	if (each) {
		if (!mas_in()) qerr(E_SYNTAX);
		pc++; Arr *a = arr_arg(); V v = arr_at(a, 0); lv_set(&l, &v); for_push(&l, 0, 1, a); return;
	}
	if (!is_num(l.t)) qerr(E_TYPE);
	expect('=');
	V a = eval(); lv_set(&l, &a);
	expect(K_TO);
	double lim = fit(eval_num(), l.t == T_INT || l.t == T_LNG ? l.t : T_DBL), step = 1;
	if (accept(K_STEP)) step = fit(eval_num(), l.t == T_INT || l.t == T_LNG ? l.t : T_DBL);
	if (l.t == T_SNG) { lim = to_sng(lim); step = to_sng(step); }
	int32_t me = stmt_pc;
	double v = l.n ? *l.n : bin_get(l.b, l.t);
	if (step >= 0 ? v > lim : v < lim) { pc = jmp[me]; jumped = 1; if (TK == ',') { pc++; jumped = 0; do_next(); } return; }
	for_push(&l, lim, step, 0);
}
/* NEXT [v [, v...]]: from pc (after NEXT). */
static void do_next(void) {
	for (;;) {
		int idx = nfor - 1;
		if (TK == TK_ID) {
			LV l; parse_lv(&l);
			while (idx >= 0 && fors[idx].f == F && !(fors[idx].lv.n == l.n && fors[idx].lv.b == l.b && fors[idx].lv.s == l.s)) idx--;
			if (idx < 0 || fors[idx].f != F) qerr(E_NEXT_SIN_FOR);
		} else if (idx < 0 || fors[idx].f != F) qerr(E_NEXT_SIN_FOR);
		nfor = idx + 1;
		struct ForF *f = &fors[idx];
		if (f->each) {
			if (++f->at < f->each->cnt) { V e = arr_at(f->each, f->at); lv_set(&f->lv, &e); pc = f->body; return; }
			nfor = idx; if (accept(',')) continue;
			return;
		}
		double v = (f->lv.n ? *f->lv.n : bin_get(f->lv.b, f->lv.t)) + f->step;
		v = fit(v, f->lv.t);
		if (f->lv.n) *f->lv.n = v; else bin_put(f->lv.b, f->lv.t, v);
		if (f->step >= 0 ? v <= f->lim : v >= f->lim) { pc = f->body; return; }
		nfor = idx;
		if (accept(',')) continue;
		return;
	}
}
static int cond_true(void) { V v = eval(); double n = need_num(&v); return n != 0; }
static void stmt_if(void) {
	int c = cond_true();
	if (TK == K_GOTO) { pc++; if (c) go_to(label_target()); else { int32_t j = pc; pc = j; goto false_part; } return; }
	expect(K_THEN);
	if (TK == TK_EOL) {          /* block IF */
		if (c) return;
		int32_t at = stmt_pc;
		for (;;) {
			int32_t nx = jmp[at];
			if (T[nx].k == K_ELSEIF) {
				pc = nx + 1;
				if (cond_true()) {          /* the rest of the line runs too (2026-12-20: ELSEIF x THEN y = 1) */
					expect(K_THEN); if (TK == TK_NUM) { go_to(label_target()); return; }
					jumped = 1; return;
				}
				at = nx; continue;
			}
			if (T[nx].k == K_ELSE) { pc = nx + 1; jumped = 1; return; }
			pc = nx + 2; return;      /* END IF */
		}
	}
	if (c) {
		if (TK == TK_NUM) { go_to(label_target()); return; }
		jumped = 1; return;           /* the statements after THEN run next */
	}
false_part:
	{
		int depth = 0;
		while (T[pc].k != TK_EOL && T[pc].k != TK_END) {
			if (T[pc].k == K_IF) depth++;
			else if (T[pc].k == K_ELSE) { if (!depth) break; depth--; }
			pc++;
		}
		if (T[pc].k == K_ELSE) {
			pc++;
			if (TK == TK_NUM) { go_to(label_target()); return; }
			jumped = 1; return;
		}
	}
}
static int case_matches(V *sv) {
	if (accept(K_ELSE)) return 1;
	int hit = 0;
	do {
		int op = 0;
		if (accept(K_IS) || TK == '=' || TK == TK_NE || TK == '<' || TK == '>' || TK == TK_LE || TK == TK_GE) {
			op = TK; pc++;
			V b = eval(); V a = *sv; if (a.t == T_STR) a.s = qs_dup(a.s);
			if (rel_true(op, compare(&a, &b))) hit = 1;
			continue;
		}
		V lo = eval();
		if (accept(K_TO)) {
			V hi = eval();
			V a = *sv, a2 = *sv; if (a.t == T_STR) { a.s = qs_dup(a.s); a2.s = qs_dup(a2.s); }
			int c1 = compare(&a, &lo), c2 = compare(&a2, &hi);
			if (c1 >= 0 && c2 <= 0) hit = 1;
		} else {
			V a = *sv; if (a.t == T_STR) a.s = qs_dup(a.s);
			if (compare(&a, &lo) == 0) hit = 1;
		}
	} while (accept(','));
	return hit;
}
static void stmt_select(void) {
	expect(K_CASE);
	V v = eval();
	if (nsel >= 64) qerr(E_STACK);
	selv[nsel++] = v;
	int32_t c = jmp[stmt_pc];
	for (;;) {
		if (T[c].k == K_CASE) {
			pc = c + 1;
			if (case_matches(&selv[nsel - 1])) { to_stmt_end(); return; }
			c = jmp[c]; continue;
		}
		pc = c + 2; nsel--; vfree(&selv[nsel]); return;
	}
}
static void stmt_on(void) {
	if (accept(K_ERROR)) {
		expect(K_GOTO);
		if (TK == TK_NUM && T[pc].d == 0) { pc++; on_error = -1; if (in_handler) err_fatal = 1; return; }
		on_error = label_target(); return;
	}
	if (TK == K_TIMER || TK == K_KEY || TK == K_PLAY || TK == K_STRIG || TK == K_PEN || TK == K_COM) { stmt_on_event(); return; }
	int32_t n = eval_lng();
	if (n < 0 || n > 255) qerr(E_ILLEGAL);
	int gosub = 0;
	if (accept(K_GOSUB)) gosub = 1; else expect(K_GOTO);
	int32_t i = 1, target = -1;
	for (;;) {
		if (i == n) target = label_target(); else if (TK == TK_NUM || TK == TK_ID) pc++; else qerr(E_SYNTAX);
		i++;
		if (!accept(',')) break;
	}
	if (target < 0) return;
	if (gosub) { if (ngos >= 512) qerr(E_STACK); gos[ngos].ret = pc; gos[ngos].f = F; ngos++; }
	go_to(target);
}
static void stmt_resume(void) {
	if (!in_handler) qerr(E_RESUME);
	in_handler = 0; F = err_frame; err_num = 0;
	if (at_end() || (TK == TK_NUM && T[pc].d == 0)) { if (!at_end()) pc++; go_to(err_resume); return; }
	if (accept(K_NEXT)) {
		pc = err_resume;
		/* past the statement that failed: to its ':' or the line's end; a block IF's THEN ends a statement too */
		to_stmt_end();
		jumped = 0;
		return;
	}
	go_to(label_target());
}
