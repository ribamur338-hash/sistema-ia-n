/* Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
 * Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
 * Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
 * Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE. */
/* Native PS/2 auxiliary port driver, UP interrupt-gate/IF=0 entry contract. */
#include <stdint.h>
#include "net45_stack.h"
typedef uint8_t u8;typedef uint32_t u32;typedef uint64_t u64;typedef int32_t i32;typedef int64_t i64;
typedef void (*Output)(unsigned);
#include "../include/compositor71.h"
#include "../include/usb_hid_info.h"
struct Event {u64 seq;i32 dx,dy,wheel;u32 buttons;};
struct State {u64 magic;u32 version,ready,id,length,index,buttons,head,tail,count;u32 errors,sync,overflow,dropped;u64 packets;i64 x,y,wheel;u32 stage;u8 packet[4];struct Event queue[32];};
#define S ((volatile struct State *)0x61400)
_Static_assert(sizeof(struct State)<=0xc00,"console reserved tail");

static u8 in(uint16_t p){u8 v;__asm__ volatile("inb %1,%0":"=a"(v):"Nd"(p):"memory");return v;}
static void out(uint16_t p,u8 v){__asm__ volatile("outb %0,%1"::"a"(v),"Nd"(p):"memory");}
/* PIT runs after cpu40_timer_start even while IRQ0 is masked. */
static u32 clock(void){out(0x43,0);u32 lo=in(0x40);return lo|((u32)in(0x40)<<8);}
static int wait(u8 mask,u8 value,u32 clocks){u32 previous=clock(),elapsed=0;if(previous>11932)return 0;
 for(u32 n=0;n<20000000;n++){if((in(0x64)&mask)==value)return 1;u32 now=clock();if(now>11932)return 0;elapsed+=previous>=now?previous-now:previous+11932-now;previous=now;if(elapsed>=clocks)return 0;__asm__ volatile("pause");}return 0;}
