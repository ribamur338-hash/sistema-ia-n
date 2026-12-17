/* Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
 * Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
 * Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
 * Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE. */
/* ---------------- nucleo2: NAV.MOD's platform (adaptar/nav.py puts this in place of the old ipc()) ----------------
 * The browser no longer runs as a process of the old kernel: it is a module the lamas call (Internet > Navegar).
 * What the old kernel did for it is done here, through the link table and the services:
 *   ipc 6 (next input event)  keys (kernel and "teclas") and the mouse ("raton") turned into Message74;
 *   ipc 8 (wait)              hlt until the clock;
 *   ipc 9 (heap pages)        alloc;
 *   ipc 22 (kernel HTTP)      not on nucleo2: the engine's own connections (over "red") are used;
 *   ipc 23 (screen, response) screen size and the region-ready flag;
 *   ipc 24 (show the view)    drawn here, bars included (before: frame/src/browser_draw.h in the kernel);
 *   int 0x80 (exit)           back to the lamas.
 * F1 or the "-" leave it kept (tabs, history, page) and the lamas take over; Internet > Navegar brings it back
 * as it was. The X of the last tab closes it for good. */
#include "../../include/kapi.h"
#include "../../include/raton.h"
#include "../../include/teclas.h"
#include "../../include/red.h"
#include "../../include/disco.h"
static const struct Kapi *K;
unsigned long long n2_region;

static volatile u32 *n2_fb;
static u32 n2_w, n2_h, n2_stride;
static volatile struct Raton *n2_m;
static volatile struct Teclas *n2_t;
static u32 n2_ttail, n2_buttons, n2_keep, n2_resumed;
static int n2_mx = -1, n2_my = -1;
static u64 n2_jmp[8];
__attribute__((naked, returns_twice)) static int n2_setjmp(u64 *b) {
	__asm__("movq %rbx,(%rdi)\nmovq %rbp,8(%rdi)\nmovq %r12,16(%rdi)\nmovq %r13,24(%rdi)\nmovq %r14,32(%rdi)\nmovq %r15,40(%rdi)\n"
		"leaq 8(%rsp),%rax\nmovq %rax,48(%rdi)\nmovq (%rsp),%rax\nmovq %rax,56(%rdi)\nxorl %eax,%eax\nret\n");
}
__attribute__((naked, noreturn)) static void n2_longjmp(u64 *b) {
	__asm__("movq (%rdi),%rbx\nmovq 8(%rdi),%rbp\nmovq 16(%rdi),%r12\nmovq 24(%rdi),%r13\nmovq 32(%rdi),%r14\nmovq 40(%rdi),%r15\n"
		"movq 48(%rdi),%rsp\nmovl $1,%eax\njmpq *56(%rdi)\n");
}
static __attribute__((noreturn)) void n2_leave(u32 keep) { n2_keep = keep; n2_longjmp(n2_jmp); }

/* ---- The pointer (the old kernel drew it over everything): what it covers is kept and put back ---- */
static const char N2_ARROW[19][13] = {
	"X............", "XX...........", "XWX..........", "XWWX.........", "XWWWX........", "XWWWWX.......", "XWWWWWX......",
	"XWWWWWWX.....", "XWWWWWWWX....", "XWWWWWWWWX...", "XWWWWWWWWWX..", "XWWWWWWXXXXX.", "XWWWXWWX.....", "XWWXXWWX.....",
	"XWX..XWWX....", "XX...XWWX....", "X.....XWWX...", "......XWWX...", ".......XX...."};
static u32 n2_under[19][13];
static int n2_px = -1, n2_py = -1;
static void n2_pointer_hide(void) {
	if (n2_px < 0) return;
	for (u32 j = 0; j < 19; j++) for (u32 i = 0; i < 13; i++) if (N2_ARROW[j][i] != '.' && (u32)n2_px + i < n2_w && (u32)n2_py + j < n2_h) n2_fb[(u64)(n2_py + j) * n2_stride + n2_px + i] = n2_under[j][i];
	n2_px = -1;
}
static void n2_pointer_show(int x, int y) {
	for (u32 j = 0; j < 19; j++) for (u32 i = 0; i < 13; i++) {
		char c = N2_ARROW[j][i];
		if (c == '.' || (u32)x + i >= n2_w || (u32)y + j >= n2_h) continue;
		volatile u32 *p = n2_fb + (u64)(y + j) * n2_stride + x + i;
		n2_under[j][i] = *p; *p = c == 'X' ? 0x000000 : 0xffffff;
	}
	n2_px = x; n2_py = y;
}

