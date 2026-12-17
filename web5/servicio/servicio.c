/* Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
 * Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
 * Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
 * Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE. */
/* SERVICIO.MOD: maintenance link, off unless the user starts it at the keyboard.
 * The HP calls the Lenovo; nothing listens on this machine. Every order carries an HMAC bound
 * to a nonce drawn for this session, so a recorded order cannot be replayed and an impostor
 * gets no answer. Orders are a closed list below: no code runs and the system area stays shut.
 * A key press ends it, and so do 30 minutes without orders. */
#pragma clang diagnostic ignored "-Wunused-function"
static void capture(unsigned c);
#define PUT_HOOK(c) capture(c)
#include "../disco/core.h"
#include "../disco/hmac.h"
/* Above the pack and below the disk state: mapped for the kernel only. */
#define CTX ((struct Ctx *)(BIG_KVA+0xf0000ull))
/* Its own TCP (2026-11-12): the kernel's single TCP46 connection stays for the AI and the browser. */
#define TCPX ((struct Tcpx *)(BIG_KVA+0xf0c00ull))
#define TCPX_RX ((u8 *)(BIG_KVA+BIG_SINK+0x100000ull))
#define TCPX_RX_BYTES 0x100000u
#define TCPX_TX ((u8 *)(BIG_KVA+BIG_SINK+0x200000ull))
#define TCPX_TX_BYTES 0x100000u
#include "../net/tcpx.h"
#include "../web/limpia.h"
_Static_assert(0x300000u<=BIG_SINK_BYTES,"both rings fit the sink, after OUT");
#define STACK_TOP (BIG_KVA+0x100000ull)
#define OUT ((u8 *)(BIG_KVA+BIG_SINK))
#define OUT_MAX 0x40000u
#define FRAME_MAX 0x40008u
#define CHUNK_HEAD 8u
#define CLOCK (*(volatile u64 *)0x8f020)
#define IDLE_TICKS (30ull*60*100)
#define NETI ((const volatile struct Net44Info *)SYSAI_NET44_ADDRESS)
#define NIC ((volatile struct Info *)SYSAI_E1000_ADDRESS)
#define ESPERA "modulos.espera"
_Static_assert(FRAME_MAX+8+32<=BUF_BYTES,"a frame fits the disk buffer");
_Static_assert(OUT_MAX<=0x100000u,"OUT stays below the receive ring");
enum {IN_OK,IN_STOP,IN_LOST};
struct Ctx {u8 key[32],nonce[16];u32 seq,got,out,capturing,stop,upload;u64 active,serviced,up_lba,up_bytes,up_done;u8 *low;struct Disk d;char up_name[96];};
_Static_assert(sizeof(struct Ctx)<=0xc00&&sizeof(struct Tcpx)<=0x400,"context and connection stay below the stack");
static void capture(unsigned c){struct Ctx *x=CTX;if(x->capturing&&x->out<OUT_MAX)OUT[x->out++]=(u8)c;}
/* ---- Waiting: network, USB keyboard, the way out ---- */
static void net_poll(void){((SysaiIpPoll)NETI->poll_api)();}
static int want_stop(void){
 struct Ctx *x=CTX;u64 now=CLOCK;
 if(now-x->active>IDLE_TICKS){text("Servicio: 30 minutos sin ordenes\n");return 1;}
 if(now-x->serviced>=5){x->serviced=now;((void(*)(u32,u64))FRAME_ENTRY)(13,0);}
 volatile u32 *head=(void *)0x6101c,*tail=(void *)0x61020;const volatile u8 *keys=(void *)0x61100;int pressed=0;
 while(*tail!=*head){u8 k=keys[*tail];*tail=(*tail+1)&63;if(k<0x80&&k!=0xe0)pressed=1;}
 if(pressed)text("Servicio: tecla pulsada\n");
 return pressed;
}
static void keys_clear(void){*(volatile u32 *)0x61020=*(volatile u32 *)0x6101c;}
static void rest(u32 *empty){if(++*empty>2000){*empty=0;tcpx_idle();}else __asm__ volatile("pause");}
/* ---- Frames: length, sequence, payload, tag ---- */
static void frame_tag(const char *kind,u32 seq,const u8 *p,u32 n,u8 *out){struct Ctx *x=CTX;struct Hmac h;u8 head[8];for(u32 i=0;i<4;i++){head[i]=(u8)(n>>(i*8));head[4+i]=(u8)(seq>>(i*8));}hmac_init(&h,x->key);hmac_add(&h,kind,3);hmac_add(&h,x->nonce,16);hmac_add(&h,head,8);hmac_add(&h,p,n);hmac_end(&h,out);}
static int send_all(const u8 *p,u32 n){
 struct Ctx *x=CTX;u32 empty=0;
 while(n){
  tcpx_service();if(!tcpx_open())return 0;if(want_stop()){x->stop=1;return 0;}
  u32 sent=tcpx_send(p,n);
  if(sent){p+=sent;n-=sent;x->active=CLOCK;empty=0;}else rest(&empty);
 }
 tcpx_service();
 return 1;
}
static int reply(const u8 *p,u32 n){struct Ctx *x=CTX;u8 head[8],tag[32];for(u32 i=0;i<4;i++){head[i]=(u8)(n>>(i*8));head[4+i]=(u8)(x->seq>>(i*8));}frame_tag("RES",x->seq,p,n,tag);return send_all(head,8)&&send_all(p,n)&&send_all(tag,32);}
static int frame_in(u32 *size){
 struct Ctx *x=CTX;u32 empty=0,need=8;x->got=0;
 for(;;){
  tcpx_service();if(want_stop())return IN_STOP;
  if(x->got>=8){u32 n=*(u32 *)BUF;if(n>FRAME_MAX)return IN_LOST;need=8+n+32;if(x->got>=need){*size=n;return IN_OK;}}
  int r=tcpx_recv(BUF+x->got,need-x->got);
  if(r<0)return IN_LOST;
  if(r>0){x->got+=(u32)r;x->active=CLOCK;empty=0;continue;}
  rest(&empty);
 }
}
/* ---- The closed list of orders ---- */
static u64 decimal(const char **p){u64 v=0;const char *s=*p;while(*s>='0'&&*s<='9')v=v*10+(u64)(*s++-'0');while(*s==' ')s++;*p=s;return v;}
static u32 token(const char **p,char *out,u32 max){u32 n=0;const char *s=*p;while(*s&&*s!=' '){if(n+1>=max||(u8)*s<33||(u8)*s>126)return 0;out[n++]=*s++;}out[n]=0;while(*s==' ')s++;*p=s;return n;}
static void show_info(void){
 struct Ctx *x=CTX;u32 files=0;u64 used=0;for(u32 i=0;i<MAX_FILES;i++)if(DIR[i].used){files++;used+=DIR[i].bytes;}
 text("SYSTEM AI servicio 1\nDisco: ");size(x->d.sectors*512);text("\nDatos: ");num(files);text(" archivos, ");size(used);text(" usados\nModulos:");
 const volatile struct PackHeader *h=(void *)(BIG_KVA+BIG_PACK);const volatile struct PackEntry *e=(void *)((const volatile u8 *)h+64);
 for(u32 i=0;i<h->count&&i<32;i++,e++){char n[13];for(u32 k=0;k<12;k++)n[k]=e->name[k];n[12]=0;put(' ');text(n);put('=');num(e->bytes);}
 text("\nReloj: ");num(CLOCK/100);text(" s\n");
}
static void order_put(const char *a){
 struct Ctx *x=CTX;char name[96];u32 n=token(&a,name,sizeof(name));u64 bytes=decimal(&a);
 if(!n||!bytes||*a){text("ERROR: uso poner NOMBRE BYTES\n");return;}
 /* Only the waiting room may be replaced: nothing else the user keeps is overwritten from here. */
 if(dir_find(name)!=MAX_FILES&&!same(name,ESPERA)){text("ERROR: ya existe\n");return;}
 u64 lba=alloc(&x->d,(bytes+511)/512);if(!lba){text("ERROR: disco lleno\n");return;}
 move(x->up_name,name,n+1);x->up_lba=lba;x->up_bytes=bytes;x->up_done=0;x->upload=1;text("OK\n");
}
static void order_chunk(u32 size){
 struct Ctx *x=CTX;u32 n=size-CHUNK_HEAD;u8 *data=BUF+8+CHUNK_HEAD;
 if(!x->upload||!n||n>x->up_bytes-x->up_done||(n%512&&n!=x->up_bytes-x->up_done)){x->upload=0;text("ERROR: trozo no valido\n");return;}
 u32 sectors=(n+511)/512;zero(data+n,sectors*512-n);
 if(!blk(&x->d,data,x->up_lba+x->up_done/512,sectors,1)){x->upload=0;text("ERROR: escritura\n");return;}
 x->up_done+=n;text("OK\n");
}
static void order_end(void){
 struct Ctx *x=CTX;if(!x->upload||x->up_done!=x->up_bytes){x->upload=0;text("ERROR: incompleto\n");return;}
 u32 slot=dir_find(x->up_name);if(slot==MAX_FILES)for(u32 i=0;i<MAX_FILES;i++)if(!DIR[i].used){slot=i;break;}
 x->upload=0;if(slot==MAX_FILES){text("ERROR: directorio lleno\n");return;}
 struct Entry *e=&DIR[slot];zero(e,sizeof(*e));u32 n=0;while(x->up_name[n])n++;move(e->name,x->up_name,n);e->lba=x->up_lba;e->bytes=x->up_bytes;e->used=1;
 if(dir_put(&x->d,slot)){text("OK guardado ");text(x->up_name);put('\n');}else text("ERROR: directorio\n");
}
/* Returns 0 when the reply already went out as raw bytes. */
static int order_read(const char *a){
 struct Ctx *x=CTX;char name[96];u32 n=token(&a,name,sizeof(name));u64 off=decimal(&a),len=decimal(&a);u32 k=n?dir_find(name):MAX_FILES;
 if(k==MAX_FILES){text("ERROR: no existe\n");return 1;}
 if(off>=DIR[k].bytes||!len||len>OUT_MAX-512){text("ERROR: rango\n");return 1;}
 if(len>DIR[k].bytes-off)len=DIR[k].bytes-off;
 u32 skip=(u32)(off%512),sectors=(u32)((skip+len+511)/512);x->capturing=0;
 if(!blk(&x->d,OUT,DIR[k].lba+off/512,sectors,0)){x->capturing=1;x->out=0;text("ERROR: lectura\n");return 1;}
 x->capturing=1;reply(OUT+skip,(u32)len);return 0;
}
static void session(void){
 struct Ctx *x=CTX;x->seq=0;x->upload=0;
 __asm__ volatile("1:rdrand %0\njnc 1b":"=r"(*(u64 *)x->nonce):: "cc");__asm__ volatile("1:rdrand %0\njnc 1b":"=r"(*(u64 *)(x->nonce+8)):: "cc");
 u8 hello[20]={'S','A','I','1'};move(hello+4,x->nonce,16);if(!send_all(hello,20))return;
 for(;;){
  u32 size=0;int got=frame_in(&size);if(got==IN_STOP)x->stop=1;if(got!=IN_OK)return;
  u32 seq=*(u32 *)(BUF+4);u8 tag[32];frame_tag("ORD",seq,BUF+8,size,tag);
  if(!tag_same(tag,BUF+8+size)||seq!=x->seq+1){text("Servicio: orden sin firma valida, rechazada\n");return;}
  x->seq=seq;x->out=0;x->capturing=1;
  if(size>=CHUNK_HEAD&&same((char *)BUF+8,"TROZO"))order_chunk(size);
  else{
   if(size>512){text("ERROR: orden larga\n");}
   else{
    char line[513];move(line,BUF+8,size);line[size]=0;const char *a=line;
    if(word(&a,"hola"))show_info();
    else if(word(&a,"ls")){u32 n=0;for(u32 i=0;i<MAX_FILES;i++)if(DIR[i].used){text(DIR[i].name);put(' ');num(DIR[i].bytes);put('\n');n++;}if(!n)text("Sin archivos\n");}
    else if(word(&a,"poner"))order_put(a);
    else if(word(&a,"fin"))order_end();
    else if(word(&a,"leer")){if(!order_read(a))continue;}
    else if(word(&a,"salir")){x->stop=1;text("Adios\n");}
    else text("ERROR: orden desconocida\n");
   }
  }
  x->capturing=0;if(!reply(OUT,x->out)||x->stop)return;
 }
}
/* The card can be found stopped (state 3) or broken (4) after a restart that kept the RAM: SALIR.MOD
 * stops it before restarting, and the kernel only starts it when its mark is missing. The driver's own
 * gates bring it back, as "net init" does. A broken one is stopped first; if it stays broken, only
 * pulling the plug clears it. */
