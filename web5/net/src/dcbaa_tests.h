/* Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
 * Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
 * Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
 * Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE. */
/* QEMU native tests use the actual DMA allocator and PMM. */
static void dcbaa_tests(Output out){
 struct DmaTests *t=(struct DmaTests *)0x8c000;clear((volatile u8 *)t,4096);t->magic=0x36334d44;
 dma_init();dcbaa_init();struct DmaInfo *d=dma_info();u64 original=dma_state_hash();
 t->pmm_free_before=*(volatile u64 *)0x6120;
 u32 sizes[3]={1,64,255};
 for(u32 k=0;k<3;k++){
  u32 slots=sizes[k];dma_test_check(t,dcbaa_create_slots(0,0x30,slots));
  const struct Dcbaa *r=dcbaa_query(0);u64 pa=r?r->pa:0,h=r?r->handle:0;u32 cap=r?r->capacity:0;
  dma_test_check(t,r&&r->entries==slots+1&&r->bytes==(slots+1)*8&&cap>=r->bytes&&!(pa&63));
  dma_test_check(t,pa&&dma_all_bytes(pa,cap,0)&&*(volatile u8 *)(0x10000+(pa>>12))==7);
  u64 allocations=d->allocs;dma_test_check(t,dcbaa_create_slots(0,0x30,slots)&&d->allocs==allocations&&dcbaa_info()->table[0].handle==h);
  dma_test_check(t,!dma_free(h)&&d->error==12&&dcbaa_query(0));
  dma_test_check(t,dcbaa_free(0)&&!dcbaa_info()->table[0].pa&&!dcbaa_info()->table[0].handle);
  dma_test_check(t,pa&&dma_all_bytes(pa,cap,0)&&!d->pages&&!d->active&&dma_state_hash()==original);
  dma_test_check(t,!dcbaa_free(0)&&dcbaa_info()->table[0].error==4);
 }
 dma_test_check(t,!dcbaa_create_slots(0,0x30,0)&&dcbaa_info()->table[0].error==1);
 dma_test_check(t,!dcbaa_create_slots(0,0x30,256)&&dcbaa_info()->table[0].error==1);
 dma_test_check(t,!dcbaa_create(16)&&!dcbaa_free(16)&&!dcbaa_query(16));
 dcbaa_create_slots(0,0x30,64);struct Dcbaa *r=&dcbaa_info()->table[0];u64 handle=r->handle,pa=r->pa;
 dma_test_check(t,!dcbaa_create_slots(0,0x31,64)&&r->error==6&&r->handle==handle);
 dma_test_check(t,!dcbaa_create_slots(0,0x30,63)&&r->error==6&&r->handle==handle);
 u64 neighbor=dma_alloc(64,64);const struct DmaBlock *n=dma_query(neighbor);u64 np=n?n->pa:0;
 if(np)for(u32 i=0;i<64;i++)*(volatile u8 *)(np+i)=0x5a;
 *(volatile u64 *)pa=0x1234;
 dma_test_check(t,!dcbaa_query(0)&&r->error==5&&!r->zero);
 dma_test_check(t,!dcbaa_create_slots(0,0x30,64)&&*(volatile u64 *)pa==0x1234);
 u32 saved_capacity=r->capacity;r->capacity-=64;
 dma_test_check(t,!dcbaa_query(0)&&r->error==3&&dma_query(handle));r->capacity=saved_capacity;
 r->pa=pa+1;dma_test_check(t,!dcbaa_free(0)&&r->error==3&&*(volatile u64 *)pa==0x1234);r->pa=pa;
 /* Corrupt software PA only: release must fail before touching either buffer. */
 r->pa=pa+64;dma_test_check(t,!dcbaa_free(0)&&r->error==3&&dma_query(handle));r->pa=pa;
 dma_test_check(t,dcbaa_free(0)&&np&&dma_all_bytes(np,64,0x5a)&&dma_all_bytes(pa,576,0));
 dma_test_check(t,dma_free(neighbor)&&dma_state_hash()==original);
 u64 handles[64];for(u32 i=0;i<64;i++)handles[i]=dma_alloc(64,64);
 u64 before=*(volatile u64 *)0x6120;dma_test_check(t,!dcbaa_create_slots(0,0x30,64)&&r->error==2&&*(volatile u64 *)0x6120==before);
 for(u32 i=0;i<64;i++)dma_free(handles[i]);
 dma_test_check(t,dma_state_hash()==original&&!d->active&&!d->pages);
 for(u32 i=0;i<16;i++)dcbaa_create_slots(i,0x30+i,255);
 dma_test_check(t,d->active==16&&d->pages==8);
 for(u32 i=0;i<16;i++)dma_test_check(t,dcbaa_query(i)&&dcbaa_free(i));
 int (*create_api)(u32)=(void *)dcbaa_info()->create_api;
 const struct Dcbaa *(*query_api)(u32)=(void *)dcbaa_info()->query_api;
 int (*free_api)(u32)=(void *)dcbaa_info()->free_api;
 const struct Native *native=(const struct Native *)0x5a040;
 dma_test_check(t,create_api(0)&&query_api(0)&&query_api(0)->maxslots==(native->caps[1]&255)&&free_api(0));
 t->pmm_free_after=*(volatile u64 *)0x6120;
 dma_test_check(t,!d->pages&&!d->active&&!d->used&&dma_state_hash()==original&&t->pmm_free_before==t->pmm_free_after);
 str(out,"DMA TEST checks=");hex(out,t->count,4);str(out," passed=");hex(out,t->passed,4);str(out," failed=");hex(out,t->failed,4);out('\n');
}
