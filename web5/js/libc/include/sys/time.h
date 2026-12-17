/* Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
 * Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
 * Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
 * Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE. */
#ifndef SYSAI_SYS_TIME_H
#define SYSAI_SYS_TIME_H
#include <time.h>
struct timeval {time_t tv_sec;long tv_usec;};
int gettimeofday(struct timeval *tv,void *tz);
#endif
