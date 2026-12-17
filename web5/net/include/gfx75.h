/* Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
 * Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
 * Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
 * Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE. */
#ifndef SYSAI_GFX75_H
#define SYSAI_GFX75_H
#include "ipc75.h"
#include "controls96.h"
#define G75 ((volatile struct Gfx75 *)*(volatile uint64_t *)0x95e0)
struct Gfx75 {
 uint64_t magic;uint32_t active,slot,head,tail,count,closing;uint64_t generation,context;uint32_t sequence,last_reply;
 uint64_t requests,replies,rejected,reads,dropped;uint32_t valid,waiting,delivered,error;
 struct Frame75 frame;struct Event75 queue[8];uint8_t pad[16];struct Frame75 scratch;
 uint32_t response,mode,vector,fault_error;uint64_t cr2,last_cr3;
 char name[13];uint64_t faults_base;struct Controls93 controls;uint64_t controls96_page;
};
_Static_assert(__builtin_offsetof(struct Gfx75,scratch)==512,"IPC assembly scratch offset");
_Static_assert(__builtin_offsetof(struct Gfx75,response)==576,"IPC response offset");
_Static_assert(__builtin_offsetof(struct Gfx75,head)==16,"IPC assembly ABI");
_Static_assert(__builtin_offsetof(struct Gfx75,tail)==20,"IPC assembly ABI");
_Static_assert(__builtin_offsetof(struct Gfx75,count)==24,"IPC assembly ABI");
_Static_assert(__builtin_offsetof(struct Gfx75,generation)==32,"IPC assembly ABI");
_Static_assert(__builtin_offsetof(struct Gfx75,context)==40,"IPC assembly ABI");
_Static_assert(__builtin_offsetof(struct Gfx75,reads)==80,"IPC assembly ABI");
_Static_assert(__builtin_offsetof(struct Gfx75,waiting)==100,"IPC assembly ABI");
_Static_assert(__builtin_offsetof(struct Gfx75,delivered)==104,"IPC assembly ABI");
_Static_assert(__builtin_offsetof(struct Gfx75,queue)==176,"IPC assembly ABI");
_Static_assert(sizeof(struct Gfx75)<=1024,"four independent graphical instances per manager page");
static int remote_kind75(uint32_t id);
static struct Reply74 remote75(const struct Message74 *m);
#endif
