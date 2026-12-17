/* Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
 * Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
 * Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
 * Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE. */
#ifndef SYSAI_IPC75_H
#define SYSAI_IPC75_H
#include <stdint.h>
#include "messages74.h"
struct Rect75 {uint16_t x,y,w,h;uint32_t rgb;};
struct Frame75 {uint32_t version,sequence,actions,count;struct Rect75 rect[2];char text[20];uint16_t text_x,text_y;};
struct Event75 {uint32_t sequence;struct Message74 message;};
_Static_assert(sizeof(struct Frame75)==64,"bounded IPC frame");
_Static_assert(sizeof(struct Event75)==40,"bounded IPC event");
#endif