static u64 rdtsc_now(void){u32 lo,hi;__asm__ volatile("rdtsc":"=a"(lo),"=d"(hi));return (u64)hi<<32|lo;}
static int nic_ready(void){return NIC->magic==SYSAI_E1000_MAGIC&&NIC->state==2;}
/* The card may still read and write memory on its own (PCI bus master) towards the pages of the previous boot:
 * that goes off first, as a clean stop does, and the driver's init turns it on again over its new buffers. */
static void nic_forget(volatile struct Info *n){
 u32 a=0x80000000u|(n->bdf<<8)|4;u16 c;
 __asm__ volatile("outl %0,%1"::"a"(a),"d"((u16)0xcf8));__asm__ volatile("inw %1,%0":"=a"(c):"d"((u16)0xcfc));
 __asm__ volatile("outl %0,%1"::"a"(a),"d"((u16)0xcf8));__asm__ volatile("outw %0,%1"::"a"((u16)(c&~4u)),"d"((u16)0xcfc));
 /* Its four DMA buffers go back to the kernel's allocator (0x8b050, as the driver's release() does): they are
  * still counted as taken, and the new init needs its own. */
 u64 give=*(volatile u64 *)0x8b050;
 for(u32 i=0;i<4;i++){if(n->handle[i]&&give)((u32(*)(u64))give)(n->handle[i]);n->handle[i]=0;n->pa[i]=0;}
 n->pins=0;n->pt=0;n->error=0;n->state=3;
}
/* TARJETA.MOD, if the pack has it: its "reiniciar" also power-cycles the I217's PHY (LANPHYPC), which is
 * what brings back a card that sends but no longer receives (error 7) without pulling the plug. */
