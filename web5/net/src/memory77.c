/* Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
 * Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
 * Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
 * Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE. */
#include "../include/memory77.h"
#include "../include/heap78.h"
#include "../include/shared79.h"
#include "../include/events80.h"
typedef uint64_t u64;typedef uint32_t u32;
#define NX (1ull<<63)
#define ADDR 0x000ffffffffff000ull
static void clear(void *p,u64 n){volatile uint8_t *b=p;while(n--)*b++=0;}
static volatile struct Memory77 *desc(u64 id){return (volatile struct Memory77 *)(MEMORY77_BASE+id*512);}
static u64 alloc(void){u64 p=((u64(*)(void))*(volatile u64 *)0x6158)();if(p>=0x200000){((u64(*)(u64))*(volatile u64 *)0x6160)(p);return 0;}if(p){clear((void *)p,4096);(*(volatile u64 *)0xc060)++;}return p;}
static void release(u64 p){if(p){clear((void *)p,4096);if(!((u64(*)(u64))*(volatile u64 *)0x6160)(p))for(;;)__asm__ volatile("cli;hlt");(*(volatile u64 *)0xc060)--;}}
static volatile struct Heap78 *heap(u64 id){return (volatile struct Heap78 *)(HEAP78_DESC_BASE+id*512);}
static u64 epoch(u64 id){return *(volatile u64 *)(0xc138+id*64);}
static u64 active(u64 id){u64 cr3;__asm__ volatile("mov %%cr3,%0":"=r"(cr3));volatile u64 *m=(void *)(0xe400+id*64);return *(volatile u32 *)0xe300==1&&*(volatile u64 *)0xe308==id&&m[7]==1&&m[0]==cr3&&m[3]&&*(volatile u64 *)(0xc110+id*64);}
static void invalidate(u64 address){__asm__ volatile("invlpg (%0)"::"r"(address):"memory");}
static void heap_destroy(u64 id){
 volatile struct Heap78 *h=heap(id);volatile u64 *pt=(void *)*(volatile u64 *)(0xe418+id*64);
 for(u32 i=0;i<48;i++)if(h->pa[i]){if(pt)pt[128+i]=0;release(h->pa[i]);}
 clear((void *)h,512);
}
static u64 heap_alloc(u64 id,u64 pages,u64 flags){
 if(!active(id))return (u64)-1;
 if(!pages||pages>48||flags)return (u64)-22;
 volatile struct Heap78 *h=heap(id);volatile u64 *pt=(void *)*(volatile u64 *)(0xe418+id*64);
 if(h->magic&&(h->magic!=HEAP78_MAGIC||h->epoch!=epoch(id)))return (u64)-1;
 u64 used=0;for(u32 i=0;i<6;i++)if(heap(i)->magic==HEAP78_MAGIC)used+=heap(i)->used;
 if(pages>MAX_HEAP78||h->used+pages>MAX_HEAP78||used+pages>MAX_HEAP_TOTAL78)return (u64)-12;
 u32 first=48;
 for(u32 i=0;i+pages<=MAX_HEAP78;i++){
  u32 n=0;while(n<pages&&!h->pa[i+n]&&!pt[128+i+n])n++;
  if(n==pages){first=i;break;}
 }
 if(first==48)return (u64)-12;
 u64 pending[48];u32 done=0;
 for(;done<pages;done++)if(!(pending[done]=alloc())){while(done)release(pending[--done]);return (u64)-12;}
 if(!h->magic){h->limit=MAX_HEAP78;h->epoch=epoch(id);h->magic=HEAP78_MAGIC;}
 for(u32 i=0;i<pages;i++){h->pa[first+i]=pending[i];pt[128+first+i]=pending[i]|7|NX;invalidate(HEAP78_BASE+(first+i)*4096);}
 h->run[first]=(uint8_t)pages;h->used+=(u32)pages;return HEAP78_BASE+first*4096;
}
static u64 heap_free(u64 id,u64 address,u64 pages){
 if(!active(id))return (u64)-1;
 if(!pages||pages>48||address<HEAP78_BASE||(address&4095)||address>=HEAP78_BASE+MAX_HEAP78*4096)return (u64)-22;
 volatile struct Heap78 *h=heap(id);u64 first=(address-HEAP78_BASE)/4096;volatile u64 *pt=(void *)*(volatile u64 *)(0xe418+id*64);
 if(h->magic!=HEAP78_MAGIC||h->epoch!=epoch(id)||first+pages>MAX_HEAP78||h->run[first]!=pages)return (u64)-22;
 for(u32 i=0;i<pages;i++)if(!h->pa[first+i]||(pt[128+first+i]&(ADDR|NX|7))!=(h->pa[first+i]|NX|7)||*(volatile uint8_t *)(0x10000+(h->pa[first+i]>>12))!=2)return (u64)-22;
 for(u32 i=0;i<pages;i++){u64 p=h->pa[first+i];pt[128+first+i]=0;invalidate(HEAP78_BASE+(first+i)*4096);h->pa[first+i]=0;release(p);}
 h->run[first]=0;h->used-=(u32)pages;return 0;
}

