/* Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
 * Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
 * Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
 * Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE. */
#ifndef SYSAI_COMPOSITOR71_H
#define SYSAI_COMPOSITOR71_H
#include <stdint.h>
#define W71 ((volatile struct Compositor71 *)0x9e00)
#define MAGIC71 0x3137434941535953ull
#define BASE71 0x54000000ull
#define WINDOWS95 4u
#define WIDTH71 200u
#define HEIGHT71 120u
#define COMPOSITOR_VERSION72 4u
struct Window71 {uint32_t open,x,y;};
struct Event71 {int32_t dx,dy;uint32_t buttons,sequence;};
struct Compositor71 {
 uint64_t magic;uint32_t version,active,pages,pt_count,error,top,drag,grab_x,grab_y,buttons,pointer_x,pointer_y,head,tail,count,lost;
 uint64_t pt[2];struct Window71 window[WINDOWS95];uint64_t moves,closes,updates;
 struct Event71 events[12];
 uint32_t capture74,focus74,binding74[WINDOWS95],messages74[5],dispatching74;uint32_t z95[WINDOWS95],clock95;
};
_Static_assert(sizeof(struct Compositor71)<=512,"host state before two client contexts");
#endif
