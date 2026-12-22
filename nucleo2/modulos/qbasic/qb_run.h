/* Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
 * Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
 * Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
 * Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE. */
/* QBASIC: running. The statement switch, event traps (ON TIMER, ON KEY), the run loop with ON ERROR, and qb_run. */

/* ---- Event traps ---- */
struct Trap { int32_t target; uint8_t state, pending; };      /* state: 0 off, 1 on, 2 stopped */
static struct Trap trap_timer, trap_key[32];
static double timer_every, timer_next;
static int any_trap;
static int key_trap(int k) {
	int n = 0;
	if (k >= 0x13B && k <= 0x144) n = k - 0x13B + 1;
	else if (k == 0x185) n = 30; else if (k == 0x186) n = 31;
	else if (k == 0x148) n = 11; else if (k == 0x14B) n = 12; else if (k == 0x14D) n = 13; else if (k == 0x150) n = 14;
	if (!n || trap_key[n].target < 0 || !trap_key[n].state) return 0;
	trap_key[n].pending = 1; any_trap = 1;
	return 1;
}
static void fire(struct Trap *t) {
	t->pending = 0;
	if (ngos >= 512) qerr(E_STACK);
	gos[ngos].ret = -pc - 1; gos[ngos].f = F; ngos++;   /* negative: RETURN goes back to the start of this statement */
	t->state = 2;                                /* stopped while its routine runs (QBasic does the same) */
	pc = t->target;
}
static struct Trap *firing;
static void check_events(void) {
	if (!any_trap || F != &G || in_handler) return;
	if (trap_timer.target >= 0 && trap_timer.state == 1 && timer_every > 0) {
		double now = timer_now();
		if (now < timer_next - 86400.0 / 2) timer_next -= 86400;          /* midnight */
		if (now >= timer_next) { timer_next = now + timer_every; firing = &trap_timer; fire(&trap_timer); return; }
	}
	for (int i = 1; i < 32; i++) if (trap_key[i].pending && trap_key[i].state == 1) { firing = &trap_key[i]; fire(&trap_key[i]); return; }
}
static void stmt_on_event(void) {
	int k = TK; pc++;
	struct Trap *t = 0; double every = 0;
	expect('(');
	double n = eval_num();
	expect(')');
	if (k == K_TIMER) { t = &trap_timer; every = n; if (n < 1 || n > 86400) qerr(E_ILLEGAL); }
	else if (k == K_KEY) { int i = (int)n; if (i < 1 || i > 31) qerr(E_ILLEGAL); t = &trap_key[i]; }
	expect(K_GOSUB);
	int32_t target = -1;
	if (TK == TK_NUM && T[pc].d == 0) pc++; else target = label_target();
	if (!t) return;                    /* ON PLAY / STRIG / PEN / COM: accepted, never fire */
	t->target = target;
	if (k == K_TIMER) { timer_every = every; timer_next = timer_now() + every; }
	any_trap = 1;
}
static void trap_state(struct Trap *t) {
	if (accept(K_ON)) { t->state = 1; if (t == &trap_timer) timer_next = timer_now() + timer_every; }
	else if (accept(K_OFF)) { t->state = 0; t->pending = 0; }
	else if (accept(K_STOP)) t->state = 2;
	else qerr(E_SYNTAX);
	any_trap = 1;
}
static void stmt_key(void) {
	if (accept('(')) {
		int n = eval_int(); expect(')');
		if (n == 0) { for (int i = 1; i < 32; i++) { int32_t save = pc; trap_state(&trap_key[i]); if (i < 31) pc = save; } return; }
		if (n < 1 || n > 31) qerr(E_ILLEGAL);
		trap_state(&trap_key[n]); return;
	}
	to_stmt_end();                     /* KEY ON / OFF / LIST / KEY n, "text": the soft-key line; nothing to show */
}

/* ---- One statement ---- */
static int run_again;
/* SHELL "B", RUN "B", CHAIN "B": the program B.BAS runs (in its own copy of QBASIC) and this one waits for it;
 * LANZAR "B": B runs in a new QBASIC window and this one goes on (Ctrl+Tab goes from one to the other). */
