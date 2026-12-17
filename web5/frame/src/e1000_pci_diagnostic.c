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
static u32 in32(u16 p){u32 v;__asm__ volatile("inl %1,%0":"=a"(v):"d"(p));return v;}
static void out32(u16 p,u32 v){__asm__ volatile("outl %0,%1"::"a"(v),"d"(p));}
static u32 cfg(u32 off){u32 old=in32(0xcf8);out32(0xcf8,0x80000000|(info()->bdf<<8)|off);u32 v=in32(0xcfc);out32(0xcf8,old);return v;}
static void command(u16 v){u32 old=in32(0xcf8);out32(0xcf8,0x80000004|(info()->bdf<<8));__asm__ volatile("outw %0,%1"::"a"(v),"d"((u16)0xcfc));out32(0xcf8,old);}
static u32 rd(u32 r){return *(volatile u32 *)(VA+r);}
static void wr(u32 r,u32 v){*(volatile u32 *)(VA+r)=v;}
struct PchState {u32 magic,pci,step,error,mdic,extcnf,fwsm,phy_id,bmcr,bmsr,owned,mac_lo,mac_hi,saved_ext;u64 waits,rate;};
static volatile struct PchState *pch(void){return (void *)0x88900;}
static int is_pch(void){return pch()->pci==0x153a8086u;}
/* All packet paths are disabled in this link-only diagnostic. */
static int error(u32 e){info()->error=e;return 0;}
static int stop(void){info()->state=1;return error(30);}
static int init(void){volatile struct Info *s=info();if(s->state==2)return 1;if(s->pins||s->pt)return error(12);s->error=0;s->state=1;zero(pch(),sizeof(*pch()));pch()->magic=0x31484350;
 volatile u8 *n=(void *)0x8f400;if(*(volatile u64 *)n!=0x54454e4941535953ull||*(volatile u32 *)(n+8)!=0x00800001)return error(1);
 u32 count=*(volatile u32 *)(n+16);if(count>16)return error(1);int found=0;for(u32 i=0;i<count;i++){volatile u8 *r=n+128+i*176;if(*(volatile u32 *)(r+4)==0x100e8086||*(volatile u32 *)(r+4)==0x153a8086){s->bdf=*(volatile u32 *)r;pch()->pci=*(volatile u32 *)(r+4);found=1;if(is_pch())break;}}if(!found)return error(2);
 if(cfg(0)!=pch()->pci)return error(3);if(is_pch()){pch()->step=100;return error(30);}return error(30);}
static int poll(void){return 0;}
static int send(const u8 *frame,u64 len){(void)frame;(void)len;return error(30);}
static void str(Output o,const char *p){while(*p)o(*p++);}static void num(Output o,u64 v){char b[24];u32 n=0;do{b[n++]='0'+v%10;v/=10;}while(v);while(n)o(b[--n]);}
static u64 lock(void){u64 f;__asm__ volatile("pushfq;popq %0;cli":"=r"(f)::"memory");return f;}
static void unlock(u64 f){__asm__ volatile("pushq %0;popfq"::"r"(f):"memory","cc");}
static int api_init(void){u64 f=lock();int r=init();unlock(f);return r;}
static int api_send(const u8 *p,u64 n){u64 f=lock();int r=send(p,n);unlock(f);return r;}
static int api_poll(void){u64 f=lock();int r=rxext()->busy?0:poll();unlock(f);return r;}
static int api_stop(void){u64 f=lock();int r=stop();unlock(f);return r;}
static int bind_rx(SysaiRxObserver callback){u64 f=lock();volatile struct SysaiRx44 *x=rxext();u64 p=(u64)callback;int ok=0;if(!x->busy&&(!p||(p>=*(volatile u32 *)0x6218&&p<(u64)*(volatile u32 *)0x6218+*(volatile u32 *)0x6220))&&(!x->callback||!p||x->callback==p)){x->callback=p;ok=1;}unlock(f);return ok;}
#include "i217_probe.h"
#include "i217_mmio_probe.h"
__attribute__((section(".text.entry"))) u64 e1000_run(Output out,u64 mode,u64 arg,u64 len){volatile struct Info *s=info();volatile struct SysaiRx44 *x=rxext();if(x->magic!=SYSAI_RX44_MAGIC){zero(x,sizeof(*x));x->magic=SYSAI_RX44_MAGIC;x->version=1;x->size=sizeof(*x);x->bind_api=(u64)bind_rx;}if(s->magic!=MAGIC){zero(s,sizeof(*s));s->magic=MAGIC;s->version=1;s->size=sizeof(*s);s->init_api=(u64)api_init;s->send_api=(u64)api_send;s->poll_api=(u64)api_poll;s->stop_api=(u64)api_stop;s->info_api=(u64)info;}
 if(mode==0&&out){const char *l=(void *)0x61080;
 if(l[0]=='n'&&l[1]=='e'&&l[2]=='t'&&l[3]==' '&&l[4]=='l'&&l[5]=='i'&&l[6]=='n'&&l[7]=='k'&&!l[8]){mmio_probe(out,5);return (u64)s;}
 if(l[0]=='n'&&l[1]=='e'&&l[2]=='t'&&l[3]==' '&&l[4]=='c'&&l[5]=='h'&&l[6]=='e'&&l[7]=='c'&&l[8]=='k'&&!l[9]){mmio_probe(out,6);return (u64)s;}
 if(l[0]=='n'&&l[1]=='e'&&l[2]=='t'&&l[3]==' '&&l[4]=='p'&&l[5]=='h'&&l[6]=='y'&&!l[7]){mmio_probe(out,4);return (u64)s;}
 if(l[0]=='n'&&l[1]=='e'&&l[2]=='t'&&l[3]==' '&&l[4]=='r'&&l[5]=='e'&&l[6]=='s'&&l[7]=='e'&&l[8]=='t'&&!l[9]){mmio_probe(out,3);return (u64)s;}
 if(l[0]=='n'&&l[1]=='e'&&l[2]=='t'&&l[3]==' '&&l[4]=='q'&&l[5]=='u'&&l[6]=='i'&&l[7]=='e'&&l[8]=='t'&&!l[9]){mmio_probe(out,2);return (u64)s;}
 if(l[0]=='n'&&l[1]=='e'&&l[2]=='t'&&l[3]==' '&&l[4]=='p'&&l[5]=='r'&&l[6]=='o'&&l[7]=='b'&&l[8]=='e'&&!l[9]){str(out,"Usa net link o net check.\n");return (u64)s;}
 if(l[0]=='n'&&l[1]=='e'&&l[2]=='t'&&l[3]==' '&&l[4]=='p'&&l[5]=='c'&&(!l[6]||l[6]==' ')){u64 f=*(volatile u64 *)0x9580;return f?((u64(*)(Output,const char *))f)(out,l):0;}
}if(mode==1)init();if(mode==2)stop();if(mode==3)poll();if(mode==4){u8 f[60];zero(f,60);for(u32 i=0;i<6;i++){f[i]=255;f[6+i]=s->mac[i];}f[12]=0x88;f[13]=0xb5;const char *p="SYSTEM AI 0.43";for(u32 i=0;p[i];i++)f[14+i]=p[i];send(f,60);}if(mode==5)return send((void *)arg,len);
 if(out){str(out,"Diagnostico: estado=");num(out,s->state);str(out," error=");num(out,s->error);str(out,"\nUsa net link o net check.\n");}return (u64)s;}
