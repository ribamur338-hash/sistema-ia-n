/* Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
 * Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
 * Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 2 o (a tu elección) cualquier versión posterior.
 * Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE. */
/* libnsfb surface "systemai": NetSurf on SYSTEM AI's screen, under LINUX.MOD (2026-11-21).
 * The page is drawn in memory and the changed boxes are copied to the screen (the real framebuffer, read through
 * LINUX.MOD's /dev/fb0, is slow to read back). Keys: the raw PS/2 set-1 bytes of /dev/systemai-teclado; mouse:
 * /dev/systemai-raton (x, y, buttons, packets). The screen's size wins over the one asked for. */
#include <stdbool.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include <fcntl.h>
#include <unistd.h>
#include <time.h>
#include <sys/ioctl.h>
#include <sys/mman.h>
#include <stdio.h>

#include "libnsfb.h"
#include "libnsfb_plot.h"
#include "libnsfb_event.h"
#include "libnsfb_plot_util.h"
#include "nsfb.h"
#include "surface.h"
#include "plot.h"
#include "cursor.h"

static int fb_fd = -1, key_fd = -1, mouse_fd = -1;
static uint8_t *screen; static int sw, sh, sline;
static int mx = -1, my = -1; static unsigned mb, mpk = ~0u;
static int ext;
static nsfb_event_t q[64]; static int qh, qt;
static void push(enum nsfb_event_type_e t, int code, int x, int y) {
	nsfb_event_t *e = &q[qt]; memset(e, 0, sizeof *e); e->type = t;
	if (t == NSFB_EVENT_MOVE_ABSOLUTE) { e->value.vector.x = x; e->value.vector.y = y; } else e->value.keycode = code;
	qt = (qt + 1) & 63; if (qt == qh) qh = (qh + 1) & 63;
}

static int screen_open(void) {
	if (fb_fd >= 0) return 0;
	fb_fd = open("/dev/fb0", O_RDWR); if (fb_fd < 0) return -1;
	uint32_t var[40], fix[20]; memset(var, 0, sizeof var); memset(fix, 0, sizeof fix);
	if (ioctl(fb_fd, 0x4600, var) < 0 || ioctl(fb_fd, 0x4602, fix) < 0) return -1;
	sw = (int)var[0]; sh = (int)var[1]; sline = (int)fix[12];
	screen = mmap(0, (size_t)sline * sh, PROT_READ | PROT_WRITE, MAP_SHARED, fb_fd, 0);
	if (screen == MAP_FAILED) { screen = 0; return -1; }
	key_fd = open("/dev/systemai-teclado", O_RDONLY); mouse_fd = open("/dev/systemai-raton", O_RDONLY);
	return 0;
}

static int sa_defaults(nsfb_t *nsfb) {
	if (screen_open() < 0) { sw = 1024; sh = 768; }
	nsfb->width = sw; nsfb->height = sh; nsfb->format = NSFB_FMT_XRGB8888;
	select_plotters(nsfb);
	return 0;
}
static int sa_alloc(nsfb_t *nsfb) {
	size_t size = (size_t)nsfb->width * nsfb->height * 4;
	uint8_t *p = realloc(nsfb->ptr, size); if (!p) return -1;
	nsfb->ptr = p; nsfb->linelen = nsfb->width * 4; return 0;
}
static int sa_initialise(nsfb_t *nsfb) { if (screen_open() < 0) return -1; nsfb->width = sw; nsfb->height = sh; nsfb->format = NSFB_FMT_XRGB8888; select_plotters(nsfb); return sa_alloc(nsfb); }
static int sa_geometry(nsfb_t *nsfb, int width, int height, enum nsfb_format_e format) {
	(void)width; (void)height; (void)format;
	if (sw) { nsfb->width = sw; nsfb->height = sh; }
	nsfb->format = NSFB_FMT_XRGB8888; select_plotters(nsfb);
	return nsfb->ptr ? sa_alloc(nsfb) : 0;
}
static int sa_finalise(nsfb_t *nsfb) { free(nsfb->ptr); nsfb->ptr = 0; return 0; }
static void copy_out(nsfb_t *nsfb, nsfb_bbox_t *box);
/* The pointer is the surface's to draw (as libnsfb's SDL surface does): out before the page is drawn under it,
 * back in before the copy to the screen (2026-11-21: on the HP there was no pointer and nothing seemed to work). */
