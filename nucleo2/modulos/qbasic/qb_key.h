/* Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
 * Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
 * Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
 * Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE. */
/* QBASIC: the keyboard. A ring of keys, INKEY$, INPUT$, the line editor INPUT uses, and the KEY(n) traps.
 * The runner (no screen) reads INPUT's lines from host->input and never waits for a key. */

static int kring[64], khead, ktail;
static const char *in_ptr;
static int runner(void) { return !H->present || H->input; }
static int key_trap(int k);               /* qb_run.h: ON KEY(n) */
static void keys_poll(void) {
	int k;
	while ((k = H->key()) >= 0) {
		if (key_trap(k)) continue;
		if (((khead + 1) & 63) != ktail) { kring[khead] = k; khead = (khead + 1) & 63; }
	}
}
static int key_pop(void) { keys_poll(); if (khead == ktail) return -1; int k = kring[ktail]; ktail = (ktail + 1) & 63; return k; }
static void check_stop(void) { if (H->stop && H->stop()) qerr(E_STOP); }
static void wait_a_moment(void) { scr_show(0); check_stop(); if (H->idle) H->idle(); }
static int key_wait(void) {
	if (runner()) return -1;
	S.cursor_on = 1;
	int k;
	while ((k = key_pop()) < 0) wait_a_moment();
	S.cursor_on = 0; S.dirty = 1;
	return k;
}
static QS *key_to_str(int k) {
	if (k < 0) return qs_new("", 0);
	if (k >= 0x100) { char b[2] = {0, (char)(k & 0xFF)}; return qs_new(b, 2); }
	char c = (char)k; return qs_new(&c, 1);
}
static QS *key_inkey(void) { scr_show(0); return key_to_str(key_pop()); }
static QS *key_chars(int count) {
	QS *r = qs_new(0, count); int n = 0;
	while (n < count) {
		if (runner()) {
			if (!in_ptr || !*in_ptr) qerr(E_NOINPUT);
			r->d[n++] = *in_ptr++;
			continue;
		}
		int k = key_wait();
		if (k >= 0x100) continue;
		r->d[n++] = (char)k;
	}
	return r;
}
/* One line typed at the cursor (Enter ends it), shown as it is typed. */
static QS *read_line(void) {
	if (runner()) {
		if (!in_ptr || !*in_ptr) qerr(E_NOINPUT);
		const char *e = in_ptr; while (*e && *e != '\n') e++;
		int n = (int)(e - in_ptr); if (n && in_ptr[n - 1] == '\r') n--;
		QS *r = qs_new(in_ptr, n);
		in_ptr = *e ? e + 1 : e;
		pr_out(r->d, r->len); scr_char('\n');
		return r;
	}
	char buf[256]; int n = 0;
	int c0 = S.cx, r0 = S.cy;
	for (;;) {
		int k = key_wait();
		if (k == 13) break;
		if (k == 27) {
			while (n) { n--; if (S.cx > 0) S.cx--; scr_put(' '); }
			continue;
		}
		if (k == 8) {
			if (n) { n--; if (S.cx > 0) S.cx--; else if (S.cy > 0) { S.cy--; S.cx = S.cols - 1; } scr_put(' '); }
			continue;
		}
		if (k >= 32 && k < 256 && n < 255) {
			buf[n++] = (char)k;
			if (S.cx >= S.cols) { scr_newline(); if (r0 > 0 && S.cy == S.bot) r0--; }
			scr_put(k); S.cx++;
		}
	}
	(void)c0;
	transcript(buf, n);
	scr_char('\n');
	return qs_new(buf, n);
}
