/* Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
 * Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
 * Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
 * Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE. */
#ifndef SYSAI_DEMO74_H
#define SYSAI_DEMO74_H
#include <stdint.h>
struct Control74 {uint32_t presses,releases,clicks,cancels;int32_t local_x,local_y;uint32_t last,armed;};
struct Text74 {uint32_t length,pos;uint8_t value[21];};
struct Demo74 {struct Control74 control;struct Text74 text;};
#define DEMO74 ((volatile struct Demo74 *)0x6ec00)
_Static_assert(sizeof(struct Demo74)==64,"two app contexts fit reserved tail");
#endif
