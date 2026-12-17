/* Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
 * Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
 * Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
 * Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE. */
/* The editor's TrueType letters (user, 2026-11-27: "cambiar la tipografía", "muchas fuentes", "tamaños y
 * colores"): stb_truetype (public domain, web5/js/descargas/stb) over the .ttf files of Fuentes/ on the data disk,
 * which editor.c reads into memory. Here only the font engine: metrics and one letter's coverage bitmap.
 * stb_truetype's own allocations (the rasteriser's edges) come from a scratch area editor.c lends, emptied
 * before every letter. */
#include "fuentes.h"
#include <stddef.h>
void *memcpy(void *d, const void *s, unsigned long n);
void *memset(void *d, int c, unsigned long n);
static unsigned char *scr; static unsigned long scr_cap, scr_top;
static void *ft_alloc(unsigned long n) { n = (n + 15) & ~15ul; if (scr_top + n > scr_cap) return 0; void *p = scr + scr_top; scr_top += n; return p; }
static double ft_floor(double x) { long long i = (long long)x; double d = (double)i; return d > x ? d - 1.0 : d; }
static double ft_ceil(double x) { long long i = (long long)x; double d = (double)i; return d < x ? d + 1.0 : d; }
static double ft_sqrt(double x) { double r; __asm__("sqrtsd %1, %0" : "=x"(r) : "x"(x)); return r; }
static double ft_fabs(double x) { return x < 0 ? -x : x; }
/* Only the signed-distance-field functions use these, and the editor never calls them. */
static double ft_zero2(double a, double b) { (void)a; (void)b; return 0; }
static double ft_zero1(double a) { (void)a; return 0; }
static unsigned long ft_strlen(const char *s) { unsigned long n = 0; while (s[n]) n++; return n; }
#define STBTT_ifloor(x) ((int)ft_floor(x))
#define STBTT_iceil(x) ((int)ft_ceil(x))
#define STBTT_sqrt(x) ft_sqrt(x)
#define STBTT_pow(x, y) ft_zero2(x, y)
#define STBTT_fmod(x, y) ft_zero2(x, y)
#define STBTT_cos(x) ft_zero1(x)
#define STBTT_acos(x) ft_zero1(x)
#define STBTT_fabs(x) ft_fabs(x)
#define STBTT_malloc(x, u) ((void)(u), ft_alloc(x))
#define STBTT_free(x, u) ((void)(x), (void)(u))
#define STBTT_assert(x) ((void)0)
#define STBTT_strlen(x) ft_strlen(x)
#define STBTT_memcpy memcpy
#define STBTT_memset memset
#define STB_TRUETYPE_IMPLEMENTATION
#define STBTT_STATIC
#pragma clang diagnostic ignored "-Wunused-function"
#pragma clang diagnostic ignored "-Wunused-variable"
#pragma clang diagnostic ignored "-Wunused-but-set-variable"
#pragma clang diagnostic ignored "-Wunused-parameter"
#pragma clang diagnostic ignored "-Wsign-compare"
#pragma clang diagnostic ignored "-Wcast-qual"
#include "../../../web5/js/descargas/stb/stb_truetype.h"

static stbtt_fontinfo FI[FT_FACES];
static unsigned char OK[FT_FACES];
void ft_scratch(void *p, unsigned long n) { scr = p; scr_cap = n; scr_top = 0; }
int ft_load(int f, const unsigned char *data, unsigned long bytes) {
	OK[f] = 0;
	if (f < 0 || f >= FT_FACES || bytes < 12) return 0;
	int at = stbtt_GetFontOffsetForIndex(data, 0); if (at < 0) return 0;
	if (!stbtt_InitFont(&FI[f], data, at)) return 0;
	OK[f] = 1; return 1;
}
int ft_ready(int f) { return f >= 0 && f < FT_FACES && OK[f]; }
/* Line metrics in whole pixels for a size in pixels (the em). */
void ft_vmetrics(int f, int px, int *asc, int *desc, int *gap) {
	int a, d, g; stbtt_GetFontVMetrics(&FI[f], &a, &d, &g);
	float sc = stbtt_ScaleForMappingEmToPixels(&FI[f], (float)px);
	*asc = (int)((float)a * sc + 0.99f); *desc = (int)((float)-d * sc + 0.99f); *gap = (int)((float)g * sc + 0.5f);
}
/* Advance of one letter in 1/64 pixel. */
int ft_adv64(int f, int px, int cp) {
	int a = 0, l = 0; stbtt_GetCodepointHMetrics(&FI[f], cp, &a, &l);
	float sc = stbtt_ScaleForMappingEmToPixels(&FI[f], (float)px);
	return (int)((float)a * sc * 64.0f + 0.5f);
}
/* One letter's coverage (0-255), w x h, its top-left at (x0, y0) from the pen on the baseline. */
int ft_glyph(int f, int px, int cp, unsigned char *out, int cap, int *w, int *h, int *x0, int *y0) {
	float sc = stbtt_ScaleForMappingEmToPixels(&FI[f], (float)px);
	int a, b, c, d; stbtt_GetCodepointBitmapBox(&FI[f], cp, sc, sc, &a, &b, &c, &d);
	*w = c - a; *h = d - b; *x0 = a; *y0 = b;
	if (*w <= 0 || *h <= 0) { *w = *h = 0; return 1; }
	if (*w * *h > cap) { *w = *h = 0; return 0; }
	scr_top = 0;
	stbtt_MakeCodepointBitmap(&FI[f], out, *w, *h, *w, sc, sc, cp);
	return 1;
}
