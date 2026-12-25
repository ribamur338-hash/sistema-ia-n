/* Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
 * Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
 * Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
 * Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE. */
/* SYSTEM AI: WPE WebKit launcher for LINUX.MOD (2026-12-15).
 * WebKit draws with Mesa on the processor (wl_shm buffers through WPEBackend-fdo); every frame is copied
 * to /dev/fb0. Keyboard and mouse come from /dev/systemai-teclado and /dev/systemai-raton.
 * The library declarations are written here (Alpine's -dev packages are not downloaded). */
#ifndef NOMBRE
#define NOMBRE "wk7"   /* its name on the data disk */
#endif
#include <stdint.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <fcntl.h>
#include <unistd.h>
#include <sys/mman.h>
#include <sys/ioctl.h>
#include <pthread.h>
/* linux/fb.h (not in this sysroot) */
#define FBIOGET_VSCREENINFO 0x4600
#define FBIOGET_FSCREENINFO 0x4602
struct fb_bitfield { uint32_t offset, length, msb_right; };
struct fb_var_screeninfo { uint32_t xres, yres, xres_virtual, yres_virtual, xoffset, yoffset, bits_per_pixel, grayscale;
	struct fb_bitfield red, green, blue, transp; uint32_t nonstd, activate, height, width, accel_flags, pixclock, left_margin,
	right_margin, upper_margin, lower_margin, hsync_len, vsync_len, sync, vmode, rotate, colorspace, reserved[4]; };
struct fb_fix_screeninfo { char id[16]; unsigned long smem_start; uint32_t smem_len, type, type_aux, visual; uint16_t xpanstep,
	ypanstep, ywrapstep; uint32_t line_length; unsigned long mmio_start; uint32_t mmio_len, accel; uint16_t capabilities, reserved[2]; };

/* ---- glib ---- */
typedef void *gpointer; typedef int gboolean;
typedef struct _GMainLoop GMainLoop;
typedef gboolean (*GSourceFunc)(gpointer);
GMainLoop *g_main_loop_new(void *ctx, gboolean running);
void g_main_loop_run(GMainLoop *);
unsigned g_timeout_add(unsigned ms, GSourceFunc f, gpointer data);
unsigned g_unix_fd_add(int fd, int cond, gboolean (*f)(int, int, gpointer), gpointer data);
void g_setenv(const char *, const char *, gboolean);

/* ---- libwpe ---- */
struct wpe_view_backend;
bool wpe_loader_init(const char *);
struct wpe_input_keyboard_event { uint32_t time; uint32_t key_code; uint32_t hardware_key_code; bool pressed; uint32_t modifiers; };
enum { wpe_input_pointer_event_type_null, wpe_input_pointer_event_type_motion, wpe_input_pointer_event_type_button };
struct wpe_input_pointer_event { int type; uint32_t time; int x; int y; uint32_t button; uint32_t state; uint32_t modifiers; };
enum { wpe_input_axis_event_type_null, wpe_input_axis_event_type_motion, wpe_input_axis_event_type_motion_smooth,
       wpe_input_axis_event_type_mask_2d = 1 << 16 };
struct wpe_input_axis_event { int type; uint32_t time; int x; int y; uint32_t axis; int32_t value; uint32_t modifiers; };
struct wpe_input_axis_2d_event { struct wpe_input_axis_event base; double x_axis; double y_axis; };
void wpe_view_backend_dispatch_keyboard_event(struct wpe_view_backend *, struct wpe_input_keyboard_event *);
void wpe_view_backend_dispatch_pointer_event(struct wpe_view_backend *, struct wpe_input_pointer_event *);
void wpe_view_backend_dispatch_axis_event(struct wpe_view_backend *, struct wpe_input_axis_event *);
void wpe_view_backend_add_activity_state(struct wpe_view_backend *, uint32_t);
enum { wpe_view_activity_state_visible = 1, wpe_view_activity_state_focused = 2, wpe_view_activity_state_in_window = 4 };

/* ---- WPEBackend-fdo ---- */
struct wpe_view_backend_exportable_fdo; struct wpe_fdo_shm_exported_buffer; struct wl_shm_buffer;
struct wpe_view_backend_exportable_fdo_client {
	void (*export_buffer_resource)(void *, void *);
	void (*export_dmabuf_resource)(void *, void *);
	void (*export_shm_buffer)(void *, struct wpe_fdo_shm_exported_buffer *);
	void (*r1)(void); void (*r2)(void); void (*r3)(void);
};
bool wpe_fdo_initialize_shm(void);
struct wpe_view_backend_exportable_fdo *wpe_view_backend_exportable_fdo_create(const struct wpe_view_backend_exportable_fdo_client *, void *, uint32_t, uint32_t);
struct wpe_view_backend *wpe_view_backend_exportable_fdo_get_view_backend(struct wpe_view_backend_exportable_fdo *);
void wpe_view_backend_exportable_fdo_dispatch_frame_complete(struct wpe_view_backend_exportable_fdo *);
void wpe_view_backend_exportable_fdo_dispatch_release_shm_exported_buffer(struct wpe_view_backend_exportable_fdo *, struct wpe_fdo_shm_exported_buffer *);
struct wl_shm_buffer *wpe_fdo_shm_exported_buffer_get_shm_buffer(struct wpe_fdo_shm_exported_buffer *);
/* libwayland-server */
void wl_shm_buffer_begin_access(struct wl_shm_buffer *);
void wl_shm_buffer_end_access(struct wl_shm_buffer *);
void *wl_shm_buffer_get_data(struct wl_shm_buffer *);
int32_t wl_shm_buffer_get_stride(struct wl_shm_buffer *);
int32_t wl_shm_buffer_get_width(struct wl_shm_buffer *);
int32_t wl_shm_buffer_get_height(struct wl_shm_buffer *);

