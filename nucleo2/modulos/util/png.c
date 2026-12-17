/* Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
 * Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
 * Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
 * Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE. */
/* UTIL.MOD's screenshots as PNG: stb_image_write (public domain, web5/js/descargas/stb_write, v1.19), only its PNG
 * writer, with memory from the kernel's pages. memset and memcpy come from ventana.h (util.c). */
#include <stddef.h>
#include "../../include/kapi.h"
extern const struct Kapi *UK;
void *memcpy(void *d, const void *s, size_t n);
void *memmove(void *d, const void *s, size_t n) { unsigned char *p = d; const unsigned char *q = s; if (p < q) while (n--) *p++ = *q++; else { p += n; q += n; while (n--) *--p = *--q; } return d; }
size_t strlen(const char *s) { size_t n = 0; while (s[n]) n++; return n; }
int abs(int v) { return v < 0 ? -v : v; }
static void *pg_malloc(size_t n) { u64 pages = (n + 16 + 4095) / 4096; u64 *p = UK->alloc(pages); if (!p) return 0; p[0] = pages; return p + 2; }
static void pg_free(void *q) { if (q) { u64 *p = (u64 *)q - 2; UK->free(p, p[0]); } }
static void *pg_realloc(void *q, size_t old, size_t n) {
	if (q) { u64 *p = (u64 *)q - 2; if (n + 16 <= p[0] * 4096) return q; }
	void *r = pg_malloc(n * 2 > n + 65536 ? n * 2 : n + 65536); if (r && q) memcpy(r, q, old < n ? old : n); pg_free(q); return r;
}
#define STBIW_MALLOC(sz) pg_malloc(sz)
#define STBIW_FREE(p) pg_free(p)
#define STBIW_REALLOC_SIZED(p, oldsz, newsz) pg_realloc(p, oldsz, newsz)
#define STBIW_ASSERT(x) ((void)0)
#define STBI_WRITE_NO_STDIO
#define STB_IMAGE_WRITE_STATIC
#define STB_IMAGE_WRITE_IMPLEMENTATION
#pragma clang diagnostic ignored "-Wunused-function"
#pragma clang diagnostic ignored "-Wunused-variable"
#pragma clang diagnostic ignored "-Wunused-but-set-variable"
#include "../../../web5/js/descargas/stb_write/stb_image_write.h"
int png_rgb(const unsigned char *rgb, int w, int h, void (*out)(void *ctx, void *data, int n), void *ctx) {
	return stbi_write_png_to_func(out, ctx, w, h, 3, rgb, w * 3);
}
