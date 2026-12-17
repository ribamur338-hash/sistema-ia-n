/* Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
 * Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
 * Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
 * Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE. */
#ifndef SYSAI_EVENTS80_H
#define SYSAI_EVENTS80_H
#include <stdint.h>
/* Preserve the 0.79 object/diagnostic layout at the start of the manager. */
#define EVENTS80_OFFSET 512
#define EVENTS80_LIMIT 64
#define EVENTS80_BLOCKED ((uint64_t)-4096)
struct Event80 {
 uint64_t epoch[6];
 uint32_t rights[6],pending[6];
 uint64_t waiting[6];
};
struct Events80 {struct Event80 object[4];};
_Static_assert(sizeof(struct Shared79)<=EVENTS80_OFFSET,"0.79 prefix is preserved");
_Static_assert(EVENTS80_OFFSET+sizeof(struct Events80)<=4096,"one shared manager page");
#endif