/* ---- WPE WebKit ---- */
typedef struct _WebKitWebViewBackend WebKitWebViewBackend; typedef struct _WebKitWebView WebKitWebView;
WebKitWebViewBackend *webkit_web_view_backend_new(struct wpe_view_backend *, void (*)(void *), void *);
WebKitWebView *webkit_web_view_new(WebKitWebViewBackend *);
void *g_object_new(unsigned long, const char *, ...); unsigned long webkit_web_view_get_type(void); void *webkit_network_session_new_ephemeral(void);
void webkit_web_view_load_uri(WebKitWebView *, const char *);
unsigned long g_signal_connect_data(gpointer, const char *, void (*)(void), gpointer, void *, int);
const char *webkit_web_view_get_uri(WebKitWebView *);
typedef struct { unsigned domain; int code; char *message; } GError;
/* What the page does, on the console: each stage of a load and why one fails (2026-12-15). */
const char *webkit_web_view_get_title(WebKitWebView *);
typedef void (*GAsyncReadyCallback)(void *, void *, gpointer);
void webkit_web_view_evaluate_javascript(WebKitWebView *, const char *, long, const char *, const char *, void *, GAsyncReadyCallback, gpointer);
void *webkit_web_view_evaluate_javascript_finish(WebKitWebView *, void *, GError **);
char *jsc_value_to_string(void *);
static int loading; static void bar_draw(void); static void set_shown(const char *);
/* An address written without http(s):// : https first; if it does not connect, www. in front, then http. */
static char typed[4200], trying[4300]; static int tries; static WebKitWebView *gview;
static void try_next(void)
{
	if (tries == 1 && strncmp(typed, "www.", 4)) snprintf(trying, sizeof trying, "https://www.%s", typed);
	else if (tries <= 2) { snprintf(trying, sizeof trying, "http://%s", typed); tries = 2; }
	else { tries = 0; return; }
	tries++; set_shown(trying); webkit_web_view_load_uri(gview, trying);
}
static void on_js(void *src, void *res, gpointer d) { (void)d; GError *e = 0; void *v = webkit_web_view_evaluate_javascript_finish(src, res, &e); printf("[wk: js %s]\n", v ? jsc_value_to_string(v) : e && e->message ? e->message : "?"); fflush(stdout); }
static void on_load(WebKitWebView *v, int ev, gpointer d) { (void)d; static const char *n[] = {"empieza", "redirige", "confirmada", "terminada"}; printf("[wk: carga %s %s]\n", ev >= 0 && ev < 4 ? n[ev] : "?", webkit_web_view_get_uri(v)); fflush(stdout);
	loading = ev != 3; set_shown(webkit_web_view_get_uri(v));
	if (ev == 3) { printf("[wk: titulo %s]\n", webkit_web_view_get_title(v) ? webkit_web_view_get_title(v) : "(nada)"); fflush(stdout);
		const char *q = "document.documentElement.outerHTML.length + ' ' + document.styleSheets.length + ' ' + document.scripts.length + ' ' + document.images.length + ' ' + document.contentType + ' ' + document.body.innerText.length";
		webkit_web_view_evaluate_javascript(v, q, -1, 0, 0, 0, on_js, 0); } }
static gboolean on_fail(WebKitWebView *v, int ev, const char *uri, GError *e, gpointer d) { (void)v; (void)ev; (void)d; printf("[wk: fallo %s: %s (%d)]\n", uri, e && e->message ? e->message : "?", e ? e->code : 0); fflush(stdout); loading = 0; bar_draw();
	if (tries && uri && !strncmp(uri, trying, strlen(trying) - 1) && e && e->code != 302) { try_next(); return 1; }
	return 0; }
void *webkit_web_context_get_default(void); void webkit_web_context_set_preferred_languages(void *, const char *const *);
void *webkit_web_view_get_settings(WebKitWebView *); void webkit_settings_set_enable_media(void *, int); void webkit_settings_set_enable_mediasource(void *, int); void webkit_settings_set_enable_webgl(void *, int);
void webkit_web_view_go_back(WebKitWebView *); void webkit_web_view_go_forward(WebKitWebView *); void webkit_web_view_reload(WebKitWebView *);
/* ---- cairo (the address bar is drawn with it, the fonts WebKit uses) ---- */
typedef struct _cairo cairo_t; typedef struct _cairo_surface cairo_surface_t;
typedef struct { double x_bearing, y_bearing, width, height, x_advance, y_advance; } cairo_text_extents_t;
cairo_surface_t *cairo_image_surface_create_for_data(unsigned char *, int, int, int, int);
cairo_t *cairo_create(cairo_surface_t *); void cairo_destroy(cairo_t *); void cairo_surface_destroy(cairo_surface_t *); void cairo_surface_flush(cairo_surface_t *);
void cairo_set_source_rgb(cairo_t *, double, double, double); void cairo_rectangle(cairo_t *, double, double, double, double);
void cairo_fill(cairo_t *); void cairo_stroke(cairo_t *); void cairo_move_to(cairo_t *, double, double); void cairo_line_to(cairo_t *, double, double);
void cairo_close_path(cairo_t *); void cairo_new_path(cairo_t *); void cairo_arc(cairo_t *, double, double, double, double, double); void cairo_set_line_width(cairo_t *, double);
void cairo_select_font_face(cairo_t *, const char *, int, int); void cairo_set_font_size(cairo_t *, double); void cairo_show_text(cairo_t *, const char *);
void cairo_text_extents(cairo_t *, const char *, cairo_text_extents_t *); void cairo_save(cairo_t *); void cairo_restore(cairo_t *); void cairo_clip(cairo_t *);

static struct wpe_view_backend_exportable_fdo *exp_fdo;
static struct wpe_view_backend *vb;
static uint8_t *fb, *fb_scr, *fb_ram; static int fbf = -1, can_min, away; static void *late; static uint32_t fbw, fbh, fbstride, fbbpp;
static uint32_t now_ms(void) { static uint32_t t; return t += 10; }

/* The mouse pointer, drawn over the page: the page under it is kept in shadow (the last frame) to put back. */
static uint32_t *shadow; static volatile int cur_x = -100, cur_y = -100;
#define BAR 34   /* the address bar's height: the page is drawn under it */
static const char *arrow[] = { "X", "XX", "X.X", "X..X", "X...X", "X....X", "X.....X", "X......X", "X.......X", "X........X", "X.........X",
	"X......XXXX", "X...X..X", "X..XX..X", "X.X  X..X", "XX   X..X", "X     X..X", "      X..X", "       XX" };
static void cursor_put(int x, int y, int draw)
{
	if (!fb || fbbpp != 32) return;
	for (int r = 0; r < 19; r++) for (int c = 0; arrow[r][c]; c++) {
		int px = x + c, py = y + r; if (px < 0 || py < 0 || px >= (int)fbw || py >= (int)fbh) continue;
		uint32_t *d = (uint32_t *)(fb + py * fbstride) + px; char k = arrow[r][c];
		if (!draw) { if (shadow) *d = shadow[py * fbw + px]; }
		else if (k == 'X') *d = 0x000000; else if (k == '.') *d = 0xffffff;
	}
}
static void cursor_move(int x, int y) { cursor_put(cur_x, cur_y, 0); cur_x = x; cur_y = y; cursor_put(x, y, 1); }
/* The pointer has its own thread (2026-12-25, user: "a saltos"): it moved in tick, on the thread that also copies each
 * frame and attends the load, and stood still meanwhile. LINUX.MOD lets this thread go first (ioctl 0x5304). It never waits
 * for the others: who has drawn over the pointer puts it back with cursor_show, which looks if it moved meanwhile. */
