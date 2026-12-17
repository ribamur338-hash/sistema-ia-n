/* Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
 * Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
 * Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
 * Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE. */
/* Kernel hook for loadable modules. It lives in the slot the built-in browser package used,
 * so the kernel does not grow. op 0: map the region, verify the pack, copy NAV.BIN to the FAT
 * buffer. op 1: map the region into the browser process. */
#include <stdint.h>
#include "big.h"
typedef uint8_t u8;typedef uint32_t u32;typedef uint64_t u64;
#define NX (1ull<<63)
#define ADDR 0x000ffffffffff000ull
/* Fixed addresses in the linked kernel: roots_apply and the wolfSSL routines it calls. */
#define ROOTS_EMBEDDED 0x226e30ull
#define WOLF_ALLOC_DER 0x245044ull
#define WOLF_ADD_CA 0x22a59cull
#define ROOT52_INFO 0x88c00ull
#define ROOT52_COUNT 24u
static void invalidate(u64 a){__asm__ volatile("invlpg (%0)"::"r"(a):"memory");}
static int kernel_map(void){
 volatile u64 *pd=(void *)*(volatile u64 *)0xd020;if(!pd||(u64)pd>=0x200000)return 0;
 if((pd[BIG_KPDE]&ADDR)==BIG_PA&&(pd[BIG_KPDE]&0x80))return 1;
 /* Never take a slot another driver owns: the browser stays closed instead. */
 for(u32 i=0;i<BIG_PDES;i++)if(pd[BIG_KPDE+i])return 0;
 u64 pages=BIG_BYTES>>12;u64 first=BIG_PA>>12;
 for(u64 i=0;i<pages;i++)if(*(volatile u8 *)(0x10000+first+i)!=1)return 0;
 u64 (*reserve)(u64)=(void *)*(volatile u64 *)0x6168;
 for(u64 i=0;i<pages;i++){if(!reserve(BIG_PA+i*4096))return 0;*(volatile u8 *)(0x10000+first+i)=3;}
 for(u32 i=0;i<BIG_PDES;i++){u64 off=(u64)i<<21;pd[BIG_KPDE+i]=(BIG_PA+off)|0x83|NX;invalidate(BIG_KVA+off);}
 const volatile u8 *f=(void *)0xb000;volatile u8 *t=(void *)(BIG_KVA+BIG_FONT);for(u32 i=0;i<4096;i++)t[i]=f[i];
 return 1;
}
static u32 nav_load(void){
 volatile u8 *out=(void *)0x70000;out[0]=0;
 if(!kernel_map())return 0;
 const volatile struct PackHeader *h=(void *)(BIG_KVA+BIG_PACK);
 if(h->magic!=BIG_MAGIC||h->bytes<64||h->bytes>0x100000||h->count>32)return 0;
 const volatile u8 *p=(void *)h;u32 v=2166136261u;for(u32 i=64;i<h->bytes;i++){v^=p[i];v*=16777619u;}
 if(v!=h->fnv)return 0;
 const volatile struct PackEntry *e=(void *)(p+64);
 for(u32 i=0;i<h->count;i++,e++){
  const char *n="NAV.BIN";u32 k=0;while(n[k]&&e->name[k]==n[k])k++;if(n[k]||e->name[k])continue;
  if(e->bytes>65536||e->offset>h->bytes||e->bytes>h->bytes-e->offset)return 0;
  for(u32 j=0;j<e->bytes;j++)out[j]=p[e->offset+j];
  *(volatile u64 *)0x68060=e->bytes;return e->bytes;
 }
 return 0;
}
static u64 pack_call(const char *name,u64 arg);
static u32 user_map(u64 id){
 if(!kernel_map())return 0;
 volatile u64 *pml4=(void *)(*(volatile u64 *)(0xe400+(id+2)*64)&ADDR);if(!pml4||!(pml4[0]&1))return 0;
 volatile u64 *pdpt=(void *)(pml4[0]&ADDR);if(!(pdpt[2]&1))return 0;
 volatile u64 *pd=(void *)(pdpt[2]&ADDR);
 for(u32 i=BIG_KERNEL_ONLY_PDES;i<BIG_PDES;i++){u64 off=(u64)i<<21;if(pd[BIG_UPDE+i]&&(pd[BIG_UPDE+i]&ADDR)!=BIG_PA+off)return 0;pd[BIG_UPDE+i]=(BIG_PA+off)|0x87|NX;invalidate(BIG_UVA+off);}
 /* The browser's JavaScript engine (user's exception, 2026-11-11): the JSCARGA.BIN module reads it from the
  * system area of the disk and makes its 2 MiB read-and-execute for this process. Without the module, or
  * if it fails, the browser opens as before, without JavaScript. */
 pack_call("JSCARGA.BIN",(u64)pd);
 return 1;
}
/* Console words the kernel does not know go to the modules. */
__attribute__((used)) u64 ext_cmd(const char *line){
 /* First word WORD runs the pack entry WORD.MOD: new commands need no kernel change. */
 char want[12];u32 k=0;while(k<8&&line[k]>='a'&&line[k]<='z'){want[k]=line[k]-32;k++;}if(!k||(line[k]&&line[k]!=' '))return 0;
 want[k]='.';want[k+1]='M';want[k+2]='O';want[k+3]='D';
 if(!kernel_map())return 0;
 const volatile struct PackHeader *h=(void *)(BIG_KVA+BIG_PACK);if(h->magic!=BIG_MAGIC||h->bytes<64||h->bytes>0x100000||h->count>32)return 0;
 const volatile u8 *p=(void *)h;u32 v=2166136261u;for(u32 i=64;i<h->bytes;i++){v^=p[i];v*=16777619u;}if(v!=h->fnv)return 0;
 const volatile struct PackEntry *e=(void *)(p+64);
 for(u32 i=0;i<h->count;i++,e++){
  u32 c=0;while(c<k+4&&e->name[c]==want[c])c++;if(c<k+4||(c<12&&e->name[c]))continue;
  volatile u64 *pd=(void *)*(volatile u64 *)0xd020;
  /* Read and execute only, at its own address; the writable alias stays supervisor. */
  if(!pd[BIG_MOD_KPDE]){pd[BIG_MOD_KPDE]=BIG_PA|0x81;invalidate(BIG_MOD_KVA);}else if((pd[BIG_MOD_KPDE]&ADDR)!=BIG_PA)return 0;
  ((u64(*)(const char *))(BIG_MOD_KVA+e->offset))(line);return 1;
 }
 return 0;
}
/* Replaces the counter in the kernel's unknown-command branch; a handled line skips its message. */
__attribute__((naked,used)) void ext_unknown(void){__asm__("incl 0x61054\npush %rax\npush %rcx\npush %rdx\npush %rsi\npush %rdi\npush %r8\npush %r9\npush %r10\npush %r11\nmovl $0x61080,%edi\ncld\ncall ext_cmd\ntest %rax,%rax\npop %r11\npop %r10\npop %r9\npop %r8\npop %rdi\npop %rsi\npop %rdx\npop %rcx\npop %rax\njz 1f\naddq $12,(%rsp)\n1: ret\n");}
/* Replaces the jump in trust52_apply: the embedded roots first, then the ROOTS.BIN module.
 * A pack problem leaves only the embedded roots, as in earlier images. */
