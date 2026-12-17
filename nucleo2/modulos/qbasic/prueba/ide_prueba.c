/* Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
 * Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
 * Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
 * Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE. */
/* Drives the editor with scripted keys (argv[2], \n = Enter, ~X = 0x100+hex scan X? no: {xx} = 0x1xx) and saves the last picture */
#include <windows.h>
#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#include "../qb.h"
static uint8_t font16[4096]; static uint32_t *shot; static int sw, sh; static const char *ks; static const char *out;
static void *a_alloc(uint64_t n) { return calloc(1, n ? n : 1); }
static void a_free(void *p, uint64_t n) { (void)n; free(p); }
static uint64_t a_ms(void) { return GetTickCount64(); }
static void save_bmp(void) {
	FILE *f = fopen(out, "wb"); if (!f || !shot) exit(3);
	uint32_t size = 54 + sw * sh * 4; uint8_t hd[54] = {'B', 'M'};
	memcpy(hd + 2, &size, 4); hd[10] = 54; hd[14] = 40; memcpy(hd + 18, &sw, 4); int nh = -sh; memcpy(hd + 22, &nh, 4); hd[26] = 1; hd[28] = 32;
	fwrite(hd, 1, 54, f); fwrite(shot, 4, (size_t)sw * sh, f); fclose(f);
}
static int mx, my, mb, mw;      /* [c,r] in the keys = a click on column c, row r (2026-12-13) */
static int a_mouse(int *x, int *y, int *w) { *x = mx; *y = my; *w = mw; return mb; }
static int a_key(void) {
	static int started; if (!started) { started = 1; return -1; }   /* the mouse is seen once with no button */
	if (mb) { mb = 0; return -1; }
	if (!*ks) { save_bmp(); exit(0); }
	if (*ks == '[') { int c = (int)strtol(ks + 1, (char **)&ks, 10); int r = (int)strtol(ks + 1, (char **)&ks, 10); ks++; mx = c * 8 + 4; my = r * 16 + 8; mb = 1; return -1; }
	if (*ks == '{') { int v = (int)strtol(ks + 1, (char **)&ks, 16); ks++; return 0x100 | v; }
	if (*ks == '\\' && ks[1] == 'n') { ks += 2; return 13; }
	if (*ks == '\\' && ks[1] == 'e') { ks += 2; return 27; }
	return (uint8_t)*ks++;
}
static void a_present(const uint32_t *rgb, int w, int h) { free(shot); shot = malloc((size_t)w * h * 4); memcpy(shot, rgb, (size_t)w * h * 4); sw = w; sh = h; }
static int a_load(const char *name, uint8_t **d, uint64_t *n) { FILE *f = fopen(name, "rb"); if (!f) return 0; fseek(f, 0, SEEK_END); long len = ftell(f); fseek(f, 0, SEEK_SET); *d = calloc(1, len + 1); fread(*d, 1, len, f); fclose(f); *n = len; return 1; }
static int a_save(const char *name, const uint8_t *d, uint64_t n) { FILE *f = fopen(name, "wb"); if (!f) return 0; fwrite(d, 1, n, f); fclose(f); return 1; }
static void a_clock(int *y, int *mo, int *d, int *h, int *mi, int *s) { time_t t = time(0); struct tm *m = localtime(&t); *y = m->tm_year + 1900; *mo = m->tm_mon + 1; *d = m->tm_mday; *h = m->tm_hour; *mi = m->tm_min; *s = m->tm_sec; }
static int a_stop(void) { return 0; }
int main(int argc, char **argv) {
	FILE *f = fopen("fuente16.bin", "rb"); fread(font16, 1, 4096, f); fclose(f);
	ks = argv[2]; out = argv[3];
	struct QbHost h = {0};
	h.alloc = a_alloc; h.free = a_free; h.ms = a_ms; h.key = a_key; h.present = a_present; h.load = a_load; h.save = a_save; h.clock = a_clock; h.stop = a_stop; h.font16 = font16; h.mouse = a_mouse;
	qb_ide(&h, argv[1][0] ? argv[1] : 0);
	save_bmp(); return 0;
}