static void cursor_show(void)
{
	for (;;) { int x = cur_x, y = cur_y; cursor_put(x, y, 1); if (x == cur_x && y == cur_y) return; cursor_put(x, y, 0); }
}
static int ptr_on, ptr_fd = -1;
#ifdef MIDE   /* only for tests: how long the pointer goes without being looked at */
#include <time.h>
static void mide(void)
{
	static long last, from; static int n, g50, g100, g200; static long mx1; struct timespec t; clock_gettime(CLOCK_MONOTONIC, &t); long ms = t.tv_sec * 1000 + t.tv_nsec / 1000000;
	if (last) { long g = ms - last; n++; if (g > mx1) mx1 = g; g50 += g > 50; g100 += g > 100; g200 += g > 200; } else from = ms;
	last = ms; if (ms - from >= 5000) { printf("[wk: puntero %d miradas, >50 ms %d, >100 %d, >200 %d, max %ld]\n", n, g50, g100, g200, mx1); fflush(stdout); from = ms; n = g50 = g100 = g200 = 0; mx1 = 0; }
}
#else
#define mide()
#endif
static void *ptr_run(void *a)
{
	(void)a; ioctl(fbf, 0x5304, 0);
	for (;;) {
		usleep(8000); mide(); int32_t m[5] = {0};
		if (away || read(ptr_fd, m, sizeof m) < 16) continue;
		int x = m[0] < 0 ? 0 : m[0] >= (int)fbw ? (int)fbw - 1 : m[0], y = m[1] < 0 ? 0 : m[1] >= (int)fbh ? (int)fbh - 1 : m[1];
		if (m[3] && (x != cur_x || y != cur_y)) cursor_move(x, y);
	}
	return 0;
}
static void on_shm(void *data, struct wpe_fdo_shm_exported_buffer *buf)
{
	(void)data;
	if (away) { if (late) { wpe_view_backend_exportable_fdo_dispatch_release_shm_exported_buffer(exp_fdo, late); wpe_view_backend_exportable_fdo_dispatch_frame_complete(exp_fdo); } late = buf; return; }   /* minimised: the next frame waits */
	struct wl_shm_buffer *b = wpe_fdo_shm_exported_buffer_get_shm_buffer(buf);
	wl_shm_buffer_begin_access(b);
	const uint8_t *src = wl_shm_buffer_get_data(b);
	int32_t st = wl_shm_buffer_get_stride(b), w = wl_shm_buffer_get_width(b), h = wl_shm_buffer_get_height(b);
	if (fb && fbbpp == 32) {
		uint32_t cw = (uint32_t)w < fbw ? (uint32_t)w : fbw, ch = (uint32_t)h < fbh - BAR ? (uint32_t)h : fbh - BAR;
		/* Only what changed goes to the screen, which is slow to write (2026-12-25); all of it now and then, in case
		 * something else was drawn there. */
		static uint32_t turn; int all = !shadow || turn++ % 64 == 0, over = 0;
		for (uint32_t y = 0; y < ch; y++) {
			const uint32_t *s = (const uint32_t *)(src + y * st); uint32_t *k = shadow ? shadow + (y + BAR) * fbw : 0; uint32_t a = 0, z = cw;
			if (!all) {
				if (!memcmp(s, k, cw * 4)) { if (over && (int)(y + BAR) > cur_y + 18) { cursor_show(); over = 0; } continue; }
				while (s[a] == k[a]) a++; while (s[z - 1] == k[z - 1]) z--;
			}
			if (k) memcpy(k + a, s + a, (z - a) * 4);
			memcpy(fb + (y + BAR) * fbstride + a * 4, s + a, (z - a) * 4);
			if ((int)(y + BAR) >= cur_y && (int)(y + BAR) <= cur_y + 18) over = 1;
			if (over && (int)(y + BAR) >= cur_y + 18) { cursor_show(); over = 0; }
		}
		cursor_show();
	}
	wl_shm_buffer_end_access(b);
	wpe_view_backend_exportable_fdo_dispatch_release_shm_exported_buffer(exp_fdo, buf);
	wpe_view_backend_exportable_fdo_dispatch_frame_complete(exp_fdo);
	static int frames; if (++frames == 1) fprintf(stderr, "[wk: cuadro %dx%d]\n", w, h);
}

