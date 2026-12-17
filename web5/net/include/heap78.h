/* Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
 * Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
 * Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
 * Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE. */
#ifndef SYSAI_HEAP78_H
#define SYSAI_HEAP78_H
#include <stdint.h>
#define HEAP78_BASE 0x80080000ull
#define HEAP78_DESC_BASE 0x6e000ull
#define HEAP78_MAGIC 0x3837504145485953ull
#define HEAP78_ABSOLUTE_PAGES 48
struct Heap78 {
 uint64_t magic;uint32_t used,limit;uint64_t epoch,reserved;
 uint64_t pa[48];uint8_t run[48],pad[48];
};
_Static_assert(sizeof(struct Heap78)==512,"heap descriptor stays below FAT file buffer");
_Static_assert(__builtin_offsetof(struct Heap78,pa)==32,"ownership ABI");
_Static_assert(__builtin_offsetof(struct Heap78,run)==416,"allocation boundaries");
#endif
