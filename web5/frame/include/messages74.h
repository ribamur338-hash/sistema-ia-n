/* Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
 * Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
 * Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
 * Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE. */
#ifndef SYSAI_MESSAGES74_H
#define SYSAI_MESSAGES74_H
#include <stdint.h>
enum MessageType74 {CREATE74=1,DRAW74,MOUSE74,KEY74,CLOSE74};
enum MousePhase74 {DOWN74=1,MOVE74,UP74,CANCEL74};
enum Action74 {FOCUS74=1,BLUR74=2,CAPTURE74=4,RELEASE74=8,INVALIDATE74=16};
struct Message74 {uint32_t type,window;int32_t x,y;uint32_t buttons,key,phase,focused,captured;};
struct Reply74 {uint32_t handled,actions,rgb;};
typedef struct Reply74 (*Client74)(const struct Message74 *message);
#endif
