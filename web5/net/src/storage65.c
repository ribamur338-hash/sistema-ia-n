/* Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
 * Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
 * Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
 * Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE. */
/* Read-only inventory: PCI config reads and ATA IDENTIFY data-in only.
 * No disk-sector commands, device reset, PCI config-data writes, DMA or MMIO. */
#include <stdint.h>
#include "net45_stack.h"
#include "../include/http47.h"
#include "../include/tls50.h"
typedef uint8_t u8;typedef uint16_t u16;typedef uint32_t u32;typedef uint64_t u64;
typedef void (*Output)(unsigned);
struct Wait {u8 status,error;u32 reason;};
static u8 in8(u16 port){u8 v;__asm__ volatile("inb %1,%0":"=a"(v):"Nd"(port):"memory");return v;}
static u16 in16(u16 port){u16 v;__asm__ volatile("inw %1,%0":"=a"(v):"Nd"(port):"memory");return v;}
static u32 in32(u16 port){u32 v;__asm__ volatile("inl %1,%0":"=a"(v):"d"(port):"memory");return v;}
static void out8(u16 port,u8 v){__asm__ volatile("outb %0,%1"::"a"(v),"Nd"(port):"memory");}
static void out32(u16 port,u32 v){__asm__ volatile("outl %0,%1"::"a"(v),"d"(port):"memory");}
static void text(Output o,const char *s){while(*s)o(*s++);}
static void number(Output o,u64 v){char b[24];u32 n=0;do{b[n++]=(u8)('0'+v%10);v/=10;}while(v);while(n)o(b[--n]);}
static void hex(Output o,u32 v,u32 digits){while(digits){u32 n=(v>>((--digits)*4))&15;o(n<10?'0'+n:'a'+n-10);}}
static void bdf(Output o,u32 v){hex(o,v>>8,2);o(':');hex(o,(v>>3)&31,2);o('.');hex(o,v&7,1);}
static u32 cfg(u32 id,u32 off){out32(0xcf8,0x80000000u|(id<<8)|off);return in32(0xcfc);}
static void delay(u16 alt){for(u32 i=0;i<4;i++)in8(alt);}
static u32 pit(void){out8(0x43,0);u32 lo=in8(0x40);return lo|((u32)in8(0x40)<<8);}
static int wait_ready(u16 base,u16 alt,u32 phase,struct Wait *w){
 u32 previous=pit(),elapsed=0;w->reason=0;w->error=0;
 if(previous>11932){w->reason=5;return 0;}
 for(u32 i=0;i<20000000u;i++){
  u8 s=in8(alt);w->status=s;
  if(!s||s==255){w->reason=1;return 0;}
  if(!(s&128)){
   if((s&32)||(phase&&(s&1))){w->reason=2;w->error=in8(base+1);return 0;}
   if(phase==1?!!(s&8):!(s&8))return 1;
  }
  u32 now=pit();if(now>11932){w->reason=5;return 0;}
  elapsed+=previous>=now?previous-now:previous+11932-now;previous=now;
  if(elapsed>=5u*1193182u){w->reason=3;return 0;}
 }
 w->reason=5;return 0;
}
static void words(Output o,const u16 *id,u32 start,u32 count){
 u32 n=count*2;while(n){u32 i=n-1;u8 ch=(u8)(id[start+i/2]>>(i%2?0:8));if(ch&&ch!=' ')break;n--;}
 for(u32 i=0;i<n;i++){u8 ch=(u8)(id[start+i/2]>>(i%2?0:8));o(ch>=32&&ch<=126?ch:'.');}
}
static void error_state(Output o,const struct Wait *w){
 text(o,w->reason==1?"absent":w->reason==2?"identify-error":w->reason==3?"timeout":"timer-unavailable");text(o," status=");hex(o,w->status,2);text(o," error=");hex(o,w->error,2);
}
static void probe(Output o,u32 channel,u32 unit,u32 owner){
 u16 base=channel?0x170:0x1f0,alt=channel?0x376:0x3f6;u8 saved=in8(base+6);struct Wait w={0};u16 id[256];int packet=0;
 text(o,"ATA ");text(o,channel?"secondary/":"primary/");text(o,unit?"slave":"master");text(o," controller=");bdf(o,owner);
 out8(base+6,(u8)(0xa0|(unit<<4)));delay(alt);
 if(!wait_ready(base,alt,0,&w))goto failed;
 for(u16 p=base+2;p<=base+5;p++)out8(p,0);
 out8(base+7,0xec);delay(alt);
 if(!wait_ready(base,alt,1,&w)){
  u8 lo=in8(base+4),hi=in8(base+5);
  if(w.reason!=2||!((lo==0x14&&hi==0xeb)||(lo==0x69&&hi==0x96)))goto failed;
  packet=1;if(!wait_ready(base,alt,0,&w))goto failed;
  for(u16 p=base+2;p<=base+5;p++)out8(p,0);
  out8(base+7,0xa1);delay(alt);if(!wait_ready(base,alt,1,&w))goto failed;
 }
 for(u32 i=0;i<256;i++)id[i]=in16(base);
 delay(alt);if(!wait_ready(base,alt,2,&w))goto failed;
 if((id[255]&255)==0xa5){u32 sum=0;for(u32 i=0;i<256;i++)sum+=(id[i]&255)+(id[i]>>8);if(sum&255){text(o," capacity=unknown state=invalid-identify-checksum");goto done;}}
 if(packet){text(o," interface=ATAPI capacity=unknown state=identified-packet; packet-capacity-not-queried");}
 else{
  u64 sectors=0,logical=512;
  if(id[49]&0x200){sectors=(u32)id[60]|((u32)id[61]<<16);if((id[83]&0xc400)==0x4400){u64 n=(u64)id[100]|((u64)id[101]<<16)|((u64)id[102]<<32)|((u64)id[103]<<48);if(n&&!(n>>48))sectors=n;else sectors=0;}}
  if((id[106]&0xd000)==0x5000){u32 n=(u32)id[117]|((u32)id[118]<<16);logical=n>=256?(u64)n*2:0;}
  text(o," interface=ATA-PIO capacity=");if(!(id[0]&0x8000)&&sectors&&logical&&sectors<=~0ull/logical){number(o,sectors*logical);text(o," bytes sectors=");number(o,sectors);text(o," logical=");number(o,logical);text(o," state=identified");}else text(o,"unknown state=unsupported-capacity");
 }
 text(o," model=");words(o,id,27,20);text(o," serial=");words(o,id,10,10);goto done;
failed:
 text(o," capacity=unknown state=");error_state(o,&w);
done:
 in8(base+7);out8(base+6,saved);delay(alt);o('\n');
}
static const char *interface(u8 subclass,u8 pi){
 if(subclass==1)return "IDE";if(subclass==6)return pi==1?"SATA/AHCI":"SATA";if(subclass==8)return pi==2?"NVMe":"NVM";
 if(subclass==0)return "SCSI";if(subclass==4)return "RAID";if(subclass==7)return "SAS";return "storage-other";
}
static int io_busy(void){
 const volatile struct Http47Info *h=(void *)SYSAI_HTTP47_ADDRESS;const volatile struct Tls50Api *t=(void *)TLS50_ADDRESS;
 return (h->magic==SYSAI_HTTP47_MAGIC&&h->state>=H47_DNS&&h->state<=H47_CLOSING)||(t->magic==TLS50_MAGIC&&(t->active||t->busy));
}
__attribute__((used,noinline)) static void storage65_impl(Output o){
 if(!o)return;u32 saved=in32(0xcf8),owners[2]={0,0},claims[2]={0,0},controllers=0,probes=0;
 text(o,"DISK LIST read-only; PCI segment 0 + enabled legacy ATA; capacity unknown where no driver\n");
 for(u32 slot=0;slot<65536;slot+=8){
  u32 limit=1;
  for(u32 fn=0;fn<limit;fn++){
   u32 id=slot|fn,ids=cfg(id,0);if((ids&65535)==65535)continue;
   u32 header=cfg(id,12);if(!fn&&(header&0x800000))limit=8;
   u32 cls=cfg(id,8);if((cls>>24)!=1)continue;
   u8 sub=(u8)(cls>>16),pi=(u8)(cls>>8);u32 command=cfg(id,4)&65535;controllers++;
   text(o,"PCI ");bdf(o,id);text(o," controller=");hex(o,ids&65535,4);o(':');hex(o,ids>>16,4);text(o," interface=");text(o,interface(sub,pi));text(o," class=01:");hex(o,sub,2);o(':');hex(o,pi,2);text(o," command=");hex(o,command,4);text(o," capacity=unknown state=PCI-detected");
   if(sub==8&&pi==2)text(o," driver=not-implemented");else if(sub!=1)text(o," access=not-supported");else text(o," access=legacy-IDENTIFY-only");o('\n');
   if(sub==1&&(header&0x7f0000)==0&&(command&1))for(u32 ch=0;ch<2;ch++)if(!(pi&(ch?4:1))){owners[ch]=id;claims[ch]++;}
  }
 }
 out32(0xcf8,saved);
 if(io_busy())text(o,"ATA probes deferred: active HTTP/TLS operation\n");
 else for(u32 ch=0;ch<2;ch++){
  if(claims[ch]==1){for(u32 unit=0;unit<2;unit++){probe(o,ch,unit,owners[ch]);probes++;}}
  else{text(o,ch?"ATA secondary: ":"ATA primary: ");text(o,claims[ch]?"ambiguous controllers; not probed\n":"no enabled compatibility controller; not probed\n");}
 }
 text(o,"Storage controllers=");number(o,controllers);text(o," ATA probes=");number(o,probes);text(o," CF8 restored=");text(o,in32(0xcf8)==saved?"yes\n":"NO\n");
}
__attribute__((naked,section(".text.entry"))) void storage65_run(Output o __attribute__((unused))){__asm__(N45_GATE("storage65_impl"));}
