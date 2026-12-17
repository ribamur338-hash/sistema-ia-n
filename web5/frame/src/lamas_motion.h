/* Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
 * Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
 * Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
 * Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE. */
/* Absolute two-second angular timeline. No frame-count-based timekeeping. */
#pragma clang attribute push (__attribute__((minsize)), apply_to=function)
#define LAMA_CACHE_VA 0x56000000ull
#define LAMA_POLL (*(volatile u32 *)0x9590)
struct LamaCache {u64 magic,pt[48];u32 pages,tables,max_width,width,height;u64 front,back,work;u16 index[512];u8 fraction[512];};
_Static_assert(sizeof(struct LamaCache)<4096,"animation metadata page");
static u64 lama_tsc(void){u32 lo,hi;__asm__ volatile("lfence;rdtsc":"=a"(lo),"=d"(hi)::"memory");return ((u64)hi<<32)|lo;}
static u32 lama_pit(void){u8 lo,hi;__asm__ volatile("outb %0,$0x43"::"a"((u8)0));__asm__ volatile("inb $0x40,%0":"=a"(lo));__asm__ volatile("inb $0x40,%0":"=a"(hi));return lo|((u32)hi<<8);}
static int lama_clock(void){
 if(LM->frequency)return 1;u32 a=1,b,c,d;__asm__ volatile("cpuid":"+a"(a),"=b"(b),"=c"(c),"=d"(d));if(!(d&16)){LM->error=2;return 0;}u32 virtual_cpu=c>>31;
 a=0x80000000;__asm__ volatile("cpuid":"+a"(a),"=b"(b),"=c"(c),"=d"(d));u32 invariant=0;if(a>=0x80000007){a=0x80000007;__asm__ volatile("cpuid":"+a"(a),"=b"(b),"=c"(c),"=d"(d));invariant=(d>>8)&1;}
 if(!invariant&&!virtual_cpu){LM->error=3;return 0;}LM->clock_kind=invariant?1:2;
 a=0;__asm__ volatile("cpuid":"+a"(a),"=b"(b),"=c"(c),"=d"(d));if(a>=0x15){a=0x15;__asm__ volatile("cpuid":"+a"(a),"=b"(b),"=c"(c),"=d"(d));if(a&&b&&c){u64 rate=(u64)c*b/a;if(rate>=1000000&&rate<=10000000000ull){LM->frequency=rate;LM->clock_method=1;return 1;}}}
 u32 previous=lama_pit(),elapsed=0;if(previous>11932){LM->error=4;return 0;}u64 start=lama_tsc();
 for(u32 i=0;i<4000000&&elapsed<59660;i++){u32 now=lama_pit();if(now>11932){LM->error=4;return 0;}elapsed+=previous>=now?previous-now:previous+11932-now;previous=now;}
 u64 cycles=lama_tsc()-start;if(elapsed<59660||!cycles){LM->error=4;return 0;}u64 rate=cycles*1193182/elapsed;if(rate<1000000||rate>10000000000ull){LM->error=4;return 0;}LM->frequency=rate;LM->clock_method=2;return 1;
}
static void lama_cache_free(volatile struct LamaCache *c){
 u64 pd=*(volatile u64 *)0xd020;for(u32 i=0;i<c->pages;i++){u64 p=((volatile u64 *)c->pt[i/512])[i%512]&0x000ffffffffff000ull;*(volatile u8 *)(0x10000+(p>>12))=2;release(p);}
 for(u32 i=0;i<c->tables;i++){((volatile u64 *)pd)[176+i]=0;*(volatile u8 *)(0x10000+(c->pt[i]>>12))=2;release(c->pt[i]);}
 for(u32 i=0;i<c->pages;i++){u64 va=LAMA_CACHE_VA+(u64)i*4096;__asm__ volatile("invlpg (%0)"::"r"(va):"memory");}
 u64 pa=(u64)c;*(volatile u8 *)(0x10000+(pa>>12))=2;release(pa);LM->cache=0;
}
static volatile struct LamaCache *lama_cache(void){return (void *)LM->cache;}
static int lama_cache_prepare(void){
 if(LM->cache)return 1;u32 max=0;for(u32 i=0;i<10;i++){u32 w=lama_left(i+1)-lama_left(i);if(w>max)max=w;}if(max>512)return 0;
 u64 bytes=((u64)S->width*2+max)*S->height*4;u32 pages=(u32)((bytes+4095)/4096),tables=(pages+511)/512;if(tables>48)return 0;
 u64 pd=*(volatile u64 *)0xd020;for(u32 i=0;i<tables;i++)if(((volatile u64 *)pd)[176+i])return 0;
 u64 root=allocate();if(!root)return 0;zero((void *)root,4096);pin71(root);volatile struct LamaCache *c=(void *)root;LM->cache=root;c->max_width=max;c->width=S->width;c->height=S->height;
 for(u32 i=0;i<tables;i++){u64 p=allocate();if(!p){lama_cache_free(c);return 0;}zero((void *)p,4096);pin71(p);c->pt[c->tables++]=p;}
 u32 hint=*(volatile u32 *)0x6150;if(hint<768)*(volatile u32 *)0x6150=768;
 for(u32 i=0;i<pages;i++){u64 p=((u64(*)(void))*(volatile u64 *)0x6158)();if(!p){*(volatile u32 *)0x6150=hint;lama_cache_free(c);return 0;}((volatile u64 *)c->pt[i/512])[i%512]=p|0x8000000000000003ull;c->pages++;pin71(p);}
 *(volatile u32 *)0x6150=hint;for(u32 i=0;i<tables;i++)((volatile u64 *)pd)[176+i]=c->pt[i]|3;
 for(u32 i=0;i<pages;i++){u64 va=LAMA_CACHE_VA+(u64)i*4096;__asm__ volatile("invlpg (%0)"::"r"(va):"memory");}
 c->front=LAMA_CACHE_VA;c->back=c->front+(u64)S->width*S->height*4;c->work=c->back+(u64)S->width*S->height*4;c->magic=0x3145484341434d4cull;
 S->render_target=c->front;lama_base(0,S->width);S->render_target=0;
 const u32 *src=(void *)c->front;u32 *dest=(void *)c->back;u64 count=(u64)S->width*S->height;__asm__ volatile("rep movsl":"+D"(dest),"+S"(src),"+c"(count)::"memory");return 1;
}
static void lama_refresh(u32 id){volatile struct LamaCache *c=lama_cache();if(!c)return;S->render_target=c->back;lama_card(id,12);S->render_target=0;}
static void lama_static(void){hide69();volatile struct LamaCache *c=lama_cache();if(c){lama_refresh(LM->selected);u32 left=lama_left(LM->selected),width=lama_left(LM->selected+1)-left,top=S->height/40,bottom=S->height*85/100;frame_blit(left,top,width,bottom-top,(const u32 *)c->back+(u64)top*S->width+left,S->width);}else lama_card(LM->selected,12);show69();__asm__ volatile("sfence":::"memory");}
static u32 lama_progress(u64 elapsed,u64 duration){return elapsed>=duration?65536:(u32)(elapsed*65536/duration);}
static u32 lama_span(u32 width,u32 progress){
 u32 i=progress>>8,f=progress&255;int32_t v=lama_cosine[i];if(i<256)v=(v*(int32_t)(256-f)+lama_cosine[i+1]*(int32_t)f)/256;if(v<0)v=-v;u32 span=(width*(u32)v+16383)/32767;return span?span:1;
}
static u32 lama_blend(u32 a,u32 b,u32 f){if(!f)return a;if(S->bpp==32&&S->rs==8&&S->gs==8&&S->bs==8){u32 rb=(((a&0xff00ff)*(256-f)+(b&0xff00ff)*f)>>8)&0xff00ff;u32 ga=((((a>>8)&0xff00ff)*(256-f)+((b>>8)&0xff00ff)*f)&0xff00ff00);return rb|ga;}return pack(mix82(unpack82(a),unpack82(b),f));}
static void lama_compose(u32 id,u32 progress){
 volatile struct LamaCache *c=lama_cache();u32 left=lama_left(id),width=lama_left(id+1)-left,span=lama_span(width,progress),offset=(width-span)/2,top=S->height/40,bottom=S->height*85/100,bg=pack(0x07101b);u32 *work=(void *)c->work;
 u32 step=span>1?((width-1)<<16)/(span-1):0;for(u32 i=0;i<span;i++){u32 coordinate=span>1?i*step:(width/2)<<16;c->index[i]=(u16)(coordinate>>16);c->fraction[i]=(u8)(coordinate>>8);}
 const u32 *face=(void *)(progress<32768?c->front:c->back);
 for(u32 y=top;y<bottom;y++){u32 *row=work+(u64)(y-top)*c->max_width;for(u32 x=0;x<width;x++)row[x]=bg;const u32 *src=face+(u64)y*S->width+left;
  for(u32 x=0;x<span;x++){u32 at=c->index[x],next=at+1<width?at+1:at;row[offset+x]=lama_blend(src[at],src[next],c->fraction[x]);}
 }
 frame_blit(left,top,width,bottom-top,work,c->max_width);
}
static void lama_present(u32 progress,u64 sample){
 hide69();lama_compose(LM->old,65536-progress);lama_compose(LM->selected,progress);show69();__asm__ volatile("sfence":::"memory");u64 now=lama_tsc();if(LM->last_present){u32 gap=(u32)((now-LM->last_present)*1000000/LM->frequency);if(gap>LM->max_gap_us)LM->max_gap_us=gap;}LM->last_present=now;LM->presented++;LM->frames++;LM->sample_time=sample;LM->progress=progress;LM->phase=(progress*12+32768)/65536;
}
#pragma clang attribute pop