/* ---- Input: the mouse sends 3-byte PS/2 packets, the keyboard raw set-1 scan codes ---- */
static int caps, numoff, kbd = -1, mouse = -1, mx, my, mbtn, ext, mods, page_btn;
static uint32_t keysym_for(int sc, int shift)
{
	static const char lo[] = "\0\0" "1234567890'\xa1" "\b\tqwertyuiop`+\r\0asdfghjkl\xf1\xb4\xba\0\xe7zxcvbnm,.-\0*\0 ";
	static const char hi[] = "\0\0" "!\"\xb7$%&/()=?\xbf" "\b\tQWERTYUIOP^*\r\0ASDFGHJKL\xd1\xa8\xaa\0\xc7ZXCVBNM;:_\0*\0 ";
	switch (sc) {
	case 0x01: return 0xff1b; case 0x0e: return 0xff08; case 0x0f: return 0xff09; case 0x1c: return 0xff0d;
	case 0x2a: return 0xffe1; case 0x36: return 0xffe2; case 0x1d: return 0xffe3; case 0x38: return 0xffe9;
	case 0x48: return 0xff52; case 0x50: return 0xff54; case 0x4b: return 0xff51; case 0x4d: return 0xff53;
	case 0x49: return 0xff55; case 0x51: return 0xff56; case 0x47: return 0xff50; case 0x4f: return 0xff57; case 0x53: return 0xffff;
	}
	if (sc >= 0x3b && sc <= 0x44) return 0xffbe + (sc - 0x3b);
	if (sc < (int)sizeof lo - 1) { unsigned char c = (unsigned char)(shift ? hi : lo)[sc]; if (c) return c; }
	return 0;
}
/* Modifiers as WPE counts them: control 1, shift 2, alt 4 (AltGr is kept apart, for the Spanish keys under it). */
static int altgr;
static uint32_t altgr_sym(int sc)
{
	switch (sc) {
	case 0x02: return '|'; case 0x03: return '@'; case 0x04: return '#'; case 0x05: return 0x7e; case 0x07: return 0xac;
	case 0x29: return '\\'; case 0x12: return 0x20ac; case 0x1a: return '['; case 0x1b: return ']'; case 0x28: return '{'; case 0x2b: return '}';
	}
	return 0;
}
/* ---- The address bar (2026-12-15): back, forward, reload, and the address; what is not an address is searched ---- */
static char shown[2048];   /* the page's address, as the bar shows it when nobody writes in it */
static uint32_t txt[1024]; static int ntxt, caret, editing, all_sel;
static int utf8(const uint32_t *t, int n, char *o, int max)
{
	int k = 0;
	for (int i = 0; i < n && k < max - 4; i++) { uint32_t c = t[i];
		if (c < 0x80) o[k++] = (char)c;
		else if (c < 0x800) { o[k++] = (char)(0xc0 | c >> 6); o[k++] = (char)(0x80 | (c & 63)); }
		else { o[k++] = (char)(0xe0 | c >> 12); o[k++] = (char)(0x80 | (c >> 6 & 63)); o[k++] = (char)(0x80 | (c & 63)); } }
	o[k] = 0; return k;
}
static void bar_draw(void)
{
	if (!fb || fbbpp != 32 || !shadow) return;
	cairo_surface_t *sf = cairo_image_surface_create_for_data((unsigned char *)shadow, 1, (int)fbw, BAR, (int)fbw * 4);
	cairo_t *c = cairo_create(sf);
	cairo_set_source_rgb(c, .87, .87, .87); cairo_rectangle(c, 0, 0, fbw, BAR); cairo_fill(c);
	cairo_set_source_rgb(c, .6, .6, .6); cairo_rectangle(c, 0, BAR - 1, fbw, 1); cairo_fill(c);
	/* back and forward: triangles; reload: an open circle with its arrow */
	cairo_set_source_rgb(c, .2, .2, .2);
	cairo_move_to(c, 8, 17); cairo_line_to(c, 24, 8); cairo_line_to(c, 24, 26); cairo_close_path(c); cairo_fill(c);
	cairo_move_to(c, 56, 17); cairo_line_to(c, 40, 8); cairo_line_to(c, 40, 26); cairo_close_path(c); cairo_fill(c);
	cairo_set_line_width(c, 2.5); cairo_new_path(c); cairo_arc(c, 79, 17, 8, 0.6, 5.6); cairo_stroke(c);
	cairo_move_to(c, 89, 7); cairo_line_to(c, 89, 15); cairo_line_to(c, 81, 15); cairo_close_path(c); cairo_fill(c);
	/* the field */
	int fx = 100, fw = (int)fbw - fx - 182; if (fw < 100) fw = 100;
	cairo_set_source_rgb(c, 1, 1, 1); cairo_rectangle(c, fx, 4, fw, BAR - 9); cairo_fill(c);
	cairo_set_source_rgb(c, editing ? .2 : .55, editing ? .4 : .55, editing ? .9 : .55); cairo_set_line_width(c, 1); cairo_rectangle(c, fx + .5, 4.5, fw - 1, BAR - 10); cairo_stroke(c);
	cairo_select_font_face(c, "Liberation Sans", 0, 0); cairo_set_font_size(c, 16);
	char s[4200]; cairo_text_extents_t te;
	if (editing) {
		utf8(txt, caret, s, sizeof s); cairo_text_extents(c, s, &te); double cw = te.x_advance;
		utf8(txt, ntxt, s, sizeof s); cairo_text_extents(c, s, &te);
		double off = cw > fw - 16 ? cw - (fw - 16) : 0;
		cairo_save(c); cairo_rectangle(c, fx + 2, 5, fw - 4, BAR - 11); cairo_clip(c);
		if (all_sel && ntxt) { cairo_set_source_rgb(c, .7, .8, 1); cairo_rectangle(c, fx + 6 - off, 8, te.x_advance, BAR - 17); cairo_fill(c); }
		cairo_set_source_rgb(c, 0, 0, 0); cairo_move_to(c, fx + 6 - off, 23); cairo_show_text(c, s);
		cairo_rectangle(c, fx + 6 - off + cw, 8, 1.5, BAR - 17); cairo_fill(c);
		cairo_restore(c);
	} else {
		cairo_save(c); cairo_rectangle(c, fx + 2, 5, fw - 4, BAR - 11); cairo_clip(c);
		cairo_set_source_rgb(c, .1, .1, .1); cairo_move_to(c, fx + 6, 23); cairo_show_text(c, shown); cairo_restore(c);
	}
	if (loading) { cairo_set_source_rgb(c, .3, .3, .3); cairo_move_to(c, fx + fw + 10, 23); cairo_show_text(c, "Cargando..."); }
	if (can_min) {   /* minimise */
		cairo_set_source_rgb(c, .25, .4, .65); cairo_rectangle(c, fbw - 62, 5, 26, BAR - 10); cairo_fill(c);
		cairo_set_source_rgb(c, 1, 1, 1); cairo_rectangle(c, fbw - 56, 16, 14, 3); cairo_fill(c);
	}
	/* close: an X on red, at the right end */
	cairo_set_source_rgb(c, .8, .2, .2); cairo_rectangle(c, fbw - 30, 5, 26, BAR - 10); cairo_fill(c);
	cairo_set_source_rgb(c, 1, 1, 1); cairo_set_line_width(c, 2.5);
	cairo_move_to(c, fbw - 23, 11); cairo_line_to(c, fbw - 11, 23); cairo_move_to(c, fbw - 11, 11); cairo_line_to(c, fbw - 23, 23); cairo_stroke(c);
	cairo_destroy(c); cairo_surface_flush(sf); cairo_surface_destroy(sf);
	for (int y = 0; y < BAR && y < (int)fbh; y++) memcpy(fb + y * fbstride, shadow + y * fbw, fbw * 4);
	if (cur_y < BAR) cursor_show();
}
/* ---- The scroll bar (2026-12-16): on the right, from the page's own scroll (asked by JS every half second);
 * a click above or below the thumb moves a page, the thumb can be dragged. ---- */
