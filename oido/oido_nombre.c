/* Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
 * Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
 * Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
 * Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE. */
/* OIDO (ACCESO.MOD's recogniser) on the Lenovo: the same oido.c, with stdio around it.
   oido_prueba.exe MODELO SONIDO.wav... */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <windows.h>
#include "../nucleo2/modulos/acceso/oido.h"
static void *mem(size_t n) { return calloc(1, n); }
static uint64_t now(void) { return GetTickCount64(); }
static float *wav16k(const char *path, int *n) {
	FILE *f = fopen(path, "rb"); if (!f) return 0; fseek(f, 0, SEEK_END); long sz = ftell(f); fseek(f, 0, SEEK_SET);
	unsigned char *b = malloc(sz); fread(b, 1, sz, f); fclose(f);
	int ch = 0, rate = 0; short *data = 0; long len = 0;
	for (long at = 12; at + 8 <= sz;) { unsigned id = *(unsigned *)(b + at), m = *(unsigned *)(b + at + 4);
		if (id == 0x20746d66) { ch = *(short *)(b + at + 10); rate = *(int *)(b + at + 12); }
		else if (id == 0x61746164) { data = (short *)(b + at + 8); len = m / 2 / ch; break; }
		at += 8 + m + (m & 1); }
	int out = (int)((double)len * 16000 / rate); float *x = malloc(sizeof(float) * out);
	for (int i = 0; i < out; i++) { double s = (double)i * rate / 16000; long j = (long)s; double fr = s - j; if (j + 1 >= len) j = len - 2;
		double a = 0, c = 0; for (int k = 0; k < ch; k++) { a += data[j * ch + k]; c += data[(j + 1) * ch + k]; }
		x[i] = (float)((a + (c - a) * fr) / ch / 32768.0); }
	*n = out; return x;
}
int main(int argc, char **argv) {
	FILE *f = fopen(argv[1], "rb"); fseek(f, 0, SEEK_END); long sz = ftell(f); fseek(f, 0, SEEK_SET);
	unsigned char *m = malloc(sz); fread(m, 1, sz, f); fclose(f);
	static struct Oido o; o.now = now;
	if (!oido_cargar(&o, m, sz, 1500, mem)) { printf("error: %s\n", o.error); return 1; }
	{ static char pt[2000]; FILE *pf = fopen(getenv("PISTA"), "rb"); pt[fread(pt, 1, 1999, pf)] = 0; oido_pista(&o, pt); }
	for (int i = 2; i < argc; i++) {
		int n; float *x = wav16k(argv[i], &n); char t[1024];
		int k = oido_texto(&o, x, n, t, sizeof t);
		printf("%s: «%s» (%d, codificar %.0f ms, descifrar %.0f ms)\n", argv[i], k >= 0 ? t : o.error, k, o.ms_enc, o.ms_dec); fflush(stdout);
	}
	return 0;
}
