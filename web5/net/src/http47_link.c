/* Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
 * Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
 * Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
 * Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE. */
/* The only HTTP unit coupled to the native TCP context/ownership adapter. */
#include "http47_internal.h"
#define HTTP_OWNER 47u
const volatile struct Tcp46Info *http47_tcp(void){return (void *)SYSAI_TCP46_ADDRESS;}
int http47_claim(void){return tcp46_claim(HTTP_OWNER);}
void http47_release(void){tcp46_release(HTTP_OWNER);}
int http47_connect(u32 ip,u32 port){return tcp46_owned_connect(HTTP_OWNER,ip,port);}
int http47_send(const u8 *p,u32 n){return tcp46_owned_send(HTTP_OWNER,p,n);}
int http47_receive(u8 *p,u32 n){return tcp46_owned_receive(HTTP_OWNER,p,n);}
int http47_close(void){return tcp46_owned_close(HTTP_OWNER);}
void http47_abort(u32 generation){tcp46_owned_abort(HTTP_OWNER,generation);}
