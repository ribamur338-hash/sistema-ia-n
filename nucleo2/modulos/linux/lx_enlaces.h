/* Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
 * Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
 * Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
 * Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE. */
/* 2026-12-20 (the user: calls left undone can leave what needs them unresolved). Symbolic links, attributes and
 * inotify over the files LINUX.MOD keeps. Links and attributes are for the files in memory (/wk/.cache, /wk/.local:
 * WebKit's databases and cache); the data disk has names and bytes only, and answers as Linux does on such disks (FAT):
 * EPERM for a link, ENOTSUP for an attribute. */
#define COLD __attribute__((noinline, minsize)) static
COLD int rf_link(const char *p) { if (!cache_ready() || !CC->links || !rf_ready()) return -1; for (u32 i = 0; i < MAX_RF; i++) if (rf[i].used && rf[i].dir == 2 && same(rf[i].name, p)) return (int)i; return -1; }
/* What a path goes through: a link at its start (a whole component) gives way to its target; all: one at the end too. */
COLD void links_follow(char *o, int all) {
	static char t[600];
	if (!cache_ready() || !CC->links || !rf_ready()) return;
	for (u32 turn = 0; turn < 40; turn++) {
		u32 i; u64 k = 0;
		for (i = 0; i < MAX_RF; i++) if (rf[i].used && rf[i].dir == 2 && pre(o, rf[i].name)) { k = len(rf[i].name); if (o[k] == '/' || (!o[k] && all)) break; }
		if (i == MAX_RF) return;
		const char *g = (const char *)rf[i].data; u64 n = 0, m = len(g), r = len(o + k);
		if (g[0] != '/') { n = k; while (n && o[n - 1] != '/') n--; move(t, o, n); }   /* from the link's own folder */
		if (n + m + r >= sizeof t) return;
		move(t + n, g, m); move(t + n + m, o + k, r + 1); path_norm(o, t);
	}
}
/* ---- inotify: what this system's programs do with the files (another module's writing is not seen) ---- */
#define F_PIDFD 15
#define F_INOT 16
#define INO_N 32
#define INO_W 120
struct Ino { u32 nw, qn, over; int next; struct { int wd; u32 mask; char name[248]; } w[INO_W]; u8 q[32768]; };
static struct F *inos[INO_N]; static u32 ino_n, ino_cookie;
COLD void ino_put(struct Ino *I, int wd, u32 mask, u32 cookie, const char *s) {
	u32 l = s ? ((u32)len(s) + 16) & ~15u : 0;
	if (I->qn + 16 + l + 16 > sizeof I->q) { if (I->over) return; I->over = 1; wd = -1; mask = 0x4000; cookie = 0; l = 0; s = 0; }   /* IN_Q_OVERFLOW */
	u8 *e = I->q + I->qn; zero(e, 16 + l); *(int *)e = wd; *(u32 *)(e + 4) = mask; *(u32 *)(e + 8) = cookie; *(u32 *)(e + 12) = l; if (s) move(e + 16, s, len(s));
	I->qn += 16 + l;
}
COLD void ino_drop(struct Ino *I, u32 k) { ino_put(I, I->w[k].wd, 0x8000, 0, 0); I->nw--; if (k != I->nw) move(&I->w[k], &I->w[I->nw], sizeof I->w[0]); }   /* IN_IGNORED */
COLD void notify2(const char *p, u32 mask, u32 cookie) {
	u64 n = len(p), d = n; while (d && p[d - 1] != '/') d--;
	for (u32 x = 0; x < INO_N; x++) if (inos[x]) {
		struct Ino *I = (struct Ino *)inos[x]->data; u32 bit = mask & 0xFFF;
		for (u32 k = 0; k < I->nw;) {
			const char *w = I->w[k].name; u64 l = len(w); u32 want = I->w[k].mask; int gone_w = 0, hit = 0;
			if (l == n && same(w, p)) {
				u32 self = bit == 0x200 ? 0x400 : bit == 0x40 ? 0x800 : bit & 0x3F;   /* DELETE_SELF, MOVE_SELF */
				if (self & want) { ino_put(I, I->w[k].wd, self | (mask & 0x40000000), 0, 0); hit = 1; }
				gone_w = bit == 0x200;
			} else if (d ? l == d - 1 && pre(p, w) : !l) { if (bit & want) { ino_put(I, I->w[k].wd, mask, cookie, p + d); hit = 1; } }
			if (gone_w || (hit && (want & 0x80000000u))) ino_drop(I, k); else k++;
		}
	}
}
static void notify(const char *p, u32 mask) { if (ino_n) notify2(p, mask, 0); }
COLD void ino_gone(struct F *f) { for (u32 x = 0; x < INO_N; x++) if (inos[x] == f) { inos[x] = 0; ino_n--; } }
COLD i64 ino_read(struct F *f, u8 *b, u64 n) {
	struct Ino *I = (struct Ino *)f->data;
	while (!I->qn) { if (f->nb) return E(11); wait_a_bit(); }
	u32 k = 0; while (k < I->qn) { u32 l = 16 + *(u32 *)(I->q + k + 12); if (k + l > n) break; k += l; }
	if (!k) return E(22);
	move(b, I->q, k); for (u32 i = k; i < I->qn; i++) I->q[i - k] = I->q[i];
	I->qn -= k; if (!I->qn) I->over = 0; return k;
}
static int pid_there(u32 pid) { for (u32 i = 0; i < MAX_P; i++) if (pr[i].used && pr[i].pid == pid) return pr[i].zombie ? 2 : 1; return 0; }
/* ---- Numbers for timers and signals; locks (2026-12-20) ---- */
#define F_TIMER 17   /* timerfd: pos, the tick it is due at (0: stopped); size, each how many ms; dpos, 1 on the calendar's clock */
#define F_SIGFD 18   /* signalfd: size, its signals */
static struct { u16 o, ex; } locks[64]; static u32 locks_n;
COLD void lock_off(u32 o) { for (u32 i = 0; i < 64; i++) if (locks[i].o == o) { locks[i].o = 0; locks_n--; } }
COLD i64 lock_call(int i, i64 op) {   /* flock: between open files, whole ones */
	if (i < 0 || i >= MAX_FD || !FD(i).kind) return E(9);
	u32 o = pr[cp].fdt[i]; i64 w = op & ~4; if (w == 8) { lock_off(o); return 0; }
	if (w != 1 && w != 2) return E(22);
	for (;;) {
		u32 x, slot = 64; for (x = 0; x < 64; x++) { if (!locks[x].o) { slot = x; continue; } if (locks[x].o != o && (w == 2 || locks[x].ex) && ofd[locks[x].o].ram == ofd[o].ram && same(ofd[locks[x].o].name, ofd[o].name)) break; }
		if (x == 64) { lock_off(o); for (slot = 0; slot < 64 && locks[slot].o; slot++) {} if (slot == 64) return E(37); locks[slot].o = (u16)o; locks[slot].ex = w == 2; locks_n++; return 0; }   /* ENOLCK */
		if (op & 4) return E(11);
		wait_a_bit();
	}
}
COLD i64 timer_read(struct F *f, u8 *b, u64 n) {
	if (n < 8) return E(22);
	while (!f->pos || lx_ticks() < f->pos) { if (f->nb) return E(11); wait_a_bit(); }
	u64 k = 1; if (f->size) { k += (lx_ticks() - f->pos) / f->size; f->pos += k * f->size; } else f->pos = 0;
	*(u64 *)b = k; return 8;
}