static int sa_claim(nsfb_t *nsfb, nsfb_bbox_t *box) {
	struct nsfb_cursor_s *c = nsfb->cursor;
	if (c && c->plotted && nsfb_plot_bbox_intersect(box, &c->loc)) nsfb_cursor_clear(nsfb, c);
	return 0;
}
static int sa_cursor(nsfb_t *nsfb, struct nsfb_cursor_s *c) {
	if (c && c->plotted) {
		nsfb_bbox_t sh = c->loc, r, all = { 0, 0, nsfb->width, nsfb->height };
		sh.x0 -= c->hotspot_x; sh.y0 -= c->hotspot_y; sh.x1 -= c->hotspot_x; sh.y1 -= c->hotspot_y;
		nsfb_plot_add_rect(&c->savloc, &sh, &r); nsfb_plot_clip(&all, &r);
		nsfb_cursor_clear(nsfb, c); nsfb_cursor_plot(nsfb, c);
		copy_out(nsfb, &r);
	}
	return 1;
}
static int sa_update(nsfb_t *nsfb, nsfb_bbox_t *box) {
	struct nsfb_cursor_s *c = nsfb->cursor;
	if (c && !c->plotted) nsfb_cursor_plot(nsfb, c);
	copy_out(nsfb, box);
	return 0;
}
static void copy_out(nsfb_t *nsfb, nsfb_bbox_t *box) {
	if (!screen || !nsfb->ptr) return;
	int x0 = box->x0 < 0 ? 0 : box->x0, y0 = box->y0 < 0 ? 0 : box->y0, x1 = box->x1 > sw ? sw : box->x1, y1 = box->y1 > sh ? sh : box->y1;
	if (x1 > nsfb->width) x1 = nsfb->width; if (y1 > nsfb->height) y1 = nsfb->height;
	for (int y = y0; y < y1; y++) memcpy(screen + (size_t)y * sline + x0 * 4, nsfb->ptr + (size_t)y * nsfb->linelen + x0 * 4, (size_t)(x1 - x0) * 4);
}

/* Set 1 to NetSurf's keys (the plain US places; NetSurf adds the shift itself). */
static int key_of(int sc, int e) {
	static const char plain[0x3a] = { 0, 27, '1', '2', '3', '4', '5', '6', '7', '8', '9', '0', '-', '=', 8, 9,
		'q', 'w', 'e', 'r', 't', 'y', 'u', 'i', 'o', 'p', '[', ']', 13, 0, 'a', 's', 'd', 'f', 'g', 'h', 'j', 'k', 'l', ';', '\'', '`', 0, '\\',
		'z', 'x', 'c', 'v', 'b', 'n', 'm', ',', '.', '/', 0, '*', 0, ' ' };
	if (e) switch (sc) {
		case 0x1c: return NSFB_KEY_RETURN; case 0x1d: return NSFB_KEY_RCTRL; case 0x47: return NSFB_KEY_HOME; case 0x48: return NSFB_KEY_UP;
		case 0x49: return NSFB_KEY_PAGEUP; case 0x4b: return NSFB_KEY_LEFT; case 0x4d: return NSFB_KEY_RIGHT; case 0x4f: return NSFB_KEY_END;
		case 0x50: return NSFB_KEY_DOWN; case 0x51: return NSFB_KEY_PAGEDOWN; case 0x53: return NSFB_KEY_DELETE; case 0x35: return '/';
		default: return 0;
	}
	switch (sc) {
		case 0x1d: return NSFB_KEY_LCTRL; case 0x2a: return NSFB_KEY_LSHIFT; case 0x36: return NSFB_KEY_RSHIFT;
		case 0x47: return NSFB_KEY_HOME; case 0x48: return NSFB_KEY_UP; case 0x49: return NSFB_KEY_PAGEUP; case 0x4b: return NSFB_KEY_LEFT;
		case 0x4d: return NSFB_KEY_RIGHT; case 0x4f: return NSFB_KEY_END; case 0x50: return NSFB_KEY_DOWN; case 0x51: return NSFB_KEY_PAGEDOWN;
		case 0x53: return NSFB_KEY_DELETE;
	}
	if (sc >= 0x3b && sc <= 0x44) return NSFB_KEY_F1 + (sc - 0x3b);
	if (sc < 0x3a) return plain[sc];
	return 0;
}
/* The Spanish keyboard (2026-11-22): the character each key gives (plain, shift, AltGr), dead keys for the accents,
 * Caps Lock on letters. A character reaches NetSurf as 0x10000 + its code (fbtk_keycode_to_ucs4 gives it back as it
 * is); with Ctrl held the plain US letter goes instead, for the shortcuts. */
