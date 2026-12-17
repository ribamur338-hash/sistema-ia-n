/* Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
 * Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
 * Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
 * Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE. */
/* The editor's TrueType engine (fuentes.c): one face per .ttf file of Fuentes/ the editor has read in. */
#ifndef EDITOR_FUENTES_H
#define EDITOR_FUENTES_H
#define FT_FACES 512
void ft_scratch(void *p, unsigned long n);
int ft_load(int f, const unsigned char *data, unsigned long bytes);
int ft_ready(int f);
void ft_vmetrics(int f, int px, int *asc, int *desc, int *gap);
int ft_adv64(int f, int px, int cp);
int ft_glyph(int f, int px, int cp, unsigned char *out, int cap, int *w, int *h, int *x0, int *y0);
#endif
