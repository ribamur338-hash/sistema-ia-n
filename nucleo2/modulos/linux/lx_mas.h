/* Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
 * Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
 * Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
 * Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE. */
/* The calls of 2026-12-20 that were answered "not done": symlink, xattr, inotify, pidfd, the scheduler's classes. */
COLD int xa_find(int i, const char *n, u32 *end) {   /* a file's page: name length, value length, name, value; a 0 ends */
	u8 *x = rf[i].xa; u32 k = 0; int at = -1; u64 l = len(n);
	while (*(u16 *)(x + k)) { u32 a = *(u16 *)(x + k), v = *(u16 *)(x + k + 2); if (a == l + 1 && same((char *)x + k + 4, n)) at = (int)k; k += 4 + a + v; }
	*end = k; return at;
}
COLD i64 xattr_call(i64 nr, i64 a1, i64 a2, i64 a3, i64 a4, i64 a5) {
	u32 op = (u32)(nr - 188) / 3, how = (u32)(nr - 188) % 3; int i; char n[256];   /* op: set, get, list, remove; how: path, link, number */
	if (how == 2) { if (a1 < 0 || a1 >= MAX_FD || !FD(a1).kind) return E(EBADF); if (!FD(a1).ram) return E(95); i = rf_find(FD(a1).name); }
	else {
		if (how) nofol = 1;
		const char *p = path((const char *)a1);
		if (!is_ram(p)) { i64 r = stat_path((const char *)a1, (u8 [144]){0}); return r < 0 ? r : E(95); }   /* ENOTSUP */
		i = rf_find(p); if (i < 0) i = rf_link(p);
		if (i < 0 && rf_isdir(p)) { for (u32 k = 0; k < MAX_RF; k++) if (rf[k].used && rf[k].dir == 1 && same(rf[k].name, p)) i = (int)k; if (i < 0 && op != 0) return op == 2 ? 0 : E(61); if (i < 0 && (i = rf_new(p)) >= 0) rf[i].dir = 1; }
	}
	if (i < 0) return E(ENOENT);
	if (op == 2) {   /* listxattr(path, list, size) */
		u64 t = 0; if (!rf[i].xa) return 0;
		for (u32 k = 0; *(u16 *)(rf[i].xa + k);) { u32 l = *(u16 *)(rf[i].xa + k); if (a3) { if (t + l > (u64)a3) return E(34); move((u8 *)a2 + t, rf[i].xa + k + 4, l); } t += l; k += 4 + l + *(u16 *)(rf[i].xa + k + 2); }
		return (i64)t;
	}
	u64 nl = len((const char *)a2); if (!nl || nl > 255) return E(34);
	move(n, (const char *)a2, nl + 1);
	if (!pre(n, "user.") && !pre(n, "security.") && !pre(n, "trusted.")) return E(95);
	u32 end = 0; int at = rf[i].xa ? xa_find(i, n, &end) : -1;
	if (op == 1) { if (at < 0) return E(61); u32 v = *(u16 *)(rf[i].xa + at + 2); if (!a4) return v; if ((u64)a4 < v) return E(34); move((u8 *)a3, rf[i].xa + at + 4 + nl + 1, v); return v; }   /* ENODATA, ERANGE */
	if (op == 0) { if ((u64)a4 > 65536) return E(7); if ((a5 & 1) && at >= 0) return E(EEXIST); if ((a5 & 2) && at < 0) return E(61); }
	else if (at < 0) return E(61);
	u32 old = at < 0 ? 0 : 4 + *(u16 *)(rf[i].xa + at) + *(u16 *)(rf[i].xa + at + 2);
	if (op == 0 && end - old + 4 + nl + 1 + (u64)a4 + 2 > 4096) return E(28);   /* one page a file, as ext4 has one block */
	if (op == 0 && !rf[i].xa) { if (rf_bytes + 4096 > RF_MAX_BYTES || !(rf[i].xa = K->alloc(1))) return E(28); zero(rf[i].xa, 4096); rf_bytes += 4096; }
	u8 *x = rf[i].xa;
	if (old) { for (u32 k = (u32)at + old; k < end; k++) x[k - old] = x[k]; end -= old; zero(x + end, 4096 - end); }
	if (op == 0) { *(u16 *)(x + end) = (u16)(nl + 1); *(u16 *)(x + end + 2) = (u16)a4; move(x + end + 4, n, nl + 1); move(x + end + 4 + nl + 1, (u8 *)a3, (u64)a4); }
	notify(rf[i].name, 4); return 0;
}
COLD i64 sys_symlink(const char *to, const char *at) {
	u64 n = len(to); if (!n) return E(ENOENT); if (n > 255) return E(36);
	nofol = 1; const char *p = path(at);
	if (!is_ram(p)) { nofol = 1; return stat_path(at, (u8 [144]){0}) ? E(EPERM) : E(EEXIST); }
	if (rf_find(p) >= 0 || rf_link(p) >= 0 || rf_isdir(p)) return E(EEXIST);
	if (rf_bytes + 4096 > RF_MAX_BYTES) return E(28);
	int i = rf_new(p); if (i < 0) return E(28);
	if (!(rf[i].data = K->alloc(1))) { rf[i].used = 0; return E(28); }
	move(rf[i].data, to, n + 1); rf[i].pages = 1; rf[i].size = n; rf[i].dir = 2; rf_bytes += 4096; CC->links++;
	notify(rf[i].name, 0x100); return 0;
}
COLD i64 inotify_call(i64 nr, i64 a1, i64 a2, i64 a3) {
	if (nr == 253 || nr == 294) {
		if (nr == 253) a1 = 0; if (a1 & ~02004000ll) return E(EINVAL);
		u32 x = 0; while (x < INO_N && inos[x]) x++; if (x == INO_N) return E(EMFILE);
		int i = new_fd(); if (i < 0) return E(EMFILE);
		u64 pg = (sizeof(struct Ino) + 4095) / 4096, b = mem_get0(pg); if (!b) { fd_close(i); return E(ENOMEM); }
		struct F *f = &FD(i); f->kind = F_INOT; f->data = (u8 *)b; f->cap = pg * 4096; f->nb = (a1 & 04000) != 0; zero(f->data, f->cap);
		((struct Ino *)b)->next = 1; inos[x] = f; ino_n++; if (a1 & 02000000) pr[cp].cx[i] = 1;
		return i;
	}
	if (a1 < 0 || a1 >= MAX_FD || !FD(a1).kind) return E(EBADF); if (FD(a1).kind != F_INOT) return E(EINVAL);
	struct Ino *I = (struct Ino *)FD(a1).data;
	if (nr == 255) { for (u32 k = 0; k < I->nw; k++) if (I->w[k].wd == (int)a2) { ino_drop(I, k); return 0; } return E(EINVAL); }
	if (!(a3 & 0xFFF)) return E(EINVAL);
	u8 st[144]; u32 nf = (a3 & 0x2000000) != 0; nofol = nf; i64 r = stat_path((const char *)a2, st); if (r < 0) return r;
	if ((a3 & 0x1000000) && (*(u32 *)(st + 24) & 0170000) != 040000) return E(ENOTDIR);
	nofol = nf; const char *p = path((const char *)a2); u64 n = len(p); if (n > 247) return E(36);
	for (u32 k = 0; k < I->nw; k++) if (same(I->w[k].name, p)) { I->w[k].mask = (a3 & 0x20000000) ? I->w[k].mask | (u32)a3 : (u32)a3; return I->w[k].wd; }
	if (I->nw == INO_W) return E(28);
	I->w[I->nw].wd = I->next++; I->w[I->nw].mask = (u32)a3; move(I->w[I->nw].name, p, n + 1);
	return I->w[I->nw++].wd;
}
COLD i64 pidfd_call(i64 nr, i64 a1, i64 a2, i64 a4) {
	if (nr == 424) { if (a1 < 0 || a1 >= MAX_FD || FD(a1).kind != F_PIDFD) return E(EBADF); if (a4) return E(EINVAL); return pid_there((u32)FD(a1).size) ? sys_kill((i64)FD(a1).size, a2) : E(3); }
	if (a1 <= 0 || (a2 & ~04000ll)) return E(EINVAL);
	if (!pid_there((u32)a1)) return E(3);
	int i = new_fd(); if (i < 0) return E(EMFILE);
	FD(i).kind = F_PIDFD; FD(i).size = (u64)a1; FD(i).nb = (a2 & 04000) != 0; pr[cp].cx[i] = 1; return i;
}
/* Classes of the scheduler: all the threads take turns alike, so the ordinary ones (OTHER, BATCH, IDLE) are kept and
 * told; the real-time ones are refused as Linux does to a program without that right. */
