/* Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
 * Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
 * Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
 * Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE. */
/* Real allocator/PMM integration test in QEMU; never touches xHCI registers. */
struct DmaTests {u32 magic,count,passed,failed;u32 result[96];u64 pmm_free_before,pmm_free_after;};
static void dma_test_check(struct DmaTests *t,int ok){t->result[t->count++]=ok?1:0;if(ok)t->passed++;else t->failed++;}
static void dma_tests(Output out){
 struct DmaTests *t=(struct DmaTests *)0x8c000;clear((volatile u8 *)t,4096);t->magic=0x36334d44;
 dma_init();struct DmaInfo *d=dma_info();t->pmm_free_before=*(volatile u64 *)0x6120;
 u64 a=dma_alloc(65,64);const struct DmaBlock *b=dma_query(a);
 dma_test_check(t,b&&b->requested==65&&b->capacity==128&&!(b->pa&63));
 u64 pa=b?b->pa:0;u32 pg=b?b->page:0;
 dma_test_check(t,b&&dma_page_allowed(pa&~4095ull)&&*(volatile u8 *)(0x10000+(pa>>12))==7);
 dma_test_check(t,d->pages==1&&d->active==1&&d->used==128);
 dma_test_check(t,dma_init()&&d->pages==1&&d->active==1&&dma_query(a));
 int zero=1;for(u32 i=0;i<128&&pa;i++)if(*(volatile u8 *)(pa+i))zero=0;dma_test_check(t,zero&&pa);
 if(pa)for(u32 i=0;i<128;i++)*(volatile u8 *)(pa+i)=0xa5;
 u64 c=dma_alloc(128,64);const struct DmaBlock *other=dma_query(c);
 dma_test_check(t,other&&other->page==pg&&other->pa>=pa+128&&d->pages==1);
 u64 other_pa=other?other->pa:0;
 if(other_pa)for(u32 i=0;i<128;i++)*(volatile u8 *)(other_pa+i)=0x5a;
 u64 (*plain_free)(u64)=(void *)*(volatile u64 *)0x6160;
 dma_test_check(t,!plain_free(pa&~4095ull)&&*(volatile u8 *)(0x10000+(pa>>12))==7);
 dma_test_check(t,dma_free(a)&&d->pages==1&&d->active==1);
 zero=1;for(u32 i=0;i<128&&pa;i++)if(*(volatile u8 *)(pa+i))zero=0;dma_test_check(t,zero&&pa);
 int intact=1;for(u32 i=0;i<128&&other_pa;i++)if(*(volatile u8 *)(other_pa+i)!=0x5a)intact=0;
 dma_test_check(t,intact&&other_pa);
 dma_test_check(t,!dma_free(a)&&d->error==5);
 u64 next=dma_alloc(64,64);dma_test_check(t,next&&next!=a);
 dma_test_check(t,!dma_free(a)&&d->error==6&&dma_query(next));
 dma_test_check(t,dma_free(next)&&dma_free(c)&&!d->pages&&!d->active);
 dma_test_check(t,*(volatile u64 *)0x6120==t->pmm_free_before);
 dma_test_check(t,!dma_alloc(0,64)&&d->error==1);
 dma_test_check(t,!dma_alloc(~0ull,64)&&d->error==1);
 dma_test_check(t,!dma_alloc(32769,4096)&&d->error==1);
 dma_test_check(t,!dma_alloc(64,0)&&d->error==2);
 dma_test_check(t,!dma_alloc(64,96)&&d->error==2);
 dma_test_check(t,!dma_alloc(64,8192)&&d->error==2);
 dma_test_check(t,!dma_free(0)&&d->error==4);
 dma_test_check(t,!dma_free(0x100000)&&d->error==4); /* kernel PA is not a handle */
 dma_test_check(t,!dma_query(0x141)&&d->error==4); /* index >64 */
 u64 page=dma_alloc(4096,4096);b=dma_query(page);
 dma_test_check(t,b&&b->capacity==4096&&!(b->pa&4095));
 dma_test_check(t,dma_free(page)&&!d->pages);
 u64 handles[64];for(u32 i=0;i<64;i++)handles[i]=dma_alloc(64,64);
 dma_test_check(t,d->active==64&&d->pages==1);
 u64 free_before=*(volatile u64 *)0x6120;
 dma_test_check(t,!dma_alloc(64,64)&&d->error==3&&*(volatile u64 *)0x6120==free_before);
 for(u32 i=0;i<64;i++)dma_free(handles[i]);
 dma_test_check(t,!d->pages&&!d->active&&*(volatile u64 *)0x6120==t->pmm_free_before);
 for(u32 i=0;i<8;i++)handles[i]=dma_alloc(4096,4096);
 dma_test_check(t,d->active==8&&d->pages==8);
 free_before=*(volatile u64 *)0x6120;
 dma_test_check(t,!dma_alloc(64,64)&&d->error==7&&*(volatile u64 *)0x6120==free_before);
 for(u32 i=0;i<8;i++)dma_free(handles[i]);
 dma_test_check(t,!d->pages&&!d->active&&*(volatile u64 *)0x6120==t->pmm_free_before);
 for(u32 align=64;align<=4096;align*=2){
  u64 h=dma_alloc(1,align);b=dma_query(h);
  dma_test_check(t,b&&b->capacity==align&&!(b->pa&(align-1))&&dma_free(h));
 }
 dma_test_check(t,!dma_page_allowed(0x100000)&&!dma_page_allowed(0x8b000)&&!dma_page_allowed(0x200000));
 u64 (*api_alloc)(u64,u64)=(void *)d->alloc_api;
 const struct DmaBlock *(*api_query)(u64)=(void *)d->query_api;
 u32 (*api_free)(u64)=(void *)d->free_api;
 struct DmaInfo *(*api_info)(void)=(void *)d->info_api;
 u64 public_handle=api_alloc(64,64);
 dma_test_check(t,public_handle&&api_query(public_handle)&&api_info()==d&&api_free(public_handle));
 t->pmm_free_after=*(volatile u64 *)0x6120;
 dma_test_check(t,t->pmm_free_after==t->pmm_free_before&&!d->active&&!d->pages&&!d->used);
 str(out,"DMA TEST checks=");hex(out,t->count,4);str(out," passed=");hex(out,t->passed,4);
 str(out," failed=");hex(out,t->failed,4);out('\n');dma_stats(out);
}