#define SB 16
static double sb_y, sb_h = 1, sb_v = 1; static int sb_asking, sb_drag, sb_grab;
static void sb_draw(void)
{
	if (!fb || fbbpp != 32 || !shadow) return;
	int x0 = (int)fbw - SB, top = BAR, len = (int)fbh - BAR;
	int th = sb_h > sb_v ? (int)(len * sb_v / sb_h) : len; if (th < 24) th = 24; if (th > len) th = len;
	int ty = sb_h > sb_v ? top + (int)((len - th) * (sb_y / (sb_h - sb_v))) : top; if (ty < top) ty = top; if (ty + th > top + len) ty = top + len - th;
	for (int y = top; y < (int)fbh; y++) for (int x = x0; x < (int)fbw; x++) {
		uint32_t c = x == x0 ? 0xc8c8c8 : 0xececec;
		if (y >= ty && y < ty + th && x >= x0 + 3 && x < (int)fbw - 3 && sb_h > sb_v) c = sb_drag ? 0x606060 : 0x909090;
		shadow[y * fbw + x] = c; ((uint32_t *)(fb + y * fbstride))[x] = c; }
	if (cur_x > x0 - 20) cursor_show();
}
static void sb_js(void *src, void *res, gpointer d)
{
	(void)d; GError *e = 0; void *v = webkit_web_view_evaluate_javascript_finish(src, res, &e); sb_asking = 0;
	if (!v) return; double a = 0, b = 1, c = 1; char *t = jsc_value_to_string(v);
	if (t && sscanf(t, "%lf %lf %lf", &a, &b, &c) == 3 && c > 0) { if (a != sb_y || b != sb_h || c != sb_v) { sb_y = a; sb_h = b; sb_v = c; sb_draw(); } }
	free(t);
}
static void sb_ask(void)
{
	if (sb_asking || !gview) return; sb_asking = 1;
	webkit_web_view_evaluate_javascript(gview, "var d=document.scrollingElement||document.documentElement,h=document.documentElement;"
		"if(h&&innerWidth>h.clientWidth&&!h.hasAttribute('data-wk-barra')&&getComputedStyle(h).overflowY=='visible')h.setAttribute('data-wk-barra','');(d?d.scrollTop:0)+' '+(d?d.scrollHeight:1)+' '+innerHeight", -1, 0, 0, 0, sb_js, 0);
}
/* The engine painted its own bar beside ours (2026-12-25, user: "duplica la barra"): the page's upright one is hidden,
 * in the top frame only; the level one, which ours is not, and a box that scrolls inside the page keep theirs. A page that
 * styles the body's bar gives it to the window: sb_ask marks it. */
void *webkit_web_view_get_user_content_manager(WebKitWebView *); void webkit_user_content_manager_add_style_sheet(void *, void *);
void *webkit_user_style_sheet_new(const char *, int, int, const char *const *, const char *const *);
static void sb_only(WebKitWebView *v)
{
	webkit_user_content_manager_add_style_sheet(webkit_web_view_get_user_content_manager(v), webkit_user_style_sheet_new(
		"html::-webkit-scrollbar,html[data-wk-barra] body::-webkit-scrollbar{width:0!important;height:12px;background:#ececec}"
		"html::-webkit-scrollbar-thumb:horizontal{background:#909090;border-radius:4px}", 1, 0, 0, 0));
}
static gboolean sb_tick(gpointer d) { (void)d; sb_ask(); return 1; }
static void sb_run(const char *js) { if (gview) webkit_web_view_evaluate_javascript(gview, js, -1, 0, 0, 0, 0, 0); }
static void sb_to(int y)   /* the thumb dragged: its top at y */
{
	int len = (int)fbh - BAR, th = (int)(len * sb_v / sb_h); if (th < 24) th = 24;
	double f = len > th ? (double)(y - BAR - sb_grab) / (len - th) : 0; if (f < 0) f = 0; if (f > 1) f = 1;
	char js[160]; snprintf(js, sizeof js, "(document.scrollingElement||document.documentElement).scrollTop=%d", (int)(f * (sb_h - sb_v)));
	sb_y = f * (sb_h - sb_v); sb_draw(); sb_run(js);
}
static void sb_press(int y)
{
	if (sb_h <= sb_v) return;
	int len = (int)fbh - BAR, th = (int)(len * sb_v / sb_h); if (th < 24) th = 24;
	int ty = BAR + (int)((len - th) * (sb_y / (sb_h - sb_v)));
	if (y < ty) sb_run("scrollBy(0,-innerHeight*0.9)");
	else if (y >= ty + th) sb_run("scrollBy(0,innerHeight*0.9)");
	else { sb_drag = 1; sb_grab = y - ty; sb_draw(); return; }
	sb_ask();
}
static void set_shown(const char *u) { if (!u) return; strncpy(shown, u, sizeof shown - 1); bar_draw(); }
/* WKRED=1 (only for tests): each resource the page asks for and when it ends. */
const char *webkit_uri_request_get_uri(void *);
const char *webkit_web_resource_get_uri(void *);
static int res_n, res_end;
static void on_res_end(void *r, gpointer d) { (void)d; res_end++; printf("[wk: fin %d/%d %.150s]\n", res_end, res_n, webkit_web_resource_get_uri(r)); fflush(stdout); }
static void on_res_fail(void *r, void *e, gpointer d) { (void)e; (void)d; printf("[wk: falla %.150s]\n", webkit_web_resource_get_uri(r)); fflush(stdout); }
static void on_res(void *v, void *r, void *req, gpointer d) { (void)v; (void)d; res_n++; printf("[wk: pide %d %.150s]\n", res_n, webkit_uri_request_get_uri(req)); fflush(stdout);
	g_signal_connect_data(r, "finished", (void (*)(void))on_res_end, 0, 0, 0); g_signal_connect_data(r, "failed", (void (*)(void))on_res_fail, 0, 0, 0); }
static WebKitWebView *red_view;
void *webkit_website_policies_new_with_policies(const char *, ...);
static int red_ping(gpointer d) { (void)d; printf("[wk: pregunta]\n"); fflush(stdout);
	if (getenv("WKSUENA")) webkit_web_view_evaluate_javascript(red_view, "(function(){for(var b of document.querySelectorAll('button'))if(/^Rechazar todo/.test((b.innerText||'').trim())){b.click();var v=document.querySelector('video');if(v)v.play();return}})()", -1, 0, 0, 0, 0, 0);
	webkit_web_view_evaluate_javascript(red_view, "document.readyState+' '+document.querySelectorAll('*').length+' '+Math.round(performance.now())+(function(){var v=document.querySelector('video,audio');return v?' VIDEO t='+v.currentTime.toFixed(1)+' rs='+v.readyState+' ns='+v.networkState+' '+v.videoWidth+'x'+v.videoHeight+(v.paused?' pausa':' suena')+(v.muted?' mudo':'')+' err='+(v.error?v.error.code+v.error.message:'no')+' '+(v.currentSrc||'').slice(0,40)+' cuadros='+(v.getVideoPlaybackQuality?v.getVideoPlaybackQuality().totalVideoFrames+'/'+v.getVideoPlaybackQuality().droppedVideoFrames:'?'):''})()", -1, 0, 0, 0, on_js, 0); return 1; }
