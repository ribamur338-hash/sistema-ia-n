/* Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
 * Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
 * Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
 * Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE. */
#ifndef SYSAI_CONTROLS93_H
#define SYSAI_CONTROLS93_H
#include <stdint.h>
#define GUI93_MAGIC 0x33495547u
#define GUI93_MAX 2u
/* Published in the application's own RW/NX page, never a kernel pointer. */
#define GUI93_PUBLIC ((volatile struct Controls93 *)0x80001300ull)
enum Role93 {BUTTON93=1,TOGGLE93=2,ENTRY93=3};
enum Flags93 {ENABLED93=1,CONFIRM93=2};
struct Control93 {uint32_t id,role,flags,value;uint16_t x,y,w,h;char label[13];uint8_t reserved[3];};
struct Controls93 {uint32_t magic,version,sequence,count;struct Control93 item[GUI93_MAX];};
_Static_assert(sizeof(struct Controls93)==96,"bounded public control metadata");
#endif
