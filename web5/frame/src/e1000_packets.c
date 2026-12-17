/* Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
 * Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
 * Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
 * Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE. */
#include <stdint.h>
typedef uint64_t u64; typedef uint32_t u32; typedef uint16_t u16; typedef uint8_t u8;
typedef void (*Output)(unsigned);
#define MAGIC 0x3343494e49415353ull
#define VA 0x401c0000ull
struct Block {u64 handle,pa;u32 requested,capacity,alignment,state,page,unit,units,span;};
#include "../include/e1000_43.h"
#include "../include/e1000_rx44.h"
static volatile struct SysaiRx44 *rxext(void){return (void *)SYSAI_RX44_ADDRESS;}
_Static_assert(__builtin_offsetof(struct Info,handle)==120,"pin ABI");
static volatile struct Info *info(void){return (void *)0x88000;}
static void zero(volatile void *p,u32 n){volatile u8 *b=p;while(n--)*b++=0;}
static void fence(void){__asm__ volatile("mfence":::"memory");}
static u32 in32(u16 p){u32 v;__asm__ volatile("inl %1,%0":"=a"(v):"d"(p));return v;}
static void out32(u16 p,u32 v){__asm__ volatile("outl %0,%1"::"a"(v),"d"(p));}
static u32 cfg(u32 off){u32 old=in32(0xcf8);out32(0xcf8,0x80000000|(info()->bdf<<8)|off);u32 v=in32(0xcfc);out32(0xcf8,old);return v;}
static void command(u16 v){u32 old=in32(0xcf8);out32(0xcf8,0x80000004|(info()->bdf<<8));__asm__ volatile("outw %0,%1"::"a"(v),"d"((u16)0xcfc));out32(0xcf8,old);}
static u32 rd(u32 r){return *(volatile u32 *)(VA+r);}
static void wr(u32 r,u32 v){*(volatile u32 *)(VA+r)=v;}
#define PCH_RD(r) rd(r)
#define PCH_WR(r,v) wr(r,v)
static void pch_delay(u32 us);
#define PCH_DELAY(us) pch_delay(us)
#include "i217_packet.h"
static volatile struct PchState *pch(void){return (void *)0x88900;}
static int is_pch(void){return pch()->pci==0x153a8086u;}
static u64 tsc(void){u32 a,d;__asm__ volatile("lfence;rdtsc":"=a"(a),"=d"(d)::"memory");return ((u64)d<<32)|a;}
static void pch_delay(u32 us){u64 ticks=pch()->rate/1000000*us,start=tsc();u32 limit=8000000;while(tsc()-start<ticks&&--limit)__asm__ volatile("pause");if(!limit)pch()->error=24;}
static int pch_quiet(void){wr(0,rd(0)|4);for(u32 i=0;i<20000;i++){if(!(rd(8)&(1u<<19)))return 1;pch_delay(5);if(pch()->error==24)return 0;}return 0;}
static int mapped(void){volatile struct Info *s=info();if(!s->pt)return 0;for(u32 i=0;i<32;i++)if((((volatile u64 *)s->pt)[448+i]&~0x60ull)!=(s->bar+i*4096+0x800000000000001bull))return 0;return 1;}
static int owned(void){volatile struct Info *s=info();if(s->pins!=15)return 0;for(u32 i=0;i<4;i++){const struct Block *b=((const struct Block *(*)(u64))*(u64 *)0x8b048)(s->handle[i]);u32 n=i==0?128:i==1?1024:i==2?16384:2048;if(!b||b->pa!=s->pa[i]||b->capacity<n||b->pa+n>0x200000)return 0;}return 1;}
static int live(void){return cfg(0)==pch()->pci&&(pch()->pci==0x100e8086||is_pch())&&((cfg(0x10)&~15u)==info()->bar)&&mapped();}
static int error(u32 e){info()->error=e;return 0;}
static void unmap(void){volatile struct Info *s=info();if(mapped())for(u32 i=0;i<32;i++){((volatile u64 *)s->pt)[448+i]=0;__asm__ volatile("invlpg (%0)"::"r"(VA+i*4096):"memory");}s->pt=0;}
static int release(void){volatile struct Info *s=info();int ok=1;for(u32 i=0;i<4;i++)if(s->handle[i]){s->pins&=~(1u<<i);if(!((u32(*)(u64))*(u64 *)0x8b050)(s->handle[i])){s->pins|=1u<<i;ok=0;}else{s->handle[i]=0;s->pa[i]=0;}}return ok;}
static int stop(void){volatile struct Info *s=info();if(!s->pt){s->state=3;return release();}if(!live()){s->state=4;return error(9);}wr(0xd8,~0u);wr(0x100,0);wr(0x400,0);(void)rd(8);if(is_pch()){pch_release(pch());wr(0x18,(rd(0x18)&~(1u<<28))|(pch()->saved_ext&(1u<<28)));pch_delay(10000);if(!pch_quiet()){command((u16)cfg(4)&~4u);s->state=4;return error(25);}}(void)rd(8);command((u16)cfg(4)&~4u);if(cfg(4)&4){s->state=4;return error(10);}fence();wr(0x2808,0);wr(0x3808,0);wr(0x2800,0);wr(0x3800,0);(void)rd(8);if(!release()){s->state=4;return error(11);}command(s->saved_command);unmap();s->state=3;s->link=0;return 1;}


