/* Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
 * Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
 * Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
 * Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE. */
#include <stdint.h>
typedef uint8_t u8;typedef uint16_t u16;typedef uint32_t u32;typedef uint64_t u64;typedef void (*Output)(unsigned);
#include "net45_stack.h"
#include "../include/frame68.h"
#include "../include/compositor71.h"
#include "../include/monitor.h"
#include "../include/http47.h"
#include "../include/http58.h"
#define S ((volatile struct Frame68Info *)SYSAI_FRAME68_ADDRESS)
struct PcMonitor {u8 prefix[176];struct MonitorStats stats;struct MonitorView front,scratch;u32 owner,valid;};
_Static_assert(__builtin_offsetof(struct PcMonitor,owner)==3280,"monitor owner ABI");
#define MON ((volatile struct PcMonitor *)*(volatile u64 *)0x95a0)
struct PcBrowser {u64 prefix[3];u32 owner;};
_Static_assert(__builtin_offsetof(struct PcBrowser,owner)==24,"browser ownership ABI");
#define BROW ((volatile struct PcBrowser *)*(volatile u64 *)0x9598)
struct PcLamas {u32 magic,visible,selected,old,phase,animating;u8 gap[104];u32 completed_us;};
_Static_assert(__builtin_offsetof(struct PcLamas,completed_us)==128,"lamas completion ABI");
#define LM ((volatile struct PcLamas *)(*(volatile u64 *)0x95f8+3840))
static u32 lamas_active(void){u64 u=*(volatile u64 *)0x95f8;return u&&LM->magic==0x31414d4c&&LM->visible;}
static u16 word(u64 p){return *(volatile u16 *)p;}
__attribute__((minsize,noinline)) static void zero(void *p,u32 n){volatile u8 *b=p;while(n--)*b++=0;}
static u64 allocate(void){u64 p=((u64(*)(void))*(volatile u64 *)0x6158)();if(p>=0x200000){((int(*)(u64))*(volatile u64 *)0x6160)(p);return 0;}return p;}
static void pin71(u64 p){*(volatile u8 *)(0x10000+(p>>12))=3;*(volatile u64 *)(0x4000+(p>>12)*8)|=0x8000000000000000ull;__asm__ volatile("invlpg (%0)"::"r"(p):"memory");}
static void text(Output o,const char *p){while(*p)o(*p++);}
static void number(Output o,u64 v){char b[24];u32 n=0;do{b[n++]=(char)('0'+v%10);v/=10;}while(v);while(n)o(b[--n]);}
static u32 len81(const char *s,u32 cap){u32 n=0;while(n<cap&&s[n])n++;return n;}
static void copy81(char *d,const char *s,u32 cap){u32 n=0;while(n+1<cap&&s[n]){d[n]=s[n];n++;}d[n]=0;}
static int equal85(const char *a,const char *b){while(*a&&*a==*b){a++;b++;}return *a==*b;}
static u32 number93(const char **p,u32 *n){u32 v=0,k=0;while(**p>='0'&&**p<='9'){u32 d=(u32)(*(*p)++-'0');if(v>(0xffffffffu-d)/10)return 0;v=v*10+d;k++;}*n=v;return !!k;}
static u64 lama_tsc(void){u32 a,d;__asm__ volatile("lfence;rdtsc":"=a"(a),"=d"(d)::"memory");return ((u64)d<<32)|a;}
#include "pc_link.h"
__attribute__((used,noinline)) static u64 pc_module_impl(u64 op){if(!op){*(volatile u64 *)0x9588=0;*(volatile u64 *)0x9580=(u64)pc_entry;return 1;}if(op==1)pc_service();return 1;}
__attribute__((naked,section(".text.entry"))) u64 pc_module(u64 op __attribute__((unused))){__asm__(N45_GATE("pc_module_impl"));}
