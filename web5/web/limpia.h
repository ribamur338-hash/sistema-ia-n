/* Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
 * Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
 * Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
 * Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE. */
/* Hooks of WEB.MOD left behind (2026-11-13: the HP fell with a page fault in WEB.MOD when "servicio" used the card
 * after a restart that kept the RAM). WEB.MOD puts its own functions in the card's poll pointer and receive
 * observer while the browser is open, and keeps the kernel's originals in the observer's spare words
 * (padding[0]: observer, padding[1]: poll). A restart keeps those pointers but not WEB.MOD's state, so the next
 * poll jumps into a dead module. If the hooks point into the module area and WEB.MOD has no live state, the
 * kernel's own functions go back. Used by MONDAT.BIN (every second) and SERVICIO.MOD (before using the card). */
#ifndef SYSAI_WEB_LIMPIA_H
#define SYSAI_WEB_LIMPIA_H
#include "../net/include/e1000_43.h"
#include "../net/include/e1000_rx44.h"
#define WEB_HOOK_SLOT 0x600efff0ull
#define WEB_HOOK_KMAGIC 0x314b424557ull
#define WEB_HOOK_LOW 0x60000000ull
static int web_hooks_clean(void){
 volatile struct Info *n=(volatile struct Info *)(uint64_t)SYSAI_E1000_ADDRESS;volatile struct SysaiRx44 *x=(volatile struct SysaiRx44 *)(uint64_t)SYSAI_RX44_ADDRESS;
 if(n->magic!=SYSAI_E1000_MAGIC||x->magic!=SYSAI_RX44_MAGIC)return 0;
 if(n->poll_api<WEB_HOOK_LOW&&x->callback<WEB_HOOK_LOW)return 0;
 uint64_t k=*(volatile uint64_t *)WEB_HOOK_SLOT;if(k>=0x1000&&k<0x200000&&*(volatile uint64_t *)k==WEB_HOOK_KMAGIC)return 0;
 uint64_t cb=x->padding[0],poll=x->padding[1];int done=0;
 if(n->poll_api>=WEB_HOOK_LOW&&poll&&poll<WEB_HOOK_LOW){n->poll_api=poll;done=1;}
 if(x->callback>=WEB_HOOK_LOW&&cb<WEB_HOOK_LOW){x->callback=cb;done=1;}
 return done;
}
#endif
