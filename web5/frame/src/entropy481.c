/* Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
 * Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
 * Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
 * Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE. */
/* Virtio entropy over transitional PCI legacy I/O. No guest PRNG or mixing.
 * Only device-written octets count as available. One descriptor in flight.
 * QEMU/host backend is a trust boundary, not authenticated by PCI identity.
 */
#include "../include/entropy481.h"
#include "net45_stack.h"
typedef uint64_t u64;typedef uint32_t u32;typedef uint16_t u16;typedef uint8_t u8;
typedef void (*Output)(unsigned);
struct R481 {
 struct Entropy481Info n;u32 saved_command,owned,configured,head,tail,used,avail,busy;
 u8 pool[512];
};
_Static_assert(sizeof(struct R481)<=2048,"unused protected xHCI metadata tail");
static volatile struct R481 *ctx(void){return (void *)SYSAI_ENTROPY481_ADDRESS;}
static u8 in8(u16 p){u8 x;__asm__ volatile("inb %1,%0":"=a"(x):"d"(p));return x;}
static u16 in16(u16 p){u16 x;__asm__ volatile("inw %1,%0":"=a"(x):"d"(p));return x;}
static u32 in32(u16 p){u32 x;__asm__ volatile("inl %1,%0":"=a"(x):"d"(p));return x;}
static void out8(u16 p,u8 x){__asm__ volatile("outb %0,%1"::"a"(x),"d"(p));}
static void out16(u16 p,u16 x){__asm__ volatile("outw %0,%1"::"a"(x),"d"(p));}
static void out32(u16 p,u32 x){__asm__ volatile("outl %0,%1"::"a"(x),"d"(p));}
static void fence(void){__asm__ volatile("mfence":::"memory");}
static void wipe(volatile void *p,u32 n){volatile u8 *b=p;while(n--)*b++=0;}
static u32 cfg_at(u32 bdf,u32 off){u32 old=in32(0xcf8);out32(0xcf8,0x80000000|(bdf<<8)|off);u32 x=in32(0xcfc);out32(0xcf8,old);return x;}
static u32 cfg(u32 off){return cfg_at(ctx()->n.bdf,off);}
static void command(u16 v){u32 old=in32(0xcf8);out32(0xcf8,0x80000004|(ctx()->n.bdf<<8));out16(0xcfc,v);out32(0xcf8,old);}
static int live(void){return cfg(0)==0x10051af4&&(cfg(0x10)&~3u)==ctx()->n.io;}
static u64 ticks(void){return *(volatile u64 *)0x8f020;}
static int err(u32 e){ctx()->n.error=e;return 0;}
static int mapped(u64 p,u32 n){
 if(p<0x1000||p>=0x200000||n>0x200000-p)return 0;
 for(u64 a=p&~4095ull;a<p+n;a+=4096){u64 e=*(volatile u64 *)(0x4000+(a>>12)*8);if((e&7)!=3||(e&0x000ffffffffff000ull)!=a)return 0;}return 1;
}
static int output_valid(u64 p,u32 n){
 volatile struct R481 *c=ctx();if(!n||n>256||!mapped(p,n))return 0;
 if(p<SYSAI_ENTROPY481_ADDRESS+2048ull&&p+n>SYSAI_ENTROPY481_ADDRESS)return 0;
 if(c->n.queue_pa&&p<c->n.queue_pa+12288&&p+n>c->n.queue_pa)return 0;
 return 1;
}
static int release(void){
 volatile struct R481 *c=ctx();int ok=1;
 for(u32 i=0;i<3;i++)if(c->owned&(1u<<i)){
  u64 pa=c->n.queue_pa+i*4096;wipe((void *)pa,4096);
  if(((int(*)(u64))*(volatile u64 *)0x6160)(pa))c->owned&=~(1u<<i);else ok=0;
 }
 if(!c->owned)c->n.queue_pa=0;return ok;
}
static int quiesce(void){
 volatile struct R481 *c=ctx();c->n.available=0;c->head=c->tail=0;wipe(c->pool,512);
 if(c->configured){
  if(!live())return err(R481_DMA_RETAINED);
  command((u16)cfg(4)&~4u);if(cfg(4)&4)return err(R481_DMA_RETAINED);
  out8(c->n.io+18,0);u32 wait=1000;while(in8(c->n.io+18)&&--wait)__asm__ volatile("pause");
  out16(c->n.io+14,0);if(!wait||in32(c->n.io+8))return err(R481_DMA_RETAINED);
  fence();c->configured=0;c->n.pending=0;
 }
 if(!release())return err(R481_DMA_RETAINED);
 if(c->n.io&&live())command(c->saved_command);return 1;
}
static int fail(u32 e){volatile struct R481 *c=ctx();c->n.failures++;c->n.state=R481_FAILED;if(quiesce())c->n.error=e;return 0;}
static int allocate(void){
 volatile struct R481 *c=ctx();
 if(*(volatile u64 *)0x6100!=0x4d4d504941535953ull||!(*(volatile u32 *)0x610c&1))return 0;
 for(u64 p=0x100000;p<=0x1fd000;p+=4096){
  volatile u8 *s=(void *)(0x10000+(p>>12));if(s[0]!=1||s[1]!=1||s[2]!=1||!mapped(p,12288))continue;
  c->n.queue_pa=p;
  for(u32 i=0;i<3;i++){if(!((int(*)(u64))*(volatile u64 *)0x6168)(p+i*4096)){release();return 0;}c->owned|=1u<<i;}
  wipe((void *)p,12288);return 1;
 }return 0;
}
static int find_source(void){
 volatile struct R481 *c=ctx();const volatile u8 *p=(void *)0x59000;
 if(*(const volatile u64 *)p!=0x4943504941535953ull||*(const volatile u32 *)(p+8)!=0x00400001||!*(const volatile u32 *)(p+56))return err(R481_INVENTORY);
 u32 count=*(const volatile u32 *)(p+12);if(count>128||*(const volatile u32 *)(p+20))return err(R481_INVENTORY);
 int modern=0;for(u32 i=0;i<count;i++){const volatile u8 *r=p+64+i*16;u32 id=*(const volatile u32 *)(r+4);
  if(id==0x10441af4)modern=1;if(id!=0x10051af4)continue;
  if(r[2]>7||r[1]>31||(r[3]&127))return err(R481_PCI);c->n.bdf=((u32)r[0]<<8)|((u32)r[1]<<3)|r[2];
  if(cfg(0)!=id||(cfg(0x2c)>>16)!=4)return err(R481_PCI);return 1;
 }return err(modern?R481_UNSUPPORTED:R481_NO_SOURCE);
}
static int post(void){
 volatile struct R481 *c=ctx();if(c->n.pending||c->n.available>256)return 1;
 u64 q=c->n.queue_pa;wipe((void *)(q+8192),256);
 *(volatile u64 *)q=q+8192;*(volatile u32 *)(q+8)=256;*(volatile u16 *)(q+12)=2;*(volatile u16 *)(q+14)=0;
 volatile u16 *av=(void *)(q+c->n.queue_size*16);av[0]=1;av[2+(c->avail&(c->n.queue_size-1))]=0;
 fence();c->avail=(u16)(c->avail+1);av[1]=c->avail;fence();c->n.pending=1;c->n.deadline=c->n.ticks+1000;out16(c->n.io+16,0);return 1;
}
static int __attribute__((used,noinline)) r481_init_impl(void){
 volatile struct R481 *c=ctx();if(c->n.state==R481_READY||c->n.state==R481_WAIT)return 1;if(c->owned||c->configured)return err(R481_DMA_RETAINED);
 c->n.error=0;c->n.state=R481_ABSENT;c->n.io=c->n.queue_size=c->n.source=c->n.pending=c->n.available=0;c->used=c->avail=c->head=c->tail=0;c->n.ticks=ticks();c->n.generation++;
 if(!find_source())return 0;u32 bar=cfg(0x10);if(!(bar&1)||(bar&~3u)<0x1000||(bar&~3u)>0xffe0)return fail(R481_PCI);
 c->n.io=bar&~3u;c->saved_command=cfg(4)&65535;command(c->saved_command|1);if(!(cfg(4)&1))return fail(R481_PCI);
 if(in8(c->n.io+18)||in32(c->n.io+8)){command(c->saved_command);return err(R481_BUSY);}
 /* Own only an inert device. No MSI-X: legacy offsets 0..19 apply. */
 if((cfg(0x34)&255)){u32 off=cfg(0x34)&255;u32 seen=0;for(u32 i=0;off&&i<48;i++){
  if(off<0x40||off>0xfc||(off&3))return fail(R481_PCI);u32 cap=cfg(off);if((cap&255)==0x11&&(cap&(1u<<31)))return fail(R481_UNSUPPORTED);u32 next=(cap>>8)&255;if(next==off)return fail(R481_PCI);off=next;seen++;if(seen==48&&off)return fail(R481_PCI);
 }}
 out8(c->n.io+18,0);c->configured=1;out8(c->n.io+18,1);out8(c->n.io+18,3);out32(c->n.io+4,0);out16(c->n.io+14,0);
 u32 n=in16(c->n.io+12);if(!n||n>128||(n&(n-1))||in32(c->n.io+8))return fail(R481_QUEUE);c->n.queue_size=n;
 if(!allocate())return fail(R481_MEMORY);out32(c->n.io+8,(u32)(c->n.queue_pa>>12));if(in32(c->n.io+8)!=(c->n.queue_pa>>12))return fail(R481_QUEUE);
 command(c->saved_command|5);if((cfg(4)&5)!=5)return fail(R481_PCI);out8(c->n.io+18,7);if(in8(c->n.io+18)!=7)return fail(R481_DEVICE);
 c->n.source=1;c->n.state=R481_WAIT;post();return 1;
}
static int __attribute__((used,noinline)) r481_poll_impl(void){
 volatile struct R481 *c=ctx();c->n.ticks=ticks();if(c->n.state!=R481_READY&&c->n.state!=R481_WAIT)return 0;
 if(!live()||(cfg(4)&5)!=5||in8(c->n.io+18)!=7)return fail(R481_DEVICE);
 if(c->owned!=7||!c->n.queue_pa)return fail(R481_MEMORY);
 volatile u16 *used=(void *)(c->n.queue_pa+4096);u16 ix=used[1];fence();u16 difference=(u16)(ix-(u16)c->used);
 if(difference){
  if(!c->n.pending||difference!=1)return fail(R481_QUEUE);u32 slot=c->used&(c->n.queue_size-1);volatile u32 *e=(void *)(c->n.queue_pa+4100+slot*8);u32 id=e[0],len=e[1];
  if(id||!len||len>256||len>512-c->n.available)return fail(R481_QUEUE);
  const volatile u8 *data=(void *)(c->n.queue_pa+8192);for(u32 i=0;i<len;i++){c->pool[c->tail]=data[i];c->tail=(c->tail+1)&511;}
  c->n.available+=len;c->n.received+=len;c->used=(u16)(c->used+1);c->n.pending=0;wipe((void *)data,256);(void)in8(c->n.io+19);
 }
 if(c->n.pending&&c->n.ticks>=c->n.deadline)return fail(R481_TIMEOUT);
 post();c->n.state=c->n.available?R481_READY:R481_WAIT;return 1;
}
static int __attribute__((used,noinline)) r481_get_impl(u8 *out,u32 n){
 volatile struct R481 *c=ctx();c->n.requests++;if(!output_valid((u64)out,n))return err(R481_ARGUMENT);
 r481_poll_impl();if(c->n.state!=R481_READY&&c->n.state!=R481_WAIT)return 0;
 if(c->n.available<n)return err(R481_AGAIN);
 for(u32 i=0;i<n;i++){out[i]=c->pool[c->head];c->pool[c->head]=0;c->head=(c->head+1)&511;}
 c->n.available-=n;c->n.delivered+=n;c->n.error=0;post();c->n.state=c->n.available?R481_READY:R481_WAIT;return 1;
}
static int __attribute__((used,noinline)) r481_stop_impl(void){volatile struct R481 *c=ctx();if(!quiesce()){c->n.state=R481_FAILED;return 0;}c->n.state=R481_STOPPED;c->n.error=0;c->n.source=0;c->n.generation++;return 1;}
#define GATE(name,args) __attribute__((naked)) static int name args {__asm__(N45_GATE(#name "_impl"));}
GATE(r481_init,(void))
GATE(r481_get,(u8 *p __attribute__((unused)),u32 n __attribute__((unused))))
GATE(r481_poll,(void))
GATE(r481_stop,(void))
static const volatile struct Entropy481Info *r481_info(void){return &ctx()->n;}
static void prepare(void){volatile struct R481 *c=ctx();if(c->n.magic==SYSAI_ENTROPY481_MAGIC)return;wipe(c,sizeof(*c));c->n.magic=SYSAI_ENTROPY481_MAGIC;c->n.version=1;c->n.size=sizeof(c->n);c->n.init_api=(u64)r481_init;c->n.get_api=(u64)r481_get;c->n.poll_api=(u64)r481_poll;c->n.stop_api=(u64)r481_stop;c->n.info_api=(u64)r481_info;}
static void text(Output o,const char *s){while(*s)o(*s++);}
static void number(Output o,u64 x){char b[24];u32 n=0;do{b[n++]='0'+x%10;x/=10;}while(x);while(n)o(b[--n]);}
static int eq(const char *a,const char *b){while(*a&&*a==*b){a++;b++;}return *a==*b;}
static void show(Output o){volatile struct Entropy481Info *n=&ctx()->n;text(o,"RNG estado=");number(o,n->state);text(o," error=");number(o,n->error);text(o," disponibles=");number(o,n->available);text(o," pendientes=");number(o,n->pending);text(o," recibidos/entregados=");number(o,n->received);o('/');number(o,n->delivered);text(o," fallos=");number(o,n->failures);o('\n');}
static void console(Output o){
 const char *p=(void *)0x61080;volatile struct R481 *c=ctx();
 if(eq(p,"rng")){show(o);return;}if(eq(p,"rng init")){r481_init();show(o);return;}if(eq(p,"rng stop")){r481_stop();show(o);return;}
 if(p[0]=='r'&&p[1]=='n'&&p[2]=='g'&&p[3]==' '&&p[4]=='g'&&p[5]=='e'&&p[6]=='t'&&p[7]==' '){
  u32 n=0,k=8;while(p[k]>='0'&&p[k]<='9'&&n<1000)n=n*10+p[k++]-'0';if(k==8||p[k]||n>1000){text(o,"Uso: rng get N (1..256)\n");return;}
  u8 out[256];for(u32 i=0;i<256;i++)out[i]=0xa5;int ok=((SysaiEntropyGet)c->n.get_api)(out,n);
  text(o,"RNG get ok=");number(o,ok);text(o," n=");number(o,n);text(o," datos=");
  if(ok){const char *h="0123456789abcdef";for(u32 i=0;i<n;i++){o(h[out[i]>>4]);o(h[out[i]&15]);}}
  else {int intact=1;for(u32 i=0;i<256;i++)if(out[i]!=0xa5)intact=0;text(o,intact?"sin modificar":"ERROR buffer");}
  wipe(out,256);o('\n');show(o);return;
 }text(o,"rng | rng init | rng get N | rng stop\n");
}
static u64 __attribute__((used,noinline)) r481_run_impl(Output o,u64 mode){prepare();if(mode==1)r481_poll_impl();else if(mode==2&&o)console(o);return (u64)&ctx()->n;}
__attribute__((naked,section(".text.entry"))) u64 entropy481_run(Output o __attribute__((unused)),u64 mode __attribute__((unused))){__asm__(N45_GATE("r481_run_impl"));}
