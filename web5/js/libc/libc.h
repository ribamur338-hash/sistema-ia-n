/* Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
 * Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
 * Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
 * Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE. */
/* What the embedder of the mini libc gives it: the memory (thrown away whole with sysai_libc_reset), a place
 * for debug text and the clock in Unix milliseconds. */
#ifndef SYSAI_LIBC_H
#define SYSAI_LIBC_H
#include <stddef.h>
typedef void (*SysaiOut)(const char *text,size_t n);
typedef long long (*SysaiNow)(void);
void sysai_libc_init(void *arena,size_t bytes,SysaiOut out,SysaiNow now);
void sysai_libc_reset(void);
size_t sysai_libc_used(void);
size_t sysai_libc_peak(void);
/* 2026-12-04: how many allocations failed, and how much of the arena was ever carved (the free lists never merge). */
size_t sysai_libc_fails(void);
size_t sysai_libc_carved(void);
#endif