#define DEAD_ACUTE 0x100001u
#define DEAD_DIAER 0x100002u
#define DEAD_GRAVE 0x100003u
#define DEAD_CIRC  0x100004u
static const uint32_t ES[0x57][3] = {
	[0x02] = { '1', '!', '|' }, [0x03] = { '2', '"', '@' }, [0x04] = { '3', 0xb7, '#' }, [0x05] = { '4', '$', '~' }, [0x06] = { '5', '%', 0x20ac },
	[0x07] = { '6', '&', 0xac }, [0x08] = { '7', '/', 0 }, [0x09] = { '8', '(', 0 }, [0x0a] = { '9', ')', 0 }, [0x0b] = { '0', '=', 0 },
	[0x0c] = { '\'', '?', 0 }, [0x0d] = { 0xa1, 0xbf, 0 },
	[0x10] = { 'q', 'Q', 0 }, [0x11] = { 'w', 'W', 0 }, [0x12] = { 'e', 'E', 0x20ac }, [0x13] = { 'r', 'R', 0 }, [0x14] = { 't', 'T', 0 },
	[0x15] = { 'y', 'Y', 0 }, [0x16] = { 'u', 'U', 0 }, [0x17] = { 'i', 'I', 0 }, [0x18] = { 'o', 'O', 0 }, [0x19] = { 'p', 'P', 0 },
	[0x1a] = { DEAD_GRAVE, DEAD_CIRC, '[' }, [0x1b] = { '+', '*', ']' },
	[0x1e] = { 'a', 'A', 0 }, [0x1f] = { 's', 'S', 0 }, [0x20] = { 'd', 'D', 0 }, [0x21] = { 'f', 'F', 0 }, [0x22] = { 'g', 'G', 0 },
	[0x23] = { 'h', 'H', 0 }, [0x24] = { 'j', 'J', 0 }, [0x25] = { 'k', 'K', 0 }, [0x26] = { 'l', 'L', 0 }, [0x27] = { 0xf1, 0xd1, 0 },
	[0x28] = { DEAD_ACUTE, DEAD_DIAER, '{' }, [0x29] = { 0xba, 0xaa, '\\' }, [0x2b] = { 0xe7, 0xc7, '}' },
	[0x2c] = { 'z', 'Z', 0 }, [0x2d] = { 'x', 'X', 0 }, [0x2e] = { 'c', 'C', 0 }, [0x2f] = { 'v', 'V', 0 }, [0x30] = { 'b', 'B', 0 },
	[0x31] = { 'n', 'N', 0 }, [0x32] = { 'm', 'M', 0 }, [0x33] = { ',', ';', 0 }, [0x34] = { '.', ':', 0 }, [0x35] = { '-', '_', 0 },
	[0x37] = { '*', '*', 0 }, [0x39] = { ' ', ' ', ' ' }, [0x56] = { '<', '>', 0 },
};
static int shift_l, shift_r, ctrl_l, ctrl_r, altgr, caps; static uint32_t dead; static int down_code[256];
static uint32_t compose(uint32_t d, uint32_t c) {
	static const char *v = "aeiouAEIOU";
	static const uint32_t ac[] = { 0xe1, 0xe9, 0xed, 0xf3, 0xfa, 0xc1, 0xc9, 0xcd, 0xd3, 0xda }, di[] = { 0xe4, 0xeb, 0xef, 0xf6, 0xfc, 0xc4, 0xcb, 0xcf, 0xd6, 0xdc },
		gr[] = { 0xe0, 0xe8, 0xec, 0xf2, 0xf9, 0xc0, 0xc8, 0xcc, 0xd2, 0xd9 }, ci[] = { 0xe2, 0xea, 0xee, 0xf4, 0xfb, 0xc2, 0xca, 0xce, 0xd4, 0xdb };
	for (int i = 0; v[i]; i++) if (c == (uint32_t)v[i]) return d == DEAD_ACUTE ? ac[i] : d == DEAD_DIAER ? di[i] : d == DEAD_GRAVE ? gr[i] : ci[i];
	return 0;
}
static uint32_t dead_char(uint32_t d) { return d == DEAD_ACUTE ? 0xb4 : d == DEAD_DIAER ? 0xa8 : d == DEAD_GRAVE ? '`' : '^'; }
static void key_event(int sc, int ext_, int up) {
	int id = (ext_ ? 0x80 : 0) | sc;
	/* modifiers */
	if (!ext_ && (sc == 0x2a || sc == 0x36)) { if (sc == 0x2a) shift_l = !up; else shift_r = !up; push(up ? NSFB_EVENT_KEY_UP : NSFB_EVENT_KEY_DOWN, sc == 0x2a ? NSFB_KEY_LSHIFT : NSFB_KEY_RSHIFT, 0, 0); return; }
	if (sc == 0x1d) { if (ext_) ctrl_r = !up; else ctrl_l = !up; push(up ? NSFB_EVENT_KEY_UP : NSFB_EVENT_KEY_DOWN, ext_ ? NSFB_KEY_RCTRL : NSFB_KEY_LCTRL, 0, 0); return; }
	if (sc == 0x38) { if (ext_) altgr = !up; return; }
	if (sc == 0x3a) { if (!up) caps ^= 1; return; }
	if (up) { if (down_code[id]) { push(NSFB_EVENT_KEY_UP, down_code[id], 0, 0); down_code[id] = 0; } return; }
	int k = 0;
	if (ext_ || sc == 0x01 || sc == 0x0e || sc == 0x0f || sc == 0x1c || sc >= 0x3b) k = key_of(sc, ext_);
	else if (ctrl_l || ctrl_r) k = key_of(sc, 0);
	else if (sc < 0x57) {
		int sh = shift_l || shift_r; uint32_t c = ES[sc][altgr ? 2 : sh ? 1 : 0];
		if (caps && !altgr && c < 0x10000) { uint32_t lo = ES[sc][0], hi = ES[sc][1]; if ((lo >= 'a' && lo <= 'z') || lo == 0xf1 || lo == 0xe7) c = sh ? lo : hi; }
		if (!c) return;
		if (c >= DEAD_ACUTE) { if (dead) { uint32_t p = dead_char(dead); push(NSFB_EVENT_KEY_DOWN, 0x10000 + p, 0, 0); push(NSFB_EVENT_KEY_UP, 0x10000 + p, 0, 0); } dead = c; return; }
		if (dead) { uint32_t m = compose(dead, c); if (!m) { uint32_t p = dead_char(dead); push(NSFB_EVENT_KEY_DOWN, 0x10000 + p, 0, 0); push(NSFB_EVENT_KEY_UP, 0x10000 + p, 0, 0); if (c == ' ') c = 0; } else c = m; dead = 0; if (!c) return; }
		k = 0x10000 + (int)c;
	}
	if (!k) return;
	down_code[id] = k; push(NSFB_EVENT_KEY_DOWN, k, 0, 0);
}
static int32_t wheel_seen = -0x7fffffff;
static void gather(void) {
	uint8_t b[64]; ssize_t n = key_fd >= 0 ? read(key_fd, b, sizeof b) : 0;
	for (ssize_t i = 0; i < n; i++) {
		if (b[i] == 0xe0) { ext = 1; continue; }
		key_event(b[i] & 0x7f, ext, b[i] & 0x80); ext = 0;
	}
	int32_t m[5];
	if (mouse_fd >= 0 && read(mouse_fd, m, sizeof m) >= 16 && (unsigned)m[3] != mpk) {
		mpk = (unsigned)m[3];
		/* The wheel: each click up is button 4, each one down button 5 (NetSurf scrolls with them). */
		if (wheel_seen == -0x7fffffff) wheel_seen = m[4];
		while (m[4] != wheel_seen) { int up = m[4] > wheel_seen; push(NSFB_EVENT_KEY_DOWN, up ? NSFB_KEY_MOUSE_4 : NSFB_KEY_MOUSE_5, 0, 0); push(NSFB_EVENT_KEY_UP, up ? NSFB_KEY_MOUSE_4 : NSFB_KEY_MOUSE_5, 0, 0); wheel_seen += up ? 1 : -1; }
		if (m[0] != mx || m[1] != my) { mx = m[0]; my = m[1]; push(NSFB_EVENT_MOVE_ABSOLUTE, 0, mx, my); }
		unsigned nb = (unsigned)m[2];
		static const int btn[3] = { NSFB_KEY_MOUSE_1, NSFB_KEY_MOUSE_3, NSFB_KEY_MOUSE_2 };
		for (int i = 0; i < 3; i++) if ((nb ^ mb) & (1u << i)) push(nb & (1u << i) ? NSFB_EVENT_KEY_DOWN : NSFB_EVENT_KEY_UP, btn[i], 0, 0);
		mb = nb;
	}
}
static bool sa_input(nsfb_t *nsfb, nsfb_event_t *event, int timeout) {
	(void)nsfb;
	struct timespec t0; clock_gettime(CLOCK_MONOTONIC, &t0);
	for (;;) {
		gather();
		if (qh != qt) { *event = q[qh]; qh = (qh + 1) & 63; return true; }
		if (timeout == 0) break;
		struct timespec t1; clock_gettime(CLOCK_MONOTONIC, &t1);
		long ms = (t1.tv_sec - t0.tv_sec) * 1000 + (t1.tv_nsec - t0.tv_nsec) / 1000000;
		if (timeout > 0 && ms >= timeout) break;
		struct timespec w = { 0, 10000000 }; nanosleep(&w, 0);
	}
	event->type = NSFB_EVENT_CONTROL; event->value.controlcode = NSFB_CONTROL_TIMEOUT;
	return true;
}

const nsfb_surface_rtns_t systemai_rtns = {
	.defaults = sa_defaults,
	.initialise = sa_initialise,
	.finalise = sa_finalise,
	.input = sa_input,
	.geometry = sa_geometry,
	.update = sa_update,
	.claim = sa_claim,
	.cursor = sa_cursor,
};
NSFB_SURFACE_DEF(systemai, NSFB_SURFACE_LINUX, &systemai_rtns)
