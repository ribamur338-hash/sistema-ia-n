/* Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
 * Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
 * Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
 * Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE. */
/* QBASIC: PRINT, PRINT USING, WRITE, and reading INPUT lines; to the screen or to a file. */

static void file_put(int n, const char *s, int len);   /* qb_file.h */
static int file_col(int n); static int file_width(int n);
static int pr_file;
struct Cap { char *d; int32_t n, room; };
static struct Cap *pr_cap;             /* FORMAT$: what would be printed goes here */
static void pr_out(const char *s, int n) {
	if (pr_cap) {
		if (pr_cap->n + n > pr_cap->room) { int32_t z = (pr_cap->n + n) * 2 + 64; char *t = qalloc((uint64_t)z); if (pr_cap->d) { mcpy(t, pr_cap->d, (uint64_t)pr_cap->n); qfree(pr_cap->d); } pr_cap->d = t; pr_cap->room = z; }
		mcpy(pr_cap->d + pr_cap->n, s, (uint64_t)n); pr_cap->n += n; return;
	}
	if (pr_file) { file_put(pr_file, s, n); return; }
	for (int i = 0; i < n; i++) scr_char((uint8_t)s[i]);
}
static int pr_col(void) { return pr_file ? file_col(pr_file) : S.cx; }
static int pr_width(void) { return pr_file ? file_width(pr_file) : S.cols; }
static void pr_nl(void) { if (pr_file) file_put(pr_file, "\r\n", 2); else scr_char('\n'); }
static void pr_spaces(int n) { while (n-- > 0) pr_out(" ", 1); }

