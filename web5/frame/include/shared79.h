/* Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
 * Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
 * Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
 * Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE. */
#ifndef SYSAI_SHARED79_H
#define SYSAI_SHARED79_H
#include <stdint.h>
#define SHARED79_BASE 0x80100000ull
#define SHARED79_OBJECTS 4
#define SHARED79_PAGES 4
#define SHARED79_CONTROL 0xe380ull
/* Control: supervisor-only manager pointer and monotonic handle serial.
   One 4KiB manager allocated lazily; it is freed with the last object. */
struct Shared79Object {
 uint64_t handle,owner,owner_epoch,pages;
 uint64_t pa[SHARED79_PAGES],epoch[6];
 uint8_t rights[6],mapped[6];
};
struct Shared79 {struct Shared79Object object[SHARED79_OBJECTS];};
_Static_assert(sizeof(struct Shared79)<=4096,"shared manager fits one page");
#endif
