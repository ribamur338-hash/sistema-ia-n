/* Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
 * Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
 * Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
 * Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE. */
/* Software-only allocator: never writes PCI, xHCI MMIO or DMA registers.
 * Own pages are PMM state 7; ordinary pmm_free accepts state 2 only.
 * API is supervisor SysV x86-64, with interrupt state preserved per operation.
 */
static int dma_handle_pinned(u64 handle);
#define DMA_MAGIC 0x414d444941535953ull
#define DMA_PAGES 8
#define DMA_BLOCKS 64
struct DmaPage {u64 pa,bits;};
struct DmaBlock {u64 handle,pa;u32 requested,capacity,alignment,state,page,unit,units,span;};
struct DmaInfo {
 u64 magic;u32 version,ready,error,active,pages,pad;u64 used,nextgen,allocs,frees;
 u64 alloc_api,query_api,free_api,info_api;
 struct DmaPage page[DMA_PAGES];struct DmaBlock block[DMA_BLOCKS];
};
_Static_assert(sizeof(struct DmaInfo)<=4096,"DMA metadata page");
static struct DmaInfo *dma_info(void){return (struct DmaInfo *)0x8b000;}
static u64 dma_irq_save(void){u64 f;__asm__ volatile("pushfq;popq %0;cli":"=r"(f)::"memory");return f;}
static void dma_irq_restore(u64 f){__asm__ volatile("pushq %0;popfq"::"r"(f):"memory","cc");}
static int dma_error(u32 error){dma_info()->error=error;return 0;}
static u64 dma_alloc(u64 bytes,u64 alignment);
static const struct DmaBlock *dma_query(u64 handle);
static u32 dma_free(u64 handle);
static int dma_init(void){
 struct DmaInfo *d=dma_info();u64 f=dma_irq_save();
 if(d->magic==DMA_MAGIC&&d->version==37&&d->ready){dma_irq_restore(f);return 1;}
 if(*(volatile u32 *)0x610c!=1){dma_irq_restore(f);return 0;}
 clear((volatile u8 *)d,4096);d->magic=DMA_MAGIC;d->version=37;d->nextgen=1;
 d->alloc_api=(u64)&dma_alloc;d->query_api=(u64)&dma_query;d->free_api=(u64)&dma_free;d->info_api=(u64)&dma_info;
 d->ready=1;dma_irq_restore(f);return 1;
}
struct DmaE820 {u64 base,length;u32 type,attrs;};
static int dma_page_allowed(u64 pa){
 if((pa&4095)||pa<0x100000||pa>0x1ff000)return 0;
 u64 start=*(volatile u32 *)0x6218,end=start+*(volatile u32 *)0x6220;
 if(start!=0x200000||end<=start||end>0x300000||(pa<end&&pa+4096>start))return 0; /* includes rounded kernel image */
 if(*(volatile u32 *)0x5000!=0x30323845||*(volatile u16 *)0x5006!=1)return 0;
 u32 count=*(volatile u16 *)0x5004;if(!count||count>128)return 0;
 const struct DmaE820 *e=(const struct DmaE820 *)0x5010;int usable=0;
 for(u32 i=0;i<count;i++){
  if(!(e[i].attrs&1)||!e[i].length)continue;
  u64 last=e[i].base+e[i].length;if(last<e[i].base)return 0;
  if(e[i].type!=1&&pa<last&&pa+4096>e[i].base)return 0;
  if(e[i].type==1&&e[i].base<=pa&&last>=pa+4096)usable=1;
 }
 u64 pte=*(volatile u64 *)(0x4000+(pa>>12)*8);
 return usable&&(pte&7)==3&&(pte&0x000ffffffffff000ull)==pa;
}
static int dma_owned(u32 page){
 struct DmaInfo *d=dma_info();
 return page<DMA_PAGES&&d->page[page].pa&&dma_page_allowed(d->page[page].pa)&&
  *(volatile u8 *)(0x10000+(d->page[page].pa>>12))==7;
}
static u64 dma_mask(u32 start,u32 units){return units==64?~0ull:((1ull<<units)-1)<<start;}
static int dma_take_page(u32 index){
 struct DmaInfo *d=dma_info();
 u64 (*alloc)(void)=(void *)*(volatile u64 *)0x6158;
 u64 (*release)(u64)=(void *)*(volatile u64 *)0x6160;
 u64 pa=alloc();if(!pa)return dma_error(7);
 if(!dma_page_allowed(pa)||*(volatile u8 *)(0x10000+(pa>>12))!=2){
  release(pa);return dma_error(8);
 }
 *(volatile u8 *)(0x10000+(pa>>12))=7;
 clear((volatile u8 *)pa,4096);d->page[index].pa=pa;d->page[index].bits=0;d->pages++;return 1;
}
#include "dma_contiguous.h"
static u64 dma_alloc(u64 bytes,u64 alignment){
 u64 f=dma_irq_save();if(!dma_init()){dma_irq_restore(f);return 0;}
 struct DmaInfo *d=dma_info();d->allocs++;
 if(!bytes||bytes>DMA_PAGES*4096ull){dma_error(1);goto bad;}
 if(alignment<64||alignment>4096||(alignment&(alignment-1))){dma_error(2);goto bad;}
 if(bytes>4096&&alignment!=4096){dma_error(2);goto bad;}
 if(d->nextgen>0x00ffffffffffffffull){dma_error(10);goto bad;}
 u32 slot=0;while(slot<DMA_BLOCKS&&d->block[slot].state==1)slot++;
 if(slot==DMA_BLOCKS){dma_error(3);goto bad;}
 if(bytes>4096){u64 h=dma_alloc_many(bytes,slot);dma_irq_restore(f);return h;}
 u32 size=(u32)((bytes+alignment-1)&~(alignment-1)),units=size/64,step=(u32)alignment/64;
 u32 page,start;
 for(page=0;page<DMA_PAGES;page++){
  if(!d->page[page].pa)continue;
  if(!dma_owned(page)){dma_error(9);goto bad;}
  for(start=0;start+units<=64;start+=step)if(!(d->page[page].bits&dma_mask(start,units)))goto found;
 }
 for(page=0;page<DMA_PAGES;page++)if(!d->page[page].pa)break;
 if(page==DMA_PAGES){dma_error(7);goto bad;}
 if(!dma_take_page(page))goto bad;start=0;
found:;
 u64 handle=(d->nextgen++<<8)|(slot+1);u64 pa=d->page[page].pa+start*64;
 clear((volatile u8 *)pa,size);d->page[page].bits|=dma_mask(start,units);
 d->block[slot]=(struct DmaBlock){handle,pa,(u32)bytes,size,(u32)alignment,1,page,start,units,0};
 d->active++;d->used+=size;d->error=0;dma_irq_restore(f);return handle;
bad:dma_irq_restore(f);return 0;
}
static struct DmaBlock *dma_lookup(u64 handle){
 struct DmaInfo *d=dma_info();u32 index=(u32)(handle&255);
 if(!handle||!index||index>DMA_BLOCKS){dma_error(4);return 0;}
 struct DmaBlock *b=&d->block[index-1];
 if(b->handle!=handle){dma_error(6);return 0;}
 if(b->state!=1){dma_error(5);return 0;}
 if(b->span){if(!dma_validate_many(b))return 0;return b;}
 if(!dma_owned(b->page)||b->unit>=64||!b->units||b->units>64||b->unit+b->units>64||
  b->pa!=d->page[b->page].pa+b->unit*64||b->capacity!=b->units*64||
  !b->requested||b->requested>b->capacity||b->alignment<64||b->alignment>4096||
  (b->alignment&(b->alignment-1))||(b->pa&(b->alignment-1))||
  (d->page[b->page].bits&dma_mask(b->unit,b->units))!=dma_mask(b->unit,b->units)){
  dma_error(9);return 0;
 }
 return b;
}
static const struct DmaBlock *dma_query(u64 handle){
 u64 f=dma_irq_save();if(!dma_init()){dma_irq_restore(f);return 0;}
 struct DmaBlock *b=dma_lookup(handle);if(b)dma_info()->error=0;
 dma_irq_restore(f);return b;
}
static u32 dma_free(u64 handle){
 u64 f=dma_irq_save();if(!dma_init()){dma_irq_restore(f);return 0;}
 struct DmaInfo *d=dma_info();d->frees++;struct DmaBlock *b=dma_lookup(handle);
 if(!b){dma_irq_restore(f);return 0;}
 if(dma_handle_pinned(handle)){dma_error(12);dma_irq_restore(f);return 0;}
 if(b->span){u32 ok=dma_free_many(b);dma_irq_restore(f);return ok;}
 u32 page=b->page;u64 pa=d->page[page].pa,mask=dma_mask(b->unit,b->units);
 clear((volatile u8 *)b->pa,b->capacity);d->page[page].bits&=~mask;
 b->state=2;d->active--;d->used-=b->capacity;
 if(!d->page[page].bits){
  /* Only this private page is converted back to PMM-owned state 2. */
  *(volatile u8 *)(0x10000+(pa>>12))=2;
  u64 (*release)(u64)=(void *)*(volatile u64 *)0x6160;
  if(!release(pa)){
   *(volatile u8 *)(0x10000+(pa>>12))=7;d->page[page].bits=mask;
   b->state=1;d->active++;d->used+=b->capacity;dma_error(9);dma_irq_restore(f);return 0;
  }
  d->page[page]=(struct DmaPage){0,0};d->pages--;
 }
 d->error=0;dma_irq_restore(f);return 1;
}
static void dma_stats(Output out){
 struct DmaInfo *d=dma_info();str(out,"DMA software: pages=");hex(out,d->pages,2);
 str(out," active=");hex(out,d->active,2);str(out," bytes=");hex(out,(u32)d->used,8);
 str(out," error=");hex(out,d->error,2);str(out," (asignador DMA compartido)\n");
}
static const char *dma_space(const char *s){while(*s==' ')s++;return s;}
static int dma_word(const char **s,const char *word){
 const char *p=dma_space(*s);while(*word){char ch=*p++;if(ch>='A'&&ch<='Z')ch+=32;if(ch!=*word++)return 0;}
 if(*p&&*p!=' ')return 0;*s=dma_space(p);return 1;
}
static int dma_number(const char **s,u64 *value){
 const char *p=dma_space(*s);u64 v=0;u32 n=0;
 while(*p&&*p!=' '){char c=*p++;u32 x;
  if(c>='0'&&c<='9')x=c-'0';else if(c>='a'&&c<='f')x=c-'a'+10;else if(c>='A'&&c<='F')x=c-'A'+10;else return 0;
  if(++n>16)return 0;v=(v<<4)|x;
 }
 if(!n)return 0;*s=dma_space(p);*value=v;return 1;
}
static void dma_command(Output out,const char *line){
 if(!dma_init()){str(out,"DMA error: PMM no disponible\n");return;}
 const char *s=line;u64 a,b;const struct DmaBlock *block=0;
 if(!dma_word(&s,"dma"))goto usage;
 if(!*s){dma_stats(out);return;}
 if(dma_word(&s,"alloc")){
  if(!dma_number(&s,&a)||!dma_number(&s,&b)||*s)goto usage;
  u64 h=dma_alloc(a,b);if(h)block=dma_query(h);
 }else if(dma_word(&s,"query")){
  if(!dma_number(&s,&a)||*s)goto usage;block=dma_query(a);
 }else if(dma_word(&s,"free")){
  if(!dma_number(&s,&a)||*s)goto usage;
  if(dma_free(a))str(out,"DMA free OK\n");dma_stats(out);return;
 }else goto usage;
 if(block){str(out,"DMA handle=");hex(out,(u32)(block->handle>>32),8);hex(out,(u32)block->handle,8);
  str(out," PA=");hex(out,(u32)block->pa,8);str(out,"\n  size=");hex(out,block->requested,8);
  str(out," capacity=");hex(out,block->capacity,8);str(out," align=");hex(out,block->alignment,4);out('\n');}
 dma_stats(out);return;
usage:dma_error(11);str(out,"Uso HEX: dma | dma alloc BYTES ALIGN | dma query HANDLE | dma free HANDLE\n");
}
