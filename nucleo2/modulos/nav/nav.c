/* Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
 * Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
 * Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
 * Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE. */
/* NAV.BIN: browser module loaded from the module pack. Downloads go to the shared region and
 * the page is composed there as pixels; the kernel only copies that surface and draws the bars. */
#include "../../../web5/nav/include/browser.h"
#include "../../../web5/nav/include/ipc75.h"
#include "../../../web5/ext/big.h"
#include "../../../web5/nav/apps/browser_core.h"
typedef uint8_t u8;typedef uint16_t u16;typedef uint32_t u32;typedef int16_t s16;typedef int32_t s32;typedef uint64_t u64;
#include "../../../web5/js/jsmapa.h"
#include "../../../web5/js/maqueta.h"
#include "../../../web5/js/red/red.h"
#define FU_NAV_ONLY
#include "../../../web5/js/fuente.h"
struct Tab {char url[192],title[24],history[4][192];uint32_t count,position,loading,home,token;};
struct Cookie {char origin[128],path[96],pair[96];uint64_t expires;uint32_t secure;};
#include "../../../web5/nav/apps/layout_state.h"
struct BrowserArena {struct BrowserView view;struct BrowserResponse response;struct BrowserRequest request;struct Event75 event;struct Layout layout;};
struct BrowserData {uint32_t magic,cpl,active,tabs,bar,editing,selected,mode,target,serial,favorite_count,blocked,width,height,updates;uint64_t arena;char input[192],status[128],favorite[8][192],shortcut[5][192];struct Tab tab[4];struct Cookie cookie[6];uint32_t redirects,dead,big,seq,flip,need_draw,kind,pic,links,items,doc_h,pics,scroll,html_len,done_pics,secure,qh,qt;uint64_t pix_top,last_pump,wait;int32_t rc;uint32_t fields,forms,known,focus,tsig,sheet,web,css_ok,css_err,mq_busy,mq_err,mq_pend;struct Message74 queue[64];};
/* Only what they hold: these pages come from the kernel's few at 1-2 MiB, and when the browser takes
 * too many of them it lands on the fixed pages of the HTTPS module (error 19). */
#define BROWSER_HEAP_PAGES 3u
_Static_assert(sizeof(struct BrowserData)<=4*4096,"four private data pages: DATOS in build_web5.py");
_Static_assert(sizeof(struct BrowserArena)<=BROWSER_HEAP_PAGES*4096,"private heap pages");
static struct BrowserData *n2_d;   /* nucleo2: its data pages come from alloc (nav_entrada.c) */
#define D n2_d
#define A ((struct BrowserArena *)D->arena)
#define SURFACE ((u32 *)(BIG_UVA+BIG_SURFACE))
#define FONT ((const u8 *)(BIG_UVA+BIG_FONT))
#define SINK ((const u8 *)(BIG_UVA+BIG_SINK))
#define PIX_BASE (BIG_UVA+BIG_ARENA+(17u<<20))
/* The pictures end where the JavaScript engine's memory starts (js/jsmapa.h). */
#define PIX_END JS_UVA(JS_HEAP_OFF)
/* The browser's own page in the shared region: history and the "go to the lamas" note (js/jsmapa.h). */
#define NAV ((struct NavShared *)JS_UVA(JS_NAV_OFF))
enum {K_NONE,K_PAGE,K_IMAGE,K_CSS};
static void pump_maybe(void);
/* Pictures are decoded by JS.BIN (js/imagen.c) into this browser's picture area. */
struct Image {u32 w,h;u32 *px;u32 frames;const u16 *delay;};
static u64 tsc(void);
static int image_decode(const u8 *d,u32 n,struct Image *im){
 const volatile struct JsInfo *j=(const void *)JS_UVA(JS_INFO_OFF);
 if(j->ready!=JS_READY||tsc()<j->tsc0||*(const volatile u64 *)JS_UVA(JS_CODE_OFF+MQ_SIGN_OFF)!=MQ_SIGN)return 0;
 struct ImgJob *q=(struct ImgJob *)JS_UVA(MQ_CSS_OFF+IMG_JOB_AT);q->magic=IMG_MAGIC;q->len=n;q->data=d;q->top=D->pix_top;q->end=PIX_END;q->yield=pump_maybe;q->frames=1;
 if(!((ImgDecode)JS_UVA(JS_CODE_OFF+IMG_ENTRY_OFF))(q)||q->top>PIX_END)return 0;
 D->pix_top=q->top;im->w=q->w;im->h=q->h;im->px=q->px;im->frames=q->frames>48?48:q->frames?q->frames:1;im->delay=q->delay;return 1;
}
/* The page's scripts, when JSCARGA.BIN has put the engine in place for this opening (a counter older than
 * its load means a previous boot: then there is no engine). They rewrite HTML before the layout. */
static u64 tsc(void);
static u32 scripts(u8 *html,u32 n){
 const volatile struct JsInfo *j=(const void *)JS_UVA(JS_INFO_OFF);if(j->ready!=JS_READY||tsc()<j->tsc0)return n;
 return ((JsPage)JS_UVA(JS_CODE_OFF))(html,n,BIG_SINK_BYTES);
}
#include "../../../web5/nav/apps/html.h"
/* rdx and r10 are zeroed too: the kernel may read a third argument there, and what an earlier call left in them
 * made the heap request fail with -22 as soon as the code around changed (2026-11-13). */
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
#include "../../include/idioma.h"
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
/* The home picture (the sailing ship by moonlight, 878x493, eight colours per 16x16 tile, 3 bits a pixel), lost
 * when the kernel was rebuilt and back on 2026-11-20 (user: "has perdido la imagen de fondo del navegador"). It is
 * a file on the data disk, Fondos/barco.bin, read the first time Inicio is drawn; without it, the plain colour.
 * Drawn as before: rows 54..492 (the picture's own bar is left out), scaled to the screen. */
