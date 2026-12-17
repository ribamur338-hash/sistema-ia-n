/* Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
 * Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
 * Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
 * Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE. */
/* WEB.MOD: the browser's own connections (web/web.h says why and how NAV uses them).
 * Resident: once installed it runs on two pointers in RAM, the NIC's poll and its receive observer,
 * until the next boot. MONDAT.BIN calls the entry with 1 once a second (install or put the hooks back);
 * the console word "web" shows the state and "web prueba HOST [PUERTO] [RUTA]" fetches a page with it.
 * It never calls the kernel's network gates: those share one protocol stack, and the poll it rides on
 * may already be running on it. So ARP and DNS are its own too, through the NIC alone. */
#pragma clang diagnostic ignored "-Wunused-function"
#include "../disco/core.h"
#include "web.h"
#include "../net/include/dns45.h"
#include "../net/include/utc482.h"
struct Tcpx;
/* The module's state, in a page of the kernel's allocator (kernel only). Fixed head for the poll wrapper. */
struct WebK {
 u64 magic,kernel_poll,stack_top;u32 busy,cur_i;struct Tcpx *cur;u64 kernel_cb;
 u8 *low;u64 pages[3];
 u64 last_use[WEB_CONNS];u32 want_dns[WEB_CONNS],opening[WEB_CONNS];
 /* DNS: one question at a time; a few answers kept. */
 u32 dns_busy,dns_id,dns_port,dns_tries,dns_ip,dns_done,dns_server,dns_hop;u64 dns_timer;char dns_name[256];
 struct {char name[64];u32 ip;u32 pad;u64 until;} cache[8];u32 cache_next;
 /* ARP answers it asked for itself. */
 struct {u32 ip;u8 mac[6];u16 pad;u64 until;} arp[4];u32 arp_next,arp_want;u64 arp_timer;
 u64 utc_base,clock_base,utc_gen;
};
_Static_assert(__builtin_offsetof(struct WebK,kernel_poll)==8&&__builtin_offsetof(struct WebK,stack_top)==16&&__builtin_offsetof(struct WebK,busy)==24,"poll wrapper offsets");
_Static_assert(sizeof(struct WebK)<=0xC00,"state before the connections");
#define WK (*(struct WebK *const *)WEB_SLOT_VA)
#define TCPX (WK->cur)
#define TCPX_RX ((u8 *)(BIG_KVA+WEB_RX_OFF+(u64)WK->cur_i*WEB_RX_BYTES))
#define TCPX_RX_BYTES WEB_RX_BYTES
#define TCPX_TX ((u8 *)(BIG_KVA+WEB_TX_OFF+(u64)WK->cur_i*WEB_TX_BYTES))
#define TCPX_TX_BYTES WEB_TX_BYTES
#include "../net/tcpx.h"
#include "limpia.h"
_Static_assert(sizeof(struct Tcpx)<=0x100,"connection record");
#define CONN(k,i) ((struct Tcpx *)((u8 *)(k)+0xC00+(u64)(i)*0x100))
#define BOX ((volatile struct WebBox *)(BIG_KVA+WEB_OFF))
#define CLOCK (*(volatile u64 *)0x8f020)
#define DNS ((const volatile struct Dns45Info *)SYSAI_DNS45_ADDRESS)
#define UTC ((const volatile struct Utc482Info *)SYSAI_UTC482_ADDRESS)
#define IDLE_LIMIT (120ull*100)
#define STACK_TOP (BIG_KVA+0x100000ull)
static void wk_use(struct WebK *k,u32 i){k->cur=CONN(k,i);k->cur_i=i;}
/* ---- Frames of its own: ARP and DNS ---- */
static int arp_find(struct WebK *k,u32 ip,u8 *mac){
 u64 now=CLOCK;
 for(u32 i=0;i<8;i++)if(TCPX_NET->arp[i].ip==ip&&TCPX_NET->arp[i].expires>now){for(u32 j=0;j<6;j++)mac[j]=TCPX_NET->arp[i].mac[j];return 1;}
 for(u32 i=0;i<4;i++)if(k->arp[i].ip==ip&&k->arp[i].until>now){for(u32 j=0;j<6;j++)mac[j]=k->arp[i].mac[j];return 1;}
 return 0;
}
static void arp_ask(struct WebK *k,u32 ip){
 u8 *f=k->low;for(u32 i=0;i<60;i++)f[i]=0;
 for(u32 i=0;i<6;i++){f[i]=0xff;f[6+i]=TCPX_NIC->mac[i];f[22+i]=TCPX_NIC->mac[i];}
 f[12]=8;f[13]=6;f[15]=1;f[16]=8;f[18]=6;f[19]=4;f[21]=1;put32(f+28,TCPX_NET->n.ip);put32(f+38,ip);
 k->arp_want=ip;k->arp_timer=CLOCK;BOX->arp_asked++;((SysaiNetSend)TCPX_NIC->send_api)(f,60);
}
static u32 hop_for(u32 ip){u32 me=TCPX_NET->n.ip,mask=TCPX_NET->n.mask;return (ip&mask)==(me&mask)?ip:TCPX_NET->n.gateway;}
static int name_ok(const char *n){u32 i=0;for(;n[i];i++){char c=n[i];if(i>=253||!((c>='a'&&c<='z')||(c>='0'&&c<='9')||c=='-'||c=='.'))return 0;}return i>0&&n[0]!='.'&&n[i-1]!='.';}
static int name_same(const volatile char *a,const char *b){u32 i=0;for(;b[i];i++)if(a[i]!=b[i])return 0;return !a[i];}
static void dns_send(struct WebK *k){
 u8 mac[6];if(!arp_find(k,k->dns_hop,mac)){if(CLOCK-k->arp_timer>=50||k->arp_want!=k->dns_hop)arp_ask(k,k->dns_hop);return;}
 u8 *f=k->low,*q=f+42;u32 n=12;for(u32 i=0;i<12;i++)q[i]=0;put16(q,(u16)k->dns_id);q[2]=1;q[5]=1;
 const char *s=k->dns_name;while(*s){u32 l=0;while(s[l]&&s[l]!='.')l++;q[n++]=(u8)l;for(u32 i=0;i<l;i++)q[n++]=(u8)s[i];s+=l;if(*s)s++;}
 q[n++]=0;q[n++]=0;q[n++]=1;q[n++]=0;q[n++]=1;
 for(u32 i=0;i<6;i++){f[i]=mac[i];f[6+i]=TCPX_NIC->mac[i];}f[12]=8;f[13]=0;
 u8 *ip=f+14,*u=f+34;for(u32 i=0;i<20;i++)ip[i]=0;ip[0]=0x45;put16(ip+2,(u16)(28+n));put16(ip+4,(u16)(k->dns_id^0x5a5a));ip[8]=64;ip[9]=17;put32(ip+12,TCPX_NET->n.ip);put32(ip+16,k->dns_server);
 put16(ip+10,(u16)~tcpx_fold(tcpx_sum(0,ip,20)));put16(u,(u16)k->dns_port);put16(u+2,53);put16(u+4,(u16)(8+n));put16(u+6,0);
 if(((SysaiNetSend)TCPX_NIC->send_api)(f,42+n))BOX->dns_queries++;
}
static int dns_skip(const u8 *p,u32 n,u32 *at){
 for(u32 hops=0;hops<128;hops++){if(*at>=n)return 0;u8 l=p[*at];if(!l){(*at)++;return 1;}if((l&0xc0)==0xc0){*at+=2;return *at<=n;}if(l&0xc0)return 0;*at+=1u+l;}
 return 0;
}
/* Called from the observer: only notes the answer; the step that follows uses it. */
static void dns_in(struct WebK *k,const u8 *p,u32 n){
 if(n<12||be16(p)!=k->dns_id||!(p[2]&0x80))return;
 if((p[3]&15)!=0){k->dns_ip=0;k->dns_done=1;return;}
 u32 qd=be16(p+4),an=be16(p+6),at=12;
 for(u32 i=0;i<qd;i++){if(!dns_skip(p,n,&at))return;at+=4;}
 for(u32 i=0;i<an&&i<32;i++){
  if(!dns_skip(p,n,&at)||at+10>n)break;u32 type=be16(p+at),cls=be16(p+at+2),len=be16(p+at+8);at+=10;if(at+len>n)break;
  if(type==1&&cls==1&&len==4){u32 ip=be32(p+at);if(ip&&ip!=0xffffffffu){k->dns_ip=ip;k->dns_done=1;return;}}
  at+=len;
 }
 k->dns_ip=0;k->dns_done=1;
}
static void dns_answer(struct WebK *k,u32 ip,const char *name){
 if(ip){u32 j=k->cache_next++%8;u32 l=0;for(;name[l]&&l<63;l++)k->cache[j].name[l]=name[l];if(name[l])l=0;k->cache[j].name[l]=0;k->cache[j].ip=ip;k->cache[j].until=CLOCK+300ull*100;}
 for(u32 i=0;i<WEB_CONNS;i++)if(k->want_dns[i]&&name_same(BOX->s[i].host,name)){k->want_dns[i]=0;k->opening[i]=ip?ip:~0u;}
}
static u32 dns_cached(struct WebK *k,const volatile char *name){
 u64 now=CLOCK;for(u32 i=0;i<8;i++)if(k->cache[i].ip&&k->cache[i].until>now){u32 j=0;while(j<64&&k->cache[i].name[j]&&k->cache[i].name[j]==name[j])j++;if(j<64&&!k->cache[i].name[j]&&!name[j])return k->cache[i].ip;}
 return 0;
}
static void dns_step(struct WebK *k){
 u64 now=CLOCK;
 if(k->dns_busy){
  if(k->dns_done){k->dns_busy=0;dns_answer(k,k->dns_ip,k->dns_name);return;}
  if(now>=k->dns_timer){if(++k->dns_tries>4){k->dns_busy=0;dns_answer(k,0,k->dns_name);return;}k->dns_timer=now+150;dns_send(k);}
  else if(k->dns_tries&&k->arp_want==k->dns_hop){u8 mac[6];if(arp_find(k,k->dns_hop,mac)&&k->dns_tries==1&&now-k->arp_timer<150){k->dns_tries=2;dns_send(k);}}
  return;
 }
 for(u32 i=0;i<WEB_CONNS;i++)if(k->want_dns[i]){
  const volatile char *h=BOX->s[i].host;u32 l=0;while(l<255&&h[l]){k->dns_name[l]=h[l];l++;}k->dns_name[l]=0;
  k->dns_server=DNS->magic==SYSAI_DNS45_MAGIC&&DNS->server?DNS->server:0;if(!k->dns_server){dns_answer(k,0,k->dns_name);return;}
  BOX->dns_server=k->dns_server;k->dns_hop=hop_for(k->dns_server);
  k->dns_busy=1;k->dns_done=0;k->dns_ip=0;k->dns_tries=1;k->dns_id=tcpx_rnd()&0xffff;k->dns_port=50000+(tcpx_rnd()%10000);k->dns_timer=now+150;dns_send(k);return;
 }
}
/* ---- The observer ---- */
static void web_rx(const volatile u8 *vf,u32 len){
 struct WebK *k=WK;
 /* Our state gone (a restart that kept the card's pointers): the kernel's observer back, and this frame to it. */
 if((u64)k<0x1000||(u64)k>=0x200000||k->magic!=WEB_KMAGIC){web_hooks_clean();u64 cb=TCPX_RXO->callback;if(cb&&cb<BIG_KVA)((SysaiRxObserver)cb)(vf,len);return;}
 const u8 *f=(const u8 *)vf;BOX->frames_in++;
 if(len>=42&&f[12]==8&&f[13]==6&&be16(f+20)==2){u32 spa=be32(f+28);if(spa&&spa==k->arp_want){u32 j=k->arp_next++%4;k->arp[j].ip=spa;for(u32 i=0;i<6;i++)k->arp[j].mac[i]=f[22+i];k->arp[j].until=CLOCK+6000;}}
 else if(len>=34&&f[12]==8&&f[13]==0&&(f[14]&0xf0)==0x40&&!(be16(f+20)&0x3fff)){
  u32 ihl=(u32)(f[14]&15)*4,tot=be16(f+16),src=be32(f+26),dst=be32(f+30);
  if(ihl>=20&&tot>=ihl+8&&tot<=len-14&&dst==TCPX_NET->n.ip&&tcpx_fold(tcpx_sum(0,f+14,ihl))==0xffff){
   const u8 *t=f+14+ihl;u32 n=tot-ihl;
   if(f[23]==6&&n>=20){u32 sp=be16(t),dp=be16(t+2);
    for(u32 i=0;i<WEB_CONNS;i++){struct Tcpx *c=CONN(k,i);if(c->state!=X_IDLE&&c->lport==dp&&c->port==sp&&c->ip==src){if(ihl==20){wk_use(k,i);tcpx_in(t,n);}return;}}}
   if(f[23]==17&&n>=8&&k->dns_busy&&src==k->dns_server&&be16(t)==53&&be16(t+2)==k->dns_port){dns_in(k,t+8,n-8);return;}
  }
 }
 ((SysaiRxObserver)k->kernel_cb)(vf,len);
}
/* ---- One step per poll ---- */
static void sock_fail(struct WebK *k,u32 i,u32 e){wk_use(k,i);struct Tcpx *c=TCPX;c->state=X_FAIL;c->error=e;k->want_dns[i]=k->opening[i]=0;}
static void sock_open(struct WebK *k,u32 i,u32 ip){
 volatile struct WebSock *s=&BOX->s[i];wk_use(k,i);struct Tcpx *c=TCPX;u8 *low=k->low;
 {u8 *z=(u8 *)c;for(u32 j=0;j<sizeof(*c);j++)z[j]=0;}
 c->low=low;c->ip=ip;c->port=s->port;c->iss=tcpx_rnd();c->rto=TCPX_RTO;c->mss=536;c->tick=c->last_rx=CLOCK;
 for(;;){c->lport=49152+(tcpx_rnd()%16000);u32 j=0;for(;j<WEB_CONNS;j++)if(j!=i&&CONN(k,j)->state!=X_IDLE&&CONN(k,j)->lport==c->lport)break;if(j==WEB_CONNS)break;}
 c->hop=hop_for(ip);if(!c->hop){c->state=X_FAIL;c->error=XE_ARP;return;}
 if(arp_find(k,c->hop,c->mac))tcpx_syn();
 else{c->state=X_ARP;c->tries=1;c->timer=CLOCK+100;arp_ask(k,c->hop);}
 k->last_use[i]=CLOCK;
}
static void sock_order(struct WebK *k,u32 i){
 volatile struct WebSock *s=&BOX->s[i];u32 cmd=s->cmd;wk_use(k,i);struct Tcpx *c=TCPX;
 if(cmd==WC_OPEN||cmd==WC_ABORT){
  if(c->irs&&(c->state==X_EST||c->state==X_CLOSING||c->state==X_SYN))tcpx_seg(TX_RST|TX_ACK,tcpx_sndseq(),0,0);
  {u8 *z=(u8 *)c;for(u32 j=0;j<sizeof(*c);j++)z[j]=0;}k->want_dns[i]=k->opening[i]=0;
  if(cmd==WC_ABORT)return;
  char h[256];u32 l=0;while(l<255&&s->host[l]){h[l]=s->host[l];l++;}h[l]=0;
  u32 port=s->port,ip=s->ip;
  if(!port||port>65535){sock_fail(k,i,WE_BAD);return;}
  if(ip){if((ip>>24)==0||(ip>>24)==127||(ip>>24)>=224){sock_fail(k,i,WE_BAD);return;}sock_open(k,i,ip);return;}
  if(!name_ok(h)){sock_fail(k,i,WE_NAME);return;}
  u32 got=dns_cached(k,s->host);if(got){BOX->dns_cached++;sock_open(k,i,got);return;}
  k->want_dns[i]=1;k->last_use[i]=CLOCK;return;
 }
 if(cmd==WC_CLOSE){if(c->state==X_EST)tcpx_close();else if(c->state==X_SYN||c->state==X_ARP){c->state=X_IDLE;}}
}
static void sock_step(struct WebK *k,u32 i,u64 now){
 volatile struct WebSock *s=&BOX->s[i];
 u32 req=s->req;if(req!=s->done){sock_order(k,i);s->done=req;}
 wk_use(k,i);struct Tcpx *c=TCPX;
 if(k->opening[i]){u32 ip=k->opening[i];k->opening[i]=0;if(ip==~0u)sock_fail(k,i,WE_DNS);else sock_open(k,i,ip);}
 if(c->state==X_ARP){
  if(arp_find(k,c->hop,c->mac))tcpx_syn();
  else if(now>=c->timer){if(c->tries>=3)tcpx_fail(XE_ARP);else{c->tries++;c->timer=now+100;arp_ask(k,c->hop);}}
 }
 else if(c->state==X_SYN){if(now>=c->timer){if(c->tries>=5)tcpx_fail(XE_SYN);else{c->tries++;c->timer=now+100*c->tries;tcpx_seg(TX_SYN,c->iss,0,0);}}}
 else if(c->state==X_EST||c->state==X_CLOSING){
  /* What NAV queued and read, checked: the rings never run past what is really there. */
  u64 tail=s->tx_tail,cons=s->rx_cons;
  if(!c->fin_req&&tail>c->tail&&tail-c->una<=TCPX_TX_BYTES){c->tail=tail;k->last_use[i]=now;}
  if(cons>c->cons&&cons<=c->rcv){c->cons=cons;k->last_use[i]=now;if(c->rcv+tcpx_offer()>=c->edge+TCPX_RWIN/2)c->need_ack=1;}
  if(c->last_rx>k->last_use[i])k->last_use[i]=c->last_rx;
  tcpx_pump();
  int flight=c->una<c->tail||(c->fin_sent&&!c->fin_acked);
  if(!flight)c->timer=0;
  else if(!c->timer)c->timer=now+c->rto;
  else if(now>=c->timer){
   if(!c->wnd&&c->una<c->tail){c->probe=1;if(now-c->last_rx>6000)tcpx_fail(XE_LOST);}
   else if(++c->tries>TCPX_TRIES)tcpx_fail(XE_LOST);
   if(c->state!=X_FAIL){c->rto=c->rto*2>TCPX_RTO_MAX?TCPX_RTO_MAX:c->rto*2;c->timer=now+c->rto;c->nxt=c->una;c->fin_out=0;c->retx++;tcpx_pump();}
  }
  if(c->state!=X_FAIL&&c->need_ack)tcpx_ack();
  if(c->state==X_CLOSING&&c->fin_acked&&c->fin_got)c->state=X_CLOSED;
  /* Left open and forgotten: reset after two minutes without anything. */
  if((c->state==X_EST||c->state==X_CLOSING)&&now-k->last_use[i]>IDLE_LIMIT){tcpx_seg(TX_RST|TX_ACK,tcpx_sndseq(),0,0);c->state=X_FAIL;c->error=WE_GONE;}
 }
 static const u8 MAP[]={WS_IDLE,WS_ARP,WS_SYN,WS_OPEN,WS_CLOSING,WS_CLOSED,WS_FAIL};
 u32 st=k->want_dns[i]?WS_DNS:c->state<=X_FAIL?MAP[c->state]:WS_FAIL;
 s->rx_head=c->rcv;s->tx_acked=c->una;s->fin=c->fin_got;s->peer=c->ip;s->lport=c->lport;s->retx=c->retx;s->segs=c->segs_in;s->error=c->error;s->state=st;
}
static void web_time(struct WebK *k,u64 now){
 if(UTC->magic==SYSAI_UTC482_MAGIC&&UTC->state==U482_VALID&&UTC->generation!=k->utc_gen&&UTC->value.unix_seconds){k->utc_gen=UTC->generation;k->utc_base=UTC->value.unix_seconds;k->clock_base=now;}
 if(k->utc_base)BOX->unix_time=k->utc_base+(now-k->clock_base)/100;
}
__attribute__((used,noinline)) void web_tick(void){
 struct WebK *k=WK;if(!k||k->magic!=WEB_KMAGIC)return;
 if(TCPX_NIC->magic!=SYSAI_E1000_MAGIC||TCPX_NIC->state!=2||!TCPX_NET->n.configured)return;
 u64 now=CLOCK;volatile struct WebBox *b=BOX;b->beats++;b->clock=now;web_time(k,now);
 dns_step(k);
 for(u32 i=0;i<WEB_CONNS;i++){volatile struct WebSock *s=&b->s[i];if(s->req!=s->done||CONN(k,i)->state!=X_IDLE||k->want_dns[i]||k->opening[i])sock_step(k,i,now);}
}
/* web_poll without our state: the kernel's functions back (web/limpia.h), and this poll done by the kernel's own. */
__attribute__((used,noinline)) static int web_poll_lost(void){web_hooks_clean();u64 p=TCPX_NIC->poll_api;if(p&&p<BIG_KVA)return ((SysaiNetPoll)p)();return 0;}
/* The NIC's poll, wrapped: the driver's first (on the caller's stack), then one step on our own. */
__attribute__((naked)) static int web_poll(void){__asm__(
 "pushq %rbx\npushq %rbp\npushq %r12\n"
 "movabsq $0x600efff0,%rax\nmovq (%rax),%rbx\n"
 "cmpq $0x1000,%rbx\njb 9f\ncmpq $0x200000,%rbx\njae 9f\nmovabsq $0x314b424557,%rax\ncmpq %rax,(%rbx)\njne 9f\n"
 "callq *8(%rbx)\nmovl %eax,%r12d\n"
 "pushfq\ncli\n"
 "cmpl $0,24(%rbx)\njne 1f\nmovl $1,24(%rbx)\n"
 "movq %rsp,%rbp\nmovq 16(%rbx),%rsp\ncld\ncall web_tick\nmovq %rbp,%rsp\nmovl $0,24(%rbx)\n"
 "1:\npopfq\nmovl %r12d,%eax\npopq %r12\npopq %rbp\npopq %rbx\nret\n"
 "9:\npopq %r12\npopq %rbp\npopq %rbx\njmp web_poll_lost\n");}
