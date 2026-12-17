/* Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
 * Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
 * Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
 * Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE. */
/* xHCI root-port HID boot mouse/keyboard. Polled, bounded, supervisor-only.
 * No storage commands, descriptor execution, or report-protocol guessing.
 * DMA pages are pinned before controller publication and never reused live.
 */
#include "../include/usb_hid_info.h"
#pragma clang attribute push (__attribute__((minsize)), apply_to=function)
#define UH_MAGIC 0x3144494842535553ull
#define UH_PTR (*(volatile u64 *)0x95d8)
#define UH_MAX 4u
#define UH_VA 0x5c000000ull
struct UhTrb {u64 p;u32 s,c;};
struct UhDev {u64 input,output,ring,control;u32 port,slot,speed,dci,protocol,iface,mps,interval,producer,cycle,ep0producer,ep0cycle,pending,bytes,error;u64 pending_pa,packets;u8 previous[8];};
struct UhPort {u32 before,after,stage,error,slot,identity,attempts,connected;};
struct Uh {u64 magic,aperture,mmio,op,rt,db,dcbaa,command,event;u32 ready,error,bdf,original_command,ports,ctx,producer,cycle,consumer,event_cycle,devices,mouse,keyboard,attempted;u64 packets,polls,last_tick;struct UhDev dev[UH_MAX];u32 scratch_required,scratch_allocated;u32 scan_frame,scan_port;struct UhPort port[64];u32 pit_previous,pit_valid,pit_error,command_snapshot,status_snapshot,mf_start,mf_end,init_phase;u64 pit_clocks;u32 pci_id,route_state,route_usb2_mask,route_usb3_mask,route_usb2_before,route_usb3_before,route_usb2_after,route_usb3_after;};
_Static_assert(__builtin_offsetof(struct Uh,pit_previous)==2696,"USB timer diagnostics ABI");
_Static_assert(__builtin_offsetof(struct Uh,pci_id)==2736,"USB routing diagnostics ABI");
_Static_assert(sizeof(struct Uh)<4096,"USB metadata page");
_Static_assert(__builtin_offsetof(struct Uh,scratch_required)==632,"USB scratch diagnostics ABI");
_Static_assert(__builtin_offsetof(struct Uh,ready)==USB_HID_READY_OFFSET&&__builtin_offsetof(struct Uh,packets)==USB_HID_PACKETS_OFFSET,"USB status ABI");
_Static_assert(__builtin_offsetof(struct Uh,port)==648,"USB port diagnostics ABI");
static volatile struct Uh *uh(void){return UH_PTR?(volatile struct Uh *)UH_PTR:0;}
static u32 ur(u64 a){return *(volatile u32 *)a;}
static void uw(u64 a,u32 v){*(volatile u32 *)a=v;__asm__ volatile("mfence":::"memory");}
static void uq(u64 a,u64 v){uw(a,(u32)v);uw(a+4,(u32)(v>>32));}
static u32 upci(u32 bdf,u32 off){
 u32 value,selector=0x80000000u|(bdf<<8)|(off&252);__asm__ volatile("outl %0,%w1"::"a"(selector),"d"(0xcf8));__asm__ volatile("inl %w1,%0":"=a"(value):"d"(0xcfc));return value;}
static void upci_write(u32 bdf,u32 off,u32 value){u32 selector=0x80000000u|(bdf<<8)|(off&252);__asm__ volatile("outl %0,%w1"::"a"(selector),"d"(0xcf8));__asm__ volatile("outl %0,%w1"::"a"(value),"d"(0xcfc));}
/* Intel 7/8/9-series shared EHCI/xHCI ports. Only the documented
 * chipset IDs and BIOS-permitted mask bits may be switched. PCI routing is
 * volatile OS state; no firmware, port-disable or routing-mask writes. */