static void observe(Output o,u64 n,u64 slot){((u64(*)(Output,u64,u64))0x2ff000)(o,n,slot);}
static int init(void){volatile struct Info *s=info();if(s->state==2)return 1;if(s->pins||s->pt)return error(12);s->error=0;s->state=1;observe(0,3,0);zero(pch(),sizeof(*pch()));pch()->magic=0x31484350;
 volatile u8 *n=(void *)0x8f400;if(*(volatile u64 *)n!=0x54454e4941535953ull||*(volatile u32 *)(n+8)!=0x00800001)return error(1);
 u32 count=*(volatile u32 *)(n+16);if(count>16)return error(1);int found=0;for(u32 i=0;i<count;i++){volatile u8 *r=n+128+i*176;if(*(volatile u32 *)(r+4)==0x100e8086||*(volatile u32 *)(r+4)==0x153a8086){s->bdf=*(volatile u32 *)r;pch()->pci=*(volatile u32 *)(r+4);found=1;if(is_pch())break;}}if(!found)return error(2);
 if(cfg(0)!=pch()->pci)return error(3);

 u32 bar=cfg(0x10);s->saved_command=cfg(4)&65535;if((s->saved_command&4)&&!is_pch())return error(4);if((bar&15)||bar<0x200000||(bar&0x1ffff))return error(5);s->bar=bar;
 if(*(volatile u32 *)0xd00c!=1)return error(6);s->pt=*(volatile u64 *)0xd028;if(s->pt<0x1000||s->pt>=0x200000||(s->pt&4095)){s->pt=0;return error(6);}for(u32 i=0;i<32;i++)if(((volatile u64 *)s->pt)[448+i]){s->pt=0;return error(6);}
 /* Reject an MMIO aperture overlapping any usable E820 range. */
 u32 ec=*(volatile u16 *)0x5004;if(!ec||ec>128){s->pt=0;return error(5);}for(u32 i=0;i<ec;i++){volatile u8 *e=(void *)(0x5010ull+i*24);u64 b=*(volatile u64 *)e,l=*(volatile u64 *)(e+8);if(*(volatile u32 *)(e+16)==1&&l&&b<bar+0x20000ull&&(b+l<b||b+l>bar)){s->pt=0;return error(5);}}
 for(u32 i=0;i<32;i++){((volatile u64 *)s->pt)[448+i]=s->bar+i*4096+0x800000000000001bull;__asm__ volatile("invlpg (%0)"::"r"(VA+i*4096):"memory");}if(is_pch()){
 u64 monitor=*(volatile u64 *)0x95a0;if(monitor>=0x100000&&monitor<0x200000)pch()->rate=*(volatile u64 *)(monitor+152);
 if(pch()->rate<1000000||pch()->rate>10000000000ull){unmap();return error(24);}
 /* Stop firmware DMA before changing any rings; never re-enable old bus mastering. */
 command((u16)s->saved_command|2);wr(0xd8,~0u);wr(0x100,0);wr(0x400,8);(void)rd(8);pch_delay(10000);if(!pch_quiet()){command((u16)cfg(4)&~4u);s->state=4;return error(25);}command((u16)(s->saved_command|2)&~4u);s->saved_command&=~4u;if(cfg(4)&4){s->state=4;return error(10);}
 pch()->step=1;pch()->saved_ext=rd(0x18);wr(0xd8,~0u);wr(0x100,0);wr(0x400,8);(void)rd(8);pch_delay(10000);
 if(!pch_acquire(pch())){stop();return error(pch()->error);}
 pch()->mac_lo=rd(0x5400);pch()->mac_hi=rd(0x5404);
 /* MAC reset only: a PHY reset without the post-reset setup left the link at 10 Mb/s. No MMIO
  * reads for 20 ms after the write. */
 wr(0,(rd(0)&~(1u<<31))|(1u<<26));pch_delay(20000);
 u64 reset_start=tsc();u32 wait=1000000,ctrl;
 do{ctrl=rd(0);if(!(ctrl&(1u<<26)))break;__asm__ volatile("pause");}while(--wait&&tsc()-reset_start<pch()->rate/20);
 if(ctrl&(1u<<26)){pch_release(pch());s->state=4;return error(7);}
 
 for(u32 k=0;k<5&&pch()->error!=24;k++)pch_delay(20000);
 if(pch()->error==24){pch_release(pch());s->state=4;return error(24);}
 pch_release(pch());pch()->step=2;wr(0x3004,rd(0x3004)|0x50000);wr(0x100c,rd(0x100c)|0x10000);wr(0,rd(0)|(1u<<19));
 wr(0xd8,~0u);
 (void)rd(0xc0);
 u32 ext=rd(0x18);
 wr(0x18,ext|(1u<<28));
 
 if(!(rd(0x5404)&0x80000000u)&&(pch()->mac_hi&0x80000000u)){
  wr(0x5400,pch()->mac_lo);wr(0x5404,pch()->mac_hi);
 }
 if(!pch_phy(pch())||pch()->error==24){u32 e=pch()->error;stop();return error(e);}
 wr(0x2828,0);wr(0x3820,1);
 /* Request coherent DMA and disable relaxed ordering before bus mastering. */
 pch()->gcr_before=rd(0x5b00);
 wr(0x5b00,pch()->gcr_before&~0x3fu);wr(0x18,rd(0x18)|0x20000u);
 

 /* Queue 0: retain unrelated fields; GRAN, P=31, H=1, W=0 plus COUNT_DESC.
  * PCH transmit arbitration bits follow the e1000e ICH/PCH hardware setup. */
 u32 txdctl=(rd(0x3828)&~0x003f3f3fu)|0x0141011fu;
 wr(0x3828,txdctl);wr(0x3840,rd(0x3840)|0x0d800000u);
 /* Experimental group: queue-1 arbitration, paired descriptor control,
  * and acknowledgment of PHYRA. Reference only: Linux e1000e ich8lan.
  * No PHY reset, ring relocation, or changes to the send path. */
 wr(0x3928,rd(0x3828));
 u32 tarc1=rd(0x3940)|0x45000000u;
 if(rd(0x400)&(1u<<28))tarc1&=~(1u<<28);else tarc1|=1u<<28;
 wr(0x3940,tarc1);
 u32 phy_status=rd(8);if(phy_status&(1u<<10))wr(8,phy_status&~(1u<<10));

 if((rd(0x3828)&0x017f3f3fu)!=(txdctl&0x017f3f3fu)||(rd(0x3840)&0x0d800000u)!=0x0d800000u){stop();return error(26);}
wr(0x5008,rd(0x5008)&~0x8000u);wr(0x5000,0);wr(0x5818,0);
}else{
 command(s->saved_command|2);wr(0xd8,~0u);wr(0,rd(0)|(1u<<26));u32 wait=1000000;while((rd(0)&(1u<<26))&&--wait)__asm__ volatile("pause");if(!wait){stop();return error(7);}wr(0xd8,~0u);(void)rd(0xc0);
}
 if(*(volatile u64 *)0x8b000!=0x414d444941535953ull||!*(volatile u32 *)0x8b00c){stop();return error(8);}for(u32 i=0;i<4;i++){u32 bytes=i==0?128:i==1?1024:i==2?16384:2048;u64 h=((u64(*)(u64,u64))*(u64 *)0x8b040)(bytes,i==2?4096:128);if(!h){stop();return error(8);}s->handle[i]=h;s->pins|=1u<<i;const struct Block *b=((const struct Block *(*)(u64))*(u64 *)0x8b048)(h);if(!b||b->handle!=h||b->state!=1||b->capacity<bytes||b->pa<0x100000||b->pa>0x200000-bytes||(b->pa&((i==2?4096:128)-1))){stop();return error(8);}
 for(u32 j=0;j<i;j++){u32 n=j==0?128:j==1?1024:j==2?16384:2048;if(b->pa<s->pa[j]+n&&b->pa+bytes>s->pa[j]){stop();return error(8);}}
 for(u64 pa=b->pa&~4095ull;pa<((b->pa+bytes+4095)&~4095ull);pa+=4096){u64 e=*(volatile u64 *)(0x4000+(pa>>12)*8);if((e&7)!=3||(e&0x000ffffffffff000ull)!=pa){stop();return error(8);}}
 s->pa[i]=b->pa;}
 u32 lo=rd(0x5400),hi=rd(0x5404);for(u32 i=0;i<6;i++)s->mac[i]=(i<4?lo>>(8*i):hi>>(8*(i-4)))&255;if(!(hi>>31)||(s->mac[0]&1)||!(lo|(hi&65535))){stop();return error(13);}
 zero((void *)s->pa[0],128);zero((void *)s->pa[1],1024);s->mac[6]=1;for(u32 i=0;i<(is_pch()?32u:128u);i++)wr(0x5200+i*4,0);for(u32 i=0;i<8;i++)*(volatile u64 *)(s->pa[0]+i*16)=s->pa[2]+i*2048;for(u32 i=0;i<64;i++)*(volatile u8 *)(s->pa[1]+i*16+12)=1;
 wr(0x2800,(u32)s->pa[0]);wr(0x2804,0);wr(0x2808,128);wr(0x2810,0);wr(0x2818,7);wr(0x3800,(u32)s->pa[1]);wr(0x3804,0);wr(0x3808,1024);wr(0x3810,0);wr(0x3818,0);s->rx_head=s->tx_head=0;
 if(!owned()){stop();return error(8);}wr(0x410,10|(8<<10)|(6<<20));wr(0,(rd(0)&~((1u<<27)|(1u<<28)|(1u<<11)|(1u<<12)|(1u<<2)))|(1<<6));command(s->saved_command|6);if((cfg(4)&6)!=6){stop();return error(10);}fence();if(is_pch())wr(0x400,(rd(0x400)&~0x3ffff0u)|8|(1u<<24)|(15<<4)|(63<<12));else wr(0x400,2|8|(16<<4)|(64<<12));wr(0x100,2|(1<<15)|(1<<26));if(is_pch())pch()->step=6;s->state=2;s->link=(rd(8)>>1)&1;observe(0,0,0);return 1;}
