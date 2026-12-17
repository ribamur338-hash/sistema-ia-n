/* Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
 * Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
 * Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
 * Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE. */
/* SYSTEM AI RAM observer. Freestanding x86-64; no kernel calls or provider writes.
 * Caller excludes IRQ. Only the RAM snapshot and reserved hardware descriptor change.
 */
typedef unsigned char u8;
typedef unsigned short u16;
typedef unsigned int u32;
typedef unsigned long long u64;
#define BAD 0xffffffffu
#define LIMIT 0x40000000ull
#define PAGE 4096ull
#define CAP 262144u
#define MAGIC 0x314d524941535953ull /* SYSAIRM1 */
struct Entry {u64 base,length;u32 type,attr;};
struct ECounts {u64 usable,nonusable,low,above,fragment,eligible;};
struct Ram41 {
 u64 magic;u16 version,size;u32 flags,error,page_size;u64 sample;
 u64 usable,nonusable,low,above,fragment,eligible;
 u64 managed,free,occupied,reserved_pmm,assigned,unmanaged,reserved_total,limit,protected_outside;
 u64 states[8];
 u32 usable_bp,managed_bp,unmanaged_bp,occupied_bp,free_bp,reserved_pmm_bp,assigned_bp,reserved_total_bp,protected_bp,above_bp;
 u32 e820_error,pmm_error;u8 reserved264[248];
};
_Static_assert(sizeof(struct Entry)==24,"E820 stride");
_Static_assert(sizeof(struct Ram41)==512,"RAM snapshot size");
static volatile struct Ram41 *info(void){return (volatile struct Ram41 *)0x8f200;}
static void zero(volatile void *p,u32 n){volatile u8 *b=p;while(n--)*b++=0;}
#ifdef RAM41_TEST
static void copy(volatile void *to,const volatile void *from,u32 n){volatile u8 *d=to;const volatile u8 *s=from;while(n--)*d++=*s++;}
#endif
static u32 basis(u64 part,u64 whole){
 if(!whole||part>whole)return BAD;
 u64 q,r;__asm__ volatile("mulq %3; divq %4":"=&a"(q),"=&d"(r):"0"(part),"r"(10000ull),"r"(whole):"cc");return (u32)q;
}
/* Enabled, nonempty entries must be sorted, disjoint, nonwrapping, for all types. */
static u32 e820_count(const volatile struct Entry *entry,u32 count,struct ECounts *out){
 zero(out,sizeof(*out));u64 previous=0;
 if(!count||count>128)return 1;
 for(u32 i=0;i<count;i++){
  u64 base=entry[i].base,len=entry[i].length;
  if(!(entry[i].attr&1)||!len)continue;
  u64 end=base+len;if(end<base||base<previous)return 2;previous=end;
  if(entry[i].type!=1){if(out->nonusable+len<out->nonusable)return 3;out->nonusable+=len;continue;}
  if(out->usable+len<out->usable)return 3;out->usable+=len;
  if(base<0x100000){u64 upper=end<0x100000?end:0x100000;out->low+=upper-base;}
  if(end>LIMIT){u64 lower=base>LIMIT?base:LIMIT;out->above+=end-lower;}
  u64 lo=base<0x100000?0x100000:base,hi=end>LIMIT?LIMIT:end;
  if(lo>=hi)continue;
  lo=(lo+PAGE-1)&~(PAGE-1);hi&=~(PAGE-1);
  if(lo<hi)out->eligible+=hi-lo;
 }
 out->fragment=out->usable-out->low-out->above-out->eligible;
 return 0;
}
static u32 read_e820(struct ECounts *totals,u32 *count){
 const volatile u8 *h=(const volatile u8 *)0x5000;
 if(*(const volatile u32 *)h!=0x30323845u||*(const volatile u16 *)(h+6)!=1||
    *(const volatile u16 *)(h+8)!=24||*(const volatile u16 *)(h+10)!=128)return 4;
 *count=*(const volatile u16 *)(h+4);return e820_count((const volatile struct Entry *)0x5010,*count,totals);
}
/* Read-only scan; unknown ownership codes or counter disagreement fail closed. */
static u32 read_pmm(volatile struct Ram41 *r,u32 map_valid,u32 count,u32 *coverage){
 const volatile u8 *p=(const volatile u8 *)0x6100;
 if(*(const volatile u64 *)p!=0x4d4d504941535953ull||*(const volatile u32 *)(p+8)!=0x00800001u||
    !(*(const volatile u32 *)(p+12)&1)||*(const volatile u32 *)(p+16)!=PAGE||
    *(const volatile u32 *)(p+20)!=CAP||*(const volatile u64 *)(p+48)!=0x10000||
    *(const volatile u64 *)(p+56)!=CAP||*(const volatile u64 *)(p+64)!=LIMIT||
    *(const volatile u64 *)(p+72)!=0x100000)return 1;
 u64 m=*(const volatile u64 *)(p+24),f=*(const volatile u64 *)(p+32),o=*(const volatile u64 *)(p+40);
 if(m>CAP||f>m||o>m||f+o!=m)return 2;
 const volatile u8 *state=(const volatile u8 *)0x10000;
 const volatile struct Entry *entry=(const volatile struct Entry *)0x5010;
 u32 next=0;u64 begin=0,end=0;*coverage=1;
 for(u32 i=0;i<CAP;i++){
  u32 s=state[i];if(s>7)return 3;r->states[s]++;
  if(!s)continue;
  if(i<256)return 4;
  if(map_valid){
   u64 pa=(u64)i*PAGE;
   while(end<=pa&&next<count){
    u32 k=next++;if(!(entry[k].attr&1)||!entry[k].length||entry[k].type!=1)continue;
    begin=entry[k].base;end=begin+entry[k].length;
   }
   if(pa<begin||pa+PAGE>end)*coverage=0;
  }
 }
 u64 got=0;for(u32 s=1;s<8;s++)got+=r->states[s];
 if(got!=m||r->states[1]!=f||got-r->states[1]!=o)return 5;
 r->managed=m*PAGE;r->free=f*PAGE;r->occupied=o*PAGE;
 r->reserved_pmm=(r->states[3]+r->states[5]+r->states[6])*PAGE;
 r->assigned=o*PAGE-r->reserved_pmm;
 return 0;
}
static const volatile struct Ram41 *update(void){
 volatile struct Ram41 *r=info();u64 seq=r->magic==MAGIC?r->sample+1:1;
 zero(r,512);r->magic=MAGIC;r->version=1;r->size=512;r->page_size=4096;r->sample=seq;r->limit=LIMIT;
 volatile u32 *bp=&r->usable_bp;for(u32 i=0;i<10;i++)bp[i]=BAD;
 struct ECounts e;u32 count=0,coverage=0;r->e820_error=read_e820(&e,&count);
 if(!r->e820_error){
  r->flags|=1;r->usable=e.usable;r->nonusable=e.nonusable;r->low=e.low;r->above=e.above;
  r->fragment=e.fragment;r->eligible=e.eligible;r->protected_outside=e.low+e.fragment;
  r->usable_bp=basis(e.usable,e.usable);r->protected_bp=basis(r->protected_outside,e.usable);r->above_bp=basis(e.above,e.usable);
 }else r->error|=1;
 r->pmm_error=read_pmm(r,r->flags&1,count,&coverage);
 if(!r->pmm_error){
  r->flags|=2;r->occupied_bp=basis(r->occupied,r->managed);r->free_bp=basis(r->free,r->managed);
  r->reserved_pmm_bp=basis(r->reserved_pmm,r->managed);r->assigned_bp=basis(r->assigned,r->managed);
 }else{r->error|=2;zero(r->states,sizeof(r->states));}
 if((r->flags&3)==3){
  if(coverage&&r->managed==r->eligible&&r->managed<=r->usable){
   r->flags|=4;r->unmanaged=r->usable-r->managed;r->reserved_total=r->reserved_pmm+r->protected_outside;
   r->managed_bp=basis(r->managed,r->usable);r->unmanaged_bp=basis(r->unmanaged,r->usable);
   r->reserved_total_bp=basis(r->reserved_total,r->usable);
  }else r->error|=4;
 }
 /* Additive 40-byte descriptor in the hardware v1 reserved tail. */
 volatile u8 *d=(volatile u8 *)(0x6600+472);zero(d,40);
 *(volatile u64 *)d=0x3134524941535953ull; /* SYSAIR41 */
 *(volatile u32 *)(d+8)=0x02000001u;*(volatile u32 *)(d+12)=r->flags;
 *(volatile u64 *)(d+16)=0x8f200;*(volatile u64 *)(d+24)=r->sample;
 volatile u32 *flags=(volatile u32 *)(0x6600+232);*flags&=~32u;
 if(r->flags==7&&r->usable&&r->managed)*flags|=32;
 return r;
}
#ifdef RAM41_TEST
static void tests(void);
#endif
__attribute__((section(".text.entry"))) const volatile struct Ram41 *ram41_run(u64 mode){
#ifdef RAM41_TEST
 if(mode==1){tests();return info();}
#else
 (void)mode;
#endif
 return update();
}
#ifdef RAM41_TEST
static volatile u32 *test_header(void){return (volatile u32 *)0x8d000;}
static void check(int ok){volatile u32 *t=test_header();u32 n=t[2]++;t[6+n]=ok?1:0;if(ok)t[3]++;else t[4]++;}
static void snapshot(u32 offset){copy((volatile void *)(0x8d000ull+offset),info(),512);}
static void tests(void){
 zero((volatile void *)0x8d000,4096);*(volatile u64 *)0x8d000=0x54535431344d4152ull;
 static const struct Entry map[]={
  {0,0x9f000,1,1},{0x9f000,0x61000,2,1},{0x100003,0x3002,1,1},
  {LIMIT,0x3000,1,1},{0x50000000,0x100000,2,1},{0,~0ull,1,0}};
 struct ECounts e;u32 err=e820_count(map,6,&e);
 check(!err&&e.usable==0x9f000+0x3002+0x3000);
 check(e.low==0x9f000&&e.above==0x3000&&e.eligible==8192&&e.fragment==0x1002);
 check(e.nonusable==0x61000+0x100000&&e.usable==e.low+e.above+e.fragment+e.eligible);
 struct Entry overlap[2]={{0,8192,1,1},{4096,8192,2,1}};check(e820_count(overlap,2,&e)!=0);
 struct Entry wrap={~0ull-15,32,1,1};check(e820_count(&wrap,1,&e)!=0);
 check(e820_count(map,0,&e)!=0&&e820_count(map,129,&e)!=0);
 check(basis(1,3)==3333&&basis(0,7)==0&&basis(7,7)==10000);
 check(basis(0,0)==BAD&&basis(2,1)==BAD);
 check(basis(~0ull-1,~0ull)==9999);
 update();snapshot(256);check(info()->flags==7&&info()->error==0);
 check(info()->managed==info()->free+info()->occupied&&info()->occupied==info()->reserved_pmm+info()->assigned);
 check(info()->usable==info()->free+info()->assigned+info()->reserved_total+info()->above);
 volatile u64 *free=(volatile u64 *)0x6120;u64 oldfree=*free;*free=oldfree+1;
 update();snapshot(768);check(!(info()->flags&2)&&info()->pmm_error&&info()->free_bp==BAD);*free=oldfree;
 volatile u16 *status=(volatile u16 *)0x5006;u16 oldstatus=*status;*status=2;
 update();snapshot(1280);check(!(info()->flags&1)&&(info()->flags&2)&&info()->reserved_total_bp==BAD);*status=oldstatus;
 volatile struct Entry *real=(volatile struct Entry *)0x5010;u32 count=*(volatile u16 *)0x5004,k=0;
 for(;k<count;k++)if(real[k].type==1&&real[k].attr&1&&real[k].base>=0x100000&&real[k].length>=8192)break;
 if(k<count){u64 length=real[k].length;real[k].length-=4096;update();snapshot(1792);check(info()->flags==3&&(info()->error&4)&&info()->managed_bp==BAD);real[k].length=length;}else check(0);
 volatile u8 *state=(volatile u8 *)0x10000;u32 page=256;while(page<CAP&&state[page]!=1)page++;
 if(page<CAP){state[page]=8;update();snapshot(2304);check(!(info()->flags&2)&&info()->pmm_error==3);state[page]=1;}else check(0);
 update();snapshot(2816);check(info()->flags==7&&!info()->error&&info()->free==oldfree*PAGE);
}
#endif