static volatile struct Shared79 *shared79(void){return (void *)*(volatile u64 *)SHARED79_CONTROL;}
static u64 live79(u64 id){return id<6&&*(volatile u64 *)(0xe438+id*64)==1&&*(volatile u64 *)(0xc110+id*64)&&epoch(id);}
static u64 token79(u64 id){if(!live79(id)||epoch(id)>(((1ull<<62)-1)>>3))return (u64)-1;return id<4?(epoch(id)<<2)|id:(1ull<<62)|(epoch(id)<<3)|id;}
static u64 target79(u64 token){return token&(1ull<<62)?token&7:token&3;}
static volatile struct Shared79Object *find79(u64 handle){
 volatile struct Shared79 *s=shared79();if(!s||!handle)return 0;
 for(u32 i=0;i<SHARED79_OBJECTS;i++)if(s->object[i].handle==handle)return &s->object[i];return 0;
}
static u64 index79(volatile struct Shared79Object *o){return (u64)(o-shared79()->object);}
static u64 authorized79(volatile struct Shared79Object *o,u64 id){return live79(id)&&o->epoch[id]==epoch(id)?o->rights[id]:0;}
static volatile struct Event80 *event80(volatile struct Shared79Object *o){
 return &((volatile struct Events80 *)((u64)shared79()+EVENTS80_OFFSET))->object[index79(o)];
}
static u64 event_rights80(volatile struct Shared79Object *o,u64 id){
 volatile struct Event80 *e=event80(o);
 return authorized79(o,id)&&e->epoch[id]==epoch(id)?e->rights[id]:0;
}
static volatile u64 *job80(u64 id,u64 state){
 if(!live79(id))return 0;
 volatile u64 *context=(void *)*(volatile u64 *)(0xe430+id*64);
 if(!context)return 0;
 for(u32 i=0;i<16;i++){
  volatile u64 *q=(void *)(0xc300ull+i*32);
  if(q[0]==state&&q[1]==id&&q[2]==context[23])return q;
 }
 return 0;
}
static void event_wake80(volatile struct Event80 *e,u64 id,u64 result){
 if(e->waiting[id]){
  if(e->waiting[id]==epoch(id)){
   volatile u64 *q=job80(id,3);
   if(q){
    volatile u64 *context=(void *)*(volatile u64 *)(0xe430+id*64);
    context[14]=result; /* Saved RAX: the interrupted WAIT returns on resume. */
    q[0]=1;*(volatile u64 *)(0xc100+id*64)=1;
   }
  }
  e->waiting[id]=0;
 }
}
static void event_forget80(volatile struct Shared79Object *o,u64 id,u64 result){
 volatile struct Event80 *e=event80(o);event_wake80(e,id,result);
 e->epoch[id]=0;e->rights[id]=0;e->pending[id]=0;
}
/* If the final other notifier disappears, a waiting owner must not be
   stranded. Accepted notifications remain valid; only unsatisfied waits
   without a surviving permitted peer receive EPIPE. */