static int writable(void){if(wait(2,0,238636))return 1;S->errors++;return 0;}
static int ctl(u8 c){if(!writable())return 0;out(0x64,c);return 1;}
static int data(u8 c){if(!writable())return 0;out(0x60,c);return 1;}
static int read(u32 aux){if(wait(1,1,1193182)){u8 s=in(0x64),b=in(0x60);if(!(s&0xc0)&&!!(s&0x20)==aux)return b;}S->errors++;return -1;}
static int send(u8 c){if(!ctl(0xd4)||!data(c))return 0;int r=read(1);if(r==0xfa)return 1;S->errors++;return 0;}
static int rate(u8 n){return send(0xf3)&&send(n);}
static void init(void){
 for(u32 i=0;i<sizeof(*S);i++)((volatile u8 *)S)[i]=0;
 S->magic=0x36364553554f4dull;S->version=1;S->stage=1;
 u8 config=0;int saved=0;
 /* Disable keyboard clock only while issuing controller/auxiliary commands. */
 if(!ctl(0xad))goto fail;
 for(u32 n=0;n<64;n++){u8 s=in(0x64);if(!(s&1))break;u8 b=in(0x60);if(!(s&0xe0)){volatile u32 *h=(void *)0x6101c,*t=(void *)0x61020;u32 next=(*h+1)&63;if(next!=*t){((volatile u8 *)0x61100)[*h]=b;*h=next;}else (*(volatile u32 *)0x61024)++;}else S->errors++;}
 if(!ctl(0x20))goto fail;int c=read(0);if(c<0)goto fail;config=(u8)c;saved=1;
 S->stage=2;if(!ctl(0xa8)||!send(0xff)||read(1)!=0xaa)goto fail;
 c=read(1);if(c!=0)goto fail;
 S->stage=3;if(!send(0xf6)||!send(0xea)||!rate(200)||!rate(100)||!rate(80)||!send(0xf2))goto fail;
 c=read(1);if(c!=0&&c!=3&&c!=4)goto fail;S->id=c;
 /* Keep ID3 when a wheel is available; no five-button extension requested. */
 S->length=c?4:3;
 S->stage=4;if(!rate(100)||!send(0xf4))goto fail;
 if(!ctl(0x60)||!data((config|2)&~0x20))goto fail;
 if(!ctl(0xae))goto fail;
 S->ready=1;S->stage=0;
 out(0xa1,in(0xa1)&~0x10);out(0x21,in(0x21)&~4);return;
fail:
 S->errors++;S->ready=0;
 /* Disable auxiliary port; keep keyboard operational and mouse IRQ masked. */
 ctl(0xa7);if(saved&&ctl(0x60))data((config|0x20)&~2);ctl(0xae);
}
static void receive(u32 value){
 if(!S->ready)return;
 if(value&0x100){S->errors++;S->index=0;return;}
 u8 b=(u8)value;u32 i=S->index;
 if(!i&&!(b&8)){S->sync++;return;}
 S->packet[i]=b;S->index=++i;if(i<S->length)return;S->index=0;
 u8 h=S->packet[0];if(h&0xc0){S->overflow++;return;}
 i32 dx=(i32)S->packet[1]-((h&0x10)?256:0),dy=(i32)S->packet[2]-((h&0x20)?256:0),w=0;
 if(S->id==3)w=(int8_t)S->packet[3];else if(S->id==4){w=S->packet[3]&15;if(w&8)w-=16;}
 u32 buttons=h&7;if(S->id==4)buttons|=(S->packet[3]&0x30)>>1;
 S->buttons=buttons;S->packets++;S->x+=dx;S->y+=dy;S->wheel+=w;
 /* Independent graphics observer: preserve the public PS/2 queue and ABI. */
 if(W71->magic==MAGIC71&&W71->version==COMPOSITOR_VERSION72){
  if(W71->count>=12)W71->lost++;
  else {volatile struct Event71 *g=&W71->events[W71->head];g->dx=dx;g->dy=dy;g->buttons=buttons;g->sequence=(u32)S->packets;W71->head=(W71->head+1)%12;W71->count++;}
 }
 if(S->count==32){S->dropped++;return;}
 volatile struct Event *e=&S->queue[S->head];e->seq=S->packets;e->dx=dx;e->dy=dy;e->wheel=w;e->buttons=buttons;S->head=(S->head+1)&31;S->count++;
}
static void text(Output o,const char *p){while(*p)o(*p++);}
static void num(Output o,u64 v){char b[24];u32 n=0;do{b[n++]='0'+v%10;v/=10;}while(v);while(n)o(b[--n]);}
static void sign(Output o,i64 v){if(v<0){o('-');num(o,0-(u64)v);}else num(o,v);}
__attribute__((minsize,noinline)) static void field(Output o,const char *s,u64 n){text(o,s);num(o,n);}
__attribute__((minsize,noinline)) static void usb_hex(Output o,u32 n){for(u32 i=0;i<8;i++){u32 digit=(n>>28)&15;o(digit<10?'0'+digit:'A'+digit-10);n<<=4;}}
__attribute__((minsize,noinline)) static int usb_status(Output o){
 u64 p=*(volatile u64 *)USB_HID_INFO_POINTER;
 if(p<0x100000||p>=0x200000||(p&4095)||*(volatile u8 *)(0x10000+(p>>12))!=3||*(volatile u64 *)p!=USB_HID_INFO_MAGIC)return 0;
 u32 ready=*(volatile u32 *)(p+USB_HID_READY_OFFSET),mice=*(volatile u32 *)(p+USB_HID_MOUSE_OFFSET);
 text(o,"MOUSE USB HID state=");text(o,ready&&mice?"ready":"unavailable");
 field(o," mice=",mice);field(o," keyboards=",*(volatile u32 *)(p+USB_HID_KEYBOARD_OFFSET));field(o," devices=",*(volatile u32 *)(p+USB_HID_DEVICES_OFFSET));
 field(o," packets=",*(volatile u64 *)(p+USB_HID_PACKETS_OFFSET));field(o," error=",*(volatile u32 *)(p+USB_HID_ERROR_OFFSET));o('\n');
 field(o,"scratchpads required=",*(volatile u32 *)(p+632));field(o," allocated=",*(volatile u32 *)(p+636));o('\n');
 text(o,"PCI=");usb_hex(o,*(volatile u32 *)(p+2736));field(o," route=",*(volatile u32 *)(p+2740));o('\n');
 text(o,"USB2 mask/before/after=");usb_hex(o,*(volatile u32 *)(p+2744));o('/');usb_hex(o,*(volatile u32 *)(p+2752));o('/');usb_hex(o,*(volatile u32 *)(p+2760));o('\n');
 text(o,"USB3 mask/before/after=");usb_hex(o,*(volatile u32 *)(p+2748));o('/');usb_hex(o,*(volatile u32 *)(p+2756));o('/');usb_hex(o,*(volatile u32 *)(p+2764));o('\n');
 field(o,"xHCI cmd=",*(volatile u32 *)(p+2708));field(o," status=",*(volatile u32 *)(p+2712));field(o," init=",*(volatile u32 *)(p+2724));o('\n');
 field(o,"clock=PIT error=",*(volatile u32 *)(p+2704));field(o," mf-start=",*(volatile u32 *)(p+2716));field(o," mf-end=",*(volatile u32 *)(p+2720));o('\n');
 field(o,"ports=",*(volatile u32 *)(p+88));o('\n');
 for(u32 i=0;i<*(volatile u32 *)(p+88)&&i<64;i++){
  const volatile u32 *d=(const void *)(p+648+i*32);if(!((d[0]|d[1])&1)&&!d[6])continue;
  field(o,"port=",i+1);field(o," status=",d[1]);field(o," stage=",d[2]);field(o," error=",d[3]);field(o," slot=",d[4]);field(o," class=",d[5]&255);field(o," tries=",d[6]);o('\n');
 }
 text(o,"USB HID boot: mouse/keyboard on xHCI root ports. No disk operations.\n");
 return ready&&mice;
}
static void command(Output o){
 if(o&&usb_status(o))return;
 if(!o)return;text(o,"MOUSE PS/2 state=");text(o,S->ready?"ready":"unavailable");field(o," id=",S->id);field(o," packet=",S->length);text(o," wheel=");text(o,S->id==3||S->id==4?"yes":"no");field(o," buttons=",S->buttons);
 text(o," x=");sign(o,S->x);text(o," y=");sign(o,S->y);text(o," wheel-total=");sign(o,S->wheel);o('\n');
 field(o,"packets=",S->packets);field(o," pending=",S->count);field(o," dropped=",S->dropped);field(o," errors=",S->errors);field(o," resync=",S->sync);field(o," overflow=",S->overflow);field(o," init-stage=",S->stage);o('\n');
 for(u32 remaining=32;remaining&&S->count;remaining--){volatile struct Event *e=&S->queue[S->tail];field(o,"event=",e->seq);text(o," dx=");sign(o,e->dx);text(o," dy=");sign(o,e->dy);text(o," wheel=");sign(o,e->wheel);field(o," buttons=",e->buttons);o('\n');S->tail=(S->tail+1)&31;S->count--;}
}
__attribute__((used,noinline)) static void mouse66_impl(u32 op,u64 arg){if(op==0)init();else if(op==1)command((Output)arg);else if(op==2)receive((u32)arg);}
__attribute__((naked,section(".text.entry"))) void mouse66_run(u32 op __attribute__((unused)),u64 arg __attribute__((unused))){__asm__(N45_GATE("mouse66_impl"));}

