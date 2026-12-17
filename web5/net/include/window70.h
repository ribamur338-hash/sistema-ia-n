/* Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
 * Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
 * Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
 * Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE. */
#ifndef SYSAI_WINDOW70_H
#define SYSAI_WINDOW70_H
#include <stdint.h>
#define W70 ((volatile struct Window70Info *)0x9e00)
#define WIN70_MAGIC 0x3037574941535953ull
#define WIN70_W 200u
#define WIN70_H 120u
#define WIN70_PAGES 24u
struct Window70Info {
 uint64_t magic;uint32_t version,open,x,y,width,height,dragging,grab_x,grab_y,buttons,painting,error,pages;
 uint64_t moves,closes,background_updates,storage[WIN70_PAGES];
 uint32_t pointer_x,pointer_y,head,tail,count,lost;
 struct Window70Event {int32_t dx,dy;uint32_t buttons,sequence;} events[12];
};
_Static_assert(sizeof(struct Window70Info)<=512,"window state in reserved metadata page");

#endif