static void event_depart80(volatile struct Shared79Object *o,u64 id){
 u64 sent=event_rights80(o,id)&1;event_forget80(o,id,(u64)-1);if(!sent)return;
 volatile struct Event80 *e=event80(o);
 for(u32 target=0;target<6;target++)if(e->waiting[target]){
  u32 sources=0;
  for(u32 source=0;source<6;source++)if(source!=target&&source!=id&&(event_rights80(o,source)&1))sources++;
  if(!sources)event_wake80(e,target,(u64)-32);
 }
}
static void event_drop80(volatile struct Shared79Object *o){
 volatile struct Event80 *e=event80(o);
 for(u32 id=0;id<6;id++)event_wake80(e,id,(u64)-125);
 clear((void *)e,sizeof(*e));
}
static void event_init80(volatile struct Shared79Object *o){
 volatile struct Event80 *e=event80(o);clear((void *)e,sizeof(*e));
 e->epoch[o->owner]=o->owner_epoch;e->rights[o->owner]=3;
}
static u64 service80(u64 op,u64 id,u64 handle,u64 b,u64 c){
 if(!active(id))return (u64)-1;
 volatile struct Shared79Object *o=find79(handle);if(!o)return (u64)-22;
 volatile struct Event80 *e=event80(o);
 if(op==11){
  if(o->owner!=id||o->owner_epoch!=epoch(id))return (u64)-1;
  u64 target=target79(b),token=token79(target);
  if(c>3||token==(u64)-1||b!=token||target==id)return (u64)-22;
  if(c&&!authorized79(o,target))return (u64)-1;
  event_forget80(o,target,(u64)-1);e->epoch[target]=c?epoch(target):0;e->rights[target]=(u32)c;return 0;
 }
 if(op==12){
  if(c)return (u64)-22;
  if(!(event_rights80(o,id)&1))return (u64)-1;
  u64 target=target79(b),token=token79(target);
  if(token==(u64)-1||b!=token)return (u64)-22;
  if(!(event_rights80(o,target)&2))return (u64)-1;
  if(e->waiting[target])event_wake80(e,target,1);
  else {if(e->pending[target]>=EVENTS80_LIMIT)return (u64)-11;e->pending[target]++;}
  return 0;
 }
 if(op==13){
  if(b||c)return (u64)-22;
  if(!(event_rights80(o,id)&2))return (u64)-1;
  if(e->pending[id]){e->pending[id]--;return 1;}
  if(!job80(id,2))return (u64)-1;
  e->waiting[id]=epoch(id);return EVENTS80_BLOCKED;
 }
 return (u64)-22;
}

