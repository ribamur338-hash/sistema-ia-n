/* Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
 * Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
 * Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
 * Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE. */
/* La foto de la pantalla en JPEG, para la IA (2026-12-18): como jpeg.c de GRABAR.MOD. */
/* GRABAR.MOD's JPEG pictures: stb_image_write (public domain, web5/js/descargas/stb_write, v1.19), only its JPEG
 * writer, with memory from the kernel's pages. */
#include <stddef.h>
#include "../../include/kapi.h"
const struct Kapi *foto_K;
/* memset and memcpy come from ventana.h (ui.c). */
void *memcpy(void *d, const void *s, size_t n);
void *memmove(void *d, const void *s, size_t n) { unsigned char *p = d; const unsigned char *q = s; if (p < q) while (n--) *p++ = *q++; else { p += n; q += n; while (n--) *--p = *--q; } return d; }
size_t strlen(const char *s) { size_t n = 0; while (s[n]) n++; return n; }
/* Blocks of whole pages with their size in front. */
static void *jp_malloc(size_t n) { u64 pages = (n + 16 + 4095) / 4096; u64 *p = foto_K->alloc(pages); if (!p) return 0; p[0] = pages; return p + 2; }
static void jp_free(void *q) { if (q) { u64 *p = (u64 *)q - 2; foto_K->free(p, p[0]); } }
static void *jp_realloc(void *q, size_t old, size_t n) { void *r = jp_malloc(n); if (r && q) memcpy(r, q, old < n ? old : n); jp_free(q); return r; }
#define STBIW_MALLOC(sz) jp_malloc(sz)
#define STBIW_FREE(p) jp_free(p)
#define STBIW_REALLOC_SIZED(p, oldsz, newsz) jp_realloc(p, oldsz, newsz)
#define STBIW_ASSERT(x) ((void)0)
#define STBI_WRITE_NO_STDIO
#define STB_IMAGE_WRITE_STATIC
#define STB_IMAGE_WRITE_IMPLEMENTATION
#pragma clang diagnostic ignored "-Wunused-function"
#pragma clang diagnostic ignored "-Wunused-variable"
#pragma clang diagnostic ignored "-Wunused-but-set-variable"
#include "../../../web5/js/descargas/stb_write/stb_image_write.h"
/* One RGB picture as JPEG, handed to out piece by piece. */
int jpeg_rgb(const unsigned char *rgb, int w, int h, int quality, void (*out)(void *ctx, void *data, int n), void *ctx) {
	return stbi_write_jpg_to_func(out, ctx, w, h, 3, rgb, quality);
}