__attribute__((used)) int ext_roots(void *ctx){
 if(!((int(*)(void *))ROOTS_EMBEDDED)(ctx))return 0;
 if(!kernel_map())return 1;
 const volatile struct PackHeader *h=(void *)(BIG_KVA+BIG_PACK);if(h->magic!=BIG_MAGIC||h->count>32)return 1;
 const u8 *p=(const u8 *)h;const volatile struct PackEntry *e=(void *)(p+64);volatile u32 *count=(void *)(ROOT52_INFO+ROOT52_COUNT);
 for(u32 i=0;i<h->count;i++,e++){
  const char *n="ROOTS.BIN";u32 k=0;while(n[k]&&e->name[k]==n[k])k++;if(n[k]||e->name[k])continue;
  const u8 *r=p+e->offset,*end=r+e->bytes;
  while(end-r>2){u32 len=(u32)r[0]|((u32)r[1]<<8);r+=2;if(len>(u64)(end-r))break;void *der=0;
   if(!((int(*)(void **,const void *,u32,int,void *))WOLF_ALLOC_DER)(&der,r,len,6,0)&&((int(*)(void *,void **,int,int))WOLF_ADD_CA)(*(void **)((char *)ctx+0x48),&der,1,0)==1)(*count)++;
   r+=len;}
  break;}
 return 1;
}
/* Pack entry by exact name (verified pack), mapped read/execute at its own address. */
static const volatile struct PackEntry *pack_find(const char *n){
 if(!kernel_map())return 0;
 const volatile struct PackHeader *h=(void *)(BIG_KVA+BIG_PACK);if(h->magic!=BIG_MAGIC||h->bytes<64||h->bytes>0x100000||h->count>32)return 0;
 const volatile u8 *p=(void *)h;u32 v=2166136261u;for(u32 i=64;i<h->bytes;i++){v^=p[i];v*=16777619u;}if(v!=h->fnv)return 0;
 const volatile struct PackEntry *e=(void *)(p+64);
 for(u32 i=0;i<h->count;i++,e++){u32 k=0;while(n[k]&&e->name[k]==n[k])k++;if(n[k]||(k<12&&e->name[k]))continue;
  if(e->offset>h->bytes||e->bytes>h->bytes-e->offset)return 0;
  volatile u64 *pd=(void *)*(volatile u64 *)0xd020;if(!pd[BIG_MOD_KPDE]){pd[BIG_MOD_KPDE]=BIG_PA|0x81;invalidate(BIG_MOD_KVA);}else if((pd[BIG_MOD_KPDE]&ADDR)!=BIG_PA)return 0;
  return e;}
 return 0;
}
/* op 2: the monitor window's program comes from the pack, as the browser's does. */
static u32 monitor_load(void){
 volatile u8 *out=(void *)0x70000;out[0]=0;*(volatile u64 *)0x68060=0;
 const volatile struct PackEntry *e=pack_find("MONITOR.APP");if(!e||e->bytes>65536)return 0;
 const volatile u8 *p=(const volatile u8 *)(BIG_KVA+BIG_PACK+e->offset);for(u32 j=0;j<e->bytes;j++)out[j]=p[j];
 *(volatile u64 *)0x68060=e->bytes;return e->bytes;
}
/* Runs a pack entry with one argument; 0 when the pack does not have it. */
static u64 pack_call(const char *name,u64 arg){
 const volatile struct PackEntry *e=pack_find(name);if(!e)return 0;
 ((u64(*)(u64))(BIG_MOD_KVA+e->offset))(arg);return 1;
}
/* The first second after boot the AI loads on its own: once, marked in the AI status page
 * (BIG+0xEF000, reloaded from disk at every boot, so a restart loads it again). */
