/* Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
 * Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
 * Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
 * Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE. */
/* FUENTE: the browser's TrueType letters (user, 2026-11-13: "le faltan fuentes de texto"). Inside JS.BIN:
 * stb_truetype (public domain) and seven DejaVu fonts (free licence) cut down to Windows-1252
 * (js/fuentes/recortar.py). The layout (js/maqueta.c) measures with fu_adv/fu_height; NAV.BIN draws a
 * text run through the entry at +48 (FU_ENTRY_OFF), which blends the antialiased letters into its surface.
 * Text of these runs is Windows-1252, one byte per letter, except Cyrillic and Greek (2026-11-13): two bytes,
 * a prefix that Windows-1252 leaves unused and then 0x40 + (letter - base). */
#ifndef SYSAI_FUENTE_H
#define SYSAI_FUENTE_H
#include <stdint.h>
/* Faces: 0 sans, 1 sans bold, 2 serif, 3 serif bold, 4 mono, 5 sans italic, 6 serif italic. */
#define FU_FACES 7u
enum {FU_SANS, FU_SERIF, FU_MONO};
#define FU_MIN_PX 6u
#define FU_MAX_PX 120u
static inline uint32_t fu_face(uint32_t fam, uint32_t bold, uint32_t italic) {
  if (fam == FU_MONO) return 4;
  if (bold) return fam == FU_SERIF ? 3 : 1;
  if (italic) return fam == FU_SERIF ? 6 : 5;
  return fam == FU_SERIF ? 2 : 0;
}
/* A text item drawn with these letters (struct MqItem): pad[1] bit 1 set, face in bits 2-4, size in px in scale. */
#define FU_ITEM 2u
#define FU_ITEM_FACE(p) (((p) >> 2) & 7u)
/* NAV's request: one run, clipped to rows [top,bottom) and columns [0,width). y is the top of the run's box. */
#define FU_MAGIC 0x31465546u /* "FUF1" */
struct FuJob {
  uint32_t magic, face, px, color;
  int32_t x, y, top, bottom;
  uint32_t width, len, uline, pad;
  uint32_t *surface;
  const uint8_t *text;
};
/* Where NAV puts its request: in the CSS area after the picture job (js/maqueta.h IMG_JOB_AT). */
#define FU_JOB_AT 3584u
#define FU_ENTRY_OFF 48u
#define FU_SIGN_OFF 56u
#define FU_SIGN 0x3153455445554546ull /* "FUENTES1" */
#define FU_PRE_CYR 0x81u /* U+0400..U+04BF */
#define FU_PRE_GRK 0x8Du /* U+0370..U+03FF */
#define FU_CYR_BASE 0x0400u
#define FU_GRK_BASE 0x0370u
static inline uint32_t fu_is_pre(uint8_t c) { return c == FU_PRE_CYR || c == FU_PRE_GRK; }
typedef uint32_t (*FuDraw)(struct FuJob *job);
#ifndef FU_NAV_ONLY
int32_t fu_adv(uint32_t face, uint32_t px, uint32_t ch);   /* advance of one letter, whole px */
int32_t fu_height(uint32_t face, uint32_t px);             /* "normal" line height */
uint32_t fu_draw(struct FuJob *job);
uint8_t fu_from_unicode(uint32_t v);                        /* 0: not in Windows-1252 */
uint32_t fu_encode(uint32_t v, uint8_t out[2]);              /* bytes written: 0, 1 or 2 */
int32_t fu_len64(uint32_t face, uint32_t px, const uint8_t *w, uint32_t n); /* width in 1/64 px */
#endif
#endif