static int uroute(volatile struct Uh *h){
 u32 id=h->pci_id,device=id>>16;
 if((id&65535)!=0x8086||(device!=0x1e31&&device!=0x8c31&&device!=0x8cb1&&device!=0x9c31&&device!=0x9cb1))return 1;
 if(upci(h->bdf,44)==0x90a8104d){h->route_state=4;return 1;}
 u32 companion=0;for(u32 i=0;i<256;i++)if((upci(i,0)&65535)==0x8086&&(upci(i,8)>>8)==0x0c0320){companion=1;break;}
 h->route_state=1;if(!companion)return 1;
 u32 m2=upci(h->bdf,0xd4),m3=upci(h->bdf,0xdc);h->route_usb2_mask=m2;h->route_usb3_mask=m3;
 if((m2&~(device==0x8c31?0x7fffu:0x3fffu))||(m3&~0x3fu)){h->route_state=5;h->error=0x225;return 0;}
 h->route_usb2_before=upci(h->bdf,0xd0);h->route_usb3_before=upci(h->bdf,0xd8);
 if(m3)upci_write(h->bdf,0xd8,h->route_usb3_before|m3);
 if(m2)upci_write(h->bdf,0xd0,h->route_usb2_before|m2);
 h->route_usb2_after=upci(h->bdf,0xd0);h->route_usb3_after=upci(h->bdf,0xd8);
 if(h->route_usb2_after!=(h->route_usb2_before|m2)||h->route_usb3_after!=(h->route_usb3_before|m3)){
  if(m2)upci_write(h->bdf,0xd0,h->route_usb2_before);
  if(m3)upci_write(h->bdf,0xd8,h->route_usb3_before);
  h->route_state=6;h->error=0x226;return 0;
 }
 h->route_state=(m2||m3)?3:2;return 1;
}
static int uwait(u64 a,u32 mask,u32 expected){for(u32 i=0;i<4000000;i++){if((ur(a)&mask)==expected)return 1;__asm__ volatile("pause");}return 0;}
/* PIT0 already runs in mode 2, divisor 11932, before this service.
 * Latch/read only: no timer reprogramming and no dependence on USB or IRQs.
 * Sample repeatedly inside waits so each PIT wrap is accounted for. */
static u32 umicroframe(volatile struct Uh *h){return ur(h->rt-32)&0x3fff;}
static u32 uframe(volatile struct Uh *h){
 u8 lo,hi;__asm__ volatile("outb %0,$0x43"::"a"((u8)0));
 __asm__ volatile("inb $0x40,%0":"=a"(lo));__asm__ volatile("inb $0x40,%0":"=a"(hi));u32 now=lo|((u32)hi<<8);
 if(now>11932){h->pit_error=1;return 0;}
 if(h->pit_valid)h->pit_clocks+=h->pit_previous>=now?h->pit_previous-now:h->pit_previous+11932-now;
 h->pit_previous=now;h->pit_valid=1;return (u32)(h->pit_clocks*8000/1193182)&0x3fff;
}
static int udelay(volatile struct Uh *h,u32 ms){u32 start=uframe(h);for(u32 i=0;i<16000000;i++){if(h->pit_error)break;if(((uframe(h)-start)&0x3fff)>=ms*8)return 1;__asm__ volatile("pause");}h->error=h->pit_error?0x222:0x223;return 0;}
static int uportwait(volatile struct Uh *h,u64 reg,u32 mask,u32 value,u32 ms){u32 start=uframe(h);for(u32 i=0;i<16000000;i++){if(h->pit_error)break;if((ur(reg)&mask)==value)return 1;if(((uframe(h)-start)&0x3fff)>=ms*8)break;__asm__ volatile("pause");}return 0;}
static u32 uneutral(u32 ps){return ps&((15u<<5)|(1u<<9)|(3u<<14)|(7u<<25));}
static u64 upage_flags(volatile u8 *saved,u32 index){u64 p=allocate();if(!p)return 0;u64 pte=*(volatile u64 *)(0x4000+(p>>12)*8);if((pte&7)!=3||(pte&0x000ffffffffff000ull)!=p){release(p);return 0;}if(saved&&(pte>>63))*saved|=1u<<index;zero((void *)p,4096);*(volatile u8 *)(0x10000+(p>>12))=3;*(volatile u64 *)(0x4000+(p>>12)*8)|=0x8000000000000000ull;__asm__ volatile("invlpg (%0)"::"r"(p):"memory");return p;}
static u64 upage(void){return upage_flags(0,0);}
static void ukey(u8 code){volatile u32 *h=(void *)0x6101c,*t=(void *)0x61020;u32 next=(*h+1)&63;if(next==*t){(*(volatile u32 *)0x61024)++;return;}((volatile u8 *)0x61100)[*h]=code;*h=next;}
static u8 uscan(u8 key){static const u8 letters[26]={0x1e,0x30,0x2e,0x20,0x12,0x21,0x22,0x23,0x17,0x24,0x25,0x26,0x32,0x31,0x18,0x19,0x10,0x13,0x1f,0x14,0x16,0x2f,0x11,0x2d,0x15,0x2c};
 if(key>=4&&key<=29)return letters[key-4];if(key>=30&&key<=38)return key-28;if(key==39)return 0x0b;if(key>=58&&key<=67)return key-58+0x3b;if(key==68)return 0x57;if(key==69)return 0x58;
 switch(key){case 40:return 0x1c;case 41:return 1;case 42:return 0x0e;case 43:return 0x0f;case 44:return 0x39;case 45:return 0x0c;case 46:return 0x0d;case 47:return 0x1a;case 48:return 0x1b;case 49:return 0x2b;case 51:return 0x27;case 52:return 0x28;case 53:return 0x29;case 54:return 0x33;case 55:return 0x34;case 56:return 0x35;case 57:return 0x3a;case 79:return 0x4d;case 80:return 0x4b;case 81:return 0x50;case 82:return 0x48;default:return 0;}}
