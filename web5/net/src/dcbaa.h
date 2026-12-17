/* Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
 * Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
 * Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
 * Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE. */
/* DCBAA software lifecycle; never installs DCBAAP or allocates slot contexts. */
#define DCBAA_MAGIC 0x4141424344494153ull
struct Dcbaa {u32 state,bdf,maxslots,entries,bytes,capacity,error,zero;u64 handle,pa;u32 reserved[4];};
struct DcbaaInfo {u64 magic;u32 version,ready;u64 create_api,query_api,free_api;u64 reserved[3];struct Dcbaa table[16];};
_Static_assert(sizeof(struct Dcbaa)==64,"DCBAA record");
_Static_assert(sizeof(struct DcbaaInfo)<=4096,"DCBAA metadata page");
static struct DcbaaInfo *dcbaa_info(void){return (struct DcbaaInfo *)0x8e000;}
static int dcbaa_create(u32 index);
static const struct Dcbaa *dcbaa_query(u32 index);
static int dcbaa_free(u32 index);
static void dcbaa_init(void){
 struct DcbaaInfo *d=dcbaa_info();
 if(d->magic==DCBAA_MAGIC&&d->version==38&&d->ready)return;
 clear((volatile u8 *)d,4096);d->magic=DCBAA_MAGIC;d->version=38;
 d->create_api=(u64)&dcbaa_create;d->query_api=(u64)&dcbaa_query;d->free_api=(u64)&dcbaa_free;d->ready=1;
}
static int dma_handle_pinned(u64 handle){
 if(*(volatile u64 *)0x88000==0x3343494e49415353ull){u32 mask=*(volatile u32 *)0x88018;for(u32 i=0;i<4;i++)if((mask&(1u<<i))&&*(volatile u64 *)(0x88078ull+i*8)==handle)return 1;}
 struct DcbaaInfo *d=dcbaa_info();if(d->magic!=DCBAA_MAGIC||!d->ready)return 0;
 for(u32 i=0;i<16;i++)if(d->table[i].state==1&&d->table[i].handle==handle)return 1;
 return 0;
}
static int dcbaa_validate(struct Dcbaa *r,int zeros){
 if(r->state!=1||r->maxslots<1||r->maxslots>255||r->entries!=r->maxslots+1||r->bytes!=r->entries*8){r->error=3;return 0;}
 const struct DmaBlock *b=dma_query(r->handle);
 if(!b||b->pa!=r->pa||(r->pa&63)||b->alignment!=64||b->requested!=r->bytes||
  b->capacity<r->bytes||b->capacity!=r->capacity||b->span){r->error=3;return 0;}
 if(zeros){
  r->zero=1;
  const volatile u64 *entry=(const volatile u64 *)r->pa;
  for(u32 i=0;i<r->entries;i++)if(entry[i]){r->zero=0;r->error=5;return 0;}
 }
 r->error=0;return 1;
}
static int dcbaa_create_slots(u32 index,u32 bdf,u32 slots){
 if(index>=16)return 0;struct Dcbaa *r=&dcbaa_info()->table[index];
 if(!slots||slots>255){r->error=1;return 0;}
 if(r->state==1){
  if(r->bdf!=bdf||r->maxslots!=slots){r->error=6;return 0;}
  return dcbaa_validate(r,1); /* idempotent, never clears an existing table */
 }
 u32 bytes=(slots+1)*8;u64 h=dma_alloc(bytes,64);
 if(!h){r->error=2;return 0;}const struct DmaBlock *b=dma_query(h);
 if(!b||b->capacity<bytes||(b->pa&63)){dma_free(h);r->error=3;return 0;}
 struct Dcbaa fresh={1,bdf,slots,slots+1,bytes,b->capacity,0,1,h,b->pa,{0,0,0,0}};
 *r=fresh;
 if(!dcbaa_validate(r,1)){
  r->state=3;
  if(dma_free(h)){r->state=0;r->pa=r->handle=0;}else r->state=1;
  r->error=3;return 0;
 }
 return 1;
}
static int dcbaa_create(u32 index){
 u64 f=dma_irq_save();dcbaa_init();int ok=0;
 u32 count=*(volatile u32 *)0x5a010;
 if(index<16&&index<count){
  struct Native *n=(struct Native *)(0x5a040ull+index*128);
  if(n->status==1)ok=dcbaa_create_slots(index,n->bdf,n->caps[1]&255);
  else dcbaa_info()->table[index].error=1;
 }else if(index<16)dcbaa_info()->table[index].error=1;
 dma_irq_restore(f);return ok;
}
static const struct Dcbaa *dcbaa_query(u32 index){
 u64 f=dma_irq_save();dcbaa_init();const struct Dcbaa *r=0;
 if(index<16){struct Dcbaa *p=&dcbaa_info()->table[index];
  if(p->state!=1)p->error=4;else if(dcbaa_validate(p,1))r=p;
 }
 dma_irq_restore(f);return r;
}
static int dcbaa_free(u32 index){
 u64 f=dma_irq_save();dcbaa_init();int ok=0;
 if(index<16){struct Dcbaa *r=&dcbaa_info()->table[index];
  if(r->state!=1)r->error=4;
  else if(dcbaa_validate(r,0)){
   r->state=3; /* exclusive IRQ section: permit only this DMA release */
   if(dma_free(r->handle)){r->state=2;r->handle=0;r->pa=0;r->zero=1;r->error=0;ok=1;}
   else{r->state=1;r->error=3;}
  }
 }
 dma_irq_restore(f);return ok;
}
static void dcbaa_report(Output out,u32 i){
 struct Dcbaa *r=&dcbaa_info()->table[i];
 str(out,"DCBAA index=");hex(out,i,2);str(out," state=");hex(out,r->state,2);str(out," error=");hex(out,r->error,2);out('\n');
 if(r->state==1){
  str(out,"  MaxSlots=");hex(out,r->maxslots,2);str(out," entries=");hex(out,r->entries,4);
  str(out," bytes=");hex(out,r->bytes,4);str(out," capacity=");hex(out,r->capacity,4);out('\n');
  str(out,"  PA=");hex(out,(u32)r->pa,8);str(out," handle=");hex(out,(u32)(r->handle>>32),8);hex(out,(u32)r->handle,8);
  str(out," zero=");hex(out,r->zero,1);str(out," (no instalada)\n");
 }
}
static void dcbaa_command(Output out,const char *line){
 u64 f=dma_irq_save();dcbaa_init();const char *s=line;u64 index=0;int op=0;
 if(!dma_word(&s,"dcbaa"))goto usage;
 if(!*s){for(u32 i=0;i<16;i++)if(dcbaa_info()->table[i].state)dcbaa_report(out,i);dma_irq_restore(f);return;}
 if(dma_word(&s,"create"))op=1;else if(dma_word(&s,"query"))op=2;else if(dma_word(&s,"free"))op=3;else goto usage;
 if(!dma_number(&s,&index)||*s||index>=16)goto usage;
 if(op==1)dcbaa_create((u32)index);else if(op==2)dcbaa_query((u32)index);else dcbaa_free((u32)index);
 dcbaa_report(out,(u32)index);dma_irq_restore(f);return;
usage:str(out,"Uso HEX: dcbaa [create|query|free INDEX]\n");dma_irq_restore(f);
}