static void unmap79(volatile struct Shared79Object *o,u64 id){
 if(o->mapped[id]){
  volatile u64 *pt=(void *)*(volatile u64 *)(0xe418+id*64);u64 slot=index79(o)*8;
  if(pt)for(u32 i=0;i<o->pages;i++){pt[256+slot+i]=0;if(active(id))invalidate(SHARED79_BASE+(slot+i)*4096);}
  o->mapped[id]=0;
 }
}
static void drop79(volatile struct Shared79Object *o){
 event_drop80(o);
 for(u32 id=0;id<6;id++)unmap79(o,id);
 for(u32 i=0;i<o->pages;i++)release(o->pa[i]);clear((void *)o,sizeof(*o));
}
static void trim79(void){
 volatile struct Shared79 *s=shared79();if(!s)return;
 for(u32 i=0;i<SHARED79_OBJECTS;i++)if(s->object[i].handle)return;
 *(volatile u64 *)SHARED79_CONTROL=0;release((u64)s);
}
static void destroy79(u64 id){
 volatile struct Shared79 *s=shared79();if(!s)return;
 for(u32 i=0;i<SHARED79_OBJECTS;i++){
  volatile struct Shared79Object *o=&s->object[i];if(!o->handle)continue;
  if(o->owner==id)drop79(o);
  else {event_depart80(o,id);unmap79(o,id);o->epoch[id]=0;o->rights[id]=0;}
 }
 trim79();
}
static u64 create79(u64 id,u64 pages){
 if(!pages||pages>SHARED79_PAGES)return (u64)-22;
 if(*(volatile u64 *)(SHARED79_CONTROL+8)>=((1ull<<63)-1))return (u64)-12;
 volatile struct Shared79 *s=shared79();
 if(!s){u64 p=alloc();if(!p)return (u64)-12;*(volatile u64 *)SHARED79_CONTROL=p;s=(void *)p;}
 volatile struct Shared79Object *o=0;
 for(u32 i=0;i<SHARED79_OBJECTS;i++)if(!s->object[i].handle){o=&s->object[i];break;}
 if(!o)return (u64)-12;
 for(u32 i=0;i<pages;i++)if(!(o->pa[i]=alloc())){
  while(i)release(o->pa[--i]);clear((void *)o,sizeof(*o));trim79();return (u64)-12;
 }
 o->owner=id;o->owner_epoch=epoch(id);o->pages=pages;o->epoch[id]=epoch(id);o->rights[id]=2;
 o->handle=++*(volatile u64 *)(SHARED79_CONTROL+8);event_init80(o);return o->handle;
}
static u64 service79(u64 op,u64 id,u64 a,u64 b,u64 c){
 if(!active(id))return (u64)-1;
 if(op==10){if(b||c||a>=6)return (u64)-22;return token79(a);}
 if(op==5){if(b||c)return (u64)-22;return create79(id,a);}
 volatile struct Shared79Object *o=find79(a);if(!o)return (u64)-22;
 if(op==6){
  if(o->owner!=id||o->owner_epoch!=epoch(id))return (u64)-1;
  u64 target=target79(b),token=token79(target);if(c>2||token==(u64)-1||b!=token)return (u64)-22;
  if(target==id)return (u64)-22;
  /* Retire every old translation, including RW -> RO downgrades. The
     target is inactive on this single-CPU kernel; its next CR3 load flushes. */
  event_forget80(o,target,(u64)-1);unmap79(o,target);o->epoch[target]=c?epoch(target):0;o->rights[target]=(uint8_t)c;return 0;
 }
 if(b||c)return (u64)-22;
 if(op==9){if(o->owner!=id||o->owner_epoch!=epoch(id))return (u64)-1;drop79(o);trim79();return 0;}
 u64 rights=authorized79(o,id);if(!rights)return (u64)-1;
 if(op==8){unmap79(o,id);return 0;}
 if(op==7){
  u64 slot=index79(o)*8;volatile u64 *pt=(void *)*(volatile u64 *)(0xe418+id*64);
  if(!o->mapped[id]){
   for(u32 i=0;i<o->pages;i++)if(pt[256+slot+i])return (u64)-22;
   for(u32 i=0;i<o->pages;i++){pt[256+slot+i]=o->pa[i]|NX|(rights==2?7:5);invalidate(SHARED79_BASE+(slot+i)*4096);}
   o->mapped[id]=1;
  }
  return SHARED79_BASE+slot*4096;
 }
 return (u64)-22;
}
static u64 page79(u64 id,u64 index,u64 *flags){
 volatile struct Shared79 *s=shared79();if(!s||index<256||index>=256+SHARED79_OBJECTS*8)return 0;
 u64 n=index-256;volatile struct Shared79Object *o=&s->object[n/8];u64 rights=authorized79(o,id);
 if(!o->handle||!o->mapped[id]||!rights||n%8>=o->pages)return 0;
 *flags=NX|(rights==2?7:5);return o->pa[n%8];
}

