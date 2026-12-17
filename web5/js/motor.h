/* Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
 * Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
 * Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
 * Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE. */
#ifndef SYSAI_JS_MOTOR_H
#define SYSAI_JS_MOTOR_H
#include <stddef.h>
#include "libc/libc.h"
int js_motor_init(void *arena,size_t bytes,SysaiNow now);
/* Runs src; what it printed (or the error) goes to out. ms: time limit, 0 for none. 1 when it ran without error. */
int js_motor_run(const char *src,size_t len,char *out,size_t cap,unsigned ms);
size_t js_motor_memory(void);
#endif
