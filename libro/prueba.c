/* Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
 * Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
 * Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
 * Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE. */
/* Prueba del lector en el Lenovo: prueba.exe ARCHIVO [N] -> el texto que sacaría (los N primeros caracteres) y cuántos
 * párrafos. clang prueba.c -o prueba.exe */
#include <stdio.h>
#include <stdlib.h>
static unsigned long long vivos;
static void *lb_alloc(unsigned long long n) { vivos += n; return malloc(n ? n : 1); }
static void lb_free(void *p, unsigned long long n) { vivos -= n; free(p); }
#include "formatos.h"
int main(int argc, char **argv) {
	if (argc < 2) return 2;
	FILE *f = fopen(argv[1], "rb"); if (!f) { printf("no se abre\n"); return 1; }
	fseek(f, 0, SEEK_END); long n = ftell(f); fseek(f, 0, SEEK_SET);
	unsigned char *d = malloc(n + 1); fread(d, 1, n, f); fclose(f);
	struct LbOut t = {0}; char err[128];
	int ok = lb_extract(argv[1], d, (lb_u64)n, &t, err);
	unsigned long long pars = 0; for (unsigned long long i = 0; i < t.n; i++) pars += t.o[i] == '\n';
	long m = argc > 2 ? atol(argv[2]) : 400;
	printf("%s: %s, %llu bytes, %llu parrafos%s%s\n", argv[1], ok ? "BIEN" : "FALLO", t.n, t.n ? pars + 1 : 0, err[0] ? " - " : "", err);
	if (t.n) { fwrite(t.o, 1, (unsigned long long)m < t.n ? (unsigned long long)m : t.n, stdout); printf("\n"); }
	if (t.o) lb_free(t.o, t.cap);
	if (vivos) printf("MEMORIA SIN LIBERAR: %llu bytes\n", vivos);
	return ok ? 0 : 1;
}