static void link_cfg(void){if(!is_pch())return;if(!info()->link)pch()->linked=0;else if(!pch()->linked)pch_link_up(pch(),(rd(8)&0xc0)==0x80);}
static int poll(void){volatile struct Info *s=info();if(s->state!=2)return 0;if(!live()||!owned()){s->state=4;return error(9);}s->link=(rd(8)>>1)&1;link_cfg();u32 done=0;while(done<8){u32 i=s->rx_head;volatile u8 *d=(void *)(s->pa[0]+i*16);u8 st=d[12];if(!(st&1))break;fence();u32 len=*(volatile u16 *)(d+8);if((st&2)&&!d[13]&&len>=14&&len<=1514){volatile u8 *b=(void *)(s->pa[2]+i*2048);for(u32 j=0;j<len;j++)s->last[j]=b[j];s->last_len=len;s->sequence++;s->rx++;s->rx_bytes+=len;volatile struct SysaiRx44 *x=rxext();if(x->callback&&!x->busy){x->busy=1;((SysaiRxObserver)x->callback)(b,len);x->delivered++;x->busy=0;}}else s->drops++;d[12]=0;d[13]=0;fence();wr(0x2818,i);s->rx_head=(i+1)&7;done++;}return done;}
static int send(const u8 *frame,u64 len){volatile struct Info *s=info();if(s->state!=2||len<14||len>1514||(u64)frame<0x1000||(u64)frame+len>0x200000)return error(14);if(!live()||!owned()){s->state=4;return error(9);}for(u64 p=(u64)frame&~4095ull;p<(((u64)frame+len+4095)&~4095ull);p+=4096){u64 e=*(volatile u64 *)(0x4000+(p>>12)*8);if(!(e&1)||(e&4)||(e&0x000ffffffffff000ull)!=p)return error(14);}s->link=(rd(8)>>1)&1;link_cfg();if(!s->link)return error(15);u32 i=s->tx_head;volatile u8 *d=(void *)(s->pa[1]+i*16),*b=(void *)s->pa[3];for(u32 j=0;j<len;j++)b[j]=frame[j];while(len<60)b[len++]=0;zero(d,16);*(volatile u64 *)d=s->pa[3];*(volatile u16 *)(d+8)=len;d[11]=11;fence();wr(0x3818,(i+1)&63);observe(0,1,i);u64 start=tsc();u32 wait=160000000;pch()->tx_slot=i;
 while(!(d[12]&1)&&--wait){__asm__ volatile("pause");if(is_pch()&&tsc()-start>=pch()->rate*2)break;}
 pch()->tx_ticks=tsc()-start;pch()->tx_loops=160000000-wait;fence();observe(0,2,i);if(!(d[12]&1)){s->timeouts++;s->state=4;return error(16);}if(d[12]&14)return error(17);s->error=0;s->tx++;s->tx_bytes+=len;s->tx_head=(i+1)&63;return 1;}
