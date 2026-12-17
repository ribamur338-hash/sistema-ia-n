/* Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
 * Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
 * Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
 * Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE. */
/* net/tcpx.h: a TCP client of a module's own, so the kernel's single TCP46 connection stays free
 * for the AI (2026-11-12: after "servicio" the AI said "Sin conexion ahora").
 * One connection per struct Tcpx. Before including, the module defines:
 *   TCPX            pointer to its struct Tcpx (the receive observer has no other way to find it)
 *   TCPX_RX, TCPX_RX_BYTES   receive ring (power of two)
 *   TCPX_TX, TCPX_TX_BYTES   send ring (power of two)
 * Same hooks as RED.MOD: the NIC's receive observer is taken while the connection lives; frames of
 * this connection stay here and every other one goes on to the kernel. ARP through the kernel's
 * table and ping_api; frames leave from a page below 2 MiB through NIC->send_api.
 * Interrupts stay closed while the module works: tcpx_service() opens them for a moment, and
 * tcpx_idle() sleeps with them open, so the observer never runs halfway through a step.
 * Sending is reliable (go-back-N, retransmission from ~300 ms doubling, three duplicate ACKs);
 * receiving takes only in-order data. Window scaling both ways. Close with FIN. */
#ifndef NET_TCPX_H
#define NET_TCPX_H
#include "src/net44_internal.h"
#include "include/e1000_43.h"
#include "include/e1000_rx44.h"
#ifndef TCPX
#error "define TCPX before including net/tcpx.h"
#endif
_Static_assert((TCPX_RX_BYTES&(TCPX_RX_BYTES-1))==0&&(TCPX_TX_BYTES&(TCPX_TX_BYTES-1))==0,"tcpx rings are powers of two");
#define TCPX_CLOCK (*(volatile u64 *)0x8f020)
#define TCPX_NIC ((volatile struct Info *)SYSAI_E1000_ADDRESS)
#define TCPX_RXO ((volatile struct SysaiRx44 *)SYSAI_RX44_ADDRESS)
#define TCPX_NET ((volatile struct Net44Context *)SYSAI_NET44_ADDRESS)
#define TX_FIN 1u
#define TX_SYN 2u
#define TX_RST 4u
#define TX_PSH 8u
#define TX_ACK 16u
#define TCPX_MSS 1460u
#define TCPX_RTO 30u
#define TCPX_RTO_MAX 400u
#define TCPX_TRIES 10u
/* Window offered: the NIC keeps only 8 frames between polls and anything out of order is dropped
 * here, so a burst larger than that costs the sender a timeout. The module may ask for more. */