static int uhas(const u8 *r,u8 key){for(u32 i=2;i<8;i++)if(r[i]==key)return 1;return 0;}
static void ureport(volatile struct UhDev *d,const u8 *b,u32 n){
 if(d->protocol==1){if(n!=8)return;for(u32 i=2;i<8;i++)if(b[i]&&b[i]<4)return;
  static const u8 mods[8]={0x1d,0x2a,0x38,0x00,0x1d,0x36,0x38,0x00};
  for(u32 i=0;i<8;i++)if(((b[0]^d->previous[0])&(1u<<i))&&mods[i]){if(i>=4&&i!=5)ukey(0xe0);ukey(mods[i]|((b[0]&(1u<<i))?0:0x80));}
  for(u32 i=2;i<8;i++){u8 k=d->previous[i],s=uscan(k);if(k&&s&&!uhas(b,k)){if(k>=79&&k<=82)ukey(0xe0);ukey(s|0x80);}}
  u8 old[8];for(u32 i=0;i<8;i++)old[i]=d->previous[i];
  for(u32 i=2;i<8;i++){u8 k=b[i],s=uscan(k);if(k&&s&&!uhas(old,k)){if(k>=79&&k<=82)ukey(0xe0);ukey(s);}}
  for(u32 i=0;i<8;i++)d->previous[i]=b[i];return;
 }
 if(n<3||n>8)return;int32_t dx=(int8_t)b[1],dy=-(int32_t)(int8_t)b[2];u32 buttons=b[0]&7;d->previous[0]=(u8)buttons;
 *(volatile u64 *)0x61400=0x36364553554f4dull;*(volatile u32 *)0x61408=1;*(volatile u32 *)0x6140c=1;*(volatile u32 *)0x6141c=buttons;
 (*(volatile u64 *)0x61440)++;*(volatile u64 *)0x61448+=(int64_t)dx;*(volatile u64 *)0x61450+=(int64_t)dy;
 if(W71->magic==MAGIC71&&W71->version==COMPOSITOR_VERSION72){if(W71->count>=12)W71->lost++;else{volatile struct Event71 *e=&W71->events[W71->head];e->dx=dx;e->dy=dy;e->buttons=buttons;e->sequence=(u32)d->packets;W71->head=(W71->head+1)%12;W71->count++;}}
}
static u64 uput(u64 ring,volatile u32 *index,volatile u32 *cycle,u64 p,u32 status,u32 control){
 volatile struct UhTrb *r=(void *)ring;u32 i=*index;u64 at=ring+i*16;
 r[i].p=p;r[i].s=status;__asm__ volatile("mfence":::"memory");r[i].c=control|*cycle;
 i++;if(i==255){r[255].p=ring;r[255].s=0;r[255].c=(6u<<10)|2|*cycle;i=0;*cycle^=1;}
 *index=i;return at;
}
static void usubmit(volatile struct Uh *h,volatile struct UhDev *d){
 if(d->pending||d->error)return;d->pending_pa=uput(d->ring,&d->producer,&d->cycle,d->input+3584,(d->mps<8?d->mps:8),(1u<<10)|32|4);d->pending=1;uw(h->db+d->slot*4,d->dci);
}
static int uevent(volatile struct Uh *h,struct UhTrb *out){
 volatile struct UhTrb *r=(void *)h->event;u32 i=h->consumer,c=r[i].c;if((c&1)!=h->event_cycle)return 0;
 __asm__ volatile("lfence":::"memory");out->p=r[i].p;out->s=r[i].s;out->c=c;i++;if(i==256){i=0;h->event_cycle^=1;}h->consumer=i;uq(h->rt+0x18,h->event+i*16+8);return 1;
}
static void uasync(volatile struct Uh *h,const struct UhTrb *e){
  if(((e->c>>10)&63)==34){u32 port=(u32)(e->p>>24)&255;if(!port||port>h->ports)return;
  if(!(ur(h->op+0x400+(port-1)*16)&1)){for(u32 i=0;i<h->devices;i++){volatile struct UhDev *d=&h->dev[i];if(d->port!=port||d->error==0x100)continue;d->error=0x100;d->pending=0;
   if(d->protocol==2){if(h->mouse)h->mouse--;if(!h->mouse)*(volatile u32 *)0x6140c=0;}
   else {for(u32 k=2;k<8;k++){u8 scan=uscan(d->previous[k]);if(scan)ukey(scan|0x80);}if(d->previous[0]&2)ukey(0xaa);if(d->previous[0]&32)ukey(0xb6);if(h->keyboard)h->keyboard--;}
  }}return;}
 if(((e->c>>10)&63)!=32)return;u32 slot=e->c>>24,ep=(e->c>>16)&31,cc=e->s>>24;
 for(u32 i=0;i<h->devices;i++){volatile struct UhDev *d=&h->dev[i];if(d->slot!=slot||d->dci!=ep||!d->pending||e->p!=d->pending_pa)continue;
  d->pending=0;if(cc!=1&&cc!=13){d->error=cc;return;}u32 left=e->s&0xffffff;u32 requested=d->mps<8?d->mps:8;if(left>requested){d->error=255;return;}d->bytes=requested-left;d->packets++;h->packets++;ureport(d,(const u8 *)(d->input+3584),d->bytes);usubmit(h,d);return;}
}
static int ucomplete(volatile struct Uh *h,u64 pointer,u32 type,u32 slot){
 u32 start=uframe(h);for(u32 i=0;i<16000000;i++){if(h->pit_error)break;if(((uframe(h)-start)&0x3fff)>=8000)break;struct UhTrb e;if(!uevent(h,&e)){__asm__ volatile("pause");continue;}u32 t=(e.c>>10)&63;
  if(t==type&&e.p==pointer&&(!slot||(e.c>>24)==slot)){u32 cc=e.s>>24;if(cc==1||cc==13)return type==33?(int)(e.c>>24):1;h->error=0x100+cc;return 0;}
  uasync(h,&e);
 }h->error=0x200+type;return 0;
}
static int ucommand(volatile struct Uh *h,u64 p,u32 type,u32 slot){u64 at=uput(h->command,&h->producer,&h->cycle,p,0,(type<<10)|(slot<<24));uw(h->db,0);return ucomplete(h,at,33,0);}
static int ucontrol(volatile struct Uh *h,volatile struct UhDev *d,u8 reqtype,u8 request,uint16_t value,uint16_t index,uint16_t size){
 if(size>512)return 0;u64 setup=(u64)reqtype|((u64)request<<8)|((u64)value<<16)|((u64)index<<32)|((u64)size<<48);
 uput(d->control,&d->ep0producer,&d->ep0cycle,setup,8,(2u<<10)|64|(size?3u<<16:0));
 if(size)uput(d->control,&d->ep0producer,&d->ep0cycle,d->input+3072,size,(3u<<10)|(1u<<16));
 u64 at=uput(d->control,&d->ep0producer,&d->ep0cycle,0,0,(4u<<10)|32|(size?0:1u<<16));
 uw(h->db+d->slot*4,1);return ucomplete(h,at,32,d->slot);
}
static int udevice(volatile struct Uh *h,u32 port){
 volatile struct UhPort *diag=&h->port[port-1];diag->stage=1;diag->error=0;diag->slot=0;diag->identity=0;diag->attempts++;
 if(h->devices==UH_MAX)return 0;u64 reg=h->op+0x400+(port-1)*16;u32 ps=ur(reg);diag->before=ps;if(!(ps&1))return 0;
 diag->stage=2;if(!udelay(h,100))return 0;ps=ur(reg);if(!(ps&1))return 0;
 if(!(ps&2)){uw(reg,uneutral(ps)|16);if(!uportwait(h,reg,16,0,200)||!uportwait(h,reg,2,2,200))return 0;ps=ur(reg);}
 diag->stage=3;if(!udelay(h,10))return 0;ps=ur(reg);u32 speed=(ps>>10)&15;if(speed<1||speed>3)return 0;
 volatile struct UhDev *d=&h->dev[h->devices];zero((void *)d,sizeof(*d));d->port=port;d->speed=speed;
 diag->stage=4;d->input=upage_flags(&d->previous[7],0);d->output=upage_flags(&d->previous[7],1);d->control=upage_flags(&d->previous[7],2);d->ring=upage_flags(&d->previous[7],3);if(!d->input||!d->output||!d->control||!d->ring)return 0;
 diag->stage=5;int slot=ucommand(h,0,9,0);if(slot<1||slot>(int)UH_MAX)return 0;d->slot=(u32)slot;diag->slot=d->slot;
 ((volatile u64 *)h->dcbaa)[d->slot]=d->output;u32 size=h->ctx;
 volatile u32 *in=(void *)d->input,*sc=(void *)(d->input+size),*ep=(void *)(d->input+size*2);
 in[1]=3;sc[0]=(speed<<20)|(1u<<27);sc[1]=port<<16;
 ep[1]=(4u<<3)|6|((speed==3?64u:8u)<<16);*(volatile u64 *)&ep[2]=d->control|1;ep[4]=8;
 diag->stage=6;d->ep0cycle=1;if(!ucommand(h,d->input,11,d->slot))return 0;
 diag->stage=7;if(!ucontrol(h,d,0x80,6,0x100,0,8))return 0;
 const u8 *buf=(const void *)(d->input+3072);u32 packet=buf[7];diag->identity=buf[4]|((u32)buf[5]<<8)|((u32)buf[6]<<16);diag->stage=8;if(packet!=8&&packet!=16&&packet!=32&&packet!=64)return 0;
 if(speed==1&&packet!=8){zero((void *)d->input,size*3);in[1]=2;for(u32 i=0;i<size/4;i++)ep[i]=((volatile u32 *)(d->output+size))[i];ep[1]=(ep[1]&0xffff)|packet<<16;if(!ucommand(h,d->input,13,d->slot))return 0;}
 diag->stage=9;if(!ucontrol(h,d,0x80,6,0x200,0,9))return 0;u32 total=buf[2]|((u32)buf[3]<<8);if(buf[0]!=9||buf[1]!=2||total<9||total>512||!buf[5])return 0;
 diag->stage=10;u32 configuration=buf[5];if(!ucontrol(h,d,0x80,6,0x200,0,(uint16_t)total))return 0;
 u32 candidate=0,iface=0,protocol=0,endpoint=0,mps=0,interval=0;
 for(u32 at=0;at+2<=total;){u32 n=buf[at],type=buf[at+1];if(n<2||n>total-at)return 0;
  if(type==4){if(n<9)return 0;candidate=buf[at+5]==3&&buf[at+6]==1&&(buf[at+7]==1||buf[at+7]==2)&&buf[at+3]==0;iface=buf[at+2];protocol=buf[at+7];}
  if(type==5&&candidate){if(n<7)return 0;u32 addr=buf[at+2],attr=buf[at+3],mp=buf[at+4]|(buf[at+5]<<8);if((addr&0x80)&&(addr&15)&&(attr&3)==3&&mp&&mp<=64&&buf[at+6]){endpoint=addr;d->iface=iface;d->protocol=protocol;mps=mp;interval=buf[at+6];break;}}
  at+=n;
 }
 diag->stage=11;if(!endpoint||mps<(d->protocol==1?8u:3u))return 0;d->dci=(endpoint&15)*2+1;d->mps=mps;d->interval=interval;
 diag->stage=12;if(!ucontrol(h,d,0,9,(uint16_t)configuration,0,0))return 0;
 diag->stage=13;if(!ucontrol(h,d,0x21,11,0,(uint16_t)d->iface,0))return 0;
 zero((void *)d->input,size*33);in[1]=1|(1u<<d->dci);
 for(u32 i=0;i<size/4;i++)sc[i]=((volatile u32 *)d->output)[i];sc[0]=(sc[0]&0x07ffffff)|(d->dci<<27);
 ep=(void *)(d->input+size*(d->dci+1));u32 exponent=0,period=1;while(period<interval&&exponent<7){period*=2;exponent++;}
 ep[0]=(speed==3?(interval>16?15:interval-1):exponent+3)<<16;
 ep[1]=(7u<<3)|6|(mps<<16);*(volatile u64 *)&ep[2]=d->ring|1;ep[4]=8|(mps<<16);
 diag->stage=14;if(!ucommand(h,d->input,12,d->slot))return 0;
 diag->stage=15;d->previous[7]=0;d->cycle=1;h->devices++;if(d->protocol==2)h->mouse++;else h->keyboard++;usubmit(h,d);return 1;
}
/* Each physical connection is attempted once. Failed slots are disabled before
 * releasing DMA pages. A timeout leaves pages pinned and stops enumeration. */