static u64 tarjeta_find(void){
 const volatile struct PackHeader *h=(void *)(BIG_KVA+BIG_PACK);if(h->magic!=BIG_MAGIC||h->count>32)return 0;
 const volatile struct PackEntry *e=(const volatile struct PackEntry *)((const volatile u8 *)h+64);
 for(u32 i=0;i<h->count;i++,e++){const char *n="TARJETA.MOD";u32 k=0;while(n[k]&&e->name[k]==n[k])k++;if(n[k]||(k<12&&e->name[k]))continue;
  if(e->offset>h->bytes||e->bytes>h->bytes-e->offset)return 0;return BIG_MOD_KVA+e->offset;}
 return 0;
}
static int nic_repair(void){
 if(web_hooks_clean())text("Servicio: quitados enganches viejos del navegador\n");
 if(NIC->magic!=SYSAI_E1000_MAGIC||!NIC->init_api||!NIC->stop_api)return 0;
 text("Servicio: la tarjeta de red no estaba activa (estado ");num(NIC->state);text(", error ");num(NIC->error);text("); la reinicio\n");
 u64 t=tarjeta_find();
 if(t){static const char line[]="tarjeta reiniciar";__asm__ volatile("sti");((u64(*)(const char *))t)(line);__asm__ volatile("cli");
  if(NIC->state==2){text("Servicio: tarjeta de red activa\n");return 1;}}
 if(NIC->state==2||NIC->state==4)((SysaiNetStop)NIC->stop_api)();
 /* Notes of a card from before a restart without power cut (state 4, error 9: its memory maps are gone):
  * the driver neither stops nor starts it with them, so they are dropped, as MONDAT.BIN does at boot. */
 if(NIC->state==4&&NIC->error==9)nic_forget(NIC);
 /* The driver starts as it always did, with interrupts open; our observer is not installed now. */
 __asm__ volatile("sti");((SysaiNetInit)NIC->init_api)();
 /* At most ~3 s even if the clock stops ticking (a hlt with no interrupt left would never return). */
 u64 until=CLOCK+300,t0=rdtsc_now();while(CLOCK<until&&NIC->state!=2&&rdtsc_now()-t0<9000000000ull)__asm__ volatile("pause");
 __asm__ volatile("cli");
 if(NIC->state==2){text("Servicio: tarjeta de red activa\n");return 1;}
 text("Servicio: no se pudo reiniciar (estado ");num(NIC->state);text(", error ");num(NIC->error);text("). Apaga, quita el enchufe 15 s y vuelve a encender\n");
 return 0;
}
static void connect_loop(u32 ip,u32 port){
 struct Ctx *x=CTX;u32 repairs=0;
 while(!x->stop){
  text("Servicio: llamando al equipo de mantenimiento\n");
  u64 until=CLOCK+1000;u32 empty=0;
  tcpx_start(ip,port,x->low);
  while(!x->stop&&CLOCK<until){
   tcpx_service();if(want_stop()){x->stop=1;break;}
   if(TCPX->state==X_EST||TCPX->state==X_FAIL)break;
   rest(&empty);
  }
  if(!x->stop&&tcpx_open()){text("Servicio: conectado\n");session();
   /* Our FIN after the last reply, and the Lenovo's back: no record is left behind on either side. */
   tcpx_close();u64 fin=CLOCK+300;
   while(CLOCK<fin&&TCPX->state==X_CLOSING){tcpx_service();tcpx_idle();}
   text(TCPX->state==X_CLOSED?"Servicio: conexion cerrada\n":"Servicio: conexion cortada\n");}
  else if(!x->stop){text("Servicio: sin respuesta (estado ");num(TCPX->state);text(", error ");num(TCPX->error);text("), reintentando\n");}
  u32 why=TCPX->error;
  tcpx_release();
  /* Error 2: the card is not ready; 7: nobody answered ARP, as with a card that sends but no longer
   * receives. Once a session: a Lenovo that is really absent must not loop here. */
  if(!x->stop&&(why==XE_CARD||why==XE_ARP||!nic_ready())&&repairs<1){repairs++;nic_repair();}
  until=CLOCK+500;while(!x->stop&&CLOCK<until){net_poll();if(want_stop())x->stop=1;else tcpx_idle();}
 }
 text("Servicio: segmentos ");num(TCPX->segs_in);text(" recibidos, ");num(TCPX->segs_out);text(" enviados, ");num(TCPX->retx);text(" reenvios, ");num(TCPX->dropped);text(" descartados, ");num(TCPX->bad);text(" malos\n");
}
__attribute__((used,noinline)) u64 servicio_impl(const char *line,u64 caller){
 if(web_hooks_clean())text("Servicio: quitados enganches viejos del navegador\n");
 /* The network gates would reset the protocol stack under a caller that lives on it. */
 if((caller>=0x9c000&&caller<0x9d000)||(caller>=0x1f0000&&caller<0x200000)){text("Servicio: no disponible desde aqui\n");return 1;}
 u32 c;__asm__ volatile("cpuid":"=c"(c):"a"(1):"rbx","rdx","cc");if(!(c&(1u<<30))){text("Servicio: el procesador no tiene RDRAND\n");return 1;}
 if(NETI->magic!=SYSAI_NET44_MAGIC||!NETI->configured){text("Servicio: la red no esta lista\n");return 1;}
 const char *a=line;if(!word(&a,"servicio"))word(&a,"servtcp");u32 ip=(192u<<24)|(168u<<16)|(1u<<8)|41u,port=8765;
 if(*a){u32 v=0;for(u32 i=0;i<4;i++){u64 k=decimal(&a);if(k>255||(i<3&&*a!='.')){text("Uso: servicio [A.B.C.D [PUERTO]]\n");return 1;}v=(v<<8)|(u32)k;if(i<3)a++;}ip=v;if(*a){u64 p=decimal(&a);if(!p||p>65535||*a){text("Uso: servicio [A.B.C.D [PUERTO]]\n");return 1;}port=(u32)p;}}
 struct Ctx *x=CTX;zero(x,sizeof(*x));x->active=x->serviced=CLOCK;
 u64 page=((u64(*)(void))*(volatile u64 *)0x6158)();if(page>=0x200000||page<0x1000){if(page)((int(*)(u64))*(volatile u64 *)0x6160)(page);text("Servicio: sin memoria\n");return 1;}x->low=(u8 *)page;
 if(!disk_open(&x->d)){((int(*)(u64))*(volatile u64 *)0x6160)(page);return 1;}
 if(!super_ok(&x->d)||!dir_load(&x->d)){text("Servicio: disco de datos sin formato\n");}
 else if(!key_read(&x->d,x->key))text("Servicio: este sistema no tiene clave de servicio\n");
 else{
  /* Interrupts stay closed and open only between steps (tcpx_service, tcpx_idle): see net/tcpx.h. */
  text("MODO SERVICIO. Pulsa una tecla para salir.\n");keys_clear();
  if(!nic_ready())nic_repair();
  connect_loop(ip,port);text("Servicio apagado\n");keys_clear();
 }
 zero(x->key,32);zero(x->nonce,16);zero(BUF,512);disk_close(&x->d);zero(x->low,4096);((int(*)(u64))*(volatile u64 *)0x6160)(page);
 return 1;
}
/* Own stack: nested network calls reuse the protocol stack and must find it free. */
__attribute__((naked,section(".text.entry"))) u64 servicio_entry(const char *line __attribute__((unused))){__asm__("pushfq\ncli\npushq %rbx\npushq %rbp\nmovq %rsp,%rbx\nmovq %rsp,%rsi\nmovabsq $0x60100000,%rsp\ncld\ncall servicio_impl\nmovq %rbx,%rsp\npopq %rbp\npopq %rbx\npopfq\nret\n");}
_Static_assert(STACK_TOP==0x60100000ull,"entry stack");