static void str(Output o,const char *p){while(*p)o(*p++);}static void num(Output o,u64 v){char b[24];u32 n=0;do{b[n++]='0'+v%10;v/=10;}while(v);while(n)o(b[--n]);}

static u64 lock(void){u64 f;__asm__ volatile("pushfq;popq %0;cli":"=r"(f)::"memory");return f;}
static void unlock(u64 f){__asm__ volatile("pushq %0;popfq"::"r"(f):"memory","cc");}
static int api_init(void){u64 f=lock();int r=init();unlock(f);return r;}
static int api_send(const u8 *p,u64 n){u64 f=lock();int r=send(p,n);unlock(f);return r;}
static int api_poll(void){u64 f=lock();int r=rxext()->busy?0:poll();unlock(f);return r;}
static int api_stop(void){u64 f=lock();int r=stop();unlock(f);return r;}
static int bind_rx(SysaiRxObserver callback){u64 f=lock();volatile struct SysaiRx44 *x=rxext();u64 p=(u64)callback;int ok=0;if(!x->busy&&(!p||(p>=*(volatile u32 *)0x6218&&p<(u64)*(volatile u32 *)0x6218+*(volatile u32 *)0x6220))&&(!x->callback||!p||x->callback==p)){x->callback=p;ok=1;}unlock(f);return ok;}
__attribute__((section(".text.entry"))) u64 e1000_run(Output out,u64 mode,u64 arg,u64 len){volatile struct Info *s=info();volatile struct SysaiRx44 *x=rxext();if(x->magic!=SYSAI_RX44_MAGIC){zero(x,sizeof(*x));x->magic=SYSAI_RX44_MAGIC;x->version=1;x->size=sizeof(*x);x->bind_api=(u64)bind_rx;}if(s->magic!=MAGIC){zero(s,sizeof(*s));s->magic=MAGIC;s->version=1;s->size=sizeof(*s);s->init_api=(u64)api_init;s->send_api=(u64)api_send;s->poll_api=(u64)api_poll;s->stop_api=(u64)api_stop;s->info_api=(u64)info;}
 if(mode==0&&out){const char *l=(void *)0x61080;int net=*(const u32 *)l==0x2074656eu;if(net&&l[4]=='d'&&l[5]=='i'&&l[6]=='a'&&l[7]=='g'&&l[8]>='1'&&l[8]<='3'&&!l[9]){observe(out,l[8]-'0'+10,0);return (u64)s;}if(net&&l[4]=='p'&&l[5]=='c'&&(!l[6]||l[6]==' ')){u64 f=*(volatile u64 *)0x9580;return f?((u64(*)(Output,const char *))f)(out,l):0;}}if(mode==1)init();if(mode==2)stop();if(mode==3)poll();if(mode==4){u8 f[60];zero(f,60);for(u32 i=0;i<6;i++){f[i]=255;f[6+i]=s->mac[i];}f[12]=0x88;f[13]=0xb5;send(f,60);}if(mode==5)return send((void *)arg,len);
 if(out){poll();str(out,"NIC estado=");num(out,s->state);str(out," error=");num(out,s->error);str(out," enlace=");num(out,s->link);str(out," TX=");num(out,s->tx);str(out," RX=");num(out,s->rx);str(out," cfg=");num(out,pch()->linked);str(out,"\n");if(mode==4)observe(out,11,0);}return (u64)s;}