static void other_program(int op) {
	QS *s = eval_str(); char nm[96]; int n = s->len < 90 ? s->len : 90;
	for (int i = 0; i < n; i++) nm[i] = s->d[i]; nm[n] = 0;
	qfree(s);
	while (n && nm[n - 1] == ' ') nm[--n] = 0;
	if (!n) qerr(E_ILLEGAL);
	if (!H->window) qerr(E_ILLEGAL);
	int r = H->window(op, nm);
	if (r == -1) qerr(E_NOTFOUND);
	if (r < -1) qerr(E_MEMORY);
	if (H->present && S.mode >= 0) scr_show(1);       /* our screen again, after the other program's */
}
static void clear_all(void) {
	for (int32_t i = 0; i < nnames; i++) {
		if (G.vars[i]) {            /* what was declared keeps its type (2026-12-20: COMMON x AS STRING, then CLEAR) */
			Var *v = G.vars[i]; int t = v->t, rt = v->rt, fix = v->fix; G.vars[i] = 0;
			if (v->byref) t = default_type(i);
			var_free(v); if (t != default_type(i)) G.vars[i] = var_new(t, rt, fix);
		}
		if (G.arrs[i] && G.arrs[i]->owned && G.arrs[i]->cnt) { arr_free(G.arrs[i]); arr_alloc(G.arrs[i]); }      /* empty, but there */
	}
	files_close_all(); nfor = 0; ngos = 0; while (nsel) vfree(&selv[--nsel]); data_next = 0;
}
static void stmt_randomize(void) {
	double n = at_end() ? timer_now() : eval_num();
	uint64_t u; mcpy(&u, &n, 8);
	uint32_t hi = (uint32_t)(u >> 32);
	rnd_seed = (rnd_seed & 0xFF) | (((hi >> 16) ^ (hi & 0xFFFF)) & 0xFFFF) << 8;
}
static void stmt_sleep(void) {
	double n = at_end() ? 0 : eval_num();
	if (runner()) return;
	uint64_t end = H->ms() + (uint64_t)(n * 1000);
	keys_poll(); int had = khead != ktail;
	if (had) ktail = khead;
	for (;;) {
		keys_poll();
		if (khead != ktail) break;
		if (n > 0 && H->ms() >= end) break;
		if (any_trap && F == &G) { int fired = 0; for (int i = 1; i < 32; i++) if (trap_key[i].pending) fired = 1; if (fired) break; }
		wait_a_moment();
	}
}
static void stmt_locate(void) {
	int row = -1, col = -1, cur = -1;
	if (!at_end() && TK != ',') row = eval_int();
	if (accept(',')) { if (!at_end() && TK != ',') col = eval_int();
		if (accept(',')) { if (!at_end() && TK != ',') cur = eval_int();
			while (accept(',')) if (!at_end() && TK != ',') eval_int(); } }
	if (row != -1) { if (row < 1 || row > S.rows) qerr(E_ILLEGAL); S.cy = row - 1; }
	if (col != -1) { if (col < 1 || col > S.cols) qerr(E_ILLEGAL); S.cx = col - 1; }
	(void)cur;
}
static void exec_stmt(void) {
	int k = TK;
	if (k == TK_ID) {
		if (mas_any && xof[T[pc].b] && mas_stmt()) return;
		int32_t pi = procof[T[pc].v];
		if (pi >= 0 && !procs[pi].isfunc && T[pc + 1].k != '=') { pc++; call_proc(&procs[pi], 0); return; }
		stmt_assign(); return;
	}
	pc++;
	switch (k) {
	case K_LET: stmt_assign(); return;
	case K_PRINT: stmt_print(); return;
	case K_LPRINT: pr_file = -1; print_items(); pr_file = 0; return;
	case K_WRITE: stmt_write(); return;
	case K_INPUT: stmt_input(); return;
	case K_LINE: if (accept(K_INPUT)) stmt_line_input(); else stmt_gfx(K_LINE); return;
	case K_IF: stmt_if(); return;
	case K_ELSEIF: case K_ELSE:
		if (jend[stmt_pc]) pc = jend[stmt_pc] + 2; else to_eol();
		return;
	case K_END:
		switch (TK) {
		case K_IF: case K_TYPE: pc++; return;
		case K_SELECT: pc++; if (nsel) vfree(&selv[--nsel]); return;
		case K_SUB: case K_FUNCTION: case K_DEF: pc++; returning = 1; return;
		}
		qerr(E_END); return;
	case K_FOR: stmt_for(); return;
	case K_NEXT: do_next(); return;
	case K_WHILE: if (!cond_true()) pc = jmp[stmt_pc] + 1; return;
	case K_WEND: go_to(jmp[stmt_pc]); return;
	case K_DO:
		if (TK == K_WHILE || TK == K_UNTIL) { int u = TK == K_UNTIL; pc++; int c = cond_true(); if (u ? c : !c) { pc = jmp[stmt_pc]; to_stmt_end(); } }
		return;
	case K_LOOP:
		if (TK == K_WHILE || TK == K_UNTIL) { int u = TK == K_UNTIL; pc++; int c = cond_true(); if (u ? c : !c) return; }
		go_to(jmp[stmt_pc]); return;
	case K_EXIT:
		if (TK == K_FOR || TK == K_DO || TK == K_WHILE) sel_drop(jend[stmt_pc]);   /* 2026-12-20: they stayed open, and 64 gave an error */
		switch (TK) {
		case K_WHILE: pc = jmp[stmt_pc]; return;
		case K_FOR: { int idx = nfor - 1; if (idx < 0 || fors[idx].f != F) qerr(E_NEXT_SIN_FOR); nfor = idx; pc = jmp[stmt_pc]; if (TK == ',') { pc++; do_next(); } return; }
		case K_DO: pc = jmp[stmt_pc]; to_stmt_end(); return;
		case K_SUB: case K_FUNCTION: case K_DEF: pc++; returning = 1; return;
		}
		qerr(E_SYNTAX); return;
	case K_SELECT: stmt_select(); return;
	case K_CASE: pc = jend[stmt_pc] + 2; if (nsel) vfree(&selv[--nsel]); return;
	case K_GOTO: go_to(label_target()); return;
	case K_GOSUB: { int32_t t = label_target(); if (ngos >= 512) qerr(E_STACK); gos[ngos].ret = pc; gos[ngos].f = F; ngos++; go_to(t); return; }
	case K_RETURN: {
		if (!ngos) qerr(E_RETURN);
		ngos--;
		if (firing && gos[ngos].ret < 0) { if (firing->state == 2) firing->state = 1; firing = 0; }
		if (!at_end()) { go_to(label_target()); return; }
		if (gos[ngos].ret < 0) go_to(-gos[ngos].ret - 1); else pc = gos[ngos].ret;
		return; }
	case K_ON: stmt_on(); return;
	case K_RESUME: stmt_resume(); return;
	case K_ERROR: { int n = eval_int(); if (n < 1 || n > 255) qerr(E_ILLEGAL); qerr(n); return; }
	case K_STOP: case K_SYSTEM: qerr(E_END); return;
	case K_DIM: stmt_dim(0); return;
	case K_REDIM: stmt_dim(1); return;
	case K_ERASE: stmt_erase(); return;
	case K_SHARED: stmt_shared_static(0); return;
	case K_STATIC: stmt_shared_static(1); return;
	case K_COMMON: {
		int sh = accept(K_SHARED);
		if (TK == '/') { pc++; if (TK == TK_ID) pc++; expect('/'); }
		do {
			if (TK != TK_ID) qerr(E_SYNTAX);
			int32_t id = T[pc].v; pc++;
			if (accept('(')) expect(')');
			if (accept(K_AS)) { int t, rt, fix; parse_as(&t, &rt, &fix); Frame *f = &G; if (!f->vars[id] && t != default_type(id)) f->vars[id] = var_new(t, rt, fix); }
			if (sh) gshared[id] = 1;
		} while (accept(','));
		return; }
	case K_CONST: stmt_const(); return;
	case K_OPTION: expect(K_BASE); option_base = eval_int(); if (option_base != 0 && option_base != 1) qerr(E_ILLEGAL); return;
	case K_DEFINT: case K_DEFLNG: case K_DEFSNG: case K_DEFDBL: case K_DEFSTR: to_stmt_end(); return;
	case K_DECLARE: to_eol(); return;
	case K_DATA: to_stmt_end(); return;
	case K_READ: stmt_read(); return;
	case K_RESTORE: stmt_restore(); return;
	case K_RANDOMIZE: stmt_randomize(); return;
	case K_SWAP: stmt_swap(); return;
	case K_TYPE: case K_SUB: case K_FUNCTION: pc = jmp[stmt_pc] + 2; return;
	case K_DEF:
		if (TK == K_SEG) { to_stmt_end(); return; }
		pc = jmp[stmt_pc]; if (T[pc].k == K_END) pc += 2;
		return;
	case K_CALL: {
		if (TK != TK_ID) qerr(E_SYNTAX);
		int32_t pi = procof[T[pc].v];
		if (pi < 0) qerr(E_LABEL);
		pc++; call_proc(&procs[pi], 1); return; }
	case K_CALLS: qerr(E_ILLEGAL); return;
	case K_CLS: { int w = at_end() ? -1 : eval_int(); if (w < -1 || w > 2) qerr(E_ILLEGAL); scr_cls(w); return; }
	case K_LOCATE: stmt_locate(); return;
	case K_SLEEP: stmt_sleep(); return;
	case K_MIDS: stmt_mid_assign(); return;
	case K_LSET: stmt_lrset(0); return;
	case K_RSET: stmt_lrset(1); return;
	case K_KEY: stmt_key(); return;
	case K_TIMER: trap_state(&trap_timer); return;
	case K_PLAY: if (TK == K_ON || TK == K_OFF || TK == K_STOP) { pc++; return; } stmt_snd(K_PLAY); return;
	case K_STRIG: case K_PEN: case K_COM: to_stmt_end(); return;
	case K_CLEAR: to_stmt_end(); clear_all(); return;
	case K_RUN: if (!at_end() && T[pc].k != TK_NUM) { other_program(QW_CALL); qerr(E_END); } run_again = 1; qerr(E_END); return;
	case K_CHAIN: other_program(QW_CALL); qerr(E_END); return;
	case K_SHELL: if (at_end()) return; other_program(QW_CALL); return;
	case K_LANZAR: other_program(QW_LAUNCH); return;
	case K_POKE: case K_ENVIRON: case K_TRON: case K_TROFF: case K_IOCTL:
		to_stmt_end(); return;
	case K_DATES: case K_TIMES: expect('='); { V v = eval(); vfree(&v); } return;
	}
	if (stmt_gfx(k) || stmt_snd(k) || stmt_file(k)) return;
	qerr(E_SYNTAX);
}

