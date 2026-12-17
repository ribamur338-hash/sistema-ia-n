/* Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
 * Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
 * Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
 * Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE. */
#ifndef SYSAI_CONTROLS96_H
#define SYSAI_CONTROLS96_H
#include "controls93.h"
#include "controls96_limits.h"
/* ABI version 2: first own data page, 16-byte header then count Control93 records.
 * No user pointer, no rights. Actual count may change on each IPC frame. */
struct Controls96 {uint32_t magic,version,sequence,count;struct Control93 item[];};
#ifdef APP77_DATA_BASE
#define GUI96_PUBLIC ((volatile struct Controls96 *)(APP77_DATA_BASE+0x300))
#else
#define GUI96_PUBLIC ((volatile struct Controls96 *)0x80001300ull)
#endif
_Static_assert(sizeof(struct Control93)==40,"stable descriptor ABI");
_Static_assert(0x300+16+64*sizeof(struct Control93)<=4096,"publication fits own data page");
#endif
