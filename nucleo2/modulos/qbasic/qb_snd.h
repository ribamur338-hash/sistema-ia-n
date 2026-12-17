/* Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
 * Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
 * Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
 * Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE. */
/* QBASIC: sound. BEEP, SOUND and PLAY (the music macro language) as tones the host plays one after another.
 * PLAY waits for its music unless MB (background); PLAY(n) counts the notes still to sound. */

static uint64_t snd_end[64]; static int snd_n;           /* when each queued note ends */
static int pl_oct, pl_len, pl_tempo, pl_style, pl_back;   /* style: 8 normal 7/8, 0 legato, 6 staccato 3/4 */
static void snd_reset(void) { snd_n = 0; pl_oct = 4; pl_len = 4; pl_tempo = 120; pl_style = 7; pl_back = 0; }
static uint64_t snd_last(void) { uint64_t now = H->ms(), e = now; for (int i = 0; i < snd_n; i++) if (snd_end[i] > e) e = snd_end[i]; return e; }
static int snd_left(void) {
	uint64_t now = H->ms(); int k = 0;
	for (int i = 0; i < snd_n; i++) if (snd_end[i] > now) snd_end[k++] = snd_end[i];
	snd_n = k; return k;
}
static void tone(double hz, double ms) {
	if (ms < 1) return;
	snd_left();
	if (snd_n >= 64) { while (snd_left() >= 32) wait_a_moment(); }
	uint64_t start = snd_last();
	snd_end[snd_n++] = start + (uint64_t)ms;
	if (H->tone && !runner()) H->tone(hz > 0 ? (uint32_t)hz : 0, (uint32_t)ms);
}
static void snd_wait(void) { if (runner()) { snd_n = 0; return; } while (snd_left()) wait_a_moment(); }
static void play_note(double hz, int len, int dots) {
	double ms = 60000.0 * 4 / ((double)pl_tempo * len);
	double extra = ms; for (int d = 0; d < dots; d++) { extra /= 2; ms += extra; }
	if (hz <= 0) { tone(0, ms); return; }
	double on = pl_style == 0 ? ms : ms * pl_style / 8;
	tone(hz, on); if (ms > on) tone(0, ms - on);
}
static double note_hz(int n) { return 261.6255653 * (double)x_exp2(((LD)n - 37) / 12); }   /* N 37 = middle C (O3 C) */
static void play(const char *s, int n) {
	int i = 0;
	#define NUM(v) do { v = -1; while (i < n && s[i] == ' ') i++; if (i < n && is_digit(s[i])) { v = 0; while (i < n && is_digit(s[i])) v = v * 10 + (s[i++] - '0'); } } while (0)
	while (i < n) {
		int c = up(s[i++]), v;
		switch (c) {
		case ' ': case ';': break;
		case 'A': case 'B': case 'C': case 'D': case 'E': case 'F': case 'G': {
			static const int semi[7] = {9, 11, 0, 2, 4, 5, 7};
			int k = semi[c - 'A'];
			if (i < n && (s[i] == '#' || s[i] == '+')) { k++; i++; } else if (i < n && s[i] == '-') { k--; i++; }
			int len = pl_len; NUM(v); if (v > 0) { if (v > 64) qerr(E_ILLEGAL); len = v; }
			int dots = 0; while (i < n && s[i] == '.') { dots++; i++; }
			play_note(note_hz(pl_oct * 12 + k + 1), len, dots);
			break; }
		case 'N': { NUM(v); if (v < 0 || v > 84) qerr(E_ILLEGAL); int dots = 0; while (i < n && s[i] == '.') { dots++; i++; } play_note(v ? note_hz(v) : 0, pl_len, dots); break; }
		case 'O': NUM(v); if (v < 0 || v > 6) qerr(E_ILLEGAL); pl_oct = v; break;
		case '<': if (pl_oct > 0) pl_oct--; break;
		case '>': if (pl_oct < 6) pl_oct++; break;
		case 'L': NUM(v); if (v < 1 || v > 64) qerr(E_ILLEGAL); pl_len = v; break;
		case 'T': NUM(v); if (v < 32 || v > 255) qerr(E_ILLEGAL); pl_tempo = v; break;
		case 'P': { NUM(v); if (v < 1 || v > 64) qerr(E_ILLEGAL); int dots = 0; while (i < n && s[i] == '.') { dots++; i++; } play_note(0, v, dots); break; }
		case 'M':
			if (i >= n) qerr(E_ILLEGAL);
			c = up(s[i++]);
			if (c == 'N') pl_style = 7; else if (c == 'L') pl_style = 0; else if (c == 'S') pl_style = 6;
			else if (c == 'F') pl_back = 0; else if (c == 'B') pl_back = 1; else qerr(E_ILLEGAL);
			break;
		case 'X': break;
		default: qerr(E_ILLEGAL);
		}
	}
	#undef NUM
}
static int stmt_snd(int k) {
	switch (k) {
	case K_BEEP: tone(800, 250); snd_wait(); return 1;
	case K_SOUND: {
		double f = eval_num(); expect(','); double d = eval_num();
		if (d < 0 || d > 65535) qerr(E_ILLEGAL);
		if (f != 32767 && (f < 37 || f > 32767)) { if (f != 0 || d != 0) qerr(E_ILLEGAL); }
		if (d == 0) { snd_n = 0; return 1; }
		tone(f >= 32767 ? 0 : f, d * 1000 / 18.2);
		if (!pl_back) snd_wait();
		return 1; }
	case K_PLAY: {
		QS *s = eval_str(); play(s->d, s->len); qfree(s);
		if (!pl_back) snd_wait();
		return 1; }
	}
	return 0;
}
