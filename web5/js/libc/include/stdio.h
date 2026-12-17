/* Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
 * Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
 * Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
 * Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE. */
/* Text to FILE goes to the engine's debug sink; nothing reads or writes files. */
#ifndef SYSAI_STDIO_H
#define SYSAI_STDIO_H
#include <stddef.h>
#include <stdarg.h>
typedef struct SysaiFile FILE;
extern FILE *stdout,*stderr,*stdin;
#define EOF (-1)
int printf(const char *f,...);
int fprintf(FILE *fp,const char *f,...);
int vfprintf(FILE *fp,const char *f,va_list ap);
int snprintf(char *b,size_t n,const char *f,...);
int vsnprintf(char *b,size_t n,const char *f,va_list ap);
int sprintf(char *b,const char *f,...);
int fputc(int c,FILE *fp);
int putchar(int c);
int fputs(const char *s,FILE *fp);
int puts(const char *s);
size_t fwrite(const void *p,size_t size,size_t n,FILE *fp);
int fflush(FILE *fp);
#define putc fputc
#endif