#define AUTO_MARK ((volatile u32 *)(BIG_KVA+0xEF000ull+0xF00))
#define AUTO_DONE 0x4f545541u /* "AUTO" */
/* op 3: once a second the monitor asks MONDAT.BIN to fill its page; it returns that page. */
static u64 monitor_data(u64 page){
 const volatile struct PackEntry *e=pack_find("MONDAT.BIN");
 if(e)page=((u64(*)(u64))(BIG_MOD_KVA+e->offset))(page);
#ifdef SYSAI_INICIO_IA
 if(*AUTO_MARK!=AUTO_DONE){*AUTO_MARK=AUTO_DONE;pack_call("IA.MOD",(u64)"ia auto");}
#endif
 return page;
}
/* op 5: a request typed in Inicio goes to the AI; op 7: INICIO.BIN draws the conversation panel. */
__attribute__((used,noinline)) static u64 ext_impl(u64 op,u64 arg){
#ifdef SYSAI_INICIO_IA
 if(op==7)return pack_call("INICIO.BIN",0);
 if(op==5)return pack_call("IA.MOD",(u64)"ia inicio");
#endif
 return op==3?monitor_data(arg):op==2?monitor_load():op?user_map(arg):nav_load();
}
/* Entry keeps every register but RAX: the first caller is hand-written kernel code. */
__attribute__((naked,section(".text.entry"))) u64 ext_entry(u64 op __attribute__((unused)),u64 arg __attribute__((unused))){__asm__("push %rcx\npush %rdx\npush %rsi\npush %rdi\npush %r8\npush %r9\npush %r10\npush %r11\ncall ext_impl\npop %r11\npop %r10\npop %r9\npop %r8\npop %rdi\npop %rsi\npop %rdx\npop %rcx\nret\n");}