#ifndef TCPX_RWIN
#define TCPX_RWIN (8u*TCPX_MSS)
#endif
/* Our window scale: the receive ring over 65535. */
#define TCPX_WS (TCPX_RX_BYTES>(1u<<20)?6u:TCPX_RX_BYTES>(1u<<18)?4u:2u)
enum {X_IDLE,X_ARP,X_SYN,X_EST,X_CLOSING,X_CLOSED,X_FAIL};
/* Error numbers: 2 and 7 as the kernel's TCP46, so the callers' repair rules still hold. */
enum {XE_NONE=0,XE_CARD=2,XE_REFUSED=3,XE_RESET=4,XE_SYN=5,XE_LOST=6,XE_ARP=7,XE_HOOK=8};
struct Tcpx {
 /* Offsets from the first byte of each direction: una, nxt, top (highest sent) and tail (queued);
  * rcv (taken in order), cons (read by the module), edge (right edge last advertised). */
 u64 old_cb,timer,tick,last_rx,una,nxt,top,tail,rcv,cons,edge;
 u64 segs_in,segs_out,retx,bad,dropped;
 u8 *low;
 u32 ip,hop,port,lport,iss,irs,state,error,tries,rto,peer_ws,ws_on,mss,wnd,dupacks;
 u32 fin_req,fin_out,fin_sent,fin_acked,fin_got,need_ack,probe,hooked;
 u16 ipid;u8 mac[6];
};
static void tcpx_pause(void){__asm__ volatile("sti\nnop\ncli":::"memory");}
/* sti's shadow lets hlt start before any interrupt: no wake-up is lost. */
static void tcpx_idle(void){__asm__ volatile("sti\nhlt\ncli":::"memory");}
static u32 tcpx_rnd(void){u32 lo,hi;__asm__ volatile("rdtsc":"=a"(lo),"=d"(hi));return lo^(hi*0x9e3779b9u);}
static u32 tcpx_fold(u64 s){while(s>>16)s=(s&0xffff)+(s>>16);return (u32)s;}
static u64 tcpx_sum(u64 s,const u8 *p,u32 n){while(n>=2){s+=(u32)p[0]<<8|p[1];p+=2;n-=2;}if(n)s+=(u32)p[0]<<8;return s;}
static u16 tcpx_tcpsum(u32 src,u32 dst,const u8 *t,u32 n){u64 s=(src>>16)+(src&0xffff)+(dst>>16)+(dst&0xffff)+6+n;return (u16)~tcpx_fold(tcpx_sum(s,t,n));}
static void tcpx_fail(u32 e){struct Tcpx *c=TCPX;if(c->state!=X_FAIL){c->error=e;c->state=X_FAIL;}}
/* ---- One segment out, built in the low page ---- */
static u32 tcpx_ackno(void){struct Tcpx *c=TCPX;return c->irs+1+(u32)c->rcv+c->fin_got;}
static u64 tcpx_offer(void){struct Tcpx *c=TCPX;u64 room=c->cons+TCPX_RX_BYTES-c->rcv;return room>TCPX_RWIN?TCPX_RWIN:room;}
static int tcpx_seg(u8 flags,u32 seq,u64 at,u32 n){
 struct Tcpx *c=TCPX;u8 *f=c->low;for(u32 i=0;i<14+20+20+12;i++)f[i]=0;
 for(u32 i=0;i<6;i++){f[i]=c->mac[i];f[6+i]=TCPX_NIC->mac[i];}f[12]=8;f[13]=0;
 u8 *t=f+34,*o=t+20;u32 hl=20;
 if(flags&TX_SYN){o[0]=2;o[1]=4;put16(o+2,TCPX_MSS);o[4]=1;o[5]=3;o[6]=3;o[7]=TCPX_WS;hl=28;}
 u32 adv=65535;
 if(!(flags&TX_SYN)){u32 ws=c->ws_on?TCPX_WS:0;u64 w=tcpx_offer()>>ws;adv=w>65535?65535:(u32)w;c->edge=c->rcv+((u64)adv<<ws);}
 put16(t,(u16)c->lport);put16(t+2,(u16)c->port);put32(t+4,seq);put32(t+8,flags&TX_ACK?tcpx_ackno():0);t[12]=(u8)((hl/4)<<4);t[13]=flags;put16(t+14,(u16)adv);
 /* Data straight from the send ring, which may wrap. */
 for(u32 i=0;i<n;i++)t[hl+i]=TCPX_TX[(at+i)&(TCPX_TX_BYTES-1)];
 u8 *ip=f+14;u32 src=TCPX_NET->n.ip;ip[0]=0x45;put16(ip+2,(u16)(20+hl+n));put16(ip+4,++c->ipid);put16(ip+6,0x4000);ip[8]=64;ip[9]=6;put32(ip+12,src);put32(ip+16,c->ip);
 put16(ip+10,(u16)~tcpx_fold(tcpx_sum(0,ip,20)));put16(t+16,tcpx_tcpsum(src,c->ip,t,hl+n));
 int ok=((SysaiNetSend)TCPX_NIC->send_api)(f,14+20+hl+n);if(ok)c->segs_out++;
 if(flags&TX_ACK)c->need_ack=0;
 return ok;
}
static u32 tcpx_sndseq(void){struct Tcpx *c=TCPX;return c->iss+1+(u32)c->nxt+(c->fin_out&&c->nxt==c->tail?1u:0u);}
static void tcpx_ack(void){tcpx_seg(TX_ACK,tcpx_sndseq(),0,0);}
/* ---- Frames in ---- */
static void tcpx_options(const u8 *t,u32 hl,u32 *mss,u32 *ws){
 for(u32 i=20;i<hl;){u8 k=t[i];if(!k)break;if(k==1){i++;continue;}if(i+1>=hl||t[i+1]<2||i+t[i+1]>hl)break;
  if(k==2&&t[i+1]==4)*mss=be16(t+i+2);if(k==3&&t[i+1]==3)*ws=t[i+2]+1u;i+=t[i+1];}
}
static void tcpx_in(const u8 *t,u32 n){
 struct Tcpx *c=TCPX;u32 hl=(u32)(t[12]>>4)*4;
 if(hl<20||hl>n||tcpx_tcpsum(c->ip,TCPX_NET->n.ip,t,n)){c->bad++;return;}
 u8 fl=t[13];u32 seq=be32(t+4),ack=be32(t+8),win=be16(t+14),size=n-hl;c->segs_in++;c->last_rx=TCPX_CLOCK;
 if(c->state==X_SYN){
  if(fl&TX_RST){if((fl&TX_ACK)&&ack==c->iss+1)tcpx_fail(XE_REFUSED);return;}
  if((fl&(TX_SYN|TX_ACK))!=(TX_SYN|TX_ACK)||ack!=c->iss+1)return;
  u32 mss=536,ws=0;tcpx_options(t,hl,&mss,&ws);
  c->mss=mss<TCPX_MSS?mss:TCPX_MSS;if(c->mss<64)c->mss=64;
  c->ws_on=ws?1:0;c->peer_ws=ws?(ws-1>14?14:ws-1):0;
  c->irs=seq;c->wnd=win;c->state=X_EST;c->need_ack=1;c->tries=0;c->rto=TCPX_RTO;c->timer=0;return;
 }
 if(c->state!=X_EST&&c->state!=X_CLOSING)return;
 int32_t off=(int32_t)(seq-(c->irs+1+(u32)c->rcv));
 if(fl&TX_RST){if(off>=0&&(u64)off<TCPX_RX_BYTES)tcpx_fail(XE_RESET);return;}
 if(fl&TX_SYN){c->need_ack=1;return;}
 if(fl&TX_ACK){
  int32_t d=(int32_t)(ack-(c->iss+1+(u32)c->una));u64 lim=c->top-c->una+(c->fin_sent?1u:0u);
  u32 w=win<<c->peer_ws;
  if(d>0&&(u64)d<=lim){
   c->una+=(u64)d;if(c->una>c->tail){c->una=c->tail;c->fin_acked=1;}
   if(c->nxt<c->una)c->nxt=c->una;
   c->tries=0;c->rto=TCPX_RTO;c->timer=0;c->dupacks=0;c->probe=0;c->wnd=w;
  }
  else if(d==0){
   /* Same ACK again, no data, nothing new: three of them and the lost segment goes again. */
   if(!size&&!(fl&TX_FIN)&&w==c->wnd&&c->una<c->top){if(++c->dupacks==3){c->nxt=c->una;c->fin_out=0;c->retx++;}}
   c->wnd=w;
  }
 }
 if(size){
  if(off>0){c->dropped++;c->need_ack=1;}
  else{
   u32 skip=(u32)-off;
   if(skip>=size)c->need_ack=1;
   else{
    u64 room=c->cons+TCPX_RX_BYTES-c->rcv;u32 k=size-skip;if(k>room){k=(u32)room;c->dropped++;}
    for(u32 i=0;i<k;i++)TCPX_RX[(c->rcv+i)&(TCPX_RX_BYTES-1)]=t[hl+skip+i];
    c->rcv+=k;c->need_ack=1;
   }
  }
 }
 /* The FIN counts only once everything before it is in. */
 if((fl&TX_FIN)&&!c->fin_got&&seq+size==c->irs+1+(u32)c->rcv){c->fin_got=1;c->need_ack=1;}
}
/* The observer the driver calls: ours stays here, the rest goes on to the kernel. */
static void tcpx_hook(const volatile u8 *vf,u32 len){
 struct Tcpx *c=TCPX;const u8 *f=(const u8 *)vf;
 if(len>=54&&f[12]==8&&f[13]==0&&f[14]==0x45&&f[23]==6){
  u32 tot=be16(f+16),src=be32(f+26),dst=be32(f+30);
  if(src==c->ip&&dst==TCPX_NET->n.ip&&tot>=40&&tot<=len-14&&!(be16(f+20)&0x3fff)){
   const u8 *t=f+34;
   if(be16(t)==c->port&&be16(t+2)==c->lport){if(tcpx_fold(tcpx_sum(0,f+14,20))==0xffff)tcpx_in(t,tot-20);else c->bad++;return;}
  }
 }
 ((SysaiRxObserver)c->old_cb)(vf,len);
}
/* ---- Neighbour ---- */
static int tcpx_arp(void){
 struct Tcpx *c=TCPX;
 for(u32 i=0;i<8;i++)if(TCPX_NET->arp[i].ip==c->hop&&TCPX_NET->arp[i].expires>TCPX_CLOCK){for(u32 k=0;k<6;k++)c->mac[k]=TCPX_NET->arp[i].mac[k];return 1;}
 return 0;
}
static void tcpx_syn(void){struct Tcpx *c=TCPX;c->state=X_SYN;c->timer=TCPX_CLOCK+100;c->tries=1;tcpx_seg(TX_SYN,c->iss,0,0);}
/* ---- The module's side ---- */
/* Starts a connection; tcpx_service() carries it on. Returns 0 (with c->error) if it cannot even start. */
static int tcpx_start(u32 ip,u32 port,u8 *low){
 struct Tcpx *c=TCPX;u8 *keep=low;
 {u8 *z=(u8 *)c;for(u32 i=0;i<sizeof(*c);i++)z[i]=0;}
 c->low=keep;c->ip=ip;c->port=port;c->lport=40000+(tcpx_rnd()&8191);c->iss=tcpx_rnd();c->rto=TCPX_RTO;c->mss=536;
 c->tick=c->last_rx=TCPX_CLOCK;
 if(TCPX_NIC->magic!=SYSAI_E1000_MAGIC||TCPX_NIC->state!=2||!TCPX_NIC->send_api||!TCPX_NIC->poll_api||TCPX_NET->n.magic!=SYSAI_NET44_MAGIC||!TCPX_NET->n.configured){c->error=XE_CARD;c->state=X_FAIL;return 0;}
 if(TCPX_RXO->magic!=SYSAI_RX44_MAGIC||!TCPX_RXO->callback){c->error=XE_HOOK;c->state=X_FAIL;return 0;}
 u32 me=TCPX_NET->n.ip,mask=TCPX_NET->n.mask;
 c->hop=(ip&mask)==(me&mask)?ip:TCPX_NET->n.gateway;if(!c->hop){c->error=XE_ARP;c->state=X_FAIL;return 0;}
 c->old_cb=TCPX_RXO->callback;TCPX_RXO->callback=(u64)tcpx_hook;c->hooked=1;
 if(tcpx_arp())tcpx_syn();
 else{c->state=X_ARP;c->tries=1;c->timer=TCPX_CLOCK+100;((SysaiPing)TCPX_NET->n.ping_api)(ip);}
 return 1;
}
static void tcpx_pump(void){
 struct Tcpx *c=TCPX;u64 right=c->una+c->wnd;
 if(c->probe&&right<=c->nxt&&c->nxt<c->tail)right=c->nxt+1;
 while(c->nxt<c->tail&&c->nxt<right){
  u64 k=c->tail-c->nxt;if(k>c->mss)k=c->mss;if(k>right-c->nxt)k=right-c->nxt;
  if(!tcpx_seg(TX_ACK|TX_PSH,c->iss+1+(u32)c->nxt,c->nxt,(u32)k))break;
  c->nxt+=k;if(c->nxt>c->top)c->top=c->nxt;
 }
 c->probe=0;
 if(c->fin_req&&!c->fin_out&&c->nxt==c->tail){if(tcpx_seg(TX_FIN|TX_ACK,c->iss+1+(u32)c->tail,0,0)){c->fin_out=c->fin_sent=1;}}
}
static void tcpx_service(void){
 struct Tcpx *c=TCPX;
 tcpx_pause();((SysaiNetPoll)TCPX_NIC->poll_api)();
 u64 now=TCPX_CLOCK;if(now!=c->tick){c->tick=now;((SysaiIpPoll)TCPX_NET->n.poll_api)();}
 if(c->state==X_ARP){
  if(tcpx_arp())tcpx_syn();
  else if(now>=c->timer){if(c->tries>=3){tcpx_fail(XE_ARP);return;}c->tries++;c->timer=now+100;((SysaiPing)TCPX_NET->n.ping_api)(c->ip);}
  return;
 }
 if(c->state==X_SYN){if(now>=c->timer){if(c->tries>=5){tcpx_fail(XE_SYN);return;}c->tries++;c->timer=now+100*c->tries;tcpx_seg(TX_SYN,c->iss,0,0);}return;}
 if(c->state!=X_EST&&c->state!=X_CLOSING)return;
 tcpx_pump();
 /* Something not yet confirmed: the timer runs; when it fires everything from una goes again. */
 int flight=c->una<c->tail||(c->fin_sent&&!c->fin_acked);
 if(!flight)c->timer=0;
 else if(!c->timer)c->timer=now+c->rto;
 else if(now>=c->timer){
  if(!c->wnd&&c->una<c->tail){c->probe=1;if(now-c->last_rx>6000){tcpx_fail(XE_LOST);return;}}
  else if(++c->tries>TCPX_TRIES){tcpx_fail(XE_LOST);return;}
  c->rto=c->rto*2>TCPX_RTO_MAX?TCPX_RTO_MAX:c->rto*2;c->timer=now+c->rto;c->nxt=c->una;c->fin_out=0;c->retx++;
  tcpx_pump();
 }
 if(c->need_ack)tcpx_ack();
 if(c->state==X_CLOSING&&c->fin_acked&&c->fin_got)c->state=X_CLOSED;
}
/* Queues what fits in the send ring; returns how many bytes. */
static u32 tcpx_send(const u8 *p,u32 n){
 struct Tcpx *c=TCPX;if(c->state!=X_EST||c->fin_req)return 0;
 u64 room=TCPX_TX_BYTES-(c->tail-c->una);if(n>room)n=(u32)room;
 for(u32 i=0;i<n;i++)TCPX_TX[(c->tail+i)&(TCPX_TX_BYTES-1)]=p[i];
 c->tail+=n;return n;
}
/* Bytes read (0: nothing yet); -1 once the other side has closed and everything was read, or on failure. */
static int tcpx_recv(u8 *p,u32 n){
 struct Tcpx *c=TCPX;u64 have=c->rcv-c->cons;if(have>n)have=n;
 for(u64 i=0;i<have;i++)p[i]=TCPX_RX[(c->cons+i)&(TCPX_RX_BYTES-1)];
 c->cons+=have;
 /* Window update when half of what may be offered has opened since the last one advertised. */
 if(have&&c->rcv+tcpx_offer()>=c->edge+TCPX_RWIN/2)c->need_ack=1;
 if(have)return (int)have;
 if(c->fin_got||(c->state!=X_EST&&c->state!=X_CLOSING))return -1;
 return 0;
}
static int tcpx_open(void){struct Tcpx *c=TCPX;return c->state==X_EST;}
/* Everything queued has been confirmed by the other side. */
static int tcpx_flushed(void){struct Tcpx *c=TCPX;return c->una==c->tail;}
/* Our FIN goes after the last queued byte. */
static void tcpx_close(void){struct Tcpx *c=TCPX;if(c->state==X_EST){c->fin_req=1;c->state=X_CLOSING;}}
/* The observer goes back to the kernel; a connection that did not close cleanly is reset. */
static void tcpx_release(void){
 struct Tcpx *c=TCPX;
 if(c->hooked){TCPX_RXO->callback=c->old_cb;c->hooked=0;}
 if(c->irs&&c->state!=X_CLOSED&&c->state!=X_IDLE&&!(c->state==X_FAIL&&(c->error==XE_RESET||c->error==XE_REFUSED)))tcpx_seg(TX_RST|TX_ACK,tcpx_sndseq(),0,0);
 c->state=X_IDLE;
}
#endif
