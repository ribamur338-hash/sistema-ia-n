/* Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
 * Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
 * Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
 * Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE. */
/* MONDAT.BIN: who uses the CPU and the RAM. Called once a second by the kernel's monitor through
 * the extension hook (op 3), in kernel context, with the page it returned last time (0 the first
 * time: it takes one from the page allocator). Reads only: the kernel's own accounting of its
 * processes, the page allocator counters, the shared region and the AI's status page.
 * It is not a console command (no .MOD name), so no typed line can reach it.
 * Besides reading, lama_link.h may start a module chosen in the lamas. */
#include <stdint.h>
#include "uso.h"
#include "../frame/include/monitor.h"
#include "../ext/big.h"
#include "../ia/ia.h"
typedef uint8_t u8;typedef uint32_t u32;typedef uint64_t u64;
/* The start of the kernel's MonitorState (frame/src/monitor_state.h), up to its snapshot. */
struct MonPrefix {u64 start,idle,idle_start,dispatch_start,dispatch_id,process[6],previous,previous_idle,previous_process[6],frequency,next,sequence;struct MonitorStats stats;};
_Static_assert(__builtin_offsetof(struct MonPrefix,process)==40,"same layout as the kernel");
#define MON ((const volatile struct MonPrefix *)*(volatile u64 *)0x95a0)
#define ST ((const volatile struct IaStatus *)IA_STATUS_VA)
struct Priv {u64 magic,tsc,busy[USO_CORES];};
#define PRIV_MAGIC 0x56495250544144ull
static u64 tsc(void){u32 lo,hi;__asm__ volatile("rdtsc":"=a"(lo),"=d"(hi));return (u64)hi<<32|lo;}
static void zero(void *p,u64 n){u8 *d=p;__asm__ volatile("rep stosb":"+D"(d),"+c"(n):"a"(0):"memory");}
static void name(struct UsoRow *r,const volatile char *s,u32 max){u32 i=0;for(;i<max&&i<31&&s[i];i++)r->name[i]=s[i];r->name[i]=0;}
static int same(const volatile char *a,const char *b){while(*b&&*a==*b){a++;b++;}return !*b&&!*a;}
static u32 bp(u64 part,u64 whole){if(!whole)return 0;u64 v=part*10000/whole;return v>10000?10000:(u32)v;}
static u64 ms(u64 ticks,u64 hz){return hz?ticks/hz*1000+(ticks%hz)*1000/hz:0;}
#include "lama_link.h"
#include "../web/limpia.h"
/* WEB.MOD, the browser's own connections (web/web.h): once the browser has been opened, asked once a
 * second to install itself or put back hooks a reset of the card took away. Called with 1, it runs on
 * this stack and only touches the NIC's two pointers and its own pages. */
