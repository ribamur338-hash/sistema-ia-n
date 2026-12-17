/* Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
 * Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
 * Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
 * Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE. */
#ifndef SYSAI_SETJMP_H
#define SYSAI_SETJMP_H
typedef long long jmp_buf[8];
int setjmp(jmp_buf b);
void longjmp(jmp_buf b,int v) __attribute__((noreturn));
#endif