/* ---- PRINT USING ---- */
static int using_field(const QS *f, int32_t i, int32_t *len) {   /* 1 = a field starts at i: string or number */
	char c = f->d[i]; int32_t n = f->len;
	if (c == '!' || c == '&') { *len = 1; return 1; }
	if (c == '\\') { int32_t j = i + 1; while (j < n && f->d[j] == ' ') j++; if (j < n && f->d[j] == '\\') { *len = j - i + 1; return 1; } return 0; }
	int32_t j = i;
	if (c == '+') j++;
	if (j + 1 < n && ((f->d[j] == '*' && f->d[j + 1] == '*') || (f->d[j] == '$' && f->d[j + 1] == '$'))) j += 2;
	if (j < n && f->d[j] == '$' && j > i && f->d[j - 1] == '*') j++;
	int any = j > i + (c == '+');
	while (j < n && (f->d[j] == '#' || f->d[j] == ',')) { j++; any = 1; }
	if (j < n && f->d[j] == '.' && (any || (j + 1 < n && f->d[j + 1] == '#'))) { j++; any = 1; while (j < n && f->d[j] == '#') j++; }
	if (!any) return 0;
	if (j + 3 < n && f->d[j] == '^' && f->d[j + 1] == '^' && f->d[j + 2] == '^' && f->d[j + 3] == '^') { j += 4; if (j < n && f->d[j] == '^') j++; }
	if (j < n && (f->d[j] == '+' || f->d[j] == '-') && c != '+') j++;
	*len = j - i; return 2;
}
static void using_number(const char *f, int32_t n, double v) {
	int lead_plus = 0, trail_plus = 0, trail_minus = 0, stars = 0, dollar = 0, comma = 0, ndig = 0, ndec = -1, expo = 0;
	int32_t i = 0;
	if (f[i] == '+') { lead_plus = 1; i++; }
	if (i + 1 < n && f[i] == '*' && f[i + 1] == '*') { stars = 1; ndig += 2; i += 2; if (i < n && f[i] == '$') { dollar = 1; i++; } }
	else if (i + 1 < n && f[i] == '$' && f[i + 1] == '$') { dollar = 1; ndig += 1; i += 2; }
	for (; i < n; i++) {
		char c = f[i];
		if (c == '#') { if (ndec >= 0) ndec++; else ndig++; }
		else if (c == ',') { if (ndec < 0) { comma = 1; ndig++; } }
		else if (c == '.') ndec = 0;
		else if (c == '^') expo++;
		else if (c == '+') trail_plus = 1;
		else if (c == '-') trail_minus = 1;
	}
	if (ndec < 0) ndec = 0;
	int neg = v < 0; double a = neg ? -v : v;
	char body[80]; int bn = 0;
	if (expo >= 4) {
		/* d.ddE+xx with the digits the field has */
		int lead = ndig - (neg && !lead_plus && !trail_plus && !trail_minus ? 1 : 0); if (lead < 1) lead = 1;
		int e = 0; LD m = a;
		if (a != 0) { char d[20]; int ex; digits_of(a, lead + ndec > 16 ? 16 : lead + ndec, d, &ex); e = ex - lead + 1; m = (LD)a / p10(e); }
		LD rr = m * p10(ndec) + 0.5L;          /* half away from zero, as PRINT USING does */
		uint64_t u = (uint64_t)rr; char dig[40]; int dn = 0;
		do { dig[dn++] = (char)('0' + u % 10); u /= 10; } while (u);
		while (dn < ndec + 1) dig[dn++] = '0';
		int ip = dn - ndec;
		if (neg && !trail_minus && !trail_plus) body[bn++] = '-'; else if (lead_plus) body[bn++] = '+';
		for (int k = 0; k < ip; k++) body[bn++] = dig[dn - 1 - k];
		if (ndec || 1) { if (ndec) { body[bn++] = '.'; for (int k = ip; k < dn; k++) body[bn++] = dig[dn - 1 - k]; } }
		body[bn++] = 'E'; body[bn++] = e < 0 ? '-' : '+'; int ae = e < 0 ? -e : e;
		if (expo == 5) body[bn++] = (char)('0' + ae / 100);
		body[bn++] = (char)('0' + ae / 10 % 10); body[bn++] = (char)('0' + ae % 10);
		if (trail_plus) body[bn++] = neg ? '-' : '+'; else if (trail_minus) body[bn++] = neg ? '-' : ' ';
		pr_out(body, bn); return;
	}
	LD rr = (LD)a * p10(ndec) + 0.5L;
	char dig[60]; int dn = 0; uint64_t u = rr > 1.8e19L ? 0 : (uint64_t)rr;
	do { dig[dn++] = (char)('0' + u % 10); u /= 10; } while (u && dn < 40);
	while (dn < ndec + 1) dig[dn++] = '0';
	int ip = dn - ndec;                     /* integer digits */
	char ints[80]; int in = 0;
	for (int k = 0; k < ip; k++) {
		ints[in++] = dig[dn - 1 - k];
		int left = ip - 1 - k;
		if (comma && left > 0 && left % 3 == 0) ints[in++] = ',';
	}
	if (ip == 1 && dig[dn - 1] == '0' && ndig == 0 && ndec > 0) in = 0;     /* ".50" when the field has no integer digits */
	char sign = 0;
	if (neg && !trail_minus && !trail_plus) sign = '-'; else if (lead_plus) sign = neg ? '-' : '+';
	int width = ndig + (lead_plus ? 1 : 0) + (dollar && !stars ? 1 : 0) + (stars && dollar ? 1 : 0);
	int need = in + (sign ? 1 : 0) + (dollar ? 1 : 0);
	if (!lead_plus && sign) width -= 0;
	int pad = width - need;
	if (pad < 0) { pr_out("%", 1); pad = 0; }
	for (int k = 0; k < pad; k++) body[bn++] = stars ? '*' : ' ';
	if (sign) body[bn++] = sign;
	if (dollar) body[bn++] = '$';
	for (int k = 0; k < in; k++) body[bn++] = ints[k];
	if (ndec) { body[bn++] = '.'; for (int k = ip; k < dn; k++) body[bn++] = dig[dn - 1 - k]; }
	else if (ndec == 0) { int dotted = 0; for (int32_t k = 0; k < n; k++) if (f[k] == '.') dotted = 1; if (dotted) body[bn++] = '.'; }
	if (trail_plus) body[bn++] = neg ? '-' : '+'; else if (trail_minus) body[bn++] = neg ? '-' : ' ';
	pr_out(body, bn);
}
/* Prints literal text of the format from *i up to the next field; returns 0 at the end of the format. */
static void using_literal(const QS *f, int32_t *i) {
	while (*i < f->len) {
		int32_t len;
		if (f->d[*i] == '_' && *i + 1 < f->len) { pr_out(f->d + *i + 1, 1); *i += 2; continue; }
		if (using_field(f, *i, &len)) return;
		pr_out(f->d + *i, 1); (*i)++;
	}
}
static void print_using(void) {
	QS *f = eval_str(); expect(';');
	int32_t i = 0; int any = 0, ended = 0;
	for (;;) {
		if (at_end()) break;
		using_literal(f, &i);
		if (i >= f->len) { if (!any && !ended) { qfree(f); qerr(E_ILLEGAL); } i = 0; using_literal(f, &i); if (i >= f->len) { qfree(f); qerr(E_ILLEGAL); } }
		int32_t len; int kind = using_field(f, i, &len);
		V v = eval(); any = 1;
		if (kind == 1) {
			QS *s = need_str(&v); char c = f->d[i];
			if (c == '!') pr_out(s->len ? s->d : " ", 1);
			else if (c == '&') pr_out(s->d, s->len);
			else { int32_t k = s->len < len ? s->len : len; pr_out(s->d, k); pr_spaces(len - k); }
			qfree(s);
		} else { double x = need_num(&v); using_number(f->d + i, len, v.t == T_SNG ? to_sng(x) : x); }
		i += len;
		if (accept(';') || accept(',')) { if (at_end()) { ended = 1; using_literal(f, &i); qfree(f); return; } continue; }
		break;
	}
	using_literal(f, &i);
	qfree(f);
	pr_nl();
}

