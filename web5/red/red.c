/* Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
 * Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
 * Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
 * Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE. */
/* RED.MOD: a TCP of its own and HTTP downloads straight to the data disk.
 * The kernel's TCP is not touched. While a download lasts this module takes the NIC's receive
 * observer: frames of its own connection stay here, every other frame goes on to the kernel as
 * before, and the observer is given back when it ends.
 * Receiver side: MSS 1460, window scaling and SACK, a 4 MiB window over a ring in the shared
 * region, segments out of order kept in place. The disk writes 2 MiB at a time while the next
 * 2 MiB fill. The directory entry is written only at the end, and only if the SHA-256 matches
 * the one given (on the command line or in the server's X-SHA256 header).
 * Downloaded bytes are data: nothing here runs them. */
#pragma clang diagnostic ignored "-Wunused-function"
#include "../disco/core.h"
#include "../disco/hmac.h"
#include "../net/src/net44_internal.h"
#include "../net/include/e1000_43.h"
#include "../net/include/e1000_rx44.h"
#include "../net/include/http47.h"
#include "../net/include/http58.h"
#include "../net/include/tls50.h"
/* Same place as SERVICIO.MOD's context: the two never run together. */
typedef int32_t i32;typedef int64_t i64;
#define CTX ((struct Ctx *)(BIG_KVA+0xf0000ull))
#define STACK_TOP (BIG_KVA+0x100000ull)
#define RING ((u8 *)(BIG_KVA+BIG_SINK))
#define RING_BYTES 0x400000ull
#define STG_BYTES 0x200000u
#define STG(i) ((u8 *)(BIG_KVA+BIG_SINK+RING_BYTES+(u64)(i)*STG_BYTES))
_Static_assert(RING_BYTES+2ull*STG_BYTES<=BIG_SINK_BYTES,"ring and staging fit the sink");
#define CLOCK (*(volatile u64 *)0x8f020)
#define NIC ((volatile struct Info *)SYSAI_E1000_ADDRESS)
#define RXO ((volatile struct SysaiRx44 *)SYSAI_RX44_ADDRESS)
#define NETC ((volatile struct Net44Context *)SYSAI_NET44_ADDRESS)
#define DNSI ((const volatile struct Dns45Info *)SYSAI_DNS45_ADDRESS)
#define T_FIN 1u
#define T_SYN 2u
#define T_RST 4u
#define T_PSH 8u
#define T_ACK 16u
#define WSCALE 7u
#define MSS 1460u
/* Work between two polls stays short: the NIC holds only 8 frames. */
#define SLICE 4096u
enum {S_IDLE,S_SYN,S_EST,S_DONE,S_FAIL};
struct Span {u64 a,b;};
struct Ctx {
 struct Disk d;struct Sha sha;
 u64 old_cb,t0,last_rx,timer,rcv,cons,fin_off,edge,body_len,body_got,lba,written;
 u64 segs,dups,ooo_segs,trims,bad,acks,disk_ticks,disk_start,loops,frames,full_polls;
 struct Span ooo[8];
 const char *err;u8 *low;
 u32 ip,hop,port,lport,state,iss,irs,snd_nxt,snd_una,tries,ws_mine,sack_ok;
 u32 fin,fin_got,need_ack,ack_now,send_req,nooo,req_len,measure,has_want,has_server,status,hdr_done,chunked,has_length;
 u32 cur,fill,busy,busy_bytes;u16 ipid;u8 mac[6];
 u8 want[32],server[32];
 char name[96],host[128],path[128];
 u8 req[512];
};
_Static_assert(sizeof(struct Ctx)<0x1000,"context stays below the stack");
/* ---- Small helpers ---- */
static u32 rnd(void){u32 lo,hi;__asm__ volatile("rdtsc":"=a"(lo),"=d"(hi));return lo^(hi*0x9e3779b9u);}
static void hex(const u8 *h){for(u32 i=0;i<32;i++){put("0123456789abcdef"[h[i]>>4]);put("0123456789abcdef"[h[i]&15]);}}
static int unhex(const char *s,u8 *out){for(u32 i=0;i<64;i++){char c=s[i];u32 v;if(c>='0'&&c<='9')v=(u32)(c-'0');else if(c>='a'&&c<='f')v=(u32)(c-'a'+10);else if(c>='A'&&c<='F')v=(u32)(c-'A'+10);else return 0;if(i&1)out[i/2]|=(u8)v;else out[i/2]=(u8)(v<<4);}return 1;}
static void ip_text(u32 ip){for(u32 i=0;i<4;i++){if(i)put('.');num((ip>>(24-i*8))&255);}}
static void mib(u64 b){num(b>>20);put(',');num(((b&0xfffff)*10)>>20);text(" MiB");}
static void speed(u64 bytes,u64 ticks){if(!ticks)ticks=1;u64 kib=bytes*100/ticks/1024;num(kib/1024);put(',');num((kib%1024)*10/1024);text(" MiB/s");}
static void fail(const char *why){struct Ctx *x=CTX;if(x->state!=S_FAIL){x->err=why;x->state=S_FAIL;}}
static void refresh(void){((void(*)(u32,u64))FRAME_ENTRY)(13,0);}
static int key_pressed(void){volatile u32 *head=(void *)0x6101c,*tail=(void *)0x61020;const volatile u8 *keys=(void *)0x61100;int p=0;while(*tail!=*head){u8 k=keys[*tail];*tail=(*tail+1)&63;if(k<0x80&&k!=0xe0)p=1;}return p;}
static void keys_clear(void){*(volatile u32 *)0x61020=*(volatile u32 *)0x6101c;}
static void net_poll(void){((SysaiIpPoll)NETC->n.poll_api)();}
static void pause_irq(void){__asm__ volatile("sti\nnop\ncli":::"memory");}
/* ---- Checksums ---- */
static u32 fold(u64 s){while(s>>16)s=(s&0xffff)+(s>>16);return (u32)s;}
static u64 sum_bytes(u64 s,const u8 *p,u32 n){while(n>=2){s+=(u32)p[0]<<8|p[1];p+=2;n-=2;}if(n)s+=(u32)p[0]<<8;return s;}
static u16 tcp_sum(u32 src,u32 dst,const u8 *t,u32 n){u64 s=(src>>16)+(src&0xffff)+(dst>>16)+(dst&0xffff)+6+n;return (u16)~fold(sum_bytes(s,t,n));}
/* ---- Sending: one frame built in the low page, out through the driver ---- */
static u32 ack_no(void){struct Ctx *x=CTX;return x->irs+1+(u32)x->rcv+x->fin_got;}
static int tx(u8 flags,u32 seq,const u8 *data,u32 n){
 struct Ctx *x=CTX;u8 *f=x->low;zero(f,14+20+60);
 move(f,x->mac,6);for(u32 i=0;i<6;i++)f[6+i]=NIC->mac[i];f[12]=8;f[13]=0;
 u8 *t=f+34,*o=t+20;u32 hl=20;
 if(flags&T_SYN){o[0]=2;o[1]=4;put16(o+2,MSS);o[4]=1;o[5]=3;o[6]=3;o[7]=WSCALE;o[8]=1;o[9]=1;o[10]=4;o[11]=2;hl=32;}
 else if(x->sack_ok&&x->nooo){u32 k=x->nooo<3?x->nooo:3;o[0]=1;o[1]=1;o[2]=5;o[3]=(u8)(2+8*k);
  for(u32 i=0;i<k;i++){put32(o+4+8*i,x->irs+1+(u32)x->ooo[i].a);put32(o+8+8*i,x->irs+1+(u32)x->ooo[i].b);}hl=24+8*k;}
 u64 right=x->cons+RING_BYTES,win=right>x->rcv?right-x->rcv:0;
 u32 adv;if(flags&T_SYN)adv=65535;else{u64 w=win>>x->ws_mine;adv=w>65535?65535:(u32)w;x->edge=x->rcv+((u64)adv<<x->ws_mine);}
 put16(t,(u16)x->lport);put16(t+2,(u16)x->port);put32(t+4,seq);put32(t+8,flags&T_ACK?ack_no():0);t[12]=(u8)((hl/4)<<4);t[13]=flags;put16(t+14,(u16)adv);
 if(n)move(t+hl,data,n);
 u8 *ip=f+14;u32 src=NETC->n.ip;ip[0]=0x45;put16(ip+2,(u16)(20+hl+n));put16(ip+4,++x->ipid);put16(ip+6,0x4000);ip[8]=64;ip[9]=6;put32(ip+12,src);put32(ip+16,x->ip);
 put16(ip+10,(u16)~fold(sum_bytes(0,ip,20)));put16(t+16,tcp_sum(src,x->ip,t,hl+n));
 return ((SysaiNetSend)NIC->send_api)(f,14+20+hl+n);
}
static void send_ack(void){struct Ctx *x=CTX;if(tx(T_ACK,x->snd_nxt,0,0))x->acks++;x->need_ack=x->ack_now=0;}
/* ---- Receiving ---- */
static void ooo_add(u64 a,u64 b){
 struct Ctx *x=CTX;
 for(u32 i=0;i<x->nooo;){if(x->ooo[i].b<a||x->ooo[i].a>b){i++;continue;}if(x->ooo[i].a<a)a=x->ooo[i].a;if(x->ooo[i].b>b)b=x->ooo[i].b;for(u32 j=i;j+1<x->nooo;j++)x->ooo[j]=x->ooo[j+1];x->nooo--;}
 if(x->nooo==8)x->nooo=7;
 for(u32 j=x->nooo;j>0;j--)x->ooo[j]=x->ooo[j-1];x->ooo[0].a=a;x->ooo[0].b=b;x->nooo++;
}
static void ooo_merge(void){
 struct Ctx *x=CTX;
 for(u32 i=0;i<x->nooo;){if(x->ooo[i].a>x->rcv){i++;continue;}if(x->ooo[i].b>x->rcv)x->rcv=x->ooo[i].b;for(u32 j=i;j+1<x->nooo;j++)x->ooo[j]=x->ooo[j+1];x->nooo--;i=0;}
}
static void ring_put(u64 at,const u8 *p,u32 n){u64 pos=at%RING_BYTES;u32 first=RING_BYTES-pos<n?(u32)(RING_BYTES-pos):n;move(RING+pos,p,first);if(n>first)move(RING,p+first,n-first);}
static void options(const u8 *t,u32 hl,u32 *ws,u32 *sack){
 for(u32 i=20;i<hl;){u8 k=t[i];if(!k)break;if(k==1){i++;continue;}if(i+1>=hl||t[i+1]<2||i+t[i+1]>hl)break;
  if(k==3&&t[i+1]==3)*ws=1;if(k==4&&t[i+1]==2)*sack=1;i+=t[i+1];}
}
static void tcp_in(const u8 *t,u32 n){
 struct Ctx *x=CTX;u32 hl=(u32)(t[12]>>4)*4;
 if(hl<20||hl>n){x->bad++;return;}
 if(tcp_sum(x->ip,NETC->n.ip,t,n)){x->bad++;return;}
 u8 fl=t[13];u32 seq=be32(t+4),ack=be32(t+8),size=n-hl;x->last_rx=CLOCK;x->segs++;
 if(x->state==S_SYN){
  if(fl&T_RST){if((fl&T_ACK)&&ack==x->iss+1)fail("el equipo remoto rechaza la conexion (puerto cerrado)");return;}
  if((fl&(T_SYN|T_ACK))!=(T_SYN|T_ACK)||ack!=x->iss+1)return;
  u32 ws=0,sack=0;options(t,hl,&ws,&sack);x->ws_mine=ws?WSCALE:0;x->sack_ok=sack;
  x->irs=seq;x->snd_una=ack;x->state=S_EST;x->send_req=1;return;
 }
 if(x->state!=S_EST)return;
 i32 off=(i32)(seq-(x->irs+1+(u32)x->rcv));
 if(fl&T_RST){if(off>=0&&(u64)off<RING_BYTES)fail("el servidor ha cortado la conexion");return;}
 if(fl&T_SYN){x->ack_now=1;return;}
 if((fl&T_ACK)&&(i32)(ack-x->snd_una)>0&&(i32)(ack-x->snd_nxt)<=0)x->snd_una=ack;
 if(off<-(i32)0x40000000||off>(i32)0x40000000){x->bad++;return;}
 i64 s=(i64)x->rcv+off,e=s+size;
 if(size){
  if(e<=(i64)x->rcv){x->dups++;send_ack();}
  else{
   u32 skip=0;if(s<(i64)x->rcv){skip=(u32)((i64)x->rcv-s);s=(i64)x->rcv;}
   i64 lim=(i64)(x->cons+RING_BYTES);if(e>lim){e=lim;x->trims++;x->ack_now=1;}
   if(e>s){
    ring_put((u64)s,t+hl+skip,(u32)(e-s));
    if((u64)s==x->rcv){x->rcv=(u64)e;if(x->nooo){ooo_merge();x->ack_now=1;}}
    /* One duplicate ACK per segment past a hole, right away: three of them start the
     * sender's fast retransmit, one ACK for a whole batch would not. */
    else{ooo_add((u64)s,(u64)e);x->ooo_segs++;send_ack();}
   }
   x->need_ack=1;
  }
 }
 if(fl&T_FIN){x->fin=1;x->fin_off=(u64)((i64)x->rcv+off+size);x->ack_now=1;}
 if(x->fin&&!x->fin_got&&x->rcv>=x->fin_off){x->rcv=x->fin_off;x->fin_got=1;x->ack_now=1;}
}
/* The observer the driver calls: ours stays here, the rest goes on to the kernel. */
static void hook(const volatile u8 *vf,u32 len){
 struct Ctx *x=CTX;const u8 *f=(const u8 *)vf;
 if(len>=54&&f[12]==8&&f[13]==0&&f[14]==0x45&&f[23]==6){
  u32 tot=be16(f+16),src=be32(f+26),dst=be32(f+30);
  if(src==x->ip&&dst==NETC->n.ip&&tot>=40&&tot<=len-14&&!(be16(f+20)&0x3fff)){
   const u8 *t=f+34;
   if(be16(t)==x->port&&be16(t+2)==x->lport){if(fold(sum_bytes(0,f+14,20))==0xffff)tcp_in(t,tot-20);else x->bad++;return;}
  }
 }
 ((SysaiRxObserver)x->old_cb)(vf,len);
}
/* ---- Disk: the write runs while the network keeps going ---- */
static void io_go(u32 p,void *data,u8 cmd,u64 lba,u32 count,u32 bytes){
 u32 b=0x100+p*0x80;volatile u32 *h=(void *)CMD;volatile u8 *f=(void *)(CMD+0x500);volatile u32 *prd=(void *)(CMD+0x580);zero((void *)CMD,1024+256+256);
 h[0]=5|1u<<6|1u<<16;h[2]=(u32)PHYS(CMD+0x500);
 f[0]=0x27;f[1]=0x80;f[2]=cmd;f[4]=(u8)lba;f[5]=(u8)(lba>>8);f[6]=(u8)(lba>>16);f[7]=0x40;f[8]=(u8)(lba>>24);f[9]=(u8)(lba>>32);f[10]=(u8)(lba>>40);f[12]=(u8)count;f[13]=(u8)(count>>8);
 prd[0]=(u32)PHYS(data);prd[1]=(u32)(PHYS(data)>>32);prd[3]=bytes-1;
 __asm__ volatile("mfence":::"memory");wr(b+0x10,~0u);wr(b+0x38,1);
}
static int io_state(u32 p){u32 b=0x100+p*0x80;if(rd(b+0x10)&(1u<<30))return -1;if(rd(b+0x38)&1)return 0;return (rd(b+0x20)&1)?-1:1;}
/* Same padlock as blk(): never below the files area, never past the disk. */
static int write_start(void){
 struct Ctx *x=CTX;u32 n=x->fill,sec=(n+511)/512;zero(STG(x->cur)+n,sec*512-n);
 u64 lba=x->lba+x->written/512;if(lba<FILES_LBA||lba+sec>x->d.sectors)return 0;
 io_go(x->d.port,STG(x->cur),0x35,lba,sec,sec*512);x->busy=1;x->busy_bytes=n;x->disk_start=CLOCK;x->cur^=1;x->fill=0;return 1;
}
/* ---- HTTP ---- */
static int lower(int c){return c>='A'&&c<='Z'?c+32:c;}
static int field(const u8 *p,const char *name){while(*name){if(lower(*p++)!=*name++)return 0;}return 1;}
static void header(void){
 struct Ctx *x=CTX;u64 have=x->rcv-x->cons;if(have>16384)have=16384;
 u32 end=0;for(u32 i=0;i+3<have;i++)if(RING[i]=='\r'&&RING[i+1]=='\n'&&RING[i+2]=='\r'&&RING[i+3]=='\n'){end=i+4;break;}
 if(!end){if(have>=16384)fail("la cabecera HTTP es demasiado larga");else if(x->fin_got)fail("el servidor ha cerrado sin responder");return;}
 const u8 *p=RING;if(end<12||!field(p,"http/1.")){fail("la respuesta no es HTTP");return;}
 x->status=(u32)(p[9]-'0')*100+(u32)(p[10]-'0')*10+(u32)(p[11]-'0');
 for(u32 i=0;i<end;){u32 j=i;while(j<end&&p[j]!='\n')j++;const u8 *l=p+i;u32 n=j-i;
  if(n>15&&field(l,"content-length:")){u64 v=0;u32 k=15;while(k<n&&l[k]==' ')k++;u32 dg=0;while(k<n&&l[k]>='0'&&l[k]<='9'){v=v*10+(u64)(l[k++]-'0');dg++;}if(dg&&dg<16){x->body_len=v;x->has_length=1;}}
  else if(n>18&&field(l,"transfer-encoding:")){for(u32 k=18;k+7<=n;k++)if(field(l+k,"chunked"))x->chunked=1;}
  else if(n>9&&field(l,"x-sha256:")){u32 k=9;while(k<n&&l[k]==' ')k++;if(k+64<=n&&unhex((const char *)l+k,x->server))x->has_server=1;}
  else if(n>9&&field(l,"location:")&&x->status/100==3){text("Redirige a: ");for(u32 k=9;k<n&&l[k]!='\r';k++)put(l[k]>=32&&l[k]<127?l[k]:'?');put('\n');}
  i=j+1;}
 if(x->status!=200){text("El servidor responde ");num(x->status);put('\n');fail(x->status/100==3?"redireccion (si va a https:// aun no se puede)":"el servidor no entrega el archivo");return;}
 if(x->chunked||!x->has_length){fail("el servidor no dice el tamano (Content-Length)");return;}
 x->cons=end;x->hdr_done=1;x->t0=CLOCK;
 if(!x->measure){u64 sec=(x->body_len+511)/512;x->lba=alloc(&x->d,sec?sec:1);if(!x->lba){fail("no hay sitio en el disco de datos");return;}}
 text("Tamano: ");mib(x->body_len);text(x->has_server?", el servidor da la huella":"");put('\n');refresh();
}
static int complete(void){struct Ctx *x=CTX;return x->hdr_done&&x->body_got==x->body_len&&!x->fill&&!x->busy;}
static void consume(void){
 struct Ctx *x=CTX;
 if(x->busy){int r=io_state(x->d.port);if(r<0){fail("error de escritura en el disco");return;}
  if(r>0){x->busy=0;x->written+=x->busy_bytes;x->disk_ticks+=CLOCK-x->disk_start;}
  else if(CLOCK-x->disk_start>3000){fail("el disco no termina de escribir");return;}}
 if(!x->hdr_done){header();if(!x->hdr_done)return;}
 u64 left=x->body_len-x->body_got;
 if(x->fill==STG_BYTES||(!left&&x->fill)){
  if(x->measure){x->fill=0;}
  else if(!x->busy){if(!write_start()){fail("escritura fuera del area de datos");return;}}
  else return;
 }
 u64 k=x->rcv-x->cons;if(k>left)k=left;if(k>STG_BYTES-x->fill)k=STG_BYTES-x->fill;if(k>SLICE)k=SLICE;
 if(k){u64 pos=x->cons%RING_BYTES;u32 first=RING_BYTES-pos<k?(u32)(RING_BYTES-pos):(u32)k;u8 *d=STG(x->cur)+x->fill;
  move(d,RING+pos,first);if(k>first)move(d+first,RING,(u32)k-first);sha_add(&x->sha,d,k);
  x->fill+=(u32)k;x->cons+=k;x->body_got+=k;
  /* Window update only when what the sender may still send has fallen below half. */
  u64 maxw=(u64)65535<<x->ws_mine;if(maxw>RING_BYTES)maxw=RING_BYTES;
  if(x->edge<x->rcv+maxw/2&&x->cons+RING_BYTES>x->edge)x->need_ack=1;}
 if(x->fin_got&&x->cons==x->rcv&&x->body_got<x->body_len)fail("la conexion se ha cerrado antes de terminar");
}
/* ---- The connection's life ---- */
static void progress(void){
 struct Ctx *x=CTX;if(!x->hdr_done)return;text("  ");mib(x->body_got);text(" de ");mib(x->body_len);text("  ");speed(x->body_got,CLOCK-x->t0);
 if(x->body_len){text("  ");num(x->body_got*100/x->body_len);put('%');}put('\n');refresh();
}
static void run(void){
 struct Ctx *x=CTX;x->t0=CLOCK;x->iss=rnd();x->snd_nxt=x->iss+1;x->state=S_SYN;x->tries=1;x->last_rx=CLOCK;x->timer=CLOCK+100;
 if(!tx(T_SYN,x->iss,0,0)){fail("la tarjeta de red no envia");return;}
 u64 tick=CLOCK,shown=CLOCK;
 while(x->state==S_SYN||x->state==S_EST){
  pause_irq();{int got=((SysaiNetPoll)NIC->poll_api)();x->loops++;if(got>0)x->frames+=(u64)got;if(got>=8)x->full_polls++;}
  u64 now=CLOCK;
  if(now!=tick){tick=now;net_poll();if(key_pressed()){fail("detenido por el usuario");break;}}
  if(x->state==S_SYN&&now>=x->timer){if(x->tries>=5){fail("sin respuesta del servidor");break;}x->tries++;x->timer=now+100*x->tries;tx(T_SYN,x->iss,0,0);}
  if(x->state==S_EST){
   if(x->send_req){x->send_req=0;x->snd_nxt=x->iss+1+x->req_len;x->tries=0;x->timer=now+100;if(tx(T_ACK|T_PSH,x->iss+1,x->req,x->req_len))x->need_ack=x->ack_now=0;text("Conectado, pidiendo el archivo\n");refresh();}
   else if(x->snd_una!=x->snd_nxt&&now>=x->timer){if(++x->tries>5){fail("el servidor no confirma la peticion");break;}x->timer=now+100*(x->tries+1);tx(T_ACK|T_PSH,x->iss+1,x->req,x->req_len);}
   if(x->need_ack||x->ack_now)send_ack();
   consume();if(x->state==S_EST&&complete())x->state=S_DONE;
  }
  if(now-x->last_rx>3000)fail("30 s sin datos del servidor");
  if(now-shown>=500){shown=now;progress();}
 }
 /* Close: our FIN, then a short wait so the server's last segments are acknowledged. */
 if(x->state==S_DONE){tx(T_FIN|T_ACK,x->snd_nxt,0,0);x->snd_nxt++;u64 end=CLOCK+50;while(CLOCK<end&&!x->fin_got){pause_irq();((SysaiNetPoll)NIC->poll_api)();if(x->need_ack||x->ack_now)send_ack();}if(x->fin_got)send_ack();}
 else if(x->irs)tx(T_RST|T_ACK,x->snd_nxt,0,0);
}
/* ---- Before connecting: address, route and neighbour ---- */
static int parse_url(const char *u){
 struct Ctx *x=CTX;
 if(u[0]=='h'&&u[1]=='t'&&u[2]=='t'&&u[3]=='p'&&u[4]=='s'&&u[5]==':'){text("HTTPS aun no esta en RED.MOD: usa http:// (por ejemplo el servidor del Lenovo)\n");return 0;}
 const char *h="http://";while(*h&&*u==*h){u++;h++;}if(*h){text("La direccion ha de empezar por http://\n");return 0;}
 u32 n=0;while(*u&&*u!='/'&&*u!=':'&&*u!=' '){if(n>=127)return 0;x->host[n++]=*u++;}x->host[n]=0;if(!n)return 0;
 x->port=80;if(*u==':'){u++;u32 p=0,dg=0;while(*u>='0'&&*u<='9'){p=p*10+(u32)(*u++-'0');if(++dg>5)return 0;}if(!p||p>65535)return 0;x->port=p;}
 n=0;if(*u!='/')x->path[n++]='/';while(*u&&*u!=' '){if(n>=127||(u8)*u<33||(u8)*u>126)return 0;x->path[n++]=*u++;}x->path[n]=0;
 return 1;
}
static int literal(const char *s,u32 *ip){u32 v=0;for(u32 i=0;i<4;i++){u32 o=0,dg=0;while(*s>='0'&&*s<='9'){o=o*10+(u32)(*s++-'0');if(++dg>3)return 0;}if(!dg||o>255)return 0;v=v<<8|o;if(i<3&&*s++!='.')return 0;}if(*s)return 0;*ip=v;return 1;}
static int resolve(void){
 struct Ctx *x=CTX;if(literal(x->host,&x->ip))return 1;
 u32 n=0;while(x->host[n])n++;move(x->low,x->host,n+1);
 if(DNSI->magic!=SYSAI_DNS45_MAGIC||!((SysaiDnsQuery)DNSI->query_api)((const char *)x->low)){text("DNS: no se puede preguntar\n");return 0;}
 u64 end=CLOCK+800;
 while(CLOCK<end){pause_irq();net_poll();u32 st=DNSI->state;if(st==D45_RESOLVED){x->ip=DNSI->result;return 1;}if(st==D45_FAILED||st==D45_TIMED_OUT)break;}
 text("DNS: no se encuentra ");text(x->host);put('\n');return 0;
}
static int arp_find(u32 hop,u8 *mac){for(u32 i=0;i<8;i++)if(NETC->arp[i].ip==hop&&NETC->arp[i].expires>CLOCK){for(u32 k=0;k<6;k++)mac[k]=NETC->arp[i].mac[k];return 1;}return 0;}
static int neighbour(void){
 struct Ctx *x=CTX;u32 me=NETC->n.ip,mask=NETC->n.mask;
 u32 top=x->ip>>24;if(!top||top==127||top>=224||x->ip==me){text("Direccion no valida\n");return 0;}
 x->hop=(x->ip&mask)==(me&mask)?x->ip:NETC->n.gateway;if(!x->hop){text("Sin ruta: falta la puerta de enlace\n");return 0;}
 for(u32 tries=0;tries<3;tries++){
  if(arp_find(x->hop,x->mac))return 1;
  /* The kernel's ping asks ARP for the next hop; the echo itself does not matter. */
  ((SysaiPing)NETC->n.ping_api)(x->ip);
  u64 end=CLOCK+100;while(CLOCK<end){pause_irq();net_poll();if(arp_find(x->hop,x->mac))return 1;}
 }
 text("No contesta ");ip_text(x->hop);text(" (ARP)\n");return 0;
}
static void request(void){
 struct Ctx *x=CTX;u8 *r=x->req;u32 n=0;
#define ADD(s) do{const char *q_=(s);while(*q_)r[n++]=(u8)*q_++;}while(0)
 ADD("GET ");ADD(x->path);ADD(" HTTP/1.1\r\nHost: ");ADD(x->host);
 if(x->port!=80){char b[8];u32 k=0,p=x->port;do{b[k++]=(char)('0'+p%10);p/=10;}while(p);r[n++]=':';while(k)r[n++]=(u8)b[--k];}
 ADD("\r\nUser-Agent: SYSTEMAI-RED/1\r\nAccept: */*\r\nAccept-Encoding: identity\r\nConnection: close\r\n\r\n");
#undef ADD
 x->req_len=n;
}
/* ---- The end: flush, compare, publish ---- */
static void finish(void){
 struct Ctx *x=CTX;u8 h[32];sha_end(&x->sha,h);
 u64 t=CLOCK-x->t0;text("Recibido: ");mib(x->body_got);text(" en ");num(t/100);text(" s, ");speed(x->body_got,t);put('\n');
 text("SHA-256 ");hex(h);put('\n');
 const u8 *ref=x->has_want?x->want:x->has_server?x->server:0;
 if(ref&&!tag_same(h,ref)){text("HUELLA DISTINTA: el archivo NO se guarda\n");return;}
 if(x->measure){text(ref?"Huella correcta (solo medida, no se guarda)\n":"Solo medida, no se guarda\n");return;}
 if(!io(x->d.port,0,0xea,0,0,0,0)){text("ERROR vaciando la cache del disco: no se guarda\n");return;}
 u32 slot=MAX_FILES;for(u32 i=0;i<MAX_FILES;i++)if(!DIR[i].used){slot=i;break;}
 if(slot==MAX_FILES||dir_find(x->name)!=MAX_FILES){text("ERROR: directorio lleno o nombre ya usado\n");return;}
 struct Entry *e=&DIR[slot];zero(e,sizeof(*e));u32 n=0;while(x->name[n])n++;move(e->name,x->name,n);e->lba=x->lba;e->bytes=x->body_len;e->used=1;
 if(!dir_put(&x->d,slot)){text("ERROR escribiendo el directorio\n");return;}
 text("Guardado ");text(x->name);text(ref?" con la huella comprobada\n":" (sin huella de referencia: comprueba la de arriba)\n");
}
static void usage(void){text("Uso: red bajar http://IP[:PUERTO]/RUTA NOMBRE [SHA256]\n     red medir http://IP[:PUERTO]/RUTA   (solo mide, no guarda)\nUna tecla la detiene.\n");}
/* Read only: every value that can make the kernel refuse to load the HTTPS module without saying why. */
static void show_v(const char *n,u64 v){text(n);put('=');num(v);put(' ');}
static void state_show(void){
 const volatile struct Http58Control *s=http58();const volatile struct Http60Refs *r=http60_refs();const volatile struct Tls50Api *t=(void *)TLS50_ADDRESS;const volatile struct Http47Info *h=(void *)SYSAI_HTTP47_ADDRESS;
 text("HTTPS: ");show_v("magic_ok",s->magic==HTTP58_MAGIC);show_v("state",s->state);show_v("error",s->error);show_v("loads",s->loads);show_v("failures",s->failures);show_v("busy",s->busy);show_v("owned",s->owned);put('\n');
 text("REFS: ");show_v("refs",r->refs);show_v("operation",r->operation_ref);show_v("peak",r->refs_peak);show_v("ref_error",r->ref_error);put('\n');
 text("TLS: ");show_v("magic_ok",t->magic==TLS50_MAGIC);show_v("active",t->active);show_v("busy",t->busy);put('\n');
 text("HTTP: ");show_v("state",h->state);show_v("error",h->error);show_v("status",h->status);put('\n');
 text("PMM 0x170: ");for(u32 i=0;i<8;i++){num(*(volatile u8 *)(0x10000ull+0x170+i));put(' ');}put('\n');
 /* The three things load58 checks for error 4: the frame's state, its page table entry, and that the allocator accepts it. */
 text("PTE: ");for(u32 i=0;i<5;i++){u64 e=*(volatile u64 *)(0x4000ull+(0x170ull+i)*8);for(int s=60;s>=0;s-=4)put("0123456789abcdef"[(e>>s)&15]);put(' ');}put('\n');
 u32 hist[10];for(u32 i=0;i<10;i++)hist[i]=0;for(u32 f=0x100;f<0x200;f++){u8 v=*(volatile u8 *)(0x10000ull+f);hist[v<9?v:9]++;}
 text("POOL 1-2 MiB: ");for(u32 i=0;i<10;i++)if(hist[i]){put('s');num(i);put('=');num(hist[i]);put(' ');}show_v("pista",*(volatile u32 *)0x6150);put('\n');
 text("Libres desde 0x170: ");u32 first=0;for(u32 f=0x100;f<0x200;f++)if(*(volatile u8 *)(0x10000ull+f)==1){first=f;break;}show_v("primera",first);
 u64 got=((u64(*)(u64))*(volatile u64 *)0x6168)(0x170000);show_v("reserva",got);if(got)show_v("libera",((u64(*)(u64))*(volatile u64 *)0x6160)(0x170000));put('\n');
}
__attribute__((used,noinline)) u64 red_impl(const char *line,u64 caller){
 if((caller>=0x9c000&&caller<0x9d000)||(caller>=0x1f0000&&caller<0x200000)){text("Red: no disponible desde aqui\n");return 1;}
 struct Ctx *x=CTX;zero(x,sizeof(*x));
 const char *a=line;word(&a,"red");
 if(word(&a,"estado")){state_show();return 1;}
 if(word(&a,"medir"))x->measure=1;else if(!word(&a,"bajar")){usage();return 1;}
 if(!parse_url(a)){usage();return 1;}
 while(*a&&*a!=' ')a++;while(*a==' ')a++;
 if(!x->measure){u32 n=0;while(*a&&*a!=' '){if(n>=95||(u8)*a<33||(u8)*a>126){text("Nombre no valido\n");return 1;}x->name[n++]=*a++;}x->name[n]=0;while(*a==' ')a++;
  if(!n){usage();return 1;}
  if(*a){u32 k=0;while(a[k]&&a[k]!=' ')k++;if(k!=64||!unhex(a,x->want)){text("La huella ha de tener 64 cifras hexadecimales\n");return 1;}x->has_want=1;}}
 if(NIC->magic!=SYSAI_E1000_MAGIC||NIC->state!=2||!NIC->send_api||!NIC->poll_api||!NETC->n.configured||NETC->n.magic!=SYSAI_NET44_MAGIC){text("Red: la tarjeta o la IP no estan listas\n");return 1;}
 if(RXO->magic!=SYSAI_RX44_MAGIC||!RXO->callback){text("Red: el nucleo no ha enlazado la recepcion\n");return 1;}
 u64 page=((u64(*)(void))*(volatile u64 *)0x6158)();if(page>=0x200000||page<0x1000){if(page)((int(*)(u64))*(volatile u64 *)0x6160)(page);text("Red: sin memoria\n");return 1;}x->low=(u8 *)page;
 int disk=0;
 if(!x->measure){
  if(!disk_open(&x->d))goto out;disk=1;
  if(!super_ok(&x->d)||!dir_load(&x->d)){text("Disco de datos sin formato\n");goto out;}
  if(dir_find(x->name)!=MAX_FILES){text("Ya existe ");text(x->name);text(": borralo antes (disco borrar NOMBRE)\n");goto out;}
 }
 keys_clear();
 if(!resolve()||!neighbour())goto out;
 request();sha_init(&x->sha);x->lport=40000+(rnd()&8191);
 text(x->measure?"Midiendo ":"Bajando ");text(x->host);put(' ');ip_text(x->ip);put(':');num(x->port);text(x->path);text("\nPulsa una tecla para detener.\n");refresh();
 /* Take the observer; the kernel's stays at hand for every frame that is not ours. */
 x->old_cb=RXO->callback;RXO->callback=(u64)hook;
 run();
 RXO->callback=x->old_cb;
 if(x->busy){u64 end=CLOCK+3000;while(io_state(x->d.port)==0&&CLOCK<end)pause_irq();}
 if(x->state==S_DONE)finish();else{text("FALLO: ");text(x->err?x->err:"?");put('\n');if(x->hdr_done){text("Recibido ");mib(x->body_got);text(". No se guarda nada.\n");}}
 text("Segmentos ");num(x->segs);text(", fuera de orden ");num(x->ooo_segs);text(", repetidos ");num(x->dups);text(", recortados ");num(x->trims);text(", malos ");num(x->bad);text(", ACK ");num(x->acks);text("\nVueltas ");num(x->loops);text(", tramas ");num(x->frames);text(", sondeos llenos ");num(x->full_polls);text(", reloj ");num(CLOCK-x->t0);put('\n');
out:
 keys_clear();if(disk)disk_close(&x->d);zero(x->low,4096);((int(*)(u64))*(volatile u64 *)0x6160)(page);refresh();
 return 1;
}
/* Own stack; interrupts open only between polls, so the observer never runs halfway through a step. */
__attribute__((naked,section(".text.entry"))) u64 red_entry(const char *line __attribute__((unused))){__asm__("pushfq\ncli\npushq %rbx\npushq %rbp\nmovq %rsp,%rbx\nmovq %rsp,%rsi\nmovabsq $0x60100000,%rsp\ncld\ncall red_impl\nmovq %rbx,%rsp\npopq %rbp\npopq %rbx\npopfq\nret\n");}
_Static_assert(STACK_TOP==0x60100000ull,"entry stack");