#define BARCO_FILE "Fondos/barco.bin"
#define BARCO_BYTES 216914u
static u8 BARCO[(BARCO_BYTES + 511) / 512 * 512] __attribute__((aligned(16)));
static u32 barco_state;   /* 0 not tried, 1 ready, 2 missing */
static struct Disco *n2_disco(void);
static int barco_ready(void) {
	if (barco_state) return barco_state == 1;
	barco_state = 2; struct Disco *d = n2_disco(); if (!d || !d->abrir()) return 0;
	for (u32 i = 0; i < d->total; i++) {
		const struct Entry *e = &d->dir[i]; u32 k = 0; if (!e->used) continue;
		while (BARCO_FILE[k] && e->name[k] == BARCO_FILE[k]) k++;
		if (BARCO_FILE[k] || e->name[k] || e->bytes != BARCO_BYTES) continue;
		if (d->leer(e->lba, BARCO, sizeof(BARCO) / 512)) barco_state = 1;
		break;
	}
	d->cerrar(); return barco_state == 1;
}
static u32 barco_rgb(u32 x, u32 y) {
	u32 bit = (y * 878 + x) * 3, at = 54592 + (bit >> 3), n = (((u32)BARCO[at] | ((u32)BARCO[at + 1] << 8)) >> (bit & 7)) & 7;
	const u8 *p = BARCO + 32 + (((y >> 4) * 55 + (x >> 4)) * 8 + n) * 4;
	return (u32)p[0] | (u32)p[1] << 8 | (u32)p[2] << 16;
}
static u32 barco_mix(u32 a, u32 b, u32 t) {
	u32 r = 0; for (u32 s = 0; s < 24; s += 8) { u32 x = (a >> s) & 255, y = (b >> s) & 255; r |= ((x * (256 - t) + y * t) >> 8) << s; } return r;
}
static void barco_draw(u32 w, u32 h) {
	for (u32 y = 0; y < h; y++) {
		volatile u32 *row = n2_fb + (u64)y * n2_stride; u32 sy = 54 * 256 + y * 438 * 256 / (h > 1 ? h - 1 : 1), iy = sy >> 8, ny = iy < 492 ? iy + 1 : iy;
		for (u32 x = 0; x < w; x++) {
			u32 sx = x * 877 * 256 / (w > 1 ? w - 1 : 1), ix = sx >> 8, nx = ix < 877 ? ix + 1 : ix;
			row[x] = barco_mix(barco_mix(barco_rgb(ix, iy), barco_rgb(nx, iy), sx & 255), barco_mix(barco_rgb(ix, ny), barco_rgb(nx, ny), sx & 255), sy & 255);
		}
	}
}
static void n2_fill(u32 x0, u32 y0, u32 w, u32 h, u32 c) {
	for (u32 y = y0; y < y0 + h && y < n2_h; y++) { volatile u32 *row = n2_fb + (u64)y * n2_stride; for (u32 x = x0; x < x0 + w && x < n2_w; x++) row[x] = c; }
}
static void n2_text(u32 x, u32 y, const volatile char *s, u32 cap, u32 fg) {
	const char *t = idioma_tr(K, (const char *)s);
	for (u32 i = 0; i < cap && *t;) {
		u16 g[16]; const char *o = t; u32 w = idioma_letra16(K, &t, g);
		if (i + w / 8 > cap || x + w > n2_w) { t = o; break; }
		for (u32 r = 0; r < 16 && y + r < n2_h; r++) { u32 bits = g[r]; volatile u32 *row = n2_fb + (u64)(y + r) * n2_stride + x; for (u32 b = 0; b < w; b++) if (bits & (0x8000u >> b)) row[b] = fg; }
		x += w; i += w / 8;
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
		u32 bx = w * 344 / 1000, by = h * 310 / 1000, bw = w * 442 / 1000, bh = h * 80 / 1000;
		if (barco_ready()) {   /* the picture has its own title and search box */
			barco_draw(w, h);
			if (v->flags & B_EDIT) { n2_fill(bx + 32, by + 8, bw - 87, bh - 16, 0x081d30); n2_text(bx + 32, by + (bh - 16) / 2, v->url, (bw - 90) / 8, 0xf1dfad); }
		} else {
			n2_fill(0, 0, w, h, 0x061323);
			n2_fill(bx, by, bw, bh, 0x0b2a44); n2_fill(bx, by, bw, 2, 0xc6a15c); n2_fill(bx, by + bh - 2, bw, 2, 0xc6a15c);
			n2_text(bx + 32, by + (bh - 16) / 2, (v->flags & B_EDIT) ? v->url : "Escribe una direccion o una busqueda", (bw - 90) / 8, (v->flags & B_EDIT) ? 0xf1dfad : 0x8094a7);
			n2_text(w / 2 - 68, by - 60, "Sistema IA \245 - Internet", 20, 0xe8ca85);
		}
	} else {
		const u32 *s = SURFACE;
		for (u32 y = 0; y < h; y++) { volatile u32 *row = n2_fb + (u64)y * n2_stride; const u32 *src = s + (u64)y * w; for (u32 x = 0; x < w; x++) row[x] = src[x]; }
	}
	if (bar) {
		n2_fill(0, 0, w, 136, 0x071827); n2_fill(0, 135, w, 1, 0xc6a15c);
		u32 tabw = (w - 200) / 4;
		for (u32 i = 0; i < v->tabs && i < 4; i++) { n2_fill(20 + i * tabw, 0, tabw, 36, i == v->active ? 0x153850 : 0x0b2132); n2_text(28 + i * tabw, 10, v->title[i], 24, 0xe4cb91); }
		n2_text(w - 114, 10, "+", 1, 0xe8ca85);
		static const char ctl[4][2] = {"<", ">", "R", "X"};
		for (u32 i = 0; i < 4; i++) n2_text(i * 56 + 22, 57, ctl[i], 1, 0xd6ba79);
		n2_fill(232, 44, w - 240 - 232, 42, 0x0a2539); n2_fill(232, 44, w - 240 - 232, 1, 0xc6a15c); n2_fill(232, 85, w - 240 - 232, 1, 0xc6a15c);
		n2_text(246, 57, v->url, (w - 240 - 246) / 8, 0xe5e6df);
		n2_text(w - 220, 57, "* Favoritos", 11, 0xd6ba79); n2_text(w - 100, 57, "Voz", 3, 0x8094a7);
		n2_text(24, 104, "Inicio | Guardar favorito | Editar acceso | Cookies: se guardan | F1: lamas", 90, 0xabbed0);
	}
	/* 2026-12-18 (user: "carecen del simbolito de minimizar y algunas la x"): "-" and X, always there. */
	n2_fill(w - 88, 0, 44, 30, 0x23364a); n2_fill(w - 73, 14, 14, 2, 0xffffff); n2_fill(w - 44, 0, 44, 30, 0xc42b1c); n2_text(w - 26, 7, "X", 1, 0xffffff);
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

static void status(const char *s){bstr(D->status,s,128);}
static void publish(uint32_t sequence);
static __attribute__((noreturn)) void quit(void){uint64_t arena=D->arena;bzero((void *)arena,BROWSER_HEAP_PAGES*4096);bzero(D,sizeof(*D));n2_leave(0);}
/* Long work keeps answering the compositor: input waits in the queue, the event queue never fills. */
static void enqueue(const struct Message74 *m){
 if(m->type==CLOSE74){bzero(&A->request,sizeof(A->request));A->request.version=1;A->request.operation=1;A->request.token=++D->serial;ipc(22,(uint64_t)&A->request,sizeof(A->request));quit();}
 if(m->type==KEY74&&!m->key)return;if(m->type!=KEY74&&m->type!=MOUSE74)return;
 u32 next=(D->qt+1)&63;if(m->type==MOUSE74&&m->phase==MOVE74&&D->qh!=D->qt){u32 last=(D->qt-1)&63;if(D->queue[last].type==MOUSE74&&D->queue[last].phase==MOVE74){D->queue[last]=*m;return;}}
 if(next==D->qh)return;D->queue[D->qt]=*m;D->qt=next;
}
static void pump(void){publish(D->seq);for(;;){ipc(8,0,0);if(ipc(6,(uint64_t)&A->event,40)==40)break;}D->seq=A->event.sequence;enqueue(&A->event.message);}
static u64 tsc(void){u32 a,d;__asm__ volatile("rdtsc":"=a"(a),"=d"(d));return ((u64)d<<32)|a;}
static void pump_maybe(void){u64 now=tsc();if(now-D->last_pump>15000000u){pump();D->last_pump=tsc();}}
/* ---- Cookies ---- */
static void origin(const char *url,char *out,char *path){uint32_t i=bprefix(url,"https://")?8:7,k=0;while(url[i]&&url[i]!='/'&&url[i]!='?'&&url[i]!='#'&&k<127)out[k++]=(char)blower((uint8_t)url[i++]);out[k]=0;bstr(path,url[i]=='/'?url+i:"/",96);}
static void cookies_send(const char *url,char *out){char host[128],path[96];origin(url,host,path);out[0]=0;for(uint32_t i=0;i<6;i++){struct Cookie *c=&D->cookie[i];if(!c->pair[0]||!beq(c->origin,host)||(c->secure&&!bprefix(url,"https://"))||(c->expires&&A->response.time_ms>=c->expires))continue;uint32_t n=blen(c->path,96);uint32_t matching=1;for(uint32_t k=0;k<n;k++)if(path[k]!=c->path[k]){matching=0;break;}if(!matching||(n&&c->path[n-1]!='/'&&path[n]&&path[n]!='/'))continue;uint32_t len=blen(out,128),add=blen(c->pair,96);if(len+add+(len?2:0)>=128)continue;if(len)bappend(out,"; ",128);bappend(out,c->pair,128);}}
static void cookies_receive(const char *url){
 char host[128],default_path[96];origin(url,host,default_path);uint32_t cut=blen(default_path,96);while(cut>1&&default_path[cut-1]!='/')cut--;default_path[cut]=0;
 for(uint32_t pos=0;pos<A->response.header_bytes;){char line[256];uint32_t n=0;while(pos<A->response.header_bytes&&A->response.headers[pos]!='\n'){char c=A->response.headers[pos++];if(c!='\r'&&n<255)line[n++]=c;}if(pos<A->response.header_bytes)pos++;line[n]=0;if(!bprefix(line,"Set-Cookie:"))continue;
  uint32_t i=11;while(line[i]==' ')i++;char pair[96],path[96];n=0;uint32_t equal=0,valid=1;while(line[i]&&line[i]!=';'){uint8_t c=(uint8_t)line[i++];if(c=='=')equal=1;if(c<=32||c>=127||c==','||c=='"'||c=='\\'||n>=95){valid=0;continue;}pair[n++]=(char)c;}pair[n]=0;if(!valid||!equal||pair[0]=='=')continue;bstr(path,default_path,96);uint32_t secure=0,remove=0;uint64_t expires=0;
  while(line[i]){if(line[i]==';')i++;while(line[i]==' ')i++;char attr[128];n=0;while(line[i]&&line[i]!=';'){if(n<127)attr[n++]=line[i];i++;}attr[n]=0;
   if(bprefix(attr,"Domain=")||bprefix(attr,"Expires=")){valid=0;break;}
   if(bprefix(attr,"Path=")){if(attr[5]!='/'){valid=0;break;}bstr(path,attr+5,96);}
   if(beq(attr,"Secure"))secure=1;
   if(bprefix(attr,"Max-Age=")){uint32_t k=8,value=0;if(attr[k]=='-'){remove=1;continue;}if(!attr[k]){valid=0;break;}for(;attr[k];k++){if(attr[k]<'0'||attr[k]>'9'||value>86400){valid=0;break;}value=value*10+attr[k]-'0';}if(!value)remove=1;else expires=A->response.time_ms+(uint64_t)value*1000;}
  }
  if(!valid||(secure&&!bprefix(url,"https://")))continue;uint32_t chosen=6;for(uint32_t j=0;j<6;j++){struct Cookie *c=&D->cookie[j];uint32_t k=0;while(pair[k]&&pair[k]!='='&&c->pair[k]==pair[k])k++;if(beq(c->origin,host)&&beq(c->path,path)&&pair[k]=='='&&c->pair[k]=='='){chosen=j;break;}if(chosen==6&&!c->pair[0])chosen=j;}if(chosen==6)chosen=0;struct Cookie *c=&D->cookie[chosen];bzero(c,sizeof(*c));if(remove)continue;bstr(c->origin,host,128);bstr(c->path,path,96);bstr(c->pair,pair,96);c->secure=secure;c->expires=expires;
 }
}
#ifdef FU_PAD
__attribute__((used,noinline)) void fu_pad(void){__asm__ volatile(".fill 500,1,0x90");}
#endif
/* ---- Painting ---- */
static void fill(u32 *p,u32 n,u32 v){u64 c=n;__asm__ volatile("rep stosl":"+D"(p),"+c"(c):"a"(v):"memory");}
static void rect(s32 x,s32 y,s32 w,s32 h,u32 color,s32 top,s32 bottom){s32 W=(s32)D->width;if(x<0){w+=x;x=0;}if(x+w>W)w=W-x;if(y<top){h-=top-y;y=top;}if(y+h>bottom)h=bottom-y;if(w<=0||h<=0)return;for(s32 r=0;r<h;r++)fill(SURFACE+(u64)(y+r)*D->width+x,(u32)w,color);}
/* A run with TrueType letters (js/fuente.h): JS.BIN draws it into the surface, as the other JS.BIN calls do. */
__attribute__((noinline)) static void fu_run(const struct Item *t,s32 y,s32 top,s32 bottom,u32 color){
 const volatile struct JsInfo *j=(const void *)JS_UVA(JS_INFO_OFF);if(j->ready!=JS_READY||tsc()<j->tsc0||*(const volatile u64 *)JS_UVA(JS_CODE_OFF+FU_SIGN_OFF)!=FU_SIGN)return;
 struct FuJob *q=(struct FuJob *)JS_UVA(MQ_CSS_OFF+FU_JOB_AT);q->magic=FU_MAGIC;q->face=FU_ITEM_FACE(t->pad[1]);q->px=t->scale;q->color=color;q->x=t->x;q->y=y;q->top=top;q->bottom=bottom;q->width=D->width;q->len=t->len;q->uline=(t->flags&I_ULINE)!=0;q->surface=SURFACE;q->text=TEXT+t->off;
 ((FuDraw)JS_UVA(JS_CODE_OFF+FU_ENTRY_OFF))(q);
}
static void text_run(const struct Item *t,s32 y,s32 top,s32 bottom){
 u32 scale=t->scale,color=t->link&&t->link==D->selected?0x7A1FA2:t->pad[1]?(t->img|(u32)t->pad[0]<<16):(t->flags&I_LINK)?0x0B57D0:(t->flags&I_HEAD)?0x10243A:0x1A1A1A;s32 W=(s32)D->width,x=t->x;const u8 *s=TEXT+t->off;
 /* TrueType letters (js/fuente.h): JS.BIN draws the run. */
 if(t->pad[1]&FU_ITEM){fu_run(t,y,top,bottom,color);return;}
 for(u32 i=0;i<t->len;i++,x+=(s32)(8*scale)){u8 c=s[i];if(c==' ')continue;
  for(u32 r=0;r<16;r++){u8 bits=FONT[(u32)c*16+r];if(!bits)continue;if(t->flags&I_BOLD)bits|=bits>>1;
   for(u32 sy=0;sy<scale;sy++){s32 py=y+(s32)(r*scale+sy);if(py<top||py>=bottom)continue;u32 *row=SURFACE+(u64)py*D->width;
    for(u32 b=0;b<8;b++)if(bits&(128>>b))for(u32 sx=0;sx<scale;sx++){s32 px=x+(s32)(b*scale+sx);if(px>=0&&px<W)row[px]=color;}}}}
 if(t->flags&I_ULINE)rect(t->x,y+(s32)(15*scale),(s32)t->w,1,color,top,bottom);
}
/* Background and border of a box (js/maqueta.h). */
static void box(const struct Item *t,s32 y,s32 top,s32 bottom){s32 w=(s32)t->w,h=(s32)t->h,b=t->scale;if(t->off!=MQ_NONE)rect(t->x,y,w,h,t->off,top,bottom);if(t->len&MQ_HAS_BORDER){u32 c=t->len&0xFFFFFF;if(t->img&1)rect(t->x,y,w,b,c,top,bottom);if(t->img&4)rect(t->x,y+h-b,w,b,c,top,bottom);if(t->img&8)rect(t->x,y,b,h,c,top,bottom);if(t->img&2)rect(t->x+w-b,y,b,h,c,top,bottom);}}
static void picture(const struct Item *t,s32 y,s32 top,s32 bottom){
 const struct Picture *p=&PICS[t->img];if(p->state!=P_READY){rect(t->x,y,(s32)t->w,(s32)t->h,0xE8ECF0,top,bottom);return;}
 s32 W=(s32)D->width;u32 w=t->w,h=t->h,avg=p->w>w||p->h>h;const u32 *base=p->px+(u64)p->cur*((((u64)p->w*p->h*4+15)&~15ull)/4);
 for(u32 dy=0;dy<h;dy++){s32 py=y+(s32)dy;if(py<top)continue;if(py>=bottom)break;u32 *row=SURFACE+(u64)py*D->width;u32 sy=(u32)((u64)dy*p->h/h),sy2=(u32)(((u64)dy*2+1)*p->h/(h*2));const u32 *a=base+(u64)sy*p->w,*b=base+(u64)sy2*p->w;
  for(u32 dx=0;dx<w;dx++){s32 px=t->x+(s32)dx;if(px<0||px>=W)continue;u32 sx=(u32)((u64)dx*p->w/w);if(!avg){row[px]=a[sx];continue;}u32 sx2=(u32)(((u64)dx*2+1)*p->w/(w*2));
   u32 c0=a[sx],c1=a[sx2],c2=b[sx],c3=b[sx2];row[px]=((((c0>>2)&0x3F3F3F)+((c1>>2)&0x3F3F3F)+((c2>>2)&0x3F3F3F)+((c3>>2)&0x3F3F3F)));}
 }
}
static void chars(s32 x,s32 y,const char *s,u32 n,u32 color,s32 top,s32 bottom){
 s32 W=(s32)D->width;for(u32 i=0;i<n;i++,x+=8){const u8 *g=FONT+(u32)(u8)s[i]*16;for(u32 r=0;r<16;r++){s32 py=y+(s32)r;if(py<top||py>=bottom||!g[r])continue;u32 *row=SURFACE+(u64)py*D->width;for(u32 b=0;b<8;b++)if((g[r]&(128>>b))&&x+(s32)b>=0&&x+(s32)b<W)row[x+(s32)b]=color;}}
}
static void field(const struct Item *t,s32 y,s32 top,s32 bottom){
 const struct Field *f=&FIELDS[t->img];u32 on=D->focus==(u32)t->img+1u,n=blen(f->value,192);s32 w=(s32)t->w,h=(s32)t->h;
 if(f->kind==F_SUBMIT){rect(t->x,y,w,h,0xC4CCD4,top,bottom);rect(t->x+1,y+1,w-2,h-2,0xEEF1F4,top,bottom);chars(t->x+8,y+4,f->value,n,0x1A1A1A,top,bottom);return;}
 rect(t->x,y,w,h,on?0x0B57D0:0x8A949E,top,bottom);rect(t->x+1,y+1,w-2,h-2,0xFFFFFF,top,bottom);
 u32 cols=(u32)(w-10)/8,from=n+1>cols?n+1-cols:0;chars(t->x+5,y+4,f->value+from,n-from,0x1A1A1A,top,bottom);
 if(on)rect(t->x+5+(s32)((n-from)*8),y+18,8,2,0x0B57D0,top,bottom);
}
static s32 view_top(void){return D->bar?136:0;}
/* The bar under the page, above the kernel's status line (its last 30 rows): the system, the programs put away
 * and the way to Inicio and the lamas, as at the foot of the lamas (user, 2026-11-12). */
#define TBAR 28
#define PAGE_END (30+TBAR)
static s32 tbar_x(u32 i){struct NavShared *s=NAV;s32 x=120;for(u32 k=0;k<i;k++)x+=(s32)blen(s->prog[k],16)*8+30;return x;}
static void tbar(void){
 struct NavShared *s=NAV;s32 y=(s32)D->height-PAGE_END,b=y+TBAR;rect(0,y,(s32)D->width,TBAR,0x0B1A2A,y,b);
 chars(12,y+6,"Sistema IA \245",12,0xE8F6FF,y,b);
 if(s->magic==NAV_MAGIC)for(u32 i=0;i<s->progs&&i<NAV_PROGS;i++){u32 n=blen(s->prog[i],16);s32 x=tbar_x(i),w=(s32)n*8+24;
  rect(x,y+3,w,TBAR-6,0x20CFFF,y,b);rect(x+1,y+4,w-2,TBAR-8,0x12324F,y,b);chars(x+12,y+6,s->prog[i],n,0xE8F6FF,y,b);}
 {const char *t=idioma_tr(K,"F1 Inicio | F4 Lamas");s32 x=(s32)D->width-20-(s32)idioma_ancho16(K,t),W=(s32)D->width;
  while(*t){u16 g[16];u32 w=idioma_letra16(K,&t,g);for(u32 r=0;r<16;r++){s32 py=y+6+(s32)r;if(py<y||py>=b||!g[r])continue;u32 *row=SURFACE+(u64)py*D->width;for(u32 k=0;k<w;k++)if((g[r]&(0x8000u>>k))&&x+(s32)k>=0&&x+(s32)k<W)row[x+(s32)k]=0xE8F6FF;}x+=(s32)w;}}
}
static u32 scroll_max(void){s32 view=(s32)D->height-PAGE_END-view_top();return (s32)D->doc_h>view?D->doc_h-(u32)view:0;}
static void draw(void){n2_dirty=1;
 D->need_draw=0;if(!D->big||!D->width||!D->height)return;
 fill(SURFACE,D->width*D->height,0xFFFFFF);s32 top=view_top(),bottom=(s32)D->height-PAGE_END;
 u32 max=scroll_max();if(D->scroll>max)D->scroll=max;s32 shift=top-(s32)D->scroll;
 for(u32 i=0;i<D->items;i++){const struct Item *t=&ITEMS[i];s32 y=t->y+shift;if(y>=bottom||y+(s32)t->h<=top)continue;
  if((t->flags&(I_RULE|I_MONO))==(I_RULE|I_MONO))box(t,y,top,bottom);else if(t->flags&I_INPUT)field(t,y,top,bottom);else if(t->flags&I_IMAGE)picture(t,y,top,bottom);else if(t->flags&I_RULE)rect(t->x,y,(s32)t->w,1,0xB0B8C0,top,bottom);else text_run(t,y,top,bottom);}
 if(max){s32 th=bottom-top,bar=th*th/(s32)D->doc_h;if(bar<24)bar=24;s32 at=top+(th-bar)*(s32)D->scroll/(s32)max;rect((s32)D->width-12,top,12,th,0xEEF0F2,top,bottom);rect((s32)D->width-10,at,8,bar,0x8A949E,top,bottom);}
 tbar();D->flip=(D->flip+1)%3;
}
/* ---- Pages and pictures ---- */
static void relayout(void){struct Tab *t=&D->tab[D->active];char keep[24];bstr(keep,t->title,24);layout(HTML,D->html_len,t->url,t);if(!t->title[0])bstr(t->title,keep,24);D->need_draw=1;}
/* The browser's own pages, translated (2026-12-05). The page font is code page 437 reached through HTML, so a letter
 * outside ASCII goes as an entity, an accented extra letter as its plain one; the catalog keys are "pag|" + the
 * Spanish (Russian and Chinese get English there: the page font has no Cyrillic nor Chinese). */
static const u16 U437[38]={0xC7,0xFC,0xE9,0xE2,0xE4,0xE0,0xE5,0xE7,0xEA,0xEB,0xE8,0xEF,0xEE,0xEC,0xC4,0xC5,0xC9,0xE6,0xC6,0xF4,0xF6,0xF2,0xFB,0xF9,0xFF,0xD6,0xDC,0xA2,0xA3,0xA5,'?','?',0xE1,0xED,0xF3,0xFA,0xF1,0xD1};
static u32 hraw(u32 n,const char *s){while(*s&&n<4000)HTML[n++]=(u8)*s++;return n;}
static u32 hput(u32 n,const char *es){
 char key[200];u32 k=0;const char *pre="pag|";while(pre[k]){key[k]=pre[k];k++;}for(const char *s=es;*s&&k<199;s++)key[k++]=*s;key[k]=0;
 const char *t=idioma_tr(K,key);if(t==key)t=es;const struct Idioma *I=idioma_de(K);
 while(*t&&n<3990){u8 c=(u8)*t++;
  if(c>=1&&c<=8){u8 d=(u8)*t;if(d)t++;u32 x=(u32)(c-1)*224+(d>=32?d-32u:0);c='?';if(I&&I->version>=2&&I->ext16&&x<I->ext16_count&&I->ext16[x].kind==1)c=I->ext16[x].base;}
  u32 u=c<0x80?c:c<0xA6?U437[c-0x80]:c==0xA8?0xBF:c==0xAD?0xA1:c==0xAE?0xAB:c==0xAF?0xBB:'?';
  if(u<0x80){HTML[n++]=(u8)u;continue;}
  HTML[n++]='&';HTML[n++]='#';HTML[n++]=(u8)('0'+u/100);HTML[n++]=(u8)('0'+u/10%10);HTML[n++]=(u8)('0'+u%10);HTML[n++]=';';}
 return n;}
static void page_msg(const char *h,const char *m){u32 n=hraw(0,"<h1>");n=hput(n,h);n=hraw(n,"</h1><p>");if(m)n=hput(n,m);D->html_len=n;D->pics=0;D->pix_top=PIX_BASE;D->scroll=0;relayout();}
static void page_text(const char *a,const char *b){u32 n=0;for(const char *s=a;*s;s++)HTML[n++]=(u8)*s;if(b)for(const char *s=b;*s&&n<4000;s++)HTML[n++]=(u8)*s;D->html_len=n;D->pics=0;D->pix_top=PIX_BASE;D->scroll=0;relayout();}
/* The browser's own connections (js/red/red.h, WEB.MOD): used when JS.BIN has them; otherwise the kernel's broker. */
#define NETJ ((struct NetJob *)JS_UVA(NET_JOB_OFF))
static u32 net_call(u32 op){const volatile struct JsInfo *j=(const void *)JS_UVA(JS_INFO_OFF);if(j->ready!=JS_READY||tsc()<j->tsc0||*(const volatile u64 *)JS_UVA(JS_CODE_OFF+NET_SIGN_OFF)!=NET_SIGN)return NET_NO;struct NetJob *q=NETJ;q->magic=NET_MAGIC;q->op=op;return ((NetCall)JS_UVA(JS_CODE_OFF+NET_ENTRY_OFF))(q);}
static int request(const char *url,uint32_t operation){
 if(operation&&D->web){net_call(NET_STOP);D->web=0;return 1;}
 if(!operation){struct NetJob *q=NETJ;bstr(q->url,url,192);q->token=D->serial+1;if(net_call(NET_START)!=NET_NO){D->serial++;D->web=1;D->rc=0;return 1;}}
 D->web=0;bzero(&A->request,sizeof(A->request));A->request.version=1;A->request.operation=operation;A->request.token=++D->serial;if(url)bstr(A->request.url,url,192);if(!operation)cookies_send(url,A->request.cookie);int64_t r=ipc(22,(uint64_t)&A->request,sizeof(A->request));D->rc=(int32_t)r;if(r<0){if(r==-13){D->blocked++;if(!D->kind||D->kind==K_PAGE)status("URL bloqueada.");}else status("Transporte ocupado.");return 0;}return 1;}
static void navigate(const char *url,uint32_t history){char copy[192];bstr(copy,url,192);if(!D->big){status("Falta memoria (384 MiB) o el paquete de modulos del navegador.");return;}if(!request(copy,0))return;struct Tab *t=&D->tab[D->active];t->token=D->serial;t->loading=1;t->home=0;D->kind=K_PAGE;D->wait=0;D->known=0;D->focus=0;D->scroll=0;bstr(t->url,copy,192);bstr(t->title,"Cargando...",24);bstr(D->input,copy,192);D->editing=0;D->mode=0;D->bar=1;D->selected=0;D->need_draw=1;status("Cargando...");
 if(history){D->redirects=0;if(t->count&&t->position+1<t->count)t->count=t->position+1;if(t->count==4){for(uint32_t i=0;i<3;i++)bcopy(t->history[i],t->history[i+1],192);t->count=3;}bstr(t->history[t->count++],copy,192);t->position=t->count-1;}}
/* Only a load in progress is stopped: asking the kernel to stop nothing answered "Transporte ocupado". */
static void stop(void){D->wait=0;if(!D->kind&&!D->tab[D->active].loading)return;if(request(0,1)){D->tab[D->active].loading=0;D->kind=K_NONE;status("Solicitud detenida.");}}
static void home(void){stop();D->tab[D->active].home=1;D->editing=0;D->mode=0;D->input[0]=0;D->items=0;D->doc_h=0;status("Inicio");}
static void tab_new(void){if(D->tabs==4){status("Limite: cuatro pestanas.");return;}stop();D->active=D->tabs++;struct Tab *t=&D->tab[D->active];bzero(t,sizeof(*t));t->home=1;bstr(t->title,"Nueva pestana",24);D->input[0]=0;D->editing=0;D->mode=0;status("Nueva pestana.");}
static void tab_show(void){struct Tab *t=&D->tab[D->active];bstr(D->input,t->url,192);D->editing=0;D->mode=0;if(!t->home&&t->url[0])navigate(t->url,0);else{D->items=0;D->doc_h=0;}}
static void tab_switch(uint32_t index){if(index>=D->tabs||index==D->active)return;stop();D->active=index;tab_show();}
/* The X on the last tab: MONDAT.BIN closes the browser the kernel's way (F1) and then opens the lamas. */
static void close_to_lamas(void){
 struct NavShared *s=NAV;if(s->magic!=NAV_MAGIC){bzero(s,sizeof(*s));s->magic=NAV_MAGIC;}stop();s->go_lamas=NAV_CLOSE;status("Cerrando el navegador...");
}
static void minimize(void);
static void go_home(void){struct NavShared *s=NAV;if(s->magic!=NAV_MAGIC){bzero(s,sizeof(*s));s->magic=NAV_MAGIC;}s->go_lamas=NAV_HOME;status("Minimizado: vuelve con Internet > Navegar.");}
static void tbar_click(u32 x){
 struct NavShared *s=NAV;if(x>=D->width-190){if(x<D->width-106)go_home();else minimize();return;}
 if(s->magic==NAV_MAGIC)for(u32 i=0;i<s->progs&&i<NAV_PROGS;i++){s32 x0=tbar_x(i),w=(s32)blen(s->prog[i],16)*8+24;if((s32)x>=x0&&(s32)x<x0+w){s->run=s->slot[i]+1;minimize();return;}}
}
/* The "-": hidden but alive, back with Internet > Navegar. */
static void minimize(void){struct NavShared *s=NAV;if(s->magic!=NAV_MAGIC){bzero(s,sizeof(*s));s->magic=NAV_MAGIC;}s->go_lamas=NAV_MIN;status("Minimizado: vuelve con Internet > Navegar.");}
static void tab_close(void){if(D->tabs==1){close_to_lamas();return;}stop();for(uint32_t i=D->active;i+1<D->tabs;i++)bcopy(&D->tab[i],&D->tab[i+1],sizeof(struct Tab));D->tabs--;if(D->active>=D->tabs)D->active=D->tabs-1;tab_show();}
static void history(int forward){struct Tab *t=&D->tab[D->active];if(!t->count||(forward?t->position+1>=t->count:t->position==0))return;t->position=forward?t->position+1:t->position-1;navigate(t->history[t->position],0);}
/* Every page that loads goes to the front of the history; the same address only once. */
static void history_add(const char *url,const char *title){
 struct NavShared *s=NAV;if(s->magic!=NAV_MAGIC){bzero(s,sizeof(*s));s->magic=NAV_MAGIC;}
 if(!url[0]||bprefix(url,"https://favoritos/"))return;
 for(u32 i=0;i<s->count;i++){u32 k=(s->next+NAV_HISTORY-1-i)%NAV_HISTORY;if(beq(s->h[k].url,url)){bstr(s->h[k].title,title,24);if(i==0)return;struct NavHistory e=s->h[k];
  for(u32 j=i;j>0;j--){u32 a=(s->next+NAV_HISTORY-1-j)%NAV_HISTORY,c=(s->next+NAV_HISTORY-j)%NAV_HISTORY;s->h[a]=s->h[c];}s->h[(s->next+NAV_HISTORY-1)%NAV_HISTORY]=e;return;}}
 bstr(s->h[s->next].url,url,192);bstr(s->h[s->next].title,title,24);s->next=(s->next+1)%NAV_HISTORY;if(s->count<NAV_HISTORY)s->count++;
}
static void favorites(void){u32 n=0;n=hraw(n,"<h1>");n=hput(n,"Favoritos de la sesion");n=hraw(n,"</h1>");for(uint32_t i=0;i<D->favorite_count;i++){const char *o="<p><a href=\"";for(const char *s=o;*s;s++)HTML[n++]=(u8)*s;for(const char *s=D->favorite[i];*s;s++)HTML[n++]=(u8)*s;HTML[n++]='"';HTML[n++]='>';for(const char *s=D->favorite[i];*s;s++)HTML[n++]=(u8)*s;o="</a>";for(const char *s=o;*s;s++)HTML[n++]=(u8)*s;}
 /* The history after the favourites, newest first: the kernel's bar has no room for its own button. */
 {struct NavShared *s=NAV;const char *o;n=hraw(n,"<h1>");n=hput(n,"Historial");n=hraw(n,"</h1>");if(!(s->magic==NAV_MAGIC&&s->count)){n=hraw(n,"<p>");n=hput(n,"Todavia no has visitado ninguna pagina.");}
  if(s->magic==NAV_MAGIC)for(u32 i=0;i<s->count;i++){const struct NavHistory *e=&s->h[(s->next+NAV_HISTORY-1-i)%NAV_HISTORY];o="<p><a href=\"";for(const char *q=o;*q;q++)HTML[n++]=(u8)*q;for(const char *q=e->url;*q;q++)HTML[n++]=(u8)*q;HTML[n++]='"';HTML[n++]='>';
   for(const char *q=e->title[0]?e->title:e->url;*q;q++)HTML[n++]=(u8)*q;o="</a> - ";for(const char *q=o;*q;q++)HTML[n++]=(u8)*q;for(const char *q=e->url;*q&&q<e->url+60;q++)HTML[n++]=(u8)*q;o="</p>";for(const char *q=o;*q;q++)HTML[n++]=(u8)*q;}}
 D->html_len=n;D->pics=0;D->pix_top=PIX_BASE;D->scroll=0;D->mode=1;D->selected=0;{struct Tab *t=&D->tab[D->active];char keep[192];bstr(keep,t->url,192);bstr(t->url,"https://favoritos/",192);relayout();bstr(t->url,keep,192);}status("Favoritos de la sesion.");}
static void favorite_add(void){struct Tab *t=&D->tab[D->active];if(t->home||!t->url[0])return;for(uint32_t i=0;i<D->favorite_count;i++)if(beq(t->url,D->favorite[i])){status("Este favorito ya existe.");return;}if(D->favorite_count==8){status("Limite: ocho favoritos.");return;}bstr(D->favorite[D->favorite_count++],t->url,192);status("Favorito guardado en esta sesion.");}
static int response_header(const char *name,char *out){
 uint32_t need=blen(name,64);for(uint32_t i=0;i<A->response.header_bytes;){uint32_t start=i;while(i<A->response.header_bytes&&A->response.headers[i]!='\n')i++;uint32_t end=i;if(i<A->response.header_bytes)i++;if(end-start<=need||A->response.headers[start+need]!=':')continue;uint32_t k=0;while(k<need&&blower((uint8_t)A->response.headers[start+k])==blower((uint8_t)name[k]))k++;if(k!=need)continue;start+=need+1;while(start<end&&A->response.headers[start]==' ')start++;while(end>start&&(A->response.headers[end-1]=='\r'||A->response.headers[end-1]==' '))end--;if(end-start>=192)return 0;bcopy(out,A->response.headers+start,end-start);out[end-start]=0;return 1;}return 0;
}
static char *num(char *p,u32 v){char r[10];u32 k=0;do{r[k++]=(char)('0'+v%10);v/=10;}while(v);while(k)*p++=r[--k];*p=0;return p;}
static void page_status(void){char s[128];char *p=s;const char *h=idioma_tr(K,D->secure?"HTTPS verificado":"HTTP sin cifrar");while(*h)*p++=*h++;u32 ready=0,failed=0,total=0;for(u32 i=0;i<D->pics;i++){total++;if(PICS[i].state==P_READY)ready++;else if(PICS[i].state==P_FAILED)failed++;}if(total){h=idioma_tr(K," | imagenes ");while(*h)*p++=*h++;p=num(p,ready);*p++='/';p=num(p,total);if(failed){h=idioma_tr(K," (");while(*h)*p++=*h++;p=num(p,failed);h=idioma_tr(K," sin mostrar)");while(*h)*p++=*h++;}if(D->kind==K_IMAGE){h=idioma_tr(K," | cargando");while(*h)*p++=*h++;}}if(MQ_ERR){h=idioma_tr(K," | maqueta error ");while(*h)*p++=*h++;p=num(p,MQ_ERR);}if(MQJ->nsheets){h=idioma_tr(K," | estilos ");while(*h)*p++=*h++;p=num(p,D->css_ok);*p++='/';p=num(p,MQJ->nsheets);if(D->css_err){h=idioma_tr(K," (error ");while(*h)*p++=*h++;p=num(p,D->css_err);*p++=')';}}*p=0;status(s);}
/* The next picture closest to what is on screen goes first. */
#define IMG_TRIES 4u
#define IMG_WAIT 1500000000ull
static void pic_next(void){
 D->kind=K_NONE;D->pic=~0u;
 s32 top=(s32)D->scroll,bottom=top+(s32)D->height;u32 best=~0u;
 for(u32 i=0;i<D->items&&best==~0u;i++){const struct Item *t=&ITEMS[i];if((t->flags&I_IMAGE)&&PICS[t->img].state==P_PENDING&&t->y<bottom&&t->y+(s32)t->h>top)best=t->img;}
 for(u32 i=0;i<D->pics&&best==~0u;i++)if(PICS[i].state==P_PENDING)best=i;
 while(best!=~0u){D->redirects=0;if(request(PICS[best].url,0)){D->kind=K_IMAGE;D->pic=best;D->tab[D->active].token=D->serial;page_status();return;}
  /* The connection of the page or the last picture may still be closing: wait, do not give it up. */
  if(D->rc==-11&&PICS[best].tries<IMG_TRIES){PICS[best].tries++;D->wait=tsc()+IMG_WAIT;page_status();return;}
  PICS[best].state=P_FAILED;best=~0u;for(u32 i=0;i<D->pics;i++)if(PICS[i].state==P_PENDING){best=i;break;}}
 relayout();page_status();
}
/* The page's external style sheets (js/maqueta.h), one after another, then the pictures. */
static void css_next(void){
 struct MqJob *q=MQJ;
 while(D->sheet<q->nsheets&&D->sheet<MQ_SHEETS){D->redirects=0;if(request(q->sheets[D->sheet],0)){D->kind=K_CSS;D->tab[D->active].token=D->serial;status("Cargando estilos de la pagina...");return;}D->sheet++;}
 if(D->sheet&&D->sheet<99){D->sheet=99;relayout();}
 pic_next();
}
static void css_done(void){struct MqJob *q=MQJ;u32 n=A->response.body_bytes;if(!n)D->css_err=2000;else if(q->css_len+n+2>=MQ_CSS_BYTES-4096)D->css_err=3000;if(n&&q->css_len+n+2<MQ_CSS_BYTES-4096){D->css_ok++;bcopy(MQCSS+q->css_len,SINK,n);q->css_len+=n;MQCSS[q->css_len++]='\n';}D->sheet++;css_next();}
static void image_done(void){
 struct Picture *p=&PICS[D->pic];struct Image im;u32 n=A->response.body_bytes;
 /* Flag 64 means the connection ended without a clean close, as Google's does: with every byte
  * the server announced, the picture is whole all the same. */
 u32 whole=!(A->response.flags&64);if(!whole){char len[192];if(response_header("Content-Length",len)){u32 v=0;for(u32 i=0;len[i]>='0'&&len[i]<='9'&&i<9;i++)v=v*10+(u32)(len[i]-'0');whole=v==n;}}
 if(A->response.status==200&&n&&whole&&image_decode(SINK,n,&im)){p->w=im.w;p->h=im.h;p->px=im.px;p->frames=im.frames;p->cur=0;p->next=0;for(u32 k=0;k<im.frames;k++)p->delay[k]=im.delay[k];p->state=P_READY;}else p->state=P_FAILED;
 relayout();pic_next();
}
static void poll(void){
 if(ipc(23,(uint64_t)&A->response,sizeof(A->response))!=sizeof(A->response))return;D->width=A->response.width;D->height=A->response.height;D->big=!!(A->response.flags&BIG_READY_FLAG);
 if(D->web){struct NetJob *q=NETJ;net_call(NET_STEP);volatile struct BrowserResponse *r=&A->response;r->token=q->token;r->state=q->state;r->error=q->error;r->status=q->status;r->flags=q->flags;r->body_bytes=q->body_bytes;u32 h=q->header_bytes<1023?q->header_bytes:0;bcopy((void *)r->headers,q->headers,h);r->header_bytes=h;}
 struct Tab *t=&D->tab[D->active];if(!D->kind||A->response.token!=t->token)return;u32 state=A->response.state;
 if(state==7){u32 st=A->response.status;
  if(D->kind==K_CSS&&st!=200){D->css_err=st;D->sheet++;css_next();return;}
  if(st==301||st==302||st==303||st==307||st==308){char location[192],resolved[192];const char *from=D->kind==K_IMAGE?PICS[D->pic].url:t->url;
   if(++D->redirects>4||!response_header("Location",location)||!burl(from,location,resolved)||(bprefix(from,"https://")&&!bprefix(resolved,"https://"))){if(D->kind==K_IMAGE){PICS[D->pic].state=P_FAILED;pic_next();return;}t->loading=0;D->kind=K_NONE;status("Redireccion rechazada: bucle, URL invalida o rebaja de HTTPS a HTTP.");page_msg("No se pudo cargar","Redireccion rechazada.");return;}
   if(D->kind==K_IMAGE){bstr(PICS[D->pic].url,resolved,192);if(request(resolved,0))t->token=D->serial;else{PICS[D->pic].state=P_FAILED;pic_next();}return;}
   u32 keep=D->redirects;navigate(resolved,0);D->redirects=keep;if(t->count)bstr(t->history[t->position],resolved,192);return;}
  if(D->kind==K_IMAGE){image_done();return;}
  if(D->kind==K_CSS){css_done();return;}
  D->redirects=0;t->loading=0;if(D->web){bstr(t->url,NETJ->final,192);bstr(D->input,t->url,192);if(t->count)bstr(t->history[t->position],t->url,192);}cookies_receive(t->url);D->secure=!!(A->response.flags&256);u32 n=A->response.body_bytes;if(n>BIG_SINK_BYTES)n=BIG_SINK_BYTES;bcopy(HTML,SINK,n);n=scripts(HTML,n);D->html_len=n;D->pics=0;D->pix_top=PIX_BASE;D->scroll=0;t->title[0]=0;MQJ->css_len=0;MQJ->nsheets=0;D->sheet=0;D->css_ok=0;D->css_err=0;
  layout(HTML,n,t->url,t);if(!t->title[0])bstr(t->title,"Documento",24);history_add(t->url,t->title);
  if(!D->items&&st==200)page_msg("Pagina sin contenido visible","Esta pagina se construye con JavaScript, que este navegador todavia no ejecuta.");
  D->need_draw=1;css_next();return;}
 if(state>=8){if(D->kind==K_CSS){D->css_err=1000+A->response.error;D->sheet++;css_next();return;}if(D->kind==K_IMAGE&&PICS[D->pic].tries<IMG_TRIES&&A->response.error!=15){PICS[D->pic].tries++;D->kind=K_NONE;D->wait=tsc()+IMG_WAIT;return;}if(D->kind==K_IMAGE){PICS[D->pic].state=P_FAILED;relayout();pic_next();return;}
  t->loading=0;D->kind=K_NONE;bstr(t->title,"Error de red",24);u32 e=A->response.error;const char *s=e==3?"Red sin configurar o sin controlador compatible.":e==13?"El servidor envio la pagina comprimida en un formato no admitido.":e==17?"HTTPS rechazado: conexion, certificado, fecha o entropia no validos.":e==7?"Tiempo de espera agotado.":e==5?"No se encontro el servidor (DNS).":e==15?"Solicitud detenida.":0;
  /* Any other failure says its number: without it the cause cannot be told apart. */
  char coded[32];if(!s){const char *base="Error HTTP/HTTPS, codigo ";u32 k=0;while(base[k]){coded[k]=base[k];k++;}if(e>=10)coded[k++]=(char)('0'+e/10%10);coded[k++]=(char)('0'+e%10);coded[k++]='.';coded[k]=0;s=coded;}
  status(s);page_msg("No se pudo cargar la pagina",s);}
}
/* ---- Input ---- */
/* The text boxes of the form first, then what fits of its hidden fields: a URL holds 191 bytes. */
/* Google answers searches only to full JavaScript (2026-11-12, user's choice): its own search box goes to
 * DuckDuckGo with the same words, as the address bar already does. */
static int google_search(const char *a){const char *p=a+(bprefix(a,"https://")?8:bprefix(a,"http://")?7:0);if(p==a)return 0;if(bprefix(p,"www."))p+=4;if(!bprefix(p,"google."))return 0;while(*p&&*p!='/')p++;return beq(p,"/search");}
static void form_send(u32 form){
 char u[192];
 if(google_search(FORMS[form]))for(u32 i=0;i<D->fields;i++){const struct Field *f=&FIELDS[i];if(f->form!=form||f->kind!=F_TEXT||!beq(f->name,"q"))continue;
  bstr(u,"https://duckduckgo.com/html/?q=",192);u32 n=blen(u,192);if(!bquery(f->value,u,&n)){status("Texto demasiado largo.");return;}navigate(u,1);return;}
 bstr(u,FORMS[form],192);u32 n=blen(u,192);u32 first=1;
 for(u32 i=0;i<D->fields;i++){const struct Field *f=&FIELDS[i];if(f->form!=form||f->kind!=F_TEXT)continue;u32 nl=blen(f->name,48);if(n+nl+2>=192){status("Texto demasiado largo.");return;}u[n++]=first?'?':'&';first=0;bcopy(u+n,f->name,nl);n+=nl;u[n++]='=';u[n]=0;if(!bquery(f->value,u,&n)){status("Texto demasiado largo.");return;}}
 for(u32 i=0;i<D->fields;i++){const struct Field *f=&FIELDS[i];if(f->form!=form||f->kind!=F_HIDDEN||!f->value[0])continue;u32 nl=blen(f->name,48),vl=blen(f->value,192);if(n+nl+vl+2>=192)continue;u[n++]=first?'?':'&';first=0;bcopy(u+n,f->name,nl);n+=nl;u[n++]='=';bcopy(u+n,f->value,vl);n+=vl;u[n]=0;}
 navigate(u,1);
}
static void edit(uint32_t shortcut){D->focus=0;D->bar=1;D->editing=1;D->input[0]=0;D->mode=shortcut?2:0;D->target=shortcut?shortcut-1:0;D->need_draw=1;status(shortcut?"Escribe una URL y pulsa Enter para guardar este acceso.":"Escribe una direccion o busqueda y pulsa Enter.");}
/* Spanish dead keys: acute (0xEF) and diaeresis (0xF9) combine with the next letter. */
static uint32_t baccent(uint32_t k,uint32_t dead){if(dead==0xF9)return k=='u'?0x81:k=='U'?0x9A:k;return k=='a'?0xA0:k=='e'?0x82:k=='i'?0xA1:k=='o'?0xA2:k=='u'?0xA3:k=='E'?0x90:k;}
static void scroll_to(s32 v){u32 max=scroll_max();u32 next=v<0?0:(u32)v>max?max:(u32)v;if(next!=D->scroll){D->scroll=next;D->need_draw=1;}}
static void key(uint32_t k){struct Tab *t=&D->tab[D->active];if(k==0)return;if(D->mode==3&&k>='1'&&k<='5'){edit(k-'0');return;}if(k==518||k==516){if(t->url[0])navigate(t->url,0);return;}if(k==517){edit(0);return;}if(k==27){if(D->kind)stop();D->focus=0;D->editing=0;D->bar=0;D->mode=0;D->need_draw=1;return;}
 if(D->editing){uint32_t n=blen(D->input,192);if(k==8){if(n)D->input[n-1]=0;}else if(k==13){char u[192];if(baddress(D->input,u)){if(D->mode==2){bstr(D->shortcut[D->target],u,192);D->editing=0;D->mode=0;status("Acceso guardado en esta sesion.");}else navigate(u,1);}else status("Direccion no valida o demasiado larga (maximo 191 bytes).");}else if(k>=32&&k<256&&n<191){if(k==0xEF||k==0xF9){D->dead=k;return;}if(D->dead){k=baccent(k,D->dead);D->dead=0;}D->input[n]=(char)k;D->input[n+1]=0;}return;}
 if(D->focus){struct Field *f=&FIELDS[D->focus-1];uint32_t n=blen(f->value,192);
  if(k==13){form_send(f->form);return;}
  if(k==8){if(n){f->value[n-1]=0;f->keep=1;}D->need_draw=1;return;}
  if(k>=32&&k<256){if(k==0xEF||k==0xF9){D->dead=k;return;}if(D->dead){k=baccent(k,D->dead);D->dead=0;}if(n<120){f->value[n]=(char)k;f->value[n+1]=0;f->keep=1;}D->need_draw=1;return;}
 }
 if(k==9){if(D->links){D->selected=(D->selected%D->links)+1;for(u32 i=0;i<D->items;i++)if(ITEMS[i].link==D->selected){s32 view=(s32)D->height-PAGE_END-view_top();if(ITEMS[i].y<(s32)D->scroll||ITEMS[i].y>(s32)D->scroll+view-24)scroll_to(ITEMS[i].y-40);break;}D->need_draw=1;}return;}if(k==13&&D->selected&&D->selected<=D->links){char u[192];bstr(u,LINKS[D->selected-1],192);navigate(u,1);return;}
 if(k==256){history(0);return;}if(k==257){history(1);return;}if(k==261){scroll_to((s32)D->scroll-80);return;}if(k==262){scroll_to((s32)D->scroll+80);return;}if(k==258){scroll_to(0);return;}if(k==259){scroll_to(0x7fffffff);return;}if(k>=32&&k<256){
  /* Typing on a page goes to its first text box; only without one does it go to the address bar. */
  for(u32 i=0;i<D->items;i++)if((ITEMS[i].flags&I_INPUT)&&FIELDS[ITEMS[i].img].kind==F_TEXT){D->focus=(u32)ITEMS[i].img+1u;s32 view=(s32)D->height-PAGE_END-view_top();if(ITEMS[i].y<(s32)D->scroll||ITEMS[i].y>(s32)D->scroll+view-24)scroll_to(ITEMS[i].y-40);key(k);return;}
  edit(0);key(k);}
}
static void mouse(const struct Message74 *m){uint32_t x=(uint32_t)m->x,y=(uint32_t)m->y;u32 was=D->bar;if(y<14)D->bar=1;else if(y>150&&!D->editing)D->bar=0;if(was!=D->bar)D->need_draw=1;if(m->phase!=DOWN74)return;
 if(y<30&&x>=D->width-88){if(x>=D->width-44)tab_close();else minimize();return;}
 if(y>=D->height-PAGE_END&&y<D->height-30){tbar_click(x);return;}
 if(D->bar&&y<36){if(x>=D->width-132){tab_new();return;}uint32_t width=(D->width-200)/4;if(x>=20)tab_switch((x-20)/width);return;}
 if(D->bar&&y>=44&&y<86){if(x<224){if(x<56)history(0);else if(x<112)history(1);else if(x<168){if(D->tab[D->active].url[0])navigate(D->tab[D->active].url,0);}else stop();}else if(x<D->width-240)edit(0);else if(x<D->width-100)favorites();else status("Voz: aun no conectada.");return;}
 if(D->bar&&y>=96&&y<130){if(x<90)home();else if(x<250)favorite_add();else if(x<400){D->mode=3;status("Editar acceso: pulsa 1, 2, 3, 4 o 5 y escribe la nueva direccion.");}else status("Cookies: se guardan en Navegador/cookies.bin al abrir el navegador.");return;}
 struct Tab *t=&D->tab[D->active];if(t->home&&D->mode!=1){uint32_t left=D->width*344/1000,top=D->height*310/1000;
 if(x>=left&&x<left+D->width*442/1000&&y>=top&&y<top+D->height*80/1000){if(x>=left+D->width*400/1000)status("Voz: aun no conectada.");else edit(0);return;}
 left=D->width*447/1000;top=D->height*433/1000;if(x>=left&&y>=top&&y<top+D->height*118/1000){uint32_t step=D->width*73/1000,i=(x-left)/step;if(i<5&&(x-left)%step<D->width*59/1000){if(!i&&!D->shortcut[0][0])favorites();else if(D->shortcut[i][0])navigate(D->shortcut[i],1);else edit(i+1);}}return;}
 s32 top=view_top();if((s32)y<top)return;
 if(x>=D->width-14){s32 th=(s32)D->height-PAGE_END-top;if(th>0)scroll_to((s32)((u64)((s32)y-top)*scroll_max()/(u32)th));return;}
 s32 dy=(s32)y-top+(s32)D->scroll;
 if(D->focus){D->focus=0;D->need_draw=1;}
 for(u32 i=0;i<D->items;i++){const struct Item *q=&ITEMS[i];if((q->flags&I_INPUT)&&dy>=q->y&&dy<q->y+(s32)q->h&&(s32)x>=q->x&&(s32)x<q->x+(s32)q->w){const struct Field *f=&FIELDS[q->img];if(f->kind==F_SUBMIT)form_send(f->form);else{D->focus=(u32)q->img+1u;D->need_draw=1;}return;}}
 for(u32 i=0;i<D->items;i++){const struct Item *q=&ITEMS[i];if(q->link&&dy>=q->y&&dy<q->y+(s32)q->h&&(s32)x>=q->x&&(s32)x<q->x+(s32)q->w){char u[192];bstr(u,LINKS[q->link-1],192);navigate(u,1);return;}}
}
static void publish(uint32_t sequence){struct BrowserView *v=&A->view;bzero(v,sizeof(*v));struct Tab *t=&D->tab[D->active];u32 is_home=t->home&&D->mode!=1;{struct NavShared *ns=NAV;if(ns->magic==NAV_MAGIC)ns->on_home=is_home;}v->version=1;v->sequence=sequence;v->flags=(is_home?B_HOME:B_SURFACE)|(D->bar?B_BAR:0)|(D->editing?B_EDIT:0)|((t->loading||D->kind)?B_BUSY:0);v->active=D->active;v->tabs=D->tabs;v->links=D->links;v->selected=D->selected;v->blocked=D->blocked;bstr(v->url,D->editing?D->input:t->url,192);bstr(v->status,D->status,128);for(uint32_t i=0;i<4;i++)bstr(v->title[i],D->tab[i].title,24);v->style[27]=(u8)D->flip;
 ipc(24,(uint64_t)v,sizeof(*v));D->updates++;
}
/* Animated GIFs: move each to its next frame when its time comes; the page is painted again. */
static void anim(void){
 if(!D->big||D->tab[D->active].home||D->kind==K_PAGE)return;const volatile struct JsInfo *j=(const void *)JS_UVA(JS_INFO_OFF);u64 hz=j->tsc_hz>100000000u?j->tsc_hz:2000000000u,now=tsc();u32 any=0;
 for(u32 i=0;i<D->pics&&i<MAX_IMAGES;i++){struct Picture *p=&PICS[i];if(p->state!=P_READY||p->frames<2)continue;
  if(!p->next){p->next=now+hz*p->delay[0]/100;continue;}if(now<p->next)continue;
  p->cur=(p->cur+1)%p->frames;p->next=now+hz*p->delay[p->cur]/100;any=1;}
 if(any){draw();publish(D->seq);}
}
static void n2_run(void){
#ifdef NAV_SPIN
 {volatile int spin=1;while(spin)ipc(8,0,0);}
#endif
 if(n2_resumed){D->need_draw=1;goto n2_loop;}
 bzero(D,sizeof(*D));D->magic=0x31574542;{struct NavShared *ns=NAV;if(ns->magic!=NAV_MAGIC){bzero(ns,sizeof(*ns));ns->magic=NAV_MAGIC;}}uint16_t cs;__asm__ volatile("mov %%cs,%0":"=r"(cs));D->cpl=cs&3;int64_t heap=ipc(9,BROWSER_HEAP_PAGES,0);if(heap<0){n2_leave(0);;}D->arena=(uint64_t)heap;bzero(A,sizeof(*A));D->tabs=1;D->tab[0].home=1;bstr(D->tab[0].title,"Nueva pestana",24);bstr(D->shortcut[1],"https://www.youtube.com/",192);bstr(D->shortcut[3],"https://administracion.gob.es/",192);D->pix_top=PIX_BASE;status("Inicio | Acerca el puntero arriba para mostrar controles.");
 n2_loop:
 for(;;){anim();if(ipc(6,(uint64_t)&A->event,40)!=40){ipc(8,0,0);continue;}D->seq=A->event.sequence;D->last_pump=tsc();enqueue(&A->event.message);
  /* The programs of the bar changed (MONDAT.BIN counts it in sig): paint it again. */
  {struct NavShared *s=NAV;if(s->magic==NAV_MAGIC&&s->sig!=D->tsig){D->tsig=s->sig;D->need_draw=1;}}
  poll();if(D->wait&&tsc()>=D->wait){D->wait=0;if(!D->kind)pic_next();}while(D->qh!=D->qt){struct Message74 m=D->queue[D->qh];D->qh=(D->qh+1)&63;if(m.type==KEY74)key(m.key);else mouse(&m);}
  if(D->need_draw&&!D->tab[D->active].home)draw();else if(D->tab[D->active].home)D->need_draw=0;
  publish(D->seq);n2_check();ipc(8,0,0);
 }
}

/* ---------------- nucleo2: NAV.MOD's entry (adaptar/nav.py appends it) ----------------
 * The lamas call it ("nav lama"). The first time it asks for its region (128 MiB, the old shared region) and its
 * data pages; F1 or "-" leave them kept ("nav.estado") so the next call finds the browser as it was. Every call
 * puts the engine in place again, as JSCARGA.BIN did at every opening: code and fresh variables from the pack
 * entry MOTOR (navegador/motor.py), its relocations, and JsInfo (clock, real time, ready). */
__attribute__((used)) const char mod_ayuda[] = "Navegador (lamas: Internet > Navegar); F1 vuelve a las lamas";
struct N2Kept {u64 magic, region, data, arena;};
#define N2_KEPT_MAGIC 0x3150454b5f56414eull /* "NAV_KEP1" */
static u64 n2_tsc(void) { u32 a, d; __asm__ volatile("lfence;rdtsc" : "=a"(a), "=d"(d) :: "memory"); return ((u64)d << 32) | a; }
static const u8 *n2_pack(const char *name, u32 *bytes) {
	const struct BootInfo *b = K->boot_info();
	if (!b->pack || !b->pack_bytes) return 0;
	const u8 *p = (const u8 *)b->pack; u32 count = *(const u32 *)(p + 16);
	for (u32 i = 0; i < count; i++) {
		const char *n = (const char *)(p + 64 + i * 20); u32 k = 0;
		while (name[k] && n[k] == name[k]) k++;
		if (!name[k] && (k == 12 || !n[k])) { *bytes = *(const u32 *)(p + 64 + i * 20 + 16); return p + *(const u32 *)(p + 64 + i * 20 + 12); }
	}
	return 0;
}
/* Days from 1970-01-01 to y-m-d (proleptic Gregorian). */
static u64 n2_days(u32 y, u32 m, u32 d) { y -= m <= 2; u32 era = y / 400, yoe = y - era * 400, doy = (153 * (m + (m > 2 ? -3 : 9)) + 2) / 5 + d - 1, doe = yoe * 365 + yoe / 4 - yoe / 100 + doy; return (u64)era * 146097 + doe - 719468; }
static int n2_engine(void) {
	u32 bytes = 0; const u8 *m = n2_pack("MOTOR", &bytes);
	if (!m || bytes < 64 || *(const u64 *)m != 0x31544f4d324e534aull) { K->print("NAV: falta el motor (MOTOR) en el paquete\n"); return 0; }
	u32 code = *(const u32 *)(m + 8), data = *(const u32 *)(m + 12), bss = *(const u32 *)(m + 16), nrel = *(const u32 *)(m + 20);
	if (64ull + code + data + nrel * 4ull > bytes || code > 0x200000 || data + bss > 0x100000) { K->print("NAV: motor danado\n"); return 0; }
	u8 *R = (u8 *)n2_region, *c = R + 0x7600000, *dv = R + 0x7400000;
	for (u32 i = 0; i < code; i++) c[i] = m[64 + i];
	for (u32 i = 0; i < data; i++) dv[i] = m[64 + code + i];
	for (u32 i = 0; i < bss; i++) dv[data + i] = 0;
	const u32 *rel = (const u32 *)(m + 64 + code + data);
	for (u32 i = 0; i < nrel; i++) { u32 off = rel[i]; if ((off >= 0x7400000 && off + 8 <= 0x7400000 + data) || (off >= 0x7600000 && off + 8 <= 0x7600000 + code)) *(u64 *)(R + off) += n2_region; }
	/* JsInfo, as JSCARGA.BIN: the processor's clock rate (measured), the real time (the PC's clock, for the
	 * certificates), and ready last. */
	volatile struct JsInfo *in = (volatile struct JsInfo *)JS_UVA(JS_INFO_OFF);
	in->ready = 0; in->error = 0; in->loads++;
	u64 t = K->ticks(); while (K->ticks() == t) {}
	u64 a = n2_tsc(), t0 = K->ticks(); while (K->ticks() - t0 < 50) {}
	in->tsc_hz = (n2_tsc() - a) * 20;
	u8 rtc[6]; K->rtc(rtc);
	in->unix_ms = (n2_days(2000 + rtc[2], rtc[1], rtc[0]) * 86400ull + rtc[3] * 3600ull + rtc[4] * 60ull + rtc[5]) * 1000ull;
	in->tsc0 = n2_tsc();
	__asm__ volatile("" ::: "memory");
	in->ready = JS_READY;
	return 1;
}
/* The cookies outlive the power going off (user, 2026-11-13: "el navegador ha de aceptar cookies"; 2026-11-14:
 * "cookies"): the engine's jar (js/red/cookies.c, 128 records of 1 KiB) comes from Navegador/cookies.bin on the
 * data disk when the browser is first opened and is written back when it is left, if it changed. Same file and
 * format as JSCARGA.BIN: the jar's magic first, its second word the checksum of the rest. Through DISCO.MOD. */
#define N2_JAR ((u8 *)(n2_region + NET_JAR_OFF))
#define N2_JAR_BYTES (128u * 1024u)
#define N2_JAR_MAGIC 0x5241414au
static const char N2_JAR_FILE[] = "Navegador/cookies.bin";
static u32 n2_fnv(const u8 *p, u64 n) { u32 v = 2166136261u; for (u64 i = 0; i < n; i++) { v ^= p[i]; v *= 16777619u; } return v; }
static struct Disco *n2_disco(void) {
	struct Disco *d = (struct Disco *)K->find("disco");
	if (!d) { K->run("disco", ""); d = (struct Disco *)K->find("disco"); }
	return d && d->magic == DISCO_MAGIC ? d : 0;
}
static void n2_cookies_load(void) {
	struct Disco *d = n2_disco(); volatile u32 *w = (volatile u32 *)N2_JAR;
	if (!d || !d->abrir()) return;
	for (u32 i = 0; i < d->total; i++) {
		const struct Entry *e = &d->dir[i]; u32 k = 0;
		if (!e->used) continue;
		while (N2_JAR_FILE[k] && e->name[k] == N2_JAR_FILE[k]) k++;
		if (N2_JAR_FILE[k] || e->name[k] || e->bytes != N2_JAR_BYTES) continue;
		if (!d->leer(e->lba, N2_JAR, N2_JAR_BYTES / 512) || w[0] != N2_JAR_MAGIC || w[1] != n2_fnv(N2_JAR + 8, N2_JAR_BYTES - 8)) for (u32 j = 0; j < N2_JAR_BYTES; j++) N2_JAR[j] = 0;
		break;
	}
	d->cerrar();
}
static void n2_cookies_save(void) {
	volatile u32 *w = (volatile u32 *)N2_JAR;
	if (w[0] != N2_JAR_MAGIC) return;
	u32 v = n2_fnv(N2_JAR + 8, N2_JAR_BYTES - 8);
	if (w[1] == v) return;
	struct Disco *d = n2_disco();
	if (!d || !d->abrir()) return;
	w[1] = v;
	if (!d->escribir(N2_JAR_FILE, N2_JAR, N2_JAR_BYTES)) w[1] = 0;
	d->cerrar();
}
u64 mod_main(const struct Kapi *k, const char *args) {
	(void)args;
	K = k;
	if (!KAPI_HAS(k, keep)) { k->print("NAV necesita una tabla de enlaces mas nueva.\n"); return 1; }
	const struct BootInfo *b = k->boot_info();
	if (!b->framebuffer || b->bpp != 32) { k->print("NAV: sin pantalla grafica de 32 bits.\n"); return 1; }
	n2_fb = (volatile u32 *)b->framebuffer; n2_w = b->width; n2_h = b->height; n2_stride = b->pitch / 4;
	n2_m = (volatile struct Raton *)k->find("raton");
	n2_t = (volatile struct Teclas *)k->find("teclas");
	n2_ttail = n2_t ? n2_t->head : 0;
	struct Red *red = (struct Red *)k->find("red");
	if (!red) { k->run("red", ""); red = (struct Red *)k->find("red"); }
	struct N2Kept *kept = (struct N2Kept *)k->find("nav.estado");
	n2_resumed = kept && kept->magic == N2_KEPT_MAGIC;
	if (!n2_resumed) {
		kept = k->alloc(1);
		u64 region = (u64)k->alloc(BIG_BYTES / 4096), data = (u64)k->alloc(4);
		if (!kept || !region || !data) { k->print("NAV: sin memoria para el navegador (128 MiB)\n"); return 1; }
		kept->magic = N2_KEPT_MAGIC; kept->region = region; kept->data = data;
	}
	n2_region = kept->region; n2_d = (struct BrowserData *)kept->data;
	/* The 8x16 font where the old shared region had it. */
	for (u32 i = 0; i < 4096; i++) ((u8 *)(n2_region + BIG_FONT))[i] = ((const u8 *)0xB000)[i];
	if (!n2_engine()) return 1;
	if (!n2_resumed) n2_cookies_load();
	*(struct Red **)JS_UVA(N2_RED_SLOT_OFF) = red && red->magic == RED_MAGIC ? red : 0;
	while (k->trykey() >= 0) {}
	n2_keep = 0;
	if (!n2_setjmp(n2_jmp)) n2_run();
	/* Back from F1, "-", the X or a close. */
	/* Its open connections go back to the "red" service, which the AI shares (2026-11-14): kept, they left the AI
	 * or the next opening without any. The engine's op 4 (js/red/red.c) closes them all. */
	{ static struct {u32 magic, op, token, pad; u8 rest[2032];} job; job.magic = 0x3154454eu; job.op = 4;
	  ((u32 (*)(void *))(n2_region + 0x7600000ull + 32))(&job); }
	n2_cookies_save();
	if (n2_keep) { kept->arena = n2_d->arena; k->publish("nav.estado", (u64)kept); }
	else {
		k->publish("nav.estado", 0);
		k->free((void *)kept->region, BIG_BYTES / 4096); k->free((void *)kept->data, 4); k->free(kept, 1);
	}
	while (k->trykey() >= 0) {}
	return 0;
}
