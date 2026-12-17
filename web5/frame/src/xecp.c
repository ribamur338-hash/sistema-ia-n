/* Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
 * Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
 * Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
 * Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE. */
/* Native, freestanding SysV x86-64. No runtime, heap, MMIO writes or DMA.
 * BAR sizing changes only the xHCI PCI memory-decode bit and BAR0/1,
 * restoring each exact value; COMMAND is written as a WORD (no W1C status).
 */
typedef unsigned char u8;
typedef unsigned short u16;
typedef unsigned int u32;
typedef unsigned long long u64;
typedef void (*Output)(unsigned);
struct Native { u32 status,bdf; u64 base; u32 caps[8],reads,command,ports;
 u8 rest[68]; }; /* 128 bytes, unchanged ABI 0.33 */
struct Node { u32 offset,header,next; };
struct Protocol { u32 offset,revision,name,ports,slot,psic,first,last; };
struct Ext { u32 status,nodes,protocols,error,reads,pci_writes; u64 size;
 struct Node node[64]; struct Protocol proto[32]; };
_Static_assert(sizeof(struct Native)==128,"native ABI");
_Static_assert(sizeof(struct Ext)<=2048,"extended ABI");
struct Context { struct Native *native; struct Ext *ext; volatile u64 *pte;
#ifdef XEC_TEST
 const u32 *fixture;u32 op_unstable,op_step;
#endif
};
static inline u32 in32(u16 p){u32 v;__asm__ volatile("inl %1,%0":"=a"(v):"d"(p));return v;}
static inline void out32(u16 p,u32 v){__asm__ volatile("outl %0,%1"::"a"(v),"d"(p):"memory");}
static inline void out16(u16 p,u16 v){__asm__ volatile("outw %0,%1"::"a"(v),"d"(p):"memory");}
static void select(struct Native *n,u32 off){out32(0xcf8,0x80000000u|(n->bdf<<8)|off);}
static u32 config(struct Native *n,u32 off){select(n,off);return in32(0xcfc);}
static void writecfg(struct Context *c,u32 off,u32 v,int word){
 select(c->native,off);if(word)out16(0xcfc,(u16)v);else out32(0xcfc,v);c->ext->pci_writes++;
}
static u64 aperture(struct Context *c){
 struct Native *n=c->native;u32 selector=in32(0xcf8),cmd=config(n,4)&0xffff;
 u32 lo=config(n,16),hi=0;int wide=(lo&6)==4;
 if(!(cmd&2)||(lo&1)||((lo&6)!=0&&!wide)){out32(0xcf8,selector);return 0;}
 if(wide)hi=config(n,20);
 writecfg(c,4,cmd&~2u,1); /* do not change BusMasterEnable */
 writecfg(c,16,~0u,0);if(wide)writecfg(c,20,~0u,0);
 u64 mask=(u64)(config(n,16)&~15u);
 mask|=(u64)(wide?config(n,20):~0u)<<32;
 if(wide)writecfg(c,20,hi,0);writecfg(c,16,lo,0);writecfg(c,4,cmd,1);
 out32(0xcf8,selector);
 u64 size=~mask+1;
 if(!size||(size&(size-1))||size<32||(n->base&(size-1)))return 0;
 if(n->base+size<n->base)return 0;
 u32 a=0x80000008u,b,cc,d;
 __asm__ volatile("cpuid":"+a"(a),"=b"(b),"=c"(cc),"=d"(d));
 u32 width=a&255;
 if(width<32||width>52||((n->base+size-1)>>width))return 0;
 return size;
}
static void invalidate(void){__asm__ volatile("invlpg (%0)"::"r"(0x401fe000ull):"memory");}
static void clear(volatile u8 *p,u32 size){while(size--)*p++=0;}
static int fail(struct Context *c,u32 status,u32 off){c->ext->status=status;c->ext->error=off;return 0;}
static int range(struct Context *c,u32 off,u32 len){
 /* 1 MiB is an additional traversal policy bound, never a claimed BAR size. */
 if((off&3)||off<32||len>c->ext->size||off>c->ext->size-len||off>0x100000u-len)
  return fail(c,3,off);
 return 1;
}
static u32 mmio32(struct Context *c,u32 off){
#ifdef XEC_TEST
 if(c->fixture)return c->fixture[off/4];
#endif
 u64 pa=c->native->base+off;
 *c->pte=(pa&~4095ull)|0x8000000000000019ull;invalidate();
 return *(volatile u32 *)(0x401fe000ull+(pa&4095));
}
static u32 read32(struct Context *c,u32 off){c->ext->reads++;return mmio32(c,off);}
static void parse(struct Context *c,u32 offset){
 struct Ext *e=c->ext;u8 used[256];clear(used,sizeof used);
 if(!offset){e->status=2;return;}
 while(offset){
  if(e->nodes==64){fail(c,5,offset);return;}
  for(u32 i=0;i<e->nodes;i++)if(e->node[i].offset==offset){fail(c,4,offset);return;}
  if(!range(c,offset,4))return;
  u32 h=read32(c,offset),id=h&255,delta=((h>>8)&255)*4,next=0,length=4;
  if(!id||h==~0u){fail(c,6,offset);return;}
  if(delta){
   next=offset+delta;
   if(next<=offset){fail(c,4,offset);return;}
   if(!range(c,next,4))return;
  }
  e->node[e->nodes++]=(struct Node){offset,h,next};
  if(id==1)length=8; /* USB Legacy Support: do not claim OS ownership. */
  if(id==2){
   if(!range(c,offset,16))return;
   u32 name=read32(c,offset+4),ports=read32(c,offset+8),slot=read32(c,offset+12);
   u32 psic=ports>>28,first=ports&255,count=(ports>>8)&255,last=first+count-1;
   length=16+psic*4;
   if(!range(c,offset,length))return;
   if(next&&next<offset+length){fail(c,4,next);return;}
   u32 major=h>>24,minor=(h>>16)&255;
   if(name!=0x20425355||!major||major==255||(minor&15)>9||(minor>>4)>9){fail(c,7,offset);return;}
   if(!first||!count||last>c->native->ports){fail(c,8,offset);return;}
   for(u32 port=first;port<=last;port++)if(used[port]){fail(c,8,offset);return;}
   for(u32 i=0;i<psic;i++){
    u32 psi=read32(c,offset+16+i*4);
    if(!(psi&15)||!(psi>>16)||((psi>>6)&3)==3){fail(c,7,offset+16+i*4);return;}
   }
   if(e->protocols==32){fail(c,11,offset);return;}
   for(u32 port=first;port<=last;port++)used[port]=1;
   e->proto[e->protocols++]=(struct Protocol){offset,h,name,ports,slot,psic,first,last};
  }
  if(!range(c,offset,length))return;
  if(next&&next<offset+length){fail(c,4,next);return;}
  offset=next;
 }
 e->status=1;
}
static void str(Output out,const char *s){while(*s)out((u8)*s++);}
static void hex(Output out,u32 v,u32 n){while(n){u32 x=(v>>((--n)*4))&15;out(x<10?'0'+x:'A'+x-10);}}
static void report(Output out,struct Ext *e){
 str(out,"  xECP status=");hex(out,e->status,2);str(out," nodes=");hex(out,e->nodes,2);
 str(out," protocols=");hex(out,e->protocols,2);str(out," BARsize=");hex(out,(u32)(e->size>>32),8);hex(out,(u32)e->size,8);
 str(out," error=");hex(out,e->error,8);out('\n');
 for(u32 i=0;i<e->nodes;i++){
  str(out,"    cap @");hex(out,e->node[i].offset,8);str(out," ID=");hex(out,e->node[i].header&255,2);
  str(out," next=");hex(out,e->node[i].next,8);out('\n');
 }
 for(u32 i=0;i<e->protocols;i++){
  struct Protocol *p=&e->proto[i];str(out,"    USB ");hex(out,p->revision>>24,2);out('.');hex(out,(p->revision>>16)&255,2);
  str(out," ports=");hex(out,p->first,2);out('-');hex(out,p->last,2);str(out," PSIC=");hex(out,p->psic,2);out('\n');
 }
 if(e->status>2)str(out,"    cadena rechazada; datos anteriores son parciales\n");
}
#include "xhci_oper.h"
#include "xhci_dma.h"
#include "dcbaa.h"
#ifdef XEC_TEST
#include "xecp_fixtures.h"
#include "oper_fixtures.h"
#include "dma_tests.h"
#include "dma_many_tests.h"
#include "dcbaa_tests.h"
#endif
__attribute__((section(".text.entry"),visibility("hidden")))
void xecp_run(Output out,u32 test){
 dcbaa_init();
 if(test==210){dcbaa_command(out,(const char *)0x61080);return;}
 if(test==200){dma_command(out,(const char *)0x61080);return;}
 dma_init();
#ifdef XEC_TEST
 if(test==201){dma_tests(out);return;}
 if(test==202){dma_many_tests(out);return;}
 if(test==203){dcbaa_tests(out);return;}
#endif
 volatile u8 *storage=(volatile u8 *)0x80000;clear(storage,32768);clear((volatile u8 *)0x8a000,2048);
#ifdef XEC_TEST
 if(test){if(test>=101)oper_fixture_run(out,test);else fixture_run(out,test);return;}
#else
 (void)test;
#endif
 struct Native *n=(struct Native *)0x5a040;u32 count=*(volatile u32 *)0x5a010;if(count>16)count=16;
 for(u32 i=0;i<count;i++,n++){
  if(n->status!=1)continue;
  struct Ext *e=(struct Ext *)(0x80000ull+i*2048);
  struct Context c={.native=n,.ext=e,.pte=0};
  str(out,"xECP PCI=");hex(out,n->bdf,4);out('\n');
  e->size=aperture(&c);
  if(!e->size){fail(&c,9,0);report(out,e);continue;}
  if(*(volatile u32 *)0xd00c!=1){fail(&c,10,0);report(out,e);continue;}
  u64 pt=*(volatile u64 *)0xd028;
  if(!pt||pt>=0x200000||(pt&4095)){fail(&c,10,0);report(out,e);continue;}
  c.pte=(volatile u64 *)(pt+4080);
  if(c.pte[0]||c.pte[1]){fail(&c,10,0);report(out,e);continue;}
  parse(&c,(n->caps[4]>>16)*4);
  struct Oper *o=(struct Oper *)(0x8a000ull+i*128);oper_read(&c,o);
  *c.pte=0;invalidate();report(out,e);oper_report(out,o);
 }
 dma_stats(out);
}

