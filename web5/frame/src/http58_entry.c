/* Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
 * Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
 * Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
 * Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE. */
/* Loaded module: HTTP client, strict decoder and streaming disk sink. */
#include "http47_internal.h"
#include "../include/http58.h"
void clear44(volatile void *p,u32 n){volatile u8 *b=p;while(n--)*b++=0;}
void copy44(volatile void *d,const volatile void *s,u32 n){volatile u8 *a=d;const volatile u8 *b=s;while(n--)*a++=*b++;}
int equal44(const volatile u8 *a,const volatile u8 *b,u32 n){while(n--)if(*a++!=*b++)return 0;return 1;}
u64 clock44(void){return *(volatile u64 *)0x8f020;}
int ip44_unicast(u32 ip){u32 a=ip>>24;return a&&a!=127&&a<224;}
const volatile struct Tcp46Info *http47_tcp(void){return (void *)SYSAI_TCP46_ADDRESS;}
int http47_claim(void){return ((int(*)(u32))http58()->tcp[0])(47);}
void http47_release(void){((void(*)(u32))http58()->tcp[1])(47);}
int http47_connect(u32 ip,u32 port){return ((int(*)(u32,u32,u32))http58()->tcp[2])(47,ip,port);}
int http47_send(const u8 *p,u32 n){return ((int(*)(u32,const u8 *,u32))http58()->tcp[3])(47,p,n);}
int http47_receive(u8 *p,u32 n){return ((int(*)(u32,u8 *,u32))http58()->tcp[4])(47,p,n);}
int http47_close(void){return ((int(*)(u32))http58()->tcp[5])(47);}
void http47_abort(u32 generation){((int(*)(u32,u32))http58()->tcp[6])(47,generation);}
__attribute__((section(".text.entry"))) u64 http58_run(Output out,u64 op,const char *line){
 const volatile struct Http58Control *s=http58();
 if(s->magic!=HTTP58_MAGIC||s->version!=1||s->size!=sizeof(*s)||s->state!=2||!s->busy)return 0;
 for(u32 i=0;i<7;i++)if(!s->tcp[i])return 0;
 if(op==0)http47_init();else if(op==1)http47_tick();else if(op==4&&out)download64_identify(out);else if(op==3&&out)download63_recover(out);else if(op==2&&out&&line)http47_console(out,line);else return 0;
 return 1;
}

int kernel_buffer_page(u64 page,int writable){u64 expected=page;if(page>=0x10000&&page<0x9f000)expected=(u64)*(volatile u32 *)0x6288+page-0x10000;u64 e=*(volatile u64 *)(0x4000+(page>>12)*8);return (e&1)&&!(e&4)&&(!writable||(e&2))&&(e&0x000ffffffffff000ull)==expected;}
