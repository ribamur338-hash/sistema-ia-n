/* Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
 * Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
 * Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
 * Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE. */
/* Internal owner-49 TCP access; all entries preserve IF/use the protocol stack. */
#include "net44_internal.h"
#include "net45_stack.h"
#include "../include/tls49.h"
extern int tcp46_claim(u32);extern void tcp46_release(u32);
extern int tcp46_owned_connect(u32,u32,u32);extern int tcp46_owned_send(u32,const u8 *,u32);extern int tcp46_owned_receive(u32,u8 *,u32);extern int tcp46_owned_close(u32);extern int tcp46_owned_abort(u32,u32);
static int __attribute__((used,noinline)) t49_claim_impl(void){return tcp46_claim(49);}
static void __attribute__((used,noinline)) t49_release_impl(void){tcp46_release(49);}
static int __attribute__((used,noinline)) t49_connect_impl(u32 ip,u32 port){return tcp46_owned_connect(49,ip,port);}
static int __attribute__((used,noinline)) t49_send_impl(const u8 *p,u32 n){return tcp46_owned_send(49,p,n);}
static int __attribute__((used,noinline)) t49_receive_impl(u8 *p,u32 n){return tcp46_owned_receive(49,p,n);}
static int __attribute__((used,noinline)) t49_close_impl(void){return tcp46_owned_close(49);}
static int __attribute__((used,noinline)) t49_abort_impl(u32 g){return tcp46_owned_abort(49,g);}
#define TG(name,args) __attribute__((naked)) static int name args {__asm__(N45_GATE(#name "_impl"));}
TG(t49_claim,(void))
__attribute__((naked)) static void t49_release(void){__asm__(N45_GATE("t49_release_impl"));}
TG(t49_connect,(u32 a __attribute__((unused)),u32 b __attribute__((unused))))
TG(t49_send,(const u8 *p __attribute__((unused)),u32 n __attribute__((unused))))
TG(t49_receive,(u8 *p __attribute__((unused)),u32 n __attribute__((unused))))
TG(t49_close,(void))
TG(t49_abort,(u32 g __attribute__((unused))))
void tls49_bridge_init(void){volatile struct Tls49Bridge *b=(void *)TLS49_BRIDGE;b->magic=TLS49_MAGIC;b->version=1;b->size=sizeof(*b);b->claim=(u64)t49_claim;b->release=(u64)t49_release;b->connect=(u64)t49_connect;b->send=(u64)t49_send;b->receive=(u64)t49_receive;b->close=(u64)t49_close;b->abort=(u64)t49_abort;}