/* ---- Input ---- */
static int n2_event(struct Event75 *e) {
	static u32 seq;
	struct Message74 *m = &e->message;
	{ u8 *z = (u8 *)e; for (u32 i = 0; i < sizeof(*e); i++) z[i] = 0; }
	if (n2_m && n2_m->ready) {
		int x = n2_m->x, y = n2_m->y; u32 b = n2_m->buttons;
		if (b != n2_buttons || x != n2_mx || y != n2_my) {
			m->type = MOUSE74; m->x = x; m->y = y; m->buttons = b;
			m->phase = (b & 1) && !(n2_buttons & 1) ? DOWN74 : !(b & 1) && (n2_buttons & 1) ? UP74 : MOVE74;
			if (x != n2_mx || y != n2_my || n2_px < 0) { n2_pointer_hide(); n2_pointer_show(x, y); }
			n2_buttons = b; n2_mx = x; n2_my = y;
			goto out;
		}
	}
	while (n2_t && n2_ttail != n2_t->head) {
		u8 c = n2_t->ring[n2_ttail & 63]; n2_ttail++;
		u32 k = c == TK_LEFT ? 256 : c == TK_RIGHT ? 257 : c == TK_UP ? 261 : c == TK_DOWN ? 262 : c >= TK_F2 && c <= TK_F12 ? 512u + (u32)(c - TK_F1) : 0;
		if (k) { m->type = KEY74; m->key = k; goto out; }
	}
	{
		long c = K->trykey();
		if (c < 0) {
			/* The old compositor sent events all the time and the loop moved the downloads on after each one:
			 * with no input, a tick every 10 ms (an empty message, which the queue ignores) does the same. */
			static u64 last;
			u64 now = K->ticks();
			if (now - last < 10) return 0;
			last = now; e->sequence = ++seq; return 1;
		}
		if (c == 5) n2_leave(1);                 /* F1: back to the lamas, the browser kept */
		m->type = KEY74; m->key = c == 10 ? 13u : (u32)c;
	}
out:
	m->focused = 1; e->sequence = ++seq;
	return 1;
}

/* ---- The view on the screen (as frame/src/browser_draw.h drew it) ---- */
static void n2_fill(u32 x0, u32 y0, u32 w, u32 h, u32 c) {
	for (u32 y = y0; y < y0 + h && y < n2_h; y++) { volatile u32 *row = n2_fb + (u64)y * n2_stride; for (u32 x = x0; x < x0 + w && x < n2_w; x++) row[x] = c; }
}
static void n2_text(u32 x, u32 y, const volatile char *s, u32 cap, u32 fg) {
	const u8 *font = (const u8 *)0xB000;
	for (u32 i = 0; i < cap && s[i]; i++, x += 8) {
		if (x + 8 > n2_w) break;
		const u8 *g = font + (u32)(u8)s[i] * 16;
		for (u32 r = 0; r < 16 && y + r < n2_h; r++) { u8 bits = g[r]; volatile u32 *row = n2_fb + (u64)(y + r) * n2_stride + x; for (u32 b = 0; b < 8; b++) if (bits & (128 >> b)) row[b] = fg; }
	}
}
/* NAV publishes its view at every turn of its loop (the old kernel repainted only what changed): the screen
 * is drawn again only when the view or the page's pixels (draw(), n2_dirty) changed. */
