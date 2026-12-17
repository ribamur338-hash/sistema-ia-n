/* Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
 * Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
 * Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
 * Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE. */
/* QEMU native integration: real PMM, bounded fault injection only in test blob. */
static u64 dma_state_hash(void){
 const volatile u8 *s=(const volatile u8 *)0x10000;u64 h=0xcbf29ce484222325ull;
 for(u32 i=0;i<262144;i++)h=(h^s[i])*0x100000001b3ull;return h;
}
static int dma_all_bytes(u64 pa,u32 size,u8 value){
 for(u32 i=0;i<size;i++)if(*(volatile u8 *)(pa+i)!=value)return 0;return 1;
}
static void dma_many_tests(Output out){
 struct DmaTests *t=(struct DmaTests *)0x8c000;clear((volatile u8 *)t,4096);t->magic=0x36334d44;
 dma_init();struct DmaInfo *d=dma_info();t->pmm_free_before=*(volatile u64 *)0x6120;u64 original=dma_state_hash();
 u64 h=dma_alloc(5000,4096);const struct DmaBlock *b=dma_query(h);u64 pa=b?b->pa:0;
 dma_test_check(t,b&&b->span==2&&b->requested==5000&&b->capacity==8192&&!(pa&4095));
 dma_test_check(t,b&&dma_validate_many((struct DmaBlock *)b)&&d->pages==2&&d->active==1);
 dma_test_check(t,pa&&dma_all_bytes(pa,8192,0));
 if(pa)for(u32 i=0;i<8192;i++)*(volatile u8 *)(pa+i)=0xa5;
 u64 neighbor=dma_alloc(64,64);const struct DmaBlock *n=dma_query(neighbor);u64 np=n?n->pa:0;
 dma_test_check(t,np&&(np+64<=pa||np>=pa+8192)&&d->pages==3);
 if(np)for(u32 i=0;i<64;i++)*(volatile u8 *)(np+i)=0x5a;
 u64 (*release)(u64)=(void *)*(volatile u64 *)0x6160;
 u64 (*reserve)(u64)=(void *)*(volatile u64 *)0x6168;
 dma_test_check(t,pa&&!release(pa)&&!release(pa+4096)&&dma_query(h));
 dma_test_check(t,!dma_free(pa+4096)&&d->error==4&&dma_query(h));
 dma_test_check(t,!dma_free(h+1)&&d->error==6&&dma_query(h));
 dma_test_check(t,pa&&dma_all_bytes(pa,8192,0xa5));
 dma_test_check(t,dma_free(h)&&d->pages==1&&d->active==1);
 dma_test_check(t,pa&&dma_all_bytes(pa,8192,0)&&np&&dma_all_bytes(np,64,0x5a));
 dma_test_check(t,!dma_free(h)&&d->error==5);
 u64 newer=dma_alloc(8192,4096);
 dma_test_check(t,newer&&newer!=h&&!dma_free(h)&&d->error==6&&dma_query(newer));
 dma_test_check(t,dma_free(newer)&&dma_free(neighbor)&&!d->pages&&!d->active);
 dma_test_check(t,dma_state_hash()==original&&*(volatile u64 *)0x6120==t->pmm_free_before);
 for(u32 pages=2;pages<=8;pages++){
  h=dma_alloc(pages*4096-1,4096);b=dma_query(h);
  dma_test_check(t,b&&b->span==pages&&b->capacity==pages*4096&&dma_validate_many((struct DmaBlock *)b)&&dma_all_bytes(b->pa,b->capacity,0));
  dma_test_check(t,dma_free(h)&&!d->pages&&dma_state_hash()==original);
 }
 h=dma_alloc(32768,4096);dma_test_check(t,h&&d->pages==8);
 dma_test_check(t,!dma_alloc(64,64)&&d->error==7&&d->pages==8);
 dma_test_check(t,dma_free(h)&&!d->pages);
 dma_test_check(t,!dma_alloc(32769,4096)&&d->error==1);
 dma_test_check(t,!dma_alloc(~0ull,4096)&&d->error==1);
 dma_test_check(t,!dma_alloc(4097,64)&&d->error==2);
 dma_test_check(t,!dma_alloc(8192,8192)&&d->error==2);
 /* Force the second reserve to fail: prefix must roll back, no generation consumed. */
 u64 generation=d->nextgen,free_before=*(volatile u64 *)0x6120;
 *(volatile u32 *)0x8c3f0=2;h=dma_alloc(12288,4096);*(volatile u32 *)0x8c3f0=0;
 dma_test_check(t,!h&&d->error==7&&!d->pages&&!d->active&&d->nextgen==generation);
 dma_test_check(t,dma_state_hash()==original&&*(volatile u64 *)0x6120==free_before);
 /* Fragment the eligible low-RAM window by reserving free odd-numbered frames. */
 u64 *held=(u64 *)0x8d000;u32 held_count=0;
 for(u64 frame=0x100000;frame<0x200000;frame+=4096){
  if(((frame>>12)&1)&&dma_page_allowed(frame)&&*(volatile u8 *)(0x10000+(frame>>12))==1&&reserve(frame))held[held_count++]=frame;
 }
 u32 remaining=0;
 for(u64 frame=0x100000;frame<0x200000;frame+=4096)
  if(dma_page_allowed(frame)&&*(volatile u8 *)(0x10000+(frame>>12))==1)remaining++;
 u64 fragmented=dma_state_hash();free_before=*(volatile u64 *)0x6120;
 h=dma_alloc(8192,4096);
 dma_test_check(t,held_count&&remaining>=2&&!h&&d->error==7&&!d->pages);
 dma_test_check(t,dma_state_hash()==fragmented&&*(volatile u64 *)0x6120==free_before);
 for(u32 i=0;i<held_count;i++)release(held[i]);
 dma_test_check(t,dma_state_hash()==original&&*(volatile u64 *)0x6120==t->pmm_free_before);
 /* Ownership fault in the middle of a span must reject free before data writes. */
 h=dma_alloc(12288,4096);b=dma_query(h);pa=b?b->pa:0;
 if(pa)for(u32 i=0;i<12288;i++)*(volatile u8 *)(pa+i)=0x6c;
 if(pa)*(volatile u8 *)(0x10000+(pa>>12)+1)=2;
 dma_test_check(t,pa&&!dma_free(h)&&d->error==9&&dma_all_bytes(pa,12288,0x6c));
 if(pa)*(volatile u8 *)(0x10000+(pa>>12)+1)=7;
 dma_test_check(t,dma_free(h)&&dma_state_hash()==original);
 t->pmm_free_after=*(volatile u64 *)0x6120;
 dma_test_check(t,!d->pages&&!d->active&&!d->used&&t->pmm_free_before==t->pmm_free_after);
 str(out,"DMA TEST checks=");hex(out,t->count,4);str(out," passed=");hex(out,t->passed,4);
 str(out," failed=");hex(out,t->failed,4);out('\n');dma_stats(out);
}
