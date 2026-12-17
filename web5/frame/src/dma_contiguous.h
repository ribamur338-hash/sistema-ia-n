/* Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
 * Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
 * Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
 * Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE. */
/* Included after single-page ownership helpers. Caller holds IRQ exclusion.
 * Preflight every physical frame, reserve through PMM, publish only on success.
 */
static int dma_reserve_many_page(u64 pa,u32 attempt){
#ifdef XEC_TEST
 if(*(volatile u32 *)0x8c3f0==attempt+1)return 0;
#else
 (void)attempt;
#endif
 u64 (*reserve)(u64)=(void *)*(volatile u64 *)0x6168;return reserve(pa)!=0;
}
static u64 dma_alloc_many(u64 bytes,u32 slot){
 struct DmaInfo *d=dma_info();u32 count=(u32)((bytes+4095)/4096),indices[DMA_PAGES],available=0;
 for(u32 i=0;i<DMA_PAGES;i++)if(!d->page[i].pa)indices[available++]=i;
 if(available<count){dma_error(7);return 0;}
 u64 first=0x100000ull;
 if(first>0x200000){dma_error(8);return 0;}
 first=(first+4095)&~4095ull;u64 base;
 for(base=first;base+count*4096ull<=0x200000;base+=4096){
  u32 i;
  for(i=0;i<count;i++){
   u64 pa=base+i*4096ull;
   if(!dma_page_allowed(pa)||*(volatile u8 *)(0x10000+(pa>>12))!=1)break;
  }
  if(i==count)break;
 }
 if(base+count*4096ull>0x200000){dma_error(7);return 0;}
 u32 taken=0;
 for(;taken<count;taken++)if(!dma_reserve_many_page(base+taken*4096ull,taken))break;
 if(taken!=count){
  u64 (*release)(u64)=(void *)*(volatile u64 *)0x6160;
  int restored=1;while(taken)if(!release(base+--taken*4096ull))restored=0;
  dma_error(restored?7:9);return 0;
 }
 /* All frames are now exclusively allocated state 2, before any data writes. */
 for(u32 i=0;i<count;i++)*(volatile u8 *)(0x10000+(base>>12)+i)=7;
 clear((volatile u8 *)base,count*4096);
 for(u32 i=0;i<count;i++)d->page[indices[i]]=(struct DmaPage){base+i*4096ull,~0ull};
 u64 handle=(d->nextgen++<<8)|(slot+1);
 d->block[slot]=(struct DmaBlock){handle,base,(u32)bytes,count*4096,4096,1,indices[0],0,count*64,count};
 d->pages+=count;d->active++;d->used+=count*4096;d->error=0;return handle;
}
static int dma_find_owned_pa(u64 pa){
 struct DmaInfo *d=dma_info();
 for(u32 i=0;i<DMA_PAGES;i++)if(d->page[i].pa==pa&&d->page[i].bits==~0ull&&dma_owned(i))return (int)i;
 return -1;
}
static int dma_validate_many(struct DmaBlock *b){
 struct DmaInfo *d=dma_info();
 if(b->span<2||b->span>DMA_PAGES||b->page>=DMA_PAGES||b->unit||b->alignment!=4096||
  (b->pa&4095)||b->capacity!=b->span*4096||b->units!=b->span*64||
  b->requested<=4096||b->requested>b->capacity||b->requested<=b->capacity-4096||
  d->page[b->page].pa!=b->pa)return dma_error(9);
 for(u32 i=0;i<b->span;i++)if(dma_find_owned_pa(b->pa+i*4096ull)<0)return dma_error(9);
 return 1;
}
static int dma_free_many(struct DmaBlock *b){
 struct DmaInfo *d=dma_info();u32 indices[DMA_PAGES],count=b->span;
 /* lookup already checked all ownership. Repeat before zeroing the whole span. */
 if(!dma_validate_many(b))return 0;
 for(u32 i=0;i<count;i++)indices[i]=(u32)dma_find_owned_pa(b->pa+i*4096ull);
 clear((volatile u8 *)b->pa,b->capacity);
 u64 (*release)(u64)=(void *)*(volatile u64 *)0x6160;
 u64 (*reserve)(u64)=(void *)*(volatile u64 *)0x6168;
 u32 done=0;
 for(;done<count;done++){
  u64 pa=b->pa+done*4096ull;*(volatile u8 *)(0x10000+(pa>>12))=2;
  if(!release(pa)){*(volatile u8 *)(0x10000+(pa>>12))=7;break;}
 }
 if(done!=count){
  /* No other CPU/IRQ allocator can race reclamation of the released prefix. */
  for(u32 i=0;i<done;i++){
   u64 pa=b->pa+i*4096ull;
   if(reserve(pa))*(volatile u8 *)(0x10000+(pa>>12))=7;
  }
  return dma_error(9);
 }
 for(u32 i=0;i<count;i++)d->page[indices[i]]=(struct DmaPage){0,0};
 b->state=2;d->pages-=count;d->active--;d->used-=b->capacity;d->error=0;return 1;
}