static void destroy(u64 id){
 destroy79(id);heap_destroy(id);volatile struct Memory77 *m=desc(id);
 /* Counts are bounded before publication, including partial allocation rollback. */
 for(u32 i=1;i<m->code_pages&&i<16;i++)release(m->code[i]);
 for(u32 i=1;i<m->data_pages&&i<16;i++)release(m->data[i]);
 for(u32 i=1;i<m->stack_pages&&i<16;i++)release(m->stack[i]);
 clear((void *)m,512);
}
static u64 prepare(u64 id,const uint8_t *source,u64 bytes,u64 data,u64 stack){
 volatile struct Memory77 *m=desc(id);volatile u64 *meta=(void *)(0xe400+id*64);
 u64 code=(bytes+2+4095)/4096;
 if(id<2||!bytes||bytes>65536-48||code>MAX_CODE77||!data||data>MAX_DATA77||!stack||stack>MAX_STACK77||m->magic)return 2;
 if(meta[7]!=1||!meta[4]||!meta[5]||!*(volatile u64 *)(0xc110+id*64))return 3;
 clear((void *)m,512);m->code_pages=code;m->data_pages=data;m->stack_pages=stack;m->code_bytes=bytes;
 m->code[0]=meta[4];m->data[0]=*(volatile u64 *)(0xc110+id*64);m->stack[0]=meta[5];
 clear((void *)m->code[0],4096);clear((void *)m->data[0],4096);clear((void *)m->stack[0],4096);
 for(u32 i=1;i<code;i++)if(!(m->code[i]=alloc()))goto fail;
 for(u32 i=1;i<data;i++)if(!(m->data[i]=alloc()))goto fail;
 for(u32 i=1;i<stack;i++)if(!(m->stack[i]=alloc()))goto fail;
 for(u64 n=0;n<bytes;n++)((volatile uint8_t *)m->code[n/4096])[n%4096]=source[n];
 *(volatile uint16_t *)(m->code[code-1]+4094)=0x80cd;
 m->stack_top=APP77_STACK+stack*4096;m->data_base=APP77_DATA;
 *(volatile u64 *)(m->stack[stack-1]+4088)=APP77_CODE+code*4096-2;
 volatile u64 *pt=(void *)meta[3];clear((void *)pt,4096);
 for(u32 i=0;i<code;i++)pt[i]=m->code[i]|5;
 for(u32 i=0;i<data;i++)pt[32+i]=m->data[i]|7|NX;
 for(u32 i=0;i<stack;i++)pt[64+i]=m->stack[i]|7|NX;
 m->magic=MEMORY77_MAGIC;return 0;
fail:destroy(id);return 4;
}
static u64 range(u64 id,u64 address,u64 length,u64 write){
 volatile struct Memory77 *m=desc(id);volatile u64 *meta=(void *)(0xe400+id*64);u64 cr3;
 __asm__ volatile("mov %%cr3,%0":"=r"(cr3));
 if((m->magic!=MEMORY77_MAGIC&&heap(id)->magic!=HEAP78_MAGIC&&!shared79())||!length||write>1||address<APP77_CODE||address+length-1<address||address+length-1>=APP77_CODE+0x200000||cr3!=meta[0])return 0;
 u64 needed=write?7:5;u64 a=((volatile u64 *)meta[0])[0],b=((volatile u64 *)meta[1])[2],c=((volatile u64 *)meta[2])[0];
 if((a&needed)!=needed||(b&needed)!=needed||(c&needed)!=needed||((a|b|c)&(NX|128))||(a&ADDR)!=meta[1]||(b&ADDR)!=meta[2]||(c&ADDR)!=meta[3])return 0;
 u64 first=(address-APP77_CODE)/4096,last=(address+length-1-APP77_CODE)/4096;
 for(u64 i=first;i<=last;i++){
  u64 owner=0,flags=0;
  if(m->magic==MEMORY77_MAGIC&&i<m->code_pages){owner=m->code[i];flags=5;}
  else if(m->magic==MEMORY77_MAGIC&&i>=32&&i<32+m->data_pages){owner=m->data[i-32];flags=7|NX;}
  else if(m->magic==MEMORY77_MAGIC&&i>=64&&i<64+m->stack_pages){owner=m->stack[i-64];flags=7|NX;}
  else if(i>=128&&i<128+MAX_HEAP78&&heap(id)->magic==HEAP78_MAGIC&&heap(id)->epoch==epoch(id)){owner=heap(id)->pa[i-128];flags=7|NX;}
  else if(i>=256)owner=page79(id,i,&flags);
  else return 0;
  u64 pte=((volatile u64 *)meta[3])[i];
  if(!owner||(pte&ADDR)!=owner||(pte&(NX|7))!=flags||(pte&needed)!=needed||*(volatile uint8_t *)(0x10000+(owner>>12))!=2)return 0;
 }
 return 1;
}
__attribute__((section(".text.entry"),used)) u64 memory77_run(u64 op,u64 id,u64 a,u64 b,u64 c,u64 d){
 if(id>=6)return op==2?0:(op>=3?(u64)-1:2);
 if(op==0)return prepare(id,(void *)a,b,c,d);
 if(op==1){destroy(id);return 1;}
 if(op==2)return range(id,a,b,c);
 if(op==3)return heap_alloc(id,a,b);
 if(op==4)return heap_free(id,a,b);
 if(op>=5&&op<=10)return service79(op,id,a,b,c);
 if(op>=11&&op<=13)return service80(op,id,a,b,c);
 return 0;
}

