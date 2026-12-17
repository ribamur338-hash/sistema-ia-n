/* Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
 * Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
 * Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
 * Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE. */
#include "../include/browser.h"
#include "../../ext/big.h"
struct BrowserState {u64 call,front,scratch;u32 owner,valid,pending,operation,token,active,dirty,error;struct BrowserRequest request;struct BrowserResponse response;u64 generation,last_tick,fetches,denied,publishes;u32 url_first,url_last,big;};
_Static_assert(sizeof(struct BrowserState)<=4096,"bounded broker page");
_Static_assert(sizeof(struct BrowserState)<=3584,"TLS identity bounce occupies final 512 bytes");
#define BROW ((volatile struct BrowserState *)*(volatile u64 *)0x9598)
static int browser_window(u32 id){return BROW&&BROW->owner==id+1;}
static void browser_init(void);
static int browser_prepare(u32 id);
static void browser_service(void);
static void browser_drop(u32 id);
static u32 browser_pixel(u32 x,u32 y);
static void browser_damage(void);
static u32 browser_key(u32 key);