/* ---- The loop and its errors ---- */
static uint32_t steps;
static void step(void) {
	int k = TK;
	if (k == ':' || k == TK_EOL) { pc++; return; }
	if (k == TK_END) qerr(E_END);
	if ((++steps & 1023) == 0) { check_stop(); keys_poll(); if (!runner()) scr_show(0); }
	if (any_trap) { int32_t before = pc; check_events(); if (pc != before) return; }
	stmt_pc = pc; jumped = 0;
	exec_stmt();
	if (jumped) return;
	k = TK;
	if (k == ':' || k == TK_EOL) pc++;
	else if (k == K_ELSE || k == TK_END) {}
	else qerr(E_SYNTAX);
}
int qb_error_line;
static void set_message(int code) {
	const char *t = err_text(code); int n = 0;
	#define PUT(s) do { const char *q_ = (s); while (*q_ && n < 150) qb_message[n++] = *q_++; } while (0)
	if (code == E_STOP || code == E_NOINPUT) { PUT(t); }
	else {
		char b[16]; int k = 0, c = code; do { b[k++] = (char)('0' + c % 10); c /= 10; } while (c);
		/* 2026-12-15: errors of our own (no QBasic number) said "Error : ..." with an empty number. */
		PUT("Error");
		if (code < 0x7b) { PUT(" "); while (k) qb_message[n++] = b[--k]; }
		PUT(": ");
		PUT(t);
	}
	int line = stmt_pc >= 0 && stmt_pc < nt ? T[stmt_pc].line : 0;
	qb_error_line = line;
	if (line) {
		PUT(" en la linea ");
		char b[16]; int k = 0; do { b[k++] = (char)('0' + line % 10); line /= 10; } while (line);
		while (k && n < 158) qb_message[n++] = b[--k];
	}
	qb_message[n] = 0;
	#undef PUT
}
static int handle_error(Frame *lf, int ld) {
	F = lf; call_depth = ld;
	if (err_code == E_END || err_fatal) return 0;
	if (err_code == E_STOP || err_code == E_NOINPUT || on_error < 0 || in_handler) { set_message(err_code); err_fatal = 1; return 0; }
	err_num = err_code; err_label_line = line_label[stmt_pc]; err_resume = stmt_pc; err_frame = F;
	in_handler = 1; F = &G; pc = on_error;
	return 1;
}
static void run_loop(void) {
	qjb saved; mcpy(saved, jb_cur, sizeof saved);
	Frame *volatile lf = F; volatile int ld = call_depth;
	if (qsetjmp(jb_cur)) {
		if (!handle_error(lf, ld)) { mcpy(jb_cur, saved, sizeof saved); qlongjmp(jb_cur); }
	}
	while (!returning) step();
	returning = 0;
	mcpy(jb_cur, saved, sizeof saved);
}

