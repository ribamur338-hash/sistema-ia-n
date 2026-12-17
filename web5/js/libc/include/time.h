/* Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
 * Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
 * Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
 * Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE. */
#ifndef SYSAI_TIME_H
#define SYSAI_TIME_H
#include <stddef.h>
typedef long long time_t;
typedef long long clock_t;
struct tm {int tm_sec,tm_min,tm_hour,tm_mday,tm_mon,tm_year,tm_wday,tm_yday,tm_isdst;long tm_gmtoff;const char *tm_zone;};
struct timespec {time_t tv_sec;long tv_nsec;};
#define CLOCK_REALTIME 0
#define CLOCK_MONOTONIC 1
#define CLOCKS_PER_SEC 1000
int clock_gettime(int id,struct timespec *ts);
time_t time(time_t *t);
struct tm *gmtime(const time_t *t);
struct tm *localtime(const time_t *t);
struct tm *gmtime_r(const time_t *t,struct tm *r);
struct tm *localtime_r(const time_t *t,struct tm *r);
time_t mktime(struct tm *tm);
clock_t clock(void);
#endif