static void on_uri(void *obj, void *spec, gpointer d) { (void)spec; (void)d; set_shown(webkit_web_view_get_uri(obj)); }
static void edit_start(void)
{
	ntxt = 0; const unsigned char *p = (const unsigned char *)shown;
	while (*p && ntxt < 1023) { uint32_t c = *p++;
		if (c >= 0xe0 && p[0] && p[1]) { c = (c & 15) << 12 | (p[0] & 63) << 6 | (p[1] & 63); p += 2; }
		else if (c >= 0xc0 && p[0]) { c = (c & 31) << 6 | (p[0] & 63); p++; }
		txt[ntxt++] = c; }
	caret = ntxt; editing = 1; all_sel = 1; bar_draw();
}
static void go(void)
{
	char t[4200]; utf8(txt, ntxt, t, sizeof t);
	char *a = t; while (*a == ' ') a++; int n = (int)strlen(a); while (n && a[n - 1] == ' ') a[--n] = 0;
	editing = 0; tries = 0; if (!n) { bar_draw(); return; }
	static char u[13000];
	if (strstr(a, "://") || !strncmp(a, "about:", 6)) snprintf(u, sizeof u, "%s", a);
	else if (!strchr(a, ' ') && strchr(a, '.') && a[0] != '.') { snprintf(u, sizeof u, "https://%s", a); snprintf(typed, sizeof typed, "%s", a); snprintf(trying, sizeof trying, "%s", u); tries = 1; set_shown(u); webkit_web_view_load_uri(gview, u); return; }
	else {   /* a search */
		int k = snprintf(u, sizeof u, "https://html.duckduckgo.com/html/?q=");
		for (unsigned char *q = (unsigned char *)a; *q && k < (int)sizeof u - 4; q++)
			if (*q == ' ') u[k++] = '+';
			else if ((*q >= '0' && *q <= '9') || (*q >= 'a' && *q <= 'z') || (*q >= 'A' && *q <= 'Z') || *q == '-' || *q == '_' || *q == '.') u[k++] = (char)*q;
			else k += snprintf(u + k, 4, "%%%02X", *q);
		u[k] = 0;
	}
	set_shown(u); webkit_web_view_load_uri(gview, u);
}
/* A key while the bar is written in. */
static void bar_key(uint32_t ks)
{
	if (ks == 0xff0d || ks == 0xff8d) { go(); return; }
	if (ks == 0xff1b) { editing = 0; bar_draw(); return; }
	if (ks == 0xff08) { if (all_sel) { ntxt = caret = 0; } else if (caret) { memmove(txt + caret - 1, txt + caret, (size_t)(ntxt - caret) * 4); caret--; ntxt--; } }
	else if (ks == 0xffff) { if (all_sel) { ntxt = caret = 0; } else if (caret < ntxt) { memmove(txt + caret, txt + caret + 1, (size_t)(ntxt - caret - 1) * 4); ntxt--; } }
	else if (ks == 0xff51) { if (caret) caret--; } else if (ks == 0xff53) { if (caret < ntxt) caret++; }
	else if (ks == 0xff50) caret = 0; else if (ks == 0xff57) caret = ntxt;
	else if ((ks >= 0x20 && ks < 0x7f) || (ks >= 0xa0 && ks <= 0xff) || ks == 0x20ac) {
		if (all_sel) ntxt = caret = 0;
		if (ntxt < 1023) { memmove(txt + caret + 1, txt + caret, (size_t)(ntxt - caret) * 4); txt[caret++] = ks; ntxt++; }
	} else return;
	all_sel = 0; bar_draw();
}
/* Minimised (2026-12-23): LINUX.MOD gives the screen, the keys and the mouse to the lamas; here everything goes on, drawn
 * in memory, and the page paints nothing until it is back. */
static void put_away(void) { if (fb_ram && ioctl(fbf, 0x5302, 0) == 1) { memcpy(fb_ram, fb_scr, (size_t)fbstride * fbh); fb = fb_ram; away = 1; printf("[wk: minimizado]\n"); fflush(stdout); } }
static int come_back(void)
{
	if (ioctl(fbf, 0x5303, 0) != 1) return 0;
	away = 0; mods = 0; altgr = 0; memcpy(fb_scr, fb_ram, (size_t)fbstride * fbh); fb = fb_scr;
	if (late) { void *b = late; late = 0; on_shm(0, b); }
	bar_draw(); printf("[wk: vuelve]\n"); fflush(stdout); return 1;
}
static void bar_click(int x)
{
	if (can_min && x >= (int)fbw - 64 && x < (int)fbw - 32) { put_away(); return; }
	if (x < 32) webkit_web_view_go_back(gview);
	else if (x < 64) webkit_web_view_go_forward(gview);
	else if (x < 96) webkit_web_view_reload(gview);
	else if (x >= (int)fbw - 32) exit(0);   /* the X */
	else if (!editing) edit_start();
}
/* 2026-12-23 (user, on the laptop: Caps Lock and the keypad did nothing here): both locks, and the keypad's own keys, which
 * come without 0xE0 (with it they are the arrows, Home, End...). Num Lock starts on; off or with Shift they are arrows. */
