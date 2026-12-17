/* Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
 * Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
 * Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
 * Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE. */
#ifndef SYSAI_APP76_H
#define SYSAI_APP76_H
#include "ipc75.h"
/* ABI1: independent RX code at 80000000, RW/NX data at 80001000,
   guard at 80002000, private RW/NX stack at 80003000. No kernel pointers. */
static inline int64_t app76_call(uint64_t op,uint64_t ptr,uint64_t size){int64_t r;__asm__ volatile("int $0x81":"=a"(r):"a"(op),"D"(ptr),"S"(size):"memory","cc");return r;}
static inline void app76_yield(void){app76_call(8,0,0);}
static inline void app76_exit(void){__asm__ volatile("int $0x80":::"memory");for(;;)app76_yield();}
#define APP76_EVENT ((volatile struct Event75 *)0x80001100ull)
#define APP76_FRAME ((volatile struct Frame75 *)0x80001200ull)
struct App76Data {uint32_t parameter,cpl;uint64_t unused;uint32_t clicks,keys,last,armed,kind;int64_t denied;};
#define APP76_DATA ((volatile struct App76Data *)0x80001000ull)
#endif