/* ---- Everything back to its start (the module may run many programs) ---- */
static void reset_all(void) {
	chunks = 0; mset(freel, 0, sizeof freel); arena = 0; arena_left = 0; mem_used = 0;
	T = 0; nt = tcap = 0; strs = 0; nstrs = cstrs = 0; datas = 0; ndata = cdata = 0; dataq = 0;
	names = 0; nnames = cnames = 0; for (int i = 0; i < 4096; i++) nhash[i] = -1;
	labels = 0; nlabels = clabels = 0; rtypes = 0; nrtypes = 0;
	mset(&G, 0, sizeof G); F = &G; gshared = 0; consts = 0; isconst = 0;
	procs = 0; nprocs = 0; procof = 0;
	pc = stmt_pc = 0; jmp = jend = 0; option_base = 0;
	nfor = ngos = nsel = 0; returning = jumped = call_depth = 0;
	on_error = -1; err_resume = 0; in_handler = err_fatal = 0; err_frame = 0; data_next = 0; line_label = 0;
	err_num = 0; err_label_line = 0; rnd_seed = 0x50000; rnd_last = 0;
	mset(&S, 0, sizeof S); khead = ktail = 0; pr_file = 0;
	mset(&trap_timer, 0, sizeof trap_timer); mset(trap_key, 0, sizeof trap_key);
	trap_timer.target = -1; for (int i = 0; i < 32; i++) trap_key[i].target = -1;
	xof = 0; mas_any = 0; dics = 0; pr_cap = 0;
	any_trap = 0; firing = 0; steps = 0; timer_set = 0; qb_message[0] = 0; err_code = 0;
}
static void files_reset(void); static void snd_reset(void); static void gfx_reset(void);
int qb_run(const struct QbHost *host, const char *source, uint32_t bytes) {
	H = host;
	int code;
	do {
		run_again = 0;
		reset_all(); files_reset(); snd_reset(); gfx_reset();
		in_ptr = host->input;
		if (qsetjmp(jb_cur)) {
			code = err_code;
			if (code != E_END) { if (!qb_message[0]) set_message(code); }
			goto out;
		}
		lex(source, bytes);
		resolve_names();
		procof = qalloc(sizeof(int32_t) * (uint64_t)nnames); for (int32_t i = 0; i < nnames; i++) procof[i] = -1;
		gshared = qalloc((uint64_t)nnames); isconst = qalloc((uint64_t)nnames); consts = qalloc(sizeof(V) * (uint64_t)nnames);
		frame_init(&G); F = &G;
		mas_names();
		structure();
		scr_mode(0, 80); scr_show(1);
		pc = 0; stmt_pc = 0;
		run_loop();
		code = E_END;
out:
		files_close_all();
		if (H->present && S.mode >= 0) { S.cursor_on = 0; scr_show(1); }
		mem_all_free();
	} while (run_again && code == E_END);
	return code == E_END ? 0 : code;
}
