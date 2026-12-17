/* Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
 * Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
 * Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
 * Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE. */
#ifndef SYSAI_MEMORY77_H
#define SYSAI_MEMORY77_H
#include <stdint.h>
#define MEMORY77_BASE 0x6f000ull
#define MEMORY77_MAGIC 0x37374d454d415953ull
#define APP77_CODE 0x80000000ull
#define APP77_DATA 0x80020000ull
#define APP77_STACK 0x80040000ull
struct Memory77 {
 uint64_t magic;uint32_t code_pages,data_pages,stack_pages,code_bytes;
 uint64_t reserved,stack_top,data_base;
 uint64_t code[16],data[16],stack[16];uint8_t pad[80];
};
_Static_assert(sizeof(struct Memory77)==512,"protected per-process descriptor");
_Static_assert(__builtin_offsetof(struct Memory77,stack_top)==32,"scheduler ABI");
_Static_assert(__builtin_offsetof(struct Memory77,data_base)==40,"entry ABI");
#endif