static u32 n2_dirty = 1;
static struct BrowserView n2_last;
static void n2_present(const struct BrowserView *v) {
	{ const u8 *a = (const u8 *)v, *b = (const u8 *)&n2_last; u32 same = 1; for (u32 i = 0; i < sizeof(*v); i++) if (a[i] != b[i] && i >= 8) { same = 0; break; }
	  if (same && !n2_dirty) return;
	  u8 *c = (u8 *)&n2_last; for (u32 i = 0; i < sizeof(*v); i++) c[i] = a[i]; n2_dirty = 0; }
	u32 w = n2_w, h = n2_h, home = !(v->flags & B_SURFACE) || (v->flags & B_HOME), bar = v->flags & B_BAR;
	n2_px = -1;                                   /* everything is drawn again, the pointer last */
	if (home) {
		n2_fill(0, 0, w, h, 0x061323);
		u32 bx = w * 344 / 1000, by = h * 310 / 1000, bw = w * 442 / 1000, bh = h * 80 / 1000;
		n2_fill(bx, by, bw, bh, 0x0b2a44); n2_fill(bx, by, bw, 2, 0xc6a15c); n2_fill(bx, by + bh - 2, bw, 2, 0xc6a15c);
		n2_text(bx + 32, by + (bh - 16) / 2, (v->flags & B_EDIT) ? v->url : "Escribe una direccion o una busqueda", (bw - 90) / 8, (v->flags & B_EDIT) ? 0xf1dfad : 0x8094a7);
		n2_text(w / 2 - 68, by - 60, "Sistema IA \245 - Internet", 20, 0xe8ca85);
	} else {
		const u32 *s = SURFACE;
		for (u32 y = 0; y < h; y++) { volatile u32 *row = n2_fb + (u64)y * n2_stride; const u32 *src = s + (u64)y * w; for (u32 x = 0; x < w; x++) row[x] = src[x]; }
	}
	if (bar) {
		n2_fill(0, 0, w, 136, 0x071827); n2_fill(0, 135, w, 1, 0xc6a15c);
		u32 tabw = (w - 200) / 4;
		for (u32 i = 0; i < v->tabs && i < 4; i++) { n2_fill(20 + i * tabw, 0, tabw, 36, i == v->active ? 0x153850 : 0x0b2132); n2_text(28 + i * tabw, 10, v->title[i], 24, 0xe4cb91); }
		n2_text(w - 90, 10, "-+ X", 4, 0xe8ca85);
		static const char ctl[4][2] = {"<", ">", "R", "X"};
		for (u32 i = 0; i < 4; i++) n2_text(i * 56 + 22, 57, ctl[i], 1, 0xd6ba79);
		n2_fill(232, 44, w - 240 - 232, 42, 0x0a2539); n2_fill(232, 44, w - 240 - 232, 1, 0xc6a15c); n2_fill(232, 85, w - 240 - 232, 1, 0xc6a15c);
		n2_text(246, 57, v->url, (w - 240 - 246) / 8, 0xe5e6df);
		n2_text(w - 220, 57, "* Favoritos", 11, 0xd6ba79); n2_text(w - 100, 57, "Voz", 3, 0x8094a7);
		n2_text(24, 104, "Inicio | Guardar favorito | Editar acceso | Cookies: se guardan | F1: lamas", 90, 0xabbed0);
	}
	n2_fill(0, h - 30, w, 30, 0x06121d); n2_fill(0, h - 30, w, 1, 0x9d824f);
	n2_text(18, h - 22, v->status, 128, 0xc0b08c);
	if (n2_m && n2_m->ready) n2_pointer_show(n2_m->x, n2_m->y);
}

/* ---- The old kernel's calls ---- */
static void n2_check(void) {
	struct NavShared *s = NAV;
	if (s->magic != NAV_MAGIC || !s->go_lamas) return;
	u32 g = s->go_lamas; s->go_lamas = 0;
	if (g == NAV_CLOSE) n2_leave(0);
	if (g == NAV_MIN || g == NAV_HOME) n2_leave(1);
}
static int64_t ipc(uint64_t n, uint64_t p, uint64_t size) {
	switch (n) {
	case 6: return n2_event((struct Event75 *)p) ? 40 : 0;
	case 8: __asm__ volatile("hlt"); return 0;
	case 9: { void *a = K->alloc(p); return a ? (int64_t)(u64)a : -12; }
	case 23: { struct BrowserResponse *r = (struct BrowserResponse *)p; r->width = n2_w; r->height = n2_h; r->flags |= BIG_READY_FLAG; return (int64_t)size; }
	case 24: n2_present((const struct BrowserView *)p); return 0;
	default: return -1;
	}
}