static void web_keep(void){
 if(!BROW_OWNER||!*BROW_OWNER)return;
 const volatile struct PackHeader *h=(void *)(BIG_KVA+BIG_PACK);if(h->magic!=BIG_MAGIC||h->count>32)return;
 volatile u64 *pd=(void *)*(volatile u64 *)0xd020;if(!pd||!(pd[BIG_MOD_KPDE]&1))return;
 const volatile struct PackEntry *e=(const volatile struct PackEntry *)((u64)h+64);
 for(u32 i=0;i<h->count;i++,e++){const char *n="WEB.MOD";u32 k=0;while(n[k]&&e->name[k]==n[k])k++;if(n[k]||e->name[k])continue;
  if(e->offset>h->bytes||e->bytes>h->bytes-e->offset)return;((u64(*)(u64))(BIG_MOD_KVA+e->offset))(1);return;}
}
__attribute__((used,noinline)) u64 mondat_impl(u64 page){
 if(!page){page=((u64(*)(void))*(volatile u64 *)0x6158)();if(page<0x1000||page>=0x200000){if(page)((int(*)(u64))*(volatile u64 *)0x6160)(page);return 0;}zero((void *)page,4096);}
 lama_watch(page);
 web_hooks_clean();
 web_keep();
 const volatile struct MonPrefix *m=MON;if(!m)return page;const volatile struct MonitorStats *s=&m->stats;
 struct Uso *u=(void *)page;struct Priv *pv=(void *)(page+2048);u64 now=tsc();
 int ai=ST->magic==IA_STATUS_MAGIC;u64 busy[USO_CORES];for(u32 i=0;i<USO_CORES;i++)busy[i]=ai?ST->busy[i]:0;
 u64 dt=pv->magic==PRIV_MAGIC&&now>pv->tsc?now-pv->tsc:0;
 /* ---- CPU ---- */
 u32 cores=ai&&ST->threads>1?ST->threads:1;if(cores>USO_CORES)cores=USO_CORES;
 u32 core0=s->ready&&s->cpu_bp<=10000?s->cpu_bp:0,ai0=dt?bp(busy[0]-pv->busy[0],dt):0;if(ai0>core0)ai0=core0;
 u32 sum=core0;u64 ai_sum=ai0;u->core_bp[0]=core0;u->core_ai_bp[0]=ai0;
 for(u32 i=1;i<USO_CORES;i++){u32 v=i<cores&&dt?bp(busy[i]-pv->busy[i],dt):0;u->core_bp[i]=v;u->core_ai_bp[i]=v;sum+=v;ai_sum+=v;}
 u->cores=cores;u32 c[4];__asm__ volatile("cpuid":"=a"(c[0]),"=b"(c[1]),"=c"(c[2]),"=d"(c[3]):"a"(1),"c"(0));u->cores_present=(c[1]>>16)&255;if(u->cores_present<cores)u->cores_present=cores;
 u->cpu_bp=sum/cores;u->ready=s->ready&&dt;
 /* ---- RAM ---- */
 u64 managed=*(volatile u64 *)0x6118*4096,pmm_free=*(volatile u64 *)0x6120*4096,pmm_used=managed>pmm_free?managed-pmm_free:0;
 volatile u64 *pd=(void *)*(volatile u64 *)0xd020;u64 big=pd&&(pd[BIG_KPDE]&1)?BIG_BYTES:0;
 u64 arena=ai?ST->arena_bytes:0,ai_used=ai?ST->used_bytes+0x200000:0;if(ai_used>arena)ai_used=arena;
 u64 procs=0;for(u32 i=1;i<s->count&&i<7;i++)procs+=s->row[i].bytes;
 u->ram_total=s->total;u->ram_free=pmm_free;u->ram_used=pmm_used+ai_used;u->ram_ai_free=arena-ai_used;
 u64 seen=managed+arena;u->ram_outside=s->total>seen?s->total-seen:0;
 /* ---- Rows ---- */
 u32 n=0;struct UsoRow *r;
 const volatile struct MonitorRow *k=&s->row[0];u64 kticks=k->ticks>busy[0]?k->ticks-busy[0]:0;
 r=&u->row[n++];zero(r,sizeof(*r));name(r,"Nucleo del sistema",31);r->kind=USO_KERNEL;
 {u64 b=pmm_used>big+procs?pmm_used-big-procs:0;r->bytes=b;}
 r->cpu_bp=(k->cpu_bp<=10000&&k->cpu_bp>ai0?k->cpu_bp-ai0:0)/cores;r->cpu_ms=ms(kticks,m->frequency);
 if(ai){r=&u->row[n++];zero(r,sizeof(*r));r->kind=USO_AI;
  if(ST->loaded&&ST->model[0]){const char *p="IA: ";u32 i=0;for(;p[i];i++)r->name[i]=p[i];for(u32 j=0;i<31&&ST->model[j];j++)r->name[i++]=ST->model[j];r->name[i]=0;}else name(r,"IA (sin modelo)",31);
  r->bytes=ai_used;r->reserved=arena;r->cpu_bp=(u32)(ai_sum/cores);u64 t=0;for(u32 i=0;i<USO_CORES;i++)t+=busy[i];r->cpu_ms=ms(t,ST->tsc_hz);}
 if(big){r=&u->row[n++];zero(r,sizeof(*r));name(r,"Modulos y navegador",31);r->kind=USO_MODULES;r->bytes=big;}
 for(u32 i=1;i<s->count&&i<7&&n<USO_ROWS;i++){const volatile struct MonitorRow *q=&s->row[i];r=&u->row[n++];zero(r,sizeof(*r));r->kind=USO_PROCESS;
  if(same(q->name,"Asistente IA"))name(r,"Asistente de reglas",31);else if(same(q->name,"MONITOR.BIN"))name(r,"Monitor de uso",31);else name(r,q->name,24);
  r->bytes=q->bytes;r->cpu_bp=q->cpu_bp<=10000?q->cpu_bp/cores:0;r->cpu_ms=ms(q->ticks,m->frequency);}
 u->rows=n;u->version=USO_VERSION;u->sequence=s->sequence;u->time_us=s->time_us;
 pv->magic=PRIV_MAGIC;pv->tsc=now;for(u32 i=0;i<USO_CORES;i++)pv->busy[i]=busy[i];
 return page;
}
__attribute__((naked,section(".text.entry"))) u64 mondat_entry(u64 page __attribute__((unused))){__asm__("pushfq\ncli\ncld\npushq %rbp\nmovq %rsp,%rbp\nandq $-16,%rsp\ncall mondat_impl\nmovq %rbp,%rsp\npopq %rbp\npopfq\nret\n");}
