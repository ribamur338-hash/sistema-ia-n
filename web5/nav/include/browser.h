/* Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
 * Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
 * Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
 * Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE. */
#ifndef BROWSER_H
#define BROWSER_H
#include <stdint.h>
#define BROWSER_VERSION 1
#define B_HOME 1u
#define B_BAR 2u
#define B_EDIT 4u
#define B_BUSY 8u
#define B_FAVORITES 16u
#define B_SHORTCUT 32u
struct BrowserRequest {uint32_t version,operation,token,reserved;char url[192],cookie[128];};
struct BrowserResponse {uint32_t version,token,state,error,status,flags,header_bytes,body_bytes,width,height;char headers[1024],body[2048];uint64_t time_ms;};
struct BrowserView {uint32_t version,sequence,flags,active,tabs,blocked,links,selected;char url[192],title[4][24],status[128],line[28][96];uint8_t style[28];uint32_t row_link[28];};
_Static_assert(sizeof(struct BrowserRequest)==336,"request copy ABI");
_Static_assert(sizeof(struct BrowserResponse)==3120,"response copy ABI");
_Static_assert(sizeof(struct BrowserView)<4096,"bounded text scene");
#endif