/* ---- Install, or put the hooks back ---- */
static u64 page_get(void){u64 p=((u64(*)(void))*(volatile u64 *)0x6158)();if(p<0x1000||p>=0x200000){if(p)((int(*)(u64))*(volatile u64 *)0x6160)(p);return 0;}zero((void *)p,4096);return p;}
__attribute__((used,noinline)) u64 web_install(void){
 struct WebK *k=*(struct WebK *volatile *)WEB_SLOT_VA;
 if(!k||k->magic!=WEB_KMAGIC){
  u64 a=page_get(),st=page_get(),lo=page_get();
  if(!a||!st||!lo){if(a)((int(*)(u64))*(volatile u64 *)0x6160)(a);if(st)((int(*)(u64))*(volatile u64 *)0x6160)(st);if(lo)((int(*)(u64))*(volatile u64 *)0x6160)(lo);return 0;}
  k=(struct WebK *)a;k->pages[0]=a;k->pages[1]=st;k->pages[2]=lo;k->stack_top=st+4096;k->low=(u8 *)lo;
  volatile struct WebBox *b=BOX;zero((void *)b,sizeof(*b));b->version=1;b->conns=WEB_CONNS;b->rx_bytes=WEB_RX_BYTES;b->tx_bytes=WEB_TX_BYTES;
  k->magic=WEB_KMAGIC;*(volatile u64 *)WEB_SLOT_VA=(u64)k;b->magic=WEB_MAGIC;
 }
 if(TCPX_NIC->magic!=SYSAI_E1000_MAGIC||TCPX_RXO->magic!=SYSAI_RX44_MAGIC)return 1;
 /* The kernel's own functions live below the shared region; anything above is another module's hook. */
 u64 cb=TCPX_RXO->callback,poll=TCPX_NIC->poll_api;
 if(!k->kernel_cb&&cb&&cb<BIG_KVA)k->kernel_cb=cb;
 if(!k->kernel_poll&&poll&&poll<BIG_KVA)k->kernel_poll=poll;
 if(k->kernel_cb&&cb==k->kernel_cb)TCPX_RXO->callback=(u64)web_rx;
 if(k->kernel_poll&&poll==k->kernel_poll)TCPX_NIC->poll_api=(u64)web_poll;
 /* The kernel's own functions also where they outlive a restart (web/limpia.h puts them back). */
 if(k->kernel_cb)TCPX_RXO->padding[0]=k->kernel_cb;if(k->kernel_poll)TCPX_RXO->padding[1]=k->kernel_poll;
 BOX->installed=(TCPX_RXO->callback==(u64)web_rx)|((TCPX_NIC->poll_api==(u64)web_poll)<<1);
 return 1;
}
/* ---- Console ---- */
static const char ST_NAME[8][10]={"libre","dns","arp","syn","abierta","cerrando","cerrada","fallo"};
static void ip_text(u32 v){for(u32 i=0;i<4;i++){if(i)put('.');num((v>>(24-8*i))&255);}}
static void show(void){
 volatile struct WebBox *b=BOX;struct WebK *k=*(struct WebK *volatile *)WEB_SLOT_VA;
 text("Web: ");if(!k||b->magic!=WEB_MAGIC){text("sin instalar\n");return;}
 text((b->installed&3)==3?"enganchado":"SIN enganche");text(", latidos ");num(b->beats);text(", tramas ");num(b->frames_in);text(", DNS ");num(b->dns_queries);text("+");num(b->dns_cached);text(", hora ");num(b->unix_time);put('\n');
 for(u32 i=0;i<WEB_CONNS;i++){volatile struct WebSock *s=&b->s[i];text("  ");num(i);text(": ");u32 st=s->state;text(st<8?ST_NAME[st]:"?");
  if(st){text(" ");ip_text(s->peer);text(" puerto ");num(s->lport);text(", recibido ");num(s->rx_head);text(", reenvios ");num(s->retx);if(s->error){text(", error ");num(s->error);}}put('\n');}
}
static int key_down(void){return *(volatile u32 *)0x6101c!=*(volatile u32 *)0x61020;}
static void keys_clear(void){*(volatile u32 *)0x61020=*(volatile u32 *)0x6101c;}
static u64 decimal(const char **p){u64 v=0;const char *s=*p;while(*s>='0'&&*s<='9')v=v*10+(u64)(*s++-'0');while(*s==' ')s++;*p=s;return v;}
static u64 tx_put(u8 *tx,u64 w,const char *q){while(*q)tx[(w++)&(WEB_TX_BYTES-1)]=(u8)*q++;return w;}
static void wait_step(void){((SysaiNetPoll)TCPX_NIC->poll_api)();tcpx_idle();}
static void prueba(const char *a){
 while(*a==' ')a++;char host[128];u32 n=0;while(*a&&*a!=' '&&n<127){host[n++]=*a++;}host[n]=0;
 u32 port=80;while(*a==' ')a++;if(*a>='0'&&*a<='9'){u64 p=decimal(&a);if(!p||p>65535){text("Puerto no valido\n");return;}port=(u32)p;}
 while(*a==' ')a++;const char *path=*a?a:"/";
 if(!n){text("Uso: web prueba HOST [PUERTO] [RUTA]\n");return;}
 volatile struct WebBox *b=BOX;volatile struct WebSock *s=&b->s[WEB_CONNS-1];
 for(u32 i=0;i<=n;i++)s->host[i]=host[i];s->port=port;s->ip=0;s->cmd=WC_OPEN;u32 req=s->req+1;s->req=req;
 u64 t0=CLOCK,until=t0+1500;while(CLOCK<until&&!(s->done==req&&(s->state==WS_OPEN||s->state==WS_FAIL))){wait_step();if(key_down())break;}
 if(s->state!=WS_OPEN){text("Web: no conecta (estado ");num(s->state);text(", error ");num(s->error);text(")\n");s->cmd=WC_ABORT;s->req++;wait_step();return;}
 text("Web: conectado a ");ip_text(s->peer);text(" en ");num(CLOCK-t0);text("0 ms\n");
 u8 *tx=(u8 *)(BIG_KVA+WEB_TX_OFF+(u64)(WEB_CONNS-1)*WEB_TX_BYTES);u64 w=s->tx_tail;
 w=tx_put(tx,w,"GET ");w=tx_put(tx,w,path);w=tx_put(tx,w," HTTP/1.1\r\nHost: ");w=tx_put(tx,w,host);w=tx_put(tx,w,"\r\nUser-Agent: SYSTEMAI-web\r\nConnection: close\r\n\r\n");s->tx_tail=w;
 const u8 *rx=(const u8 *)(BIG_KVA+WEB_RX_OFF+(u64)(WEB_CONNS-1)*WEB_RX_BYTES);u64 got=0,shown=0;until=CLOCK+3000;
 while(CLOCK<until){
  wait_step();u64 head=s->rx_head;
  while(got<head){u8 c=rx[got&(WEB_RX_BYTES-1)];if(shown<400){put(c=='\r'?' ':c);shown++;}got++;}s->rx_cons=got;
  if(s->fin||s->state==WS_FAIL||s->state==WS_CLOSED)break;if(key_down())break;
 }
 s->cmd=WC_CLOSE;s->req++;u64 end=CLOCK+100;while(CLOCK<end&&s->state!=WS_CLOSED&&s->state!=WS_FAIL)wait_step();
 text("\nWeb: ");num(got);text(" bytes en ");num(CLOCK-t0);text("0 ms, reenvios ");num(s->retx);text(", estado ");num(s->state);put('\n');
}
__attribute__((used,noinline)) u64 web_impl(const char *line){
 const char *a=line;word(&a,"web");
 if(!web_install()){text("Web: sin memoria\n");return 1;}
 while(*a==' ')a++;
 if(a[0]=='p'&&a[1]=='r'){while(*a&&*a!=' ')a++;keys_clear();prueba(a);keys_clear();}
 show();return 1;
}
/* MONDAT calls with 1: install on the caller's stack (it may be inside a console command that owns
 * the module stack). A typed line runs on the module stack, as every other module. */
__attribute__((naked,section(".text.entry"))) u64 web_entry(const char *line __attribute__((unused))){__asm__(
 "cmpq $1,%rdi\njne 1f\npushfq\ncli\npushq %rbp\nmovq %rsp,%rbp\nandq $-16,%rsp\ncld\ncall web_install\nmovq %rbp,%rsp\npopq %rbp\npopfq\nret\n"
 "1:\npushfq\ncli\npushq %rbx\npushq %rbp\nmovq %rsp,%rbx\nmovabsq $0x60100000,%rsp\ncld\ncall web_impl\nmovq %rbx,%rsp\npopq %rbp\npopq %rbx\npopfq\nret\n");}
_Static_assert(STACK_TOP==0x60100000ull,"entry stack");
