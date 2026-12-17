/* Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
 * Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
 * Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
 * Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE. */
#ifndef SYSAI_STDLIB_H
#define SYSAI_STDLIB_H
#include <stddef.h>
void *malloc(size_t n);
void *calloc(size_t a,size_t b);
void *realloc(void *p,size_t n);
void free(void *p);
size_t malloc_usable_size(void *p);
void abort(void) __attribute__((noreturn));
void exit(int c) __attribute__((noreturn));
void qsort(void *base,size_t n,size_t size,int (*cmp)(const void *,const void *));
int abs(int v);
long labs(long v);
long long llabs(long long v);
int atoi(const char *s);
long strtol(const char *s,char **end,int base);
unsigned long strtoul(const char *s,char **end,int base);
char *getenv(const char *name);
#define alloca(n) __builtin_alloca(n)
#define EXIT_SUCCESS 0
#define EXIT_FAILURE 1
#endif