static uint32_t pad_sym(int sc)
{
	static const char pad[] = "789-456+1230.";
	if (sc == 0x37) return '*';
	if (sc == 0x4a || sc == 0x4e) return (uint32_t)pad[sc - 0x47];
	if (sc < 0x47 || sc > 0x53) return 0;
	if (numoff || (mods & 2)) return sc == 0x52 ? 0xff63 : 0;
	return (uint32_t)pad[sc - 0x47];
}
static uint32_t caps_sym(uint32_t ks)
{
	if (!caps) return ks;
	if ((ks >= 'a' && ks <= 'z') || ks == 0xf1 || ks == 0xe7) return ks - 32;
	if ((ks >= 'A' && ks <= 'Z') || ks == 0xd1 || ks == 0xc7) return ks + 32;
	return ks;
}
static void key(int sc, int e, int up)
{
	if (!e && (sc == 0x3a || (sc == 0x45 && !(mods & 1)))) {   /* a held key repeats: only its first press counts */
		static int down[2]; int n = sc == 0x45;
		if (!up && !down[n]) { if (n) numoff = !numoff; else caps = !caps; }
		down[n] = !up; return;
	}
	if (sc == 0x2a || sc == 0x36) mods = up ? mods & ~2 : mods | 2;
	else if (sc == 0x1d) mods = up ? mods & ~1 : mods | 1;
	else if (sc == 0x38 && e) altgr = !up;
	else if (sc == 0x38) mods = up ? mods & ~4 : mods | 4;
	if (sc == 0x58 && !up) exit(0);   /* F12: out */
	uint32_t ks = altgr && !(e) ? altgr_sym(sc) : 0;
	if (!ks) ks = e && sc == 0x38 ? 0xfe03 : e && sc == 0x1d ? 0xffe4 : e && sc == 0x1c ? 0xff8d : keysym_for(sc, mods & 2);
	if (e && sc == 0x35) ks = '/';
	if (!e) { uint32_t p = pad_sym(sc); ks = p ? p : caps_sym(ks); }
	if (!up && ((sc == 0x26 && (mods & 1)) || sc == 0x40)) { if (!editing) edit_start(); return; }   /* Ctrl+L or F6: write an address */
	if (!up && (mods & 4) && !e && ks == 0xff51) { webkit_web_view_go_back(gview); return; }      /* Alt+Left: back */
	if (!up && (mods & 4) && !e && ks == 0xff53) { webkit_web_view_go_forward(gview); return; }   /* Alt+Right: forward */
	if (!up && sc == 0x3f) { webkit_web_view_reload(gview); return; }                              /* F5 */
	if (editing) { if (!up && ks) bar_key(ks); return; }
	struct wpe_input_keyboard_event ev = { now_ms(), ks, (uint32_t)sc + 8, !up, (uint32_t)mods };
	if (ks) wpe_view_backend_dispatch_keyboard_event(vb, &ev);
}
/* Each 15 ms: the keys that came (raw set-1), and the mouse as LINUX.MOD gives it (x, y, buttons, packets, wheel). */
static gboolean tick(gpointer d)
{
	(void)d; uint8_t b[64]; if (away) { if (!come_back()) return 1; int32_t m0[5] = {0}; if (read(mouse, m0, sizeof m0) >= 16) mbtn = m0[2] & 7; page_btn = 0; }
	int n = kbd >= 0 ? (int)read(kbd, b, sizeof b) : 0;
	for (int i = 0; i < n; i++) { if (b[i] == 0xe0) { ext = 1; continue; } key(b[i] & 0x7f, ext, b[i] & 0x80); ext = 0; }
	static int32_t mpk = -1, wheel = 0x7fffffff; int32_t m[5] = {0};
	if (mouse >= 0 && read(mouse, m, sizeof m) >= 16 && m[3] != mpk) {
		mpk = m[3];
		int x = m[0] < 0 ? 0 : m[0] >= (int)fbw ? (int)fbw - 1 : m[0], y = m[1] < 0 ? 0 : m[1] >= (int)fbh ? (int)fbh - 1 : m[1];
		int py = y < BAR ? 0 : y - BAR;
		struct wpe_input_pointer_event e = { wpe_input_pointer_event_type_motion, now_ms(), x, py, 0, 0, (uint32_t)mods };
		int on_sb = x >= (int)fbw - SB && y >= BAR;
		if (x != mx || y != my) { mx = x; my = y; if (sb_drag) sb_to(y); else if ((y >= BAR && !on_sb) || page_btn) wpe_view_backend_dispatch_pointer_event(vb, &e); if (!ptr_on) cursor_move(x, y); }
		int nb = m[2] & 7;
		if (sb_drag && !(nb & 1)) { sb_drag = 0; sb_draw(); sb_ask(); }
		for (int j = 0; j < 3; j++) if ((nb ^ mbtn) & (1 << j)) {
			int down = (nb >> j) & 1;
			if (down && on_sb && !page_btn) { if (j == 0) sb_press(y); continue; }   /* on the scroll bar */
			if (down && y < BAR) { if (j == 0) bar_click(x); continue; }   /* on the bar */
			if (!down && !(page_btn & (1 << j))) continue;                  /* pressed on the bar */
			if (down && editing) { editing = 0; bar_draw(); }               /* a click on the page leaves the bar */
			page_btn = down ? page_btn | (1 << j) : page_btn & ~(1 << j);
			e.type = wpe_input_pointer_event_type_button; e.button = j == 0 ? 1 : j == 1 ? 2 : 3; e.state = (uint32_t)down;
			wpe_view_backend_dispatch_pointer_event(vb, &e);
		}
		mbtn = nb;
		if (wheel == 0x7fffffff) wheel = m[4];
		if (m[4] != wheel && my < BAR) wheel = m[4];
		if (m[4] != wheel && my >= BAR) {
			/* By JS (2026-12-16: WPE's axis events, plain or 2D, moved nothing): the scrollable box under the pointer,
			 * or else the page; 3 lines (120 px) a notch, positive down. */
			char js[700]; snprintf(js, sizeof js, "(function(x,y,d){var e=document.elementFromPoint(x,y);while(e&&e!==document.body&&e!==document.documentElement){"
				"var o=getComputedStyle(e).overflowY;if((o=='auto'||o=='scroll')&&e.scrollHeight>e.clientHeight){e.scrollBy(0,d);return;}e=e.parentElement;}"
				"scrollBy(0,d);})(%d,%d,%d)", mx, my - BAR, (int)(wheel - m[4]) * 120);
			sb_run(js); wheel = m[4]; sb_ask();
		}
	}
	return 1;
}

