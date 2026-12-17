/* Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
 * Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
 * Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
 * Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE. */
#ifndef SYSAI_APP78_H
#define SYSAI_APP78_H
#include <stdint.h>
/* INT81 page services are valid for both existing application layouts.
   Return a local virtual base or negative errno; free requires the exact run. */
static inline int64_t heap78_call(uint64_t op,uint64_t a,uint64_t b,uint64_t reserved){int64_t r;__asm__ volatile("int $0x81":"=a"(r):"a"(op),"D"(a),"S"(b),"d"(reserved):"memory","cc");return r;}
static inline int64_t app_pages_alloc(uint64_t pages){return heap78_call(9,pages,0,0);}
static inline int64_t app_pages_free(uint64_t address,uint64_t pages){return heap78_call(10,address,pages,0);}
#endif