static int uenumerate(volatile struct Uh *h,u32 port){
 volatile struct UhPort *diag=&h->port[port-1];u32 prior=h->error;h->error=0;
 int ok=udevice(h,port);diag->after=ur(h->op+0x400+(port-1)*16);
 if(ok){h->error=prior;return 1;}
 u32 failure=h->error?h->error:0x300+diag->stage;diag->error=failure;
 if(failure>=0x200&&failure<=0x223){h->error=failure;return 0;}
 volatile struct UhDev *d=&h->dev[h->devices];
 if(d->slot&&!ucommand(h,0,10,d->slot)){diag->error=h->error;return 0;}
 if(d->slot)((volatile u64 *)h->dcbaa)[d->slot]=0;
 u64 pages[4]={d->input,d->output,d->control,d->ring};
 for(u32 i=0;i<4;i++)if(pages[i]){*(volatile u8 *)(0x10000+(pages[i]>>12))=2;if(!(d->previous[7]&(1u<<i)))*(volatile u64 *)(0x4000+(pages[i]>>12)*8)&=~0x8000000000000000ull;__asm__ volatile("invlpg (%0)"::"r"(pages[i]):"memory");release(pages[i]);}
 zero((void *)d,sizeof(*d));h->error=prior?prior:failure;return 1;
}
static void udebug(const char *s){while(*s){u8 c=(u8)*s++;__asm__ volatile("outb %0,$0xe9"::"a"(c));}}
static int uinitialize_body(volatile struct Uh *h){
 u32 old_cf8;__asm__ volatile("inl %w1,%0":"=a"(old_cf8):"d"(0xcf8));u32 bdf=0xffffffff;
 for(u32 i=0;i<256;i++){u32 id=upci(i,0);if((id&65535)==65535)continue;if((upci(i,8)>>8)==0x0c0330){bdf=i;break;}}
 __asm__ volatile("outl %0,%w1"::"a"(old_cf8),"d"(0xcf8));if(bdf==0xffffffff){h->error=1;return 0;}h->bdf=bdf;h->pci_id=upci(bdf,0);
 u32 lo=upci(bdf,16);if((lo&1)||((lo&6)!=0&&(lo&6)!=4)){h->error=2;return 0;}u64 bar=lo&~15u;if((lo&6)==4)bar|=(u64)upci(bdf,20)<<32;
 if(!bar||(bar&4095)){h->error=3;return 0;}
 u32 records=*(volatile u32 *)0x5a010;if(records>16)return 0;for(u32 i=0;i<records;i++){const volatile u8 *rec=(void *)(0x5a040ull+i*128);if(*(volatile u32 *)rec==1&&*(volatile u32 *)(rec+4)==bdf&&*(volatile u64 *)(rec+8)==bar)h->aperture=*(volatile u64 *)(0x80018ull+i*2048);}if(h->aperture<4096||h->aperture>0x200000-(bar&0x1fffff)){h->error=12;return 0;}
 u32 count=*(volatile uint16_t *)0x5004;if(!count||count>128||*(volatile uint16_t *)0x5006!=1)return 0;
 for(u32 i=0;i<count;i++){const volatile u64 *e=(void *)(0x5010ull+i*24);u64 end=e[0]+e[1];if(end<e[0])return 0;if(((volatile u32 *)e)[4]==1&&(((volatile u32 *)e)[5]&1)&&bar<end&&bar+h->aperture>e[0])return 0;}
 u64 pd=*(volatile u64 *)0xd020;if(!pd||pd>=0x200000||((volatile u64 *)pd)[224])return 0;
 ((volatile u64 *)pd)[224]=(bar&~0x1fffffull)|0x800000000000009bull;__asm__ volatile("invlpg (%0)"::"r"(UH_VA):"memory");h->mmio=UH_VA+(bar&0x1fffff);
 u64 m=h->mmio;u32 cap=ur(m),params=ur(m+4),hc=ur(m+16),dboff=ur(m+20)&~3u,rtoff=ur(m+24)&~31u;
 u32 length=cap&255,ports=params>>24;if(length<32||length>128||!ports||ports>64||(params&255)<UH_MAX||dboff>h->aperture-20||rtoff>h->aperture-64||length+0x400+ports*16>h->aperture){h->error=4;return 0;}
 h->ports=ports;h->ctx=hc&4?64:32;h->op=m+length;h->db=m+dboff;h->rt=m+rtoff+32;
 u32 ext=(hc>>16)*4;for(u32 i=0;ext&&i<64;i++){if(ext<32||ext>h->aperture-8){h->error=5;return 0;}u32 v=ur(m+ext);if((v&255)==1){uw(m+ext,v|(1u<<24));if(!uwait(m+ext,1u<<16,0)){h->error=6;return 0;}uw(m+ext+4,ur(m+ext+4)&0xffff0000u);break;}u32 next=(v>>8)&255;if(!next)break;ext+=next*4;}
 uw(h->op,ur(h->op)&~1u);if(!uwait(h->op+4,1,1)){h->error=7;return 0;}uw(h->op,2);if((h->pci_id&65535)==0x8086&&!udelay(h,1))return 0;if(!uwait(h->op,2,0)||!uwait(h->op+4,2048,0)||!(ur(h->op+8)&1)){h->error=8;return 0;}
 h->dcbaa=upage();h->command=upage();h->event=upage();if(!h->dcbaa||!h->command||!h->event){h->error=9;return 0;}
 u32 sp=ur(m+8),scratch=((sp>>27)&31)|(((sp>>21)&31)<<5);
#ifdef USB_HID_TEST_SCRATCH
 scratch=USB_HID_TEST_SCRATCH;
#endif
 h->scratch_required=scratch;if(scratch>(4096u-512u)/sizeof(u64)){h->error=10;return 0;}
 if(scratch){((volatile u64 *)h->dcbaa)[0]=h->dcbaa+512;for(u32 i=0;i<scratch;i++){u64 page=upage();if(!page){h->error=9;return 0;}((volatile u64 *)(h->dcbaa+512))[i]=page;h->scratch_allocated++;}}
 h->cycle=1;h->event_cycle=1;((volatile u64 *)(h->dcbaa+256))[0]=h->event;((volatile u32 *)(h->dcbaa+256))[2]=256;
 uw(h->op+0x38,UH_MAX);uq(h->op+0x30,h->dcbaa);uq(h->op+0x18,h->command|1);uw(h->rt,0);uw(h->rt+8,1);uq(h->rt+0x10,h->dcbaa+256);uq(h->rt+0x18,h->event);
 h->original_command=upci(bdf,4)&65535;upci_write(bdf,4,h->original_command|6);uw(h->op,1);if(!uwait(h->op+4,1,0)){h->error=11;return 0;}
 if(!uroute(h))return 0;
 /* Allow physical connect detection and power to settle after controller reset. */
 for(u32 port=1;port<=ports;port++){u64 reg=h->op+0x400+(port-1)*16;u32 ps=ur(reg);if((hc&8)&&!(ps&(1u<<9)))uw(reg,uneutral(ps)|(1u<<9));}
 h->init_phase=1;h->mf_start=umicroframe(h);
 for(u32 port=1;port<=ports;port++){h->port[port-1].before=h->port[port-1].after=ur(h->op+0x400+(port-1)*16);}
 if(!udelay(h,100))return 0;
 h->mf_end=umicroframe(h);h->command_snapshot=ur(h->op);h->status_snapshot=ur(h->op+4);h->init_phase=2;
 if(h->status_snapshot&((1u<<12)|(1u<<2)|1u)){h->error=0x224;return 0;}
 for(u32 port=1;port<=ports&&h->devices<UH_MAX;port++){
  volatile struct UhPort *diag=&h->port[port-1];diag->before=diag->after=ur(h->op+0x400+(port-1)*16);diag->connected=diag->after&1;
  if(diag->connected&&!uenumerate(h,port))return 0;
 }
 h->init_phase=3;h->scan_frame=ticks82();h->ready=1;udebug(h->mouse?"USB HID MOUSE READY\n":"USB HID NO MOUSE\n");if(h->keyboard)udebug("USB HID KEYBOARD READY\n");return 1;
}
static int uinitialize(volatile struct Uh *h){u32 saved;__asm__ volatile("inl %w1,%0":"=a"(saved):"d"(0xcf8));int result=uinitialize_body(h);if(h->op){h->command_snapshot=ur(h->op);h->status_snapshot=ur(h->op+4);}if(h->rt)h->mf_end=umicroframe(h);__asm__ volatile("outl %0,%w1"::"a"(saved),"d"(0xcf8));return result;}
static void usb_hid_poll(void){
 volatile struct Uh *h=uh();if(!h){u64 page=upage();if(!page)return;UH_PTR=page;h=(void *)page;h->magic=UH_MAGIC;h->attempted=1;if(!uinitialize(h)){udebug("USB HID INIT FAILED\n");for(u32 shift=12;;shift-=4){u8 v=(u8)((h->error>>shift)&15);v=(u8)(v<10?v+48:v+55);__asm__ volatile("outb %0,$0xe9"::"a"(v));if(!shift)break;}udebug("\n");return;}}
 if(h->magic!=UH_MAGIC||!h->ready)return;u32 now=ticks82();if(h->last_tick==now)return;h->last_tick=now;h->polls++;
 for(u32 i=0;i<32;i++){struct UhTrb e;if(!uevent(h,&e))break;uasync(h,&e);}
 /* Poll one port per interval; this also catches connections whose event was
  * consumed during a control transfer. No retries on an unchanged connection. */
 u32 frame=ticks82();if(frame!=h->scan_frame&&h->devices<UH_MAX){
  h->scan_frame=frame;u32 port=h->scan_port+1;h->scan_port=port%h->ports;
  volatile struct UhPort *diag=&h->port[port-1];u32 ps=ur(h->op+0x400+(port-1)*16),connected=ps&1;diag->after=ps;
  if(!connected)diag->connected=0;
  else if(!diag->connected){diag->connected=1;if(!uenumerate(h,port))h->ready=0;}
 }

}
/* For IA.MOD inside the frame service: interrupts are closed, the tick does not advance and
 * usb_hid_poll would return at once; this makes it look at the keyboard anyway. */
#ifdef SYSAI_INICIO_IA
static void ai_poll82(void){volatile struct Uh *h=uh();if(h)h->last_tick=ticks82()-1;usb_hid_poll();}
#endif




#pragma clang attribute pop