/* The window white from the first moment (2026-12-20, the user's photo: the bar above and the desktop still behind). */
static void screen_start(void)
{
	int f = fbf = open("/dev/fb0", O_RDWR);
	struct fb_var_screeninfo v; struct fb_fix_screeninfo x;
	if (f >= 0 && ioctl(f, FBIOGET_VSCREENINFO, &v) == 0 && ioctl(f, FBIOGET_FSCREENINFO, &x) == 0) {
		fbw = v.xres; fbh = v.yres; fbbpp = v.bits_per_pixel; fbstride = x.line_length;
		fb = mmap(0, x.smem_len, PROT_READ | PROT_WRITE, MAP_SHARED, f, 0); if (fb == MAP_FAILED) fb = 0;
		fb_scr = fb; can_min = fb && ioctl(f, 0x5301, 0) == 1; if (can_min) can_min = (fb_ram = malloc((size_t)x.line_length * fbh)) != 0;
	}
	if (fb && fbbpp == 32) for (uint32_t y = 0; y < fbh; y++) memset(fb + y * fbstride, 0xFF, fbw * 4);
}
int main(int argc, char **argv)
{
	/* What WebKit needs here, set before its libraries start: bmalloc reads GIGACAGE_ENABLED before main, so the
	 * first run sets it and starts itself again. "-d" in front: Wayland and EGL messages too. */
	if (!getenv("GIGACAGE_ENABLED")) {
#ifdef PRUEBA   /* only for tests (minimiza.py): the lama opens this page, playing without a click */
		static char *pa[] = { NOMBRE, PRUEBA, 0 }; argv = pa; argc = 2; setenv("WKRED", "1", 1); setenv("WKSUENA", "1", 1);
#endif
		setenv("GIGACAGE_ENABLED", "0", 1); setenv("Malloc", "1", 1);   /* bmalloc fails on LINUX.MOD (InitializeWebProcess arrived invalid): the system malloc */ setenv("NO_AT_BRIDGE", "1", 1); setenv("WEBKIT_DISABLE_SANDBOX_THIS_IS_DANGEROUS", "1", 1);
		setenv("LIBGL_ALWAYS_SOFTWARE", "1", 1); setenv("GALLIUM_DRIVER", "llvmpipe", 1); setenv("HOME", "/wk", 1); setenv("LANG", "es_ES.UTF-8", 1); setenv("LANGUAGE", "es", 1);
		setenv("GST_PLUGIN_SYSTEM_PATH_1_0", "/usr/lib/gstreamer-1.0", 1); setenv("GST_REGISTRY_FORK", "no", 1); setenv("GST_REGISTRY", "/wk/.cache/gst.bin", 1);
		if (argc > 1 && !strcmp(argv[1], "-d")) { setenv("WAYLAND_DEBUG", "1", 1); setenv("EGL_LOG_LEVEL", "debug", 1); setenv("G_MESSAGES_DEBUG", "all", 1); setenv("WEBKIT_DEBUG", "all", 1); }
		screen_start();
		execv("/" NOMBRE, argv);   /* 2026-12-25: wk7, as the data disk keeps the earlier ones */
		fprintf(stderr, "[wk: execv falla]\n"); return 1;
	}
	if (argc > 1 && !strcmp(argv[1], "-d")) { argv++; argc--; }
	const char *url = argc > 1 ? argv[1] : "https://es.wikipedia.org/";
	screen_start();
	if (!fbw) { fbw = 1280; fbh = 800; }
	fprintf(stderr, "[wk: pantalla %ux%u %u bits]\n", fbw, fbh, fbbpp);
	if (!wpe_loader_init("libWPEBackend-fdo-1.0.so.1")) { fprintf(stderr, "[wk: wpe_loader_init falla]\n"); return 1; }
	if (!wpe_fdo_initialize_shm()) { fprintf(stderr, "[wk: wpe_fdo_initialize_shm falla]\n"); return 1; }
	static const struct wpe_view_backend_exportable_fdo_client cl = { 0, 0, on_shm, 0, 0, 0 };
	shadow = malloc((size_t)fbw * fbh * 4); if (shadow) memset(shadow, 0xFF, (size_t)fbw * fbh * 4);
	loading = 1; set_shown(url);
	exp_fdo = wpe_view_backend_exportable_fdo_create(&cl, 0, fbw - SB, fbh - BAR);
	vb = wpe_view_backend_exportable_fdo_get_view_backend(exp_fdo);
	WebKitWebView *view;
	if (getenv("WKEFIMERA")) view = g_object_new(webkit_web_view_get_type(), "backend", webkit_web_view_backend_new(vb, 0, 0), "network-session", webkit_network_session_new_ephemeral(), (char *)0);
	else if (getenv("WKSUENA")) view = g_object_new(webkit_web_view_get_type(), "backend", webkit_web_view_backend_new(vb, 0, 0), "website-policies", webkit_website_policies_new_with_policies("autoplay", 0, (char *)0), (char *)0);   /* only for tests: plays without a click */
	else view = webkit_web_view_new(webkit_web_view_backend_new(vb, 0, 0));
	{ static const char *const es[] = { "es-ES", "es", 0 }; webkit_web_context_set_preferred_languages(webkit_web_context_get_default(), es); }   /* pages in Spanish */
	/* Sound and video (2026-12-23): GStreamer has its elements now (lista.py); without them a page with video never got painted. */
	{ void *st = webkit_web_view_get_settings(view); int media = !getenv("WKSINVIDEO"); webkit_settings_set_enable_media(st, media); webkit_settings_set_enable_mediasource(st, media); webkit_settings_set_enable_webgl(st, 0); }
	wpe_view_backend_add_activity_state(vb, wpe_view_activity_state_visible | wpe_view_activity_state_focused | wpe_view_activity_state_in_window);
	fprintf(stderr, "[wk: cargando %s]\n", url);
	g_signal_connect_data(view, "load-changed", (void (*)(void))on_load, 0, 0, 0);
	g_signal_connect_data(view, "load-failed", (void (*)(void))on_fail, 0, 0, 0);
	g_signal_connect_data(view, "notify::uri", (void (*)(void))on_uri, 0, 0, 0);
	if (getenv("WKRED")) { g_signal_connect_data(view, "resource-load-started", (void (*)(void))on_res, 0, 0, 0); red_view = view; g_timeout_add(10000, red_ping, 0); }
	sb_only(view); gview = view; set_shown(url);
	webkit_web_view_load_uri(view, url);
	kbd = open("/dev/systemai-teclado", O_RDONLY | O_NONBLOCK);
	mouse = open("/dev/systemai-raton", O_RDONLY | O_NONBLOCK);
	{ pthread_t t; pthread_attr_t at; pthread_attr_init(&at); pthread_attr_setstacksize(&at, 65536); ptr_fd = open("/dev/systemai-raton", O_RDONLY | O_NONBLOCK);
		ptr_on = ptr_fd >= 0 && fb && shadow && !pthread_create(&t, &at, ptr_run, 0); }
	g_timeout_add(15, tick, 0);
	g_timeout_add(500, sb_tick, 0); sb_draw();
	g_main_loop_run(g_main_loop_new(0, 0));
	return 0;
}