/* ---- PRINT ---- */
static void print_value(V *v) {
	if (v->t == T_STR) { pr_out(v->s->d, v->s->len); vfree(v); return; }
	char b[48]; int n = 0;
	if (v->n >= 0) b[n++] = ' ';
	n += fmt_num(b + n, v->n, v->t);
	b[n++] = ' ';
	int w = pr_width();
	if (w > 0 && pr_col() > 0 && pr_col() + n > w) pr_nl();
	pr_out(b, n);
}
static void print_items(void) {
	if (accept(K_USING)) { print_using(); return; }
	int newline = 1;
	while (!at_end()) {
		newline = 1;
		if (TK == ';') { pc++; newline = 0; continue; }
		if (TK == ',') {
			pc++; newline = 0;
			int c = pr_col(), w = pr_width(), next = (c / 14 + 1) * 14;
			if (w > 0 && next >= w) pr_nl(); else pr_spaces(next - c);
			continue;
		}
		if (TK == K_TAB || TK == K_SPC) {
			int k = TK; pc++; expect('('); int32_t n = eval_lng(); expect(')');
			int w = pr_width();
			if (k == K_SPC) { if (n < 0) n = 0; if (w > 0) n %= w; pr_spaces(n); }
			else {
				if (n < 1) n = 1;
				if (w > 0) { n = (n - 1) % w + 1; }
				if (pr_col() > n - 1) pr_nl();
				pr_spaces(n - 1 - pr_col());
			}
			newline = 0;
			if (TK == ';') { pc++; }
			continue;
		}
		V v = eval(); print_value(&v);
	}
	if (newline) pr_nl();
}
static void stmt_print(void) {
	pr_file = 0;
	if (accept('#')) { pr_file = eval_int(); expect(','); }
	print_items();
	pr_file = 0;
}
static void write_value(V *v) {
	if (v->t == T_STR) { pr_out("\"", 1); pr_out(v->s->d, v->s->len); pr_out("\"", 1); vfree(v); return; }
	char b[48]; int n = fmt_num(b, v->n, v->t); pr_out(b, n);
}
static void stmt_write(void) {
	pr_file = 0;
	if (accept('#')) { pr_file = eval_int(); if (!at_end()) expect(','); }
	int first = 1;
	while (!at_end()) {
		if (!first) { expect(','); pr_out(",", 1); }
		first = 0;
		V v = eval(); write_value(&v);
	}
	pr_nl();
	pr_file = 0;
}
