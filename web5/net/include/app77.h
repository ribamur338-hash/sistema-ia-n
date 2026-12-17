/* Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
 * Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
 * Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
 * Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE. */
#ifndef SYSAI_APP77_H
#define SYSAI_APP77_H
#include "app76.h"
#undef APP76_EVENT
#undef APP76_FRAME
#undef APP76_DATA
#define APP77_DATA_BASE 0x80020000ull
#define APP77_STACK_BASE 0x80040000ull
#define APP76_EVENT ((volatile struct Event75 *)(APP77_DATA_BASE+0x100))
#define APP76_FRAME ((volatile struct Frame75 *)(APP77_DATA_BASE+0x200))
#define APP76_DATA ((volatile struct App76Data *)APP77_DATA_BASE)
#endif