COLD i64 sched_call(i64 nr, i64 a1, i64 a2, i64 a3) {
	static struct { u32 tid, pol; } S_[MAX_TH]; i64 tid = a1 ? a1 : th[cur].tid; u32 i;
	if (a1 < 0) return E(EINVAL);
	for (i = 0; i < MAX_TH; i++) if (th[i].tid == tid && th[i].state != T_FREE && th[i].state != T_DEAD) break;
	if (i == MAX_TH) return E(3);
	if (S_[i].tid != (u32)tid) { S_[i].tid = (u32)tid; S_[i].pol = 0; }
	if (nr == 145) return S_[i].pol;
	const int *pa = (const int *)(nr == 144 ? a3 : a2); if (!pa) return E(EINVAL);
	if (nr == 143) { *(int *)a2 = 0; return 0; }
	u32 pol = nr == 144 ? (u32)a2 & ~0x40000000u : S_[i].pol & ~0x40000000u;   /* SCHED_RESET_ON_FORK */
	if (pol == 1 || pol == 2) return *pa < 1 || *pa > 99 ? E(EINVAL) : E(EPERM);
	if ((pol != 0 && pol != 3 && pol != 5) || *pa) return E(EINVAL);
	if (nr == 144) S_[i].pol = (u32)a2;
	return 0;
}
/* ---- The rest of what the installed libraries ask for (webkit/faltan.py tells which) ---- */
static int sig_waits(u64 set) { for (u32 i = 0; i < MAX_TH; i++) if (th[i].p == cp && th[i].state != T_FREE && th[i].state != T_DEAD && (th[i].pend & set)) return (int)i; return -1; }
COLD int sig_take(u64 set) { int i = sig_waits(set); if (i < 0) return 0; u64 m = th[i].pend & set; int s = 1; while (!(m & 1)) { m >>= 1; s++; } th[i].pend &= ~SIGBIT(s); return s; }
COLD i64 sigfd_read(struct F *f, u8 *b, u64 n) {
	if (n < 128) return E(EINVAL);
	u64 k = 0; int s;
	while (sig_waits(f->size) < 0) { if (f->nb) return E(EAGAIN); wait_a_bit(); }
	while (k + 128 <= n && (s = sig_take(f->size))) { zero(b + k, 128); *(u32 *)(b + k) = (u32)s; k += 128; }
	return (i64)k;
}
static struct { u32 pid; u64 at, every; } itm[MAX_P]; static u64 itm_next;
COLD void itm_set(void) { itm_next = 0; for (u32 i = 0; i < MAX_P; i++) if (itm[i].at && (!itm_next || itm[i].at < itm_next)) itm_next = itm[i].at; }
COLD void itm_run(void) {   /* the alarms that are due: SIGALRM, as kill gives it */
	u64 t = lx_ticks();
	for (u32 i = 0; i < MAX_P; i++) if (itm[i].at && itm[i].at <= t) {
		u32 pid = itm[i].pid; itm[i].at = itm[i].every ? t + itm[i].every : 0; itm_set();
		if (pr[i].used && pr[i].pid == pid && !pr[i].zombie) sys_kill(pid, 14); else { itm[i].at = 0; itm_set(); }
	}
}
COLD i64 itimer_call(i64 nr, i64 a1, i64 a2, i64 a3) {
	u64 t = lx_ticks(), left = itm[cp].at && itm[cp].pid == pr[cp].pid ? itm[cp].at > t ? itm[cp].at - t : 1 : 0, ev = left ? itm[cp].every : 0;
	u64 *o = (u64 *)(nr == 36 ? a2 : a3); const u64 *n = (const u64 *)a2; u64 at = 0, every = 0;
	if (nr == 37) { at = (u64)(u32)a1 * 1000; }
	else { if (a1 < 0 || a1 > 2) return E(EINVAL); if (a1) { if (o) zero((u8 *)o, 32); return nr == 38 && n && (n[2] | n[3]) ? E(EINVAL) : 0; }   /* only the real clock */
		if (nr == 38 && n) { every = n[0] * 1000 + (n[1] + 999) / 1000; at = n[2] * 1000 + (n[3] + 999) / 1000; }
		if (o) { o[0] = ev / 1000; o[1] = ev % 1000 * 1000; o[2] = left / 1000; o[3] = left % 1000 * 1000; }
		if (nr == 36) return 0; }
	itm[cp].pid = pr[cp].pid; itm[cp].at = at ? t + at : 0; itm[cp].every = every; itm_set();
	return nr == 37 ? (i64)((left + 999) / 1000) : 0;
}
COLD i64 timerfd_call(i64 nr, i64 a1, i64 a2, i64 a3, i64 a4) {
	if (nr == 283) { if ((a1 != 0 && a1 != 1 && a1 != 7) || (a2 & ~02004000ll)) return E(EINVAL); int i = new_fd(); if (i < 0) return E(EMFILE); FD(i).kind = F_TIMER; FD(i).dpos = a1 == 0; FD(i).nb = (a2 & 04000) != 0; if (a2 & 02000000) pr[cp].cx[i] = 1; return i; }
	if (a1 < 0 || a1 >= MAX_FD || !FD(a1).kind) return E(EBADF); struct F *f = &FD(a1); if (f->kind != F_TIMER) return E(EINVAL);
	u64 *o = (u64 *)(nr == 287 ? a2 : a4), t = lx_ticks(), every = 0, at = 0; const u64 *n = (const u64 *)a3;
	if (nr == 286) { if (!n || n[1] > 999999999 || n[3] > 999999999) return E(EINVAL); every = ts_ms(n); if (n[2] | n[3]) { at = ts_ms(n + 2); if (a2 & 1) { if (f->dpos) { u64 w = now_ms(); at = at > w ? t + at - w : t; } } else at += t; if (!at) at = 1; } }
	if (o) { u64 left = f->pos ? f->pos > t ? f->pos - t : 1 : 0; o[0] = f->size / 1000; o[1] = f->size % 1000 * 1000000; o[2] = left / 1000; o[3] = left % 1000 * 1000000; }
	if (nr == 286) { f->pos = at; f->size = at ? every : 0; }
	return 0;
}
static i64 lx_sys2(i64 nr, i64 a1, i64 a2, i64 a3, i64 a4, i64 a5, i64 a6);
COLD i64 copy_call(i64 out, i64 *oo, i64 in, i64 *io, u64 n) {   /* sendfile, copy_file_range */
	if (in < 0 || in >= MAX_FD || out < 0 || out >= MAX_FD || !FD(in).kind || !FD(out).kind) return E(EBADF);
	if (FD(in).kind != F_FILE || (oo && FD(out).kind != F_FILE)) return E(EINVAL);
	u8 *t = K->alloc(16); if (!t) return E(ENOMEM);
	u64 ki = FD(in).pos, ko = FD(out).pos, d = 0; i64 r = 0;
	if (io) FD(in).pos = (u64)*io;
	if (oo) FD(out).pos = (u64)*oo;
	while (d < n) {
		r = sys_read((int)in, t, n - d > 65536 ? 65536 : n - d); if (r <= 0) break;
		i64 w = sys_write((int)out, t, (u64)r);
		if (w != r) { FD(in).pos -= (u64)(r - (w > 0 ? w : 0)); if (w > 0) d += (u64)w; r = w; break; }
		d += (u64)r;
	}
	if (io) { *io = (i64)FD(in).pos; FD(in).pos = ki; }
	if (oo) { *oo = (i64)FD(out).pos; FD(out).pos = ko; }
	K->free(t, 16); return d ? (i64)d : r;
}
COLD i64 mas_call(i64 nr, i64 a1, i64 a2, i64 a3, i64 a4, i64 a5, i64 a6) {
	switch (nr) {
	case 34: { u64 m = th[cur].mask; return lx_sys2(130, (i64)&m, 8, 0, 0, 0, 0); }   /* pause */
	case 36: case 37: case 38: return itimer_call(nr, nr == 37 ? a1 : (int)a1, a2, a3);
	case 40: return copy_call((int)a1, 0, (int)a2, (i64 *)a3, (u64)a4);
	case 326: if (a6) return E(EINVAL); return copy_call((int)a3, (i64 *)a4 ? (i64 *)a4 : (i64 *)&FD((u32)a3 < MAX_FD ? a3 : 0).pos, (int)a1, (i64 *)a2, (u64)a5);
	case 73: return lock_call((int)a1, (int)a2);
	case 76: { i64 f = sys_open((const char *)a1, 1); if (f < 0) return f; i64 r = lx_sys2(77, f, a2, 0, 0, 0, 0); i64 w = flush(&FD(f)); fd_close((int)f); return r ? r : w; }
	case 85: return sys_open((const char *)a1, 01101);
	case 105: case 106: case 113: case 114: case 117: case 119: case 122: case 123: case 109: case 115: case 116: return 0;   /* the one user there is, root */
	case 118: case 120: *(u32 *)a1 = *(u32 *)a2 = *(u32 *)a3 = 0; return 0;
	case 121: return 1;
	case 140: return 20; case 141: return 0;            /* priorities: the turns are alike (20 is nice 0) */
	case 162: case 306: for (u32 o = 1; o < MAX_OFD; o++) if (ofd[o].kind == F_FILE) flush(&ofd[o]); return 0;
	case 103: case 133: case 259: case 165: case 166: case 172: case 173: case 272: case 308: return E(EPERM);   /* kernel log, devices, mounts, ports, namespaces */
	case 275: case 276: return E(EINVAL);               /* splice, tee: not for these files; the programs then copy */
	case 128: {   /* rt_sigtimedwait */
		u64 set = *(const u64 *)a1, s = lx_ticks(), ms = a3 ? ts_ms((const u64 *)a3) : 0; int g;
		while (!(g = sig_take(set))) { if (a3 && lx_ticks() - s >= ms) return E(EAGAIN); if (th[cur].pend & ~th[cur].mask) return E(4); wait_a_bit(); }
		if (a2) { zero((u8 *)a2, 128); *(u32 *)a2 = (u32)g; } return g; }
	case 282: case 289: { u64 set = *(const u64 *)a2 & ~UNBLOCKABLE; i64 fl = nr == 289 ? (u32)a4 : 0; if (fl & ~02004000ll) return E(EINVAL); int i = (int)a1;
		if (i == -1) { i = new_fd(); if (i < 0) return E(EMFILE); FD(i).kind = F_SIGFD; FD(i).nb = (fl & 04000) != 0; if (fl & 02000000) pr[cp].cx[i] = 1; }
		else if (i < 0 || i >= MAX_FD || !FD(i).kind) return E(EBADF); else if (FD(i).kind != F_SIGFD) return E(EINVAL);
		FD(i).size = set; return i; }
	case 283: case 286: case 287: return timerfd_call(nr, (int)a1, nr == 287 ? a2 : (u32)a2, a3, a4);
	case 285: {   /* fallocate */
		a1 = (int)a1; u32 mode = (u32)a2; if (a1 < 0 || a1 >= MAX_FD || FD(a1).kind != F_FILE || !FD(a1).write) return E(EBADF); if (a3 < 0 || a4 <= 0) return E(EINVAL);
		struct F *f = &FD(a1); u64 end = (u64)a3 + (u64)a4;
		if (mode == 3) { if ((u64)a3 < f->size) { zero(f->data + a3, (end < f->size ? end : f->size) - (u64)a3); f->dirty = 1; } return 0; }   /* a hole: zeros */
		if (mode > 1) return E(95);
		if (mode == 1) return 0;
		return end > f->size ? lx_sys2(77, a1, (i64)end, 0, 0, 0, 0) : 0; }
	case 295: case 296: {   /* preadv, pwritev */
		a1 = (int)a1; if (a1 < 0 || a1 >= MAX_FD || FD(a1).kind != F_FILE) return E(ESPIPE);
		u64 keep = FD(a1).pos; FD(a1).pos = (u64)a4; i64 r = lx_sys2(nr == 295 ? 19 : 20, a1, a2, a3, 0, 0, 0); FD(a1).pos = keep; return r; }
	case 299: case 307: {   /* recvmmsg, sendmmsg: several messages of 64 bytes, each with what it carried at 56 */
		i64 k; for (k = 0; k < (i64)(u32)a3; k++) { i64 r = lx_sys2(nr == 299 ? 47 : 46, a1, a2 + k * 64, (i64)((u64)a4 & ~0x10000ull) | (nr == 299 && k ? 0x40 : 0), 0, 0, 0); if (r < 0) return k ? k : r; *(u32 *)(a2 + k * 64 + 56) = (u32)r; if (nr == 299 && !r) { k++; break; } }
		return k; }
	case 436: { u32 a = (u32)a1, b = (u32)a2; if (a > b || (a3 & ~4ll)) return E(EINVAL); for (; a <= b && a < MAX_FD; a++) if (pr[cp].fdt[a]) { if (a3 & 4) pr[cp].cx[a] = 1; else fd_close((int)a); } return 0; }   /* close_range */
	}
	return E(ENOSYS);
}
