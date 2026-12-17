/* Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
 * Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
 * Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
 * Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE. */
#ifndef SYSAI_UI81_H
#define SYSAI_UI81_H
#include <stdint.h>
#define UI81_POINTER 0x95f8ull
#define UI81_MAGIC 0x3138495549415953ull
struct Ui81 {
 uint64_t magic;uint32_t home,scale,contrast,focus,length,sequence,pending,steps;
 uint32_t intent,confidence,requests,rejected,completed,provider,connected,listening;
 uint32_t voice_id,browsing,browser_id,serial,rx_len,rx_drop,tx_head,tx_tail;
 uint32_t errors,spoken,voice_inputs,mouse_buttons,generation,caret,hello_tick,response_offset;
 char input[128],response[256],rx[256];uint8_t tx[1024];
};
_Static_assert(sizeof(struct Ui81)<=4096,"one resident presentation page");
#endif
