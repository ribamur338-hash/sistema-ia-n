/* Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
 * Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
 * Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
 * Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE. */
#ifndef SYSAI_JS_PAGINA_H
#define SYSAI_JS_PAGINA_H
#include <stddef.h>
#include "libc/libc.h"
int js_page_init(void *heap,size_t bytes,SysaiNow now);
/* Runs the scripts of html (len bytes, room for cap) and rewrites it; returns the new length. ms: time limit. */
unsigned js_page_core(unsigned char *html,unsigned len,unsigned cap,unsigned ms);
unsigned js_page_scripts(void);
unsigned js_page_errors(void);
unsigned js_page_skipped(void);
#endif
