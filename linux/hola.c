/* Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
 * Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
 * Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
 * Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE. */
/* First Linux program for LINUX.MOD: console, arguments, memory, files, time. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <dirent.h>
int main(int argc, char **argv) {
	printf("Hola desde Linux en SYSTEM AI. argc=%d\n", argc);
	for (int i = 0; i < argc; i++) printf("  argv[%d] = %s\n", i, argv[i]);
	size_t n = 50u << 20; char *p = malloc(n);
	if (!p) { printf("malloc fallo\n"); return 1; }
	memset(p, 7, n); long s = 0; for (size_t i = 0; i < n; i += 4096) s += p[i];
	printf("malloc de 50 MiB bien, suma %ld\n", s); free(p);
	char *q = 0; for (int i = 1; i < 2000; i++) { q = realloc(q, i * 100); q[i * 100 - 1] = 1; } free(q);
	printf("realloc bien\n");
	FILE *f = fopen("linux_prueba.txt", "w"); if (!f) { printf("fopen w fallo\n"); return 2; }
	fprintf(f, "linea uno\nlinea %d\n", 2); fclose(f);
	f = fopen("linux_prueba.txt", "r"); if (!f) { printf("fopen r fallo\n"); return 3; }
	char b[100]; while (fgets(b, sizeof b, f)) printf("leido: %s", b); fclose(f);
	time_t t = time(0); struct tm *tm = gmtime(&t);
	printf("fecha %04d-%02d-%02d %02d:%02d\n", tm->tm_year + 1900, tm->tm_mon + 1, tm->tm_mday, tm->tm_hour, tm->tm_min);
	double x = 1.5; for (int i = 0; i < 10; i++) x = x * 1.1 + 0.25;
	printf("coma flotante %.4f\n", x);
	DIR *d = opendir("IA"); int c = 0; struct dirent *e; if (d) { while ((e = readdir(d))) { if (c < 5) printf("  IA/%s\n", e->d_name); c++; } closedir(d); }
	printf("carpeta IA: %d entradas\n", c);
	return 42;
}
