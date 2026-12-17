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
/* The AI panel of Inicio. Its header sits in the gap after Ui81: from byte 2048 this page belongs to
 * Ui82, Ui83, Ui85, Ui86, Ui100 and Lamas. The pointers are frame functions and tables, called
 * directly, never through the protocol gate: IA.MOD runs on its own stack while the frame service
 * waits on the small protocol stack. draw repaints panel and status; poll reads the USB keyboard.
 * glyph(x,y,c,font,rgb), restore(x,y,w,h), alpha(x,y,rgb,alpha); fonts: Glyph82[5][256]; sizes: u16[5].
 * The answer itself (UTF-8, ends in 0) is only for IA.MOD and INICIO.BIN: it lives in the AI status
 * page of the shared region, BIG+0xEF000+0x400, which every boot reloads from disk. */
#define UI81_AI 1904u
#define UI81_AI_MAGIC 0x3149414941534953ull /* "SISAIAI1" */
#define UI81_AI_TEXT 0x600ef400ull
#define UI81_AI_TEXT_BYTES 2048u
struct Ui81Ai {uint64_t magic,draw,poll,glyph,restore,alpha,fonts,sizes;uint32_t width,height,active,len,busy,pad;};
_Static_assert(sizeof(struct Ui81)<=UI81_AI&&UI81_AI+sizeof(struct Ui81Ai)<=2048,"the header fits between Ui81 and Ui82");
#endif
