/* Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
 * Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
 * Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
 * Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE. */
/* Native entropy provider v1 over the CPU RDRAND instruction. Same ABI as the virtio
 * provider: no guest PRNG or mixing, and only instruction-delivered bytes are returned. */
#include "../include/entropy481.h"
#include "net45_stack.h"
typedef uint64_t u64;typedef uint32_t u32;typedef uint8_t u8;
typedef void (*Output)(unsigned);
static volatile struct Entropy481Info *ctx(void){return (void *)SYSAI_ENTROPY481_ADDRESS;}
static void wipe(volatile void *p,u32 n){volatile u8 *b=p;while(n--)*b++=0;}
static int supported(void){u32 a=1,b,c=0,d;__asm__ volatile("cpuid":"+a"(a),"=b"(b),"+c"(c),"=d"(d));return (c>>30)&1;}
static int word(u64 *v){for(u32 i=0;i<64;i++){u64 x;u8 ok;__asm__ volatile("rdrand %0\nsetc %1":"=r"(x),"=qm"(ok)::"cc");if(ok){*v=x;return 1;}__asm__ volatile("pause");}return 0;}
static int fail(u32 e){volatile struct Entropy481Info *c=ctx();c->state=R481_FAILED;c->error=e;c->available=0;c->failures++;return 0;}
static int __attribute__((used,noinline)) r481_init_impl(void){
 volatile struct Entropy481Info *c=ctx();if(c->state==R481_READY)return 1;c->generation++;
 if(!supported()){c->state=R481_ABSENT;c->error=R481_NO_SOURCE;c->available=0;return 0;}
 u64 v;if(!word(&v))return fail(R481_DEVICE);
 c->state=R481_READY;c->error=0;c->source=1;c->available=SYSAI_ENTROPY481_MAX;return 1;
}
static int __attribute__((used,noinline)) r481_poll_impl(void){return 0;}
static int __attribute__((used,noinline)) r481_get_impl(u8 *out,u32 n){
 volatile struct Entropy481Info *c=ctx();u64 p=(u64)out;c->requests++;
 if(c->state!=R481_READY){c->error=R481_AGAIN;return 0;}
 if(!n||n>SYSAI_ENTROPY481_MAX||p<0x1000||p>=0x200000||n>0x200000-p){c->error=R481_ARGUMENT;return 0;}
 u8 tmp[SYSAI_ENTROPY481_MAX];u32 done=0;
 while(done<n){u64 v;if(!word(&v)){wipe(tmp,sizeof(tmp));return fail(R481_DEVICE);}for(u32 i=0;i<8&&done<n;i++){tmp[done++]=(u8)v;v>>=8;}}
 for(u32 i=0;i<n;i++)out[i]=tmp[i];wipe(tmp,sizeof(tmp));c->delivered+=n;c->received+=n;return 1;
}
static int __attribute__((used,noinline)) r481_stop_impl(void){volatile struct Entropy481Info *c=ctx();c->state=R481_STOPPED;c->error=0;c->source=0;c->available=0;c->generation++;return 1;}
#define GATE(name,args) __attribute__((naked)) static int name args {__asm__(N45_GATE(#name "_impl"));}
GATE(r481_init,(void))
GATE(r481_poll,(void))
GATE(r481_get,(u8 *p __attribute__((unused)),u32 n __attribute__((unused))))
GATE(r481_stop,(void))
static const volatile struct Entropy481Info *r481_info(void){return ctx();}
static void prepare(void){volatile struct Entropy481Info *c=ctx();if(c->magic==SYSAI_ENTROPY481_MAGIC)return;wipe(c,sizeof(*c));c->magic=SYSAI_ENTROPY481_MAGIC;c->version=1;c->size=sizeof(*c);c->init_api=(u64)r481_init;c->get_api=(u64)r481_get;c->poll_api=(u64)r481_poll;c->stop_api=(u64)r481_stop;c->info_api=(u64)r481_info;}
static void text(Output o,const char *p){while(*p)o(*p++);}
static void num(Output o,u64 v){char b[24];u32 n=0;do{b[n++]='0'+v%10;v/=10;}while(v);while(n)o(b[--n]);}
static int eq(const char *a,const char *b){while(*a&&*a==*b){a++;b++;}return *a==*b;}
static void show(Output o){volatile struct Entropy481Info *c=ctx();text(o,"RNG RDRAND estado=");num(o,c->state);text(o," error=");num(o,c->error);text(o," entregados=");num(o,c->delivered);text(o," fallos=");num(o,c->failures);o('\n');}
static void console(Output o){const char *p=(void *)0x61080;if(eq(p,"rng init"))r481_init_impl();else if(eq(p,"rng stop"))r481_stop_impl();show(o);}
static u64 __attribute__((used,noinline)) r481_run_impl(Output o,u64 mode){prepare();if(mode==2&&o)console(o);return (u64)ctx();}
__attribute__((naked,section(".text.entry"))) u64 entropy481_run(Output o __attribute__((unused)),u64 mode __attribute__((unused))){__asm__(N45_GATE("r481_run_impl"));}
