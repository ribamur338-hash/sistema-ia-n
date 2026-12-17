/* Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
 * Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
 * Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
 * Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE. */
/* One active-open connection, bounded stop-and-wait TX and in-order RX stream. */
#include "net44_internal.h"
#include "kernel_buffer.h"
#include "net45_stack.h"
#include "../include/tcp46.h"
#define FIN 1u
#define SYN 2u
#define RST 4u
#define PSH 8u
#define ACK 16u
#define RX_CAP 2048u
#define TX_CAP 512u
#define TW_TICKS 24000ull
struct TimeWait {u64 expires;u32 ip,seq,ack;u16 local,remote;u8 mac[6];u8 pad[2];};
struct Tcp46 {
 struct Tcp46Info n;u64 ip_generation,sent_tick;
 u32 iss,irs,hop,retries,rto,close_requested,peer_fin,tx_seq,tx_len,tx_flags;
 u32 rx_head,rx_tail,rx_count,arp_tries,wl1,wl2,srtt8,rttvar4,rtt_init,retransmitted,serial,peer_mss,lease;
 u8 mac[6];u8 pad[2];struct TimeWait tw[4];u8 tx[TX_CAP],rx[RX_CAP];
};
_Static_assert(sizeof(struct Tcp46)<=4096,"TCP46 owns one protected metadata page");
static volatile struct Tcp46 *tcp(void){return (void *)SYSAI_TCP46_ADDRESS;}
static void count(u32 n){tcp()->n.counter[n]++;}
static int before(u32 a,u32 b){return (int32_t)(a-b)<0;}
static int after(u32 a,u32 b){return before(b,a);}
static int live_state(u32 s){return s>=T46_ESTABLISHED&&s<=T46_LAST_ACK&&s!=T46_TIME_WAIT;}
static u32 available(void){return RX_CAP-tcp()->rx_count;}
static u16 check_sum(u32 src,u32 dst,const volatile u8 *p,u32 n){
 u32 sum=(src>>16)+(src&65535)+(dst>>16)+(dst&65535)+6+n;
 while(n>1){sum+=be16(p);p+=2;n-=2;}if(n)sum+=(u32)*p<<8;
 while(sum>>16)sum=(sum&65535)+(sum>>16);return (u16)~sum;
}
/* Single IPv4 frame; no second MTU-sized buffer on the protocol stack. */
static int emit_to(u32 dst,const volatile u8 *mac,u16 local,u16 remote,u32 seq,u32 ack,u32 window,u8 flags,const volatile u8 *data,u32 len){
 u8 h[24];u32 hlen=flags&SYN?24:20;clear44(h,24);put16(h,local);put16(h+2,remote);put32(h+4,seq);put32(h+8,ack);h[12]=(hlen/4)<<4;h[13]=flags;put16(h+14,window);
 if(flags&SYN){h[20]=2;h[21]=4;put16(h+22,TX_CAP);}
 u32 src=net44()->n.ip,sum=(src>>16)+(src&65535)+(dst>>16)+(dst&65535)+6+hlen+len;
 for(u32 i=0;i<hlen;i+=2)sum+=be16(h+i);
 for(u32 i=0;i<len;i+=2)sum+=i+1<len?be16(data+i):(u32)data[i]<<8;
 while(sum>>16)sum=(sum&65535)+(sum>>16);put16(h+16,(u16)~sum);
 if(!ipv4_45_send_parts(dst,mac,h,hlen,data,len,6))return 0;
 count(T46_SEG_TX);tcp()->n.counter[T46_BYTES_TX]+=len;return 1;
}
static int emit(u32 seq,u8 flags,const volatile u8 *p,u32 n){volatile struct Tcp46 *c=tcp();return emit_to(c->n.remote_ip,c->mac,c->n.local_port,c->n.remote_port,seq,flags&ACK?c->n.rcv_nxt:0,available(),flags,p,n);}
static void fail(u32 error){volatile struct Tcp46 *c=tcp();c->n.error=error;c->n.state=T46_FAILED;c->tx_flags=c->tx_len=c->n.tx_pending=c->close_requested=0;c->n.deadline=0;}
static int send_ack(void){if(!emit(tcp()->n.snd_nxt,ACK,0,0)){fail(T46_TX);return 0;}return 1;}
static int pending_send(int retry){
 volatile struct Tcp46 *c=tcp();if(retry){count(T46_RETRANSMIT);c->retries++;c->retransmitted=1;}
 if(!emit(c->tx_seq,c->tx_flags,c->tx,c->tx_len)){fail(T46_TX);return 0;}
 if(!retry)c->sent_tick=c->n.ticks;c->n.deadline=c->n.ticks+c->rto;return 1;
}
static int track(u8 flags,const volatile u8 *data,u32 len){
 volatile struct Tcp46 *c=tcp();c->tx_seq=c->n.snd_nxt;c->tx_len=len;c->tx_flags=flags;
 if(len)copy44(c->tx,data,len);c->n.tx_pending=len+!!(flags&SYN)+!!(flags&FIN);c->n.snd_nxt+=c->n.tx_pending;c->retries=0;c->retransmitted=0;
 return pending_send(0);
}
static void rtt_update(void){
 volatile struct Tcp46 *c=tcp();if(c->retransmitted)return;u32 sample=(u32)(c->n.ticks-c->sent_tick);if(!sample)sample=1;
 if(!c->rtt_init){c->srtt8=sample*8;c->rttvar4=sample*2;c->rtt_init=1;}
 else {u32 avg=c->srtt8/8,delta=avg>sample?avg-sample:sample-avg;c->rttvar4=(c->rttvar4*3)/4+delta;c->srtt8=(c->srtt8*7)/8+sample;}
 c->rto=c->srtt8/8+(c->rttvar4?c->rttvar4:1);if(c->rto<100)c->rto=100;if(c->rto>1600)c->rto=1600;
}
static void closed(void){volatile struct Tcp46 *c=tcp();c->n.state=T46_CLOSED;c->n.error=0;c->n.tx_pending=c->tx_flags=c->tx_len=c->close_requested=0;c->n.deadline=0;count(T46_CLOSES);}
static void time_wait(void){
 volatile struct Tcp46 *c=tcp();for(u32 i=0;i<4;i++)if(c->tw[i].expires<=c->n.ticks){
  volatile struct TimeWait *t=&c->tw[i];t->expires=c->n.ticks+TW_TICKS;t->ip=c->n.remote_ip;t->seq=c->n.snd_nxt;t->ack=c->n.rcv_nxt;t->local=c->n.local_port;t->remote=c->n.remote_port;copy44(t->mac,c->mac,6);
  c->n.state=T46_TIME_WAIT;c->n.error=0;c->n.deadline=t->expires;c->n.tx_pending=c->tx_flags=c->tx_len=c->close_requested=0;count(T46_CLOSES);return;
 }
 fail(T46_BUSY);
}
static void close_ready(void){
 volatile struct Tcp46 *c=tcp();if(!c->close_requested||c->n.tx_pending)return;
 if(c->n.state!=T46_ESTABLISHED&&c->n.state!=T46_CLOSE_WAIT)return;
 if(!c->n.peer_window){if(!c->n.deadline)c->n.deadline=c->n.ticks+3000;return;}
 u32 next=c->n.state==T46_CLOSE_WAIT?T46_LAST_ACK:T46_FIN_WAIT1;c->close_requested=0;c->n.state=next;track(FIN|ACK,0,0);
}
static void acknowledge(u32 ack){
 volatile struct Tcp46 *c=tcp();if(!after(ack,c->n.snd_una))return;
 c->n.snd_una=ack;if(!c->n.tx_pending)return;
 u32 end=c->tx_seq+c->tx_len+!!(c->tx_flags&(SYN|FIN));
 if(!before(ack,end)){
  u32 flags=c->tx_flags;rtt_update();c->tx_len=c->tx_flags=c->n.tx_pending=0;c->n.deadline=0;
  if(flags&FIN){if(c->n.state==T46_FIN_WAIT1){c->n.state=T46_FIN_WAIT2;c->n.deadline=c->n.ticks+3000;}
   else if(c->n.state==T46_CLOSING)time_wait();else if(c->n.state==T46_LAST_ACK)closed();}
 }else if(c->tx_len){u32 consumed=ack-c->tx_seq;if(consumed<=c->tx_len){for(u32 i=0;i<c->tx_len-consumed;i++)c->tx[i]=c->tx[i+consumed];c->tx_len-=consumed;c->tx_seq=ack;c->n.tx_pending=c->tx_len;c->n.deadline=c->n.ticks+c->rto;}}
}
static int options(const volatile u8 *p,u32 hlen,u32 *mss){
 for(u32 i=20;i<hlen;){u8 kind=p[i];if(!kind)break;if(kind==1){i++;continue;}
  if(i+2>hlen||p[i+1]<2||p[i+1]>hlen-i)return 0;
  if(kind==2){if(p[i+1]!=4||!be16(p+i+2))return 0;*mss=be16(p+i+2);}i+=p[i+1];
 }return 1;
}
void tcp46_input(u32 src,const volatile u8 *p,u32 len){
 volatile struct Tcp46 *c=tcp();c->n.ticks=clock44();
 if(len<20){count(T46_LENGTH);return;}u32 hlen=(p[12]>>4)*4;
 if(hlen<20||hlen>60||hlen>len||(p[12]&15)||(p[13]&32)||((p[13]&SYN)&&(p[13]&(FIN|RST)))){count(T46_LENGTH);return;}
 if(check_sum(src,net44()->n.ip,p,len)){count(T46_CHECKSUM);return;}
 u32 mss=TX_CAP;if(!options(p,hlen,&mss)){count(T46_LENGTH);return;}
 u16 sport=be16(p),dport=be16(p+2);u32 seq=be32(p+4),ack=be32(p+8),size=len-hlen;u8 flags=p[13];
 count(T46_SEG_RX);
 for(u32 i=0;i<4;i++)if(c->tw[i].expires>c->n.ticks&&c->tw[i].ip==src&&c->tw[i].remote==sport&&c->tw[i].local==dport){
  volatile struct TimeWait *t=&c->tw[i];if(!(flags&RST)&&(flags&FIN)&&seq+size+1==t->ack){emit_to(src,t->mac,t->local,t->remote,t->seq,t->ack,0,ACK,0,0);t->expires=c->n.ticks+TW_TICKS;if(c->n.state==T46_TIME_WAIT&&c->n.local_port==dport)c->n.deadline=t->expires;count(T46_DUPLICATE);}return;
 }
 if(src!=c->n.remote_ip||sport!=c->n.remote_port||dport!=c->n.local_port||c->n.state==T46_CLOSED||c->n.state==T46_FAILED||c->n.state==T46_ARP||c->n.state==T46_TIME_WAIT){count(T46_WRONG_TUPLE);return;}
 if(c->n.state==T46_SYN_SENT){
  if(flags&RST){if((flags&ACK)&&ack==c->n.snd_nxt){count(T46_RESETS);fail(T46_RESET);}else count(T46_BAD_ACK);return;}
  if((flags&(SYN|ACK))!=(SYN|ACK)||size){count(T46_BAD_SEQUENCE);return;}
  if(ack!=c->n.snd_nxt){count(T46_BAD_ACK);return;}
  c->irs=seq;c->n.rcv_nxt=seq+1;c->n.snd_una=ack;c->n.peer_window=be16(p+14);c->peer_mss=mss<TX_CAP?mss:TX_CAP;c->n.mss=c->peer_mss;c->wl1=seq;c->wl2=ack;
  rtt_update();c->tx_flags=c->tx_len=c->n.tx_pending=0;c->n.deadline=0;c->n.state=T46_ESTABLISHED;c->n.error=0;count(T46_CONNECTIONS);send_ack();return;
 }
 if(flags&RST){if(seq==c->n.rcv_nxt){count(T46_RESETS);fail(T46_RESET);}else{count(T46_BAD_SEQUENCE);send_ack();}return;}
 if(flags&SYN){if(seq==c->irs&&(flags&ACK)&&ack==c->iss+1)count(T46_DUPLICATE);else count(T46_BAD_SEQUENCE);send_ack();return;}
 u32 span=size+!!(flags&FIN),window=available();
 if((!span&&seq!=c->n.rcv_nxt)||(span&&(!window||!after(seq+span,c->n.rcv_nxt)||!before(seq,c->n.rcv_nxt+window)))){count(span&&!after(seq+span,c->n.rcv_nxt)?T46_DUPLICATE:T46_BAD_SEQUENCE);send_ack();return;}
 if(!(flags&ACK)||after(ack,c->n.snd_nxt)){count(T46_BAD_ACK);send_ack();return;}
 if(!before(ack,c->n.snd_una)&&(!before(seq,c->wl1)&&(seq!=c->wl1||!before(ack,c->wl2)))){c->n.peer_window=be16(p+14);c->wl1=seq;c->wl2=ack;}
 acknowledge(ack);if(c->n.state==T46_CLOSED||c->n.state==T46_TIME_WAIT)return;
 if(!span)return;
 if(after(seq,c->n.rcv_nxt)||c->peer_fin){count(T46_BAD_SEQUENCE);send_ack();return;}
 u32 skip=before(seq,c->n.rcv_nxt)?c->n.rcv_nxt-seq:0;if(skip>size)skip=size;
 u32 take=size-skip;if(take>available()){take=available();count(T46_RX_FULL);}
 for(u32 i=0;i<take;i++){c->rx[c->rx_tail]=p[hlen+skip+i];c->rx_tail=(c->rx_tail+1)&(RX_CAP-1);}
 c->rx_count+=take;c->n.rx_available=c->rx_count;c->n.rcv_nxt+=take;c->n.counter[T46_BYTES_RX]+=take;
 if((flags&FIN)&&seq+size==c->n.rcv_nxt&&available()){
  c->n.rcv_nxt++;c->peer_fin=1;
  if(c->n.state==T46_ESTABLISHED)c->n.state=T46_CLOSE_WAIT;
  else if(c->n.state==T46_FIN_WAIT1)c->n.state=T46_CLOSING;
  else if(c->n.state==T46_FIN_WAIT2)time_wait();
 }
 send_ack();
}
static int connect_impl(u32 ip,u32 port){
 volatile struct Tcp46 *c=tcp();c->n.ticks=clock44();
 if(c->n.state!=T46_CLOSED&&c->n.state!=T46_FAILED&&c->n.state!=T46_TIME_WAIT){c->n.error=T46_BUSY;return 0;}
 if(!net44()->n.configured){c->n.error=T46_CONFIG;return 0;}
 if(!link44_ready()||!net44()->attached){c->n.error=T46_DRIVER;return 0;}
 if(!port||port>65535||ip==net44()->n.ip||!ip44_unicast(ip)){c->n.error=T46_ARGUMENT;return 0;}
 u32 hop=route44(ip);if(!hop){c->n.error=T46_ROUTE;return 0;}
 int free_tw=0;for(u32 i=0;i<4;i++)if(c->tw[i].expires<=c->n.ticks)free_tw=1;if(!free_tw){c->n.error=T46_BUSY;return 0;}
 u32 low,high;__asm__ volatile("rdtsc":"=a"(low),"=d"(high));u32 mix=low^(high*0x9e3779b9u)^(++c->serial*40503u);
 u32 local=49152+(mix&16383);for(u32 tries=0;tries<16;tries++){int busy=local==dns45()->n.source_port;for(u32 i=0;i<4;i++)if(c->tw[i].expires>c->n.ticks&&c->tw[i].local==local)busy=1;if(!busy)break;local=49152+((local+1)&16383);}
 c->n.remote_ip=ip;c->n.remote_port=port;c->n.local_port=local;c->hop=hop;c->ip_generation=net44()->n.generation;
 c->iss=mix+(u32)c->n.ticks*641;c->irs=0;c->n.snd_una=c->n.snd_nxt=c->iss;c->n.rcv_nxt=0;c->n.peer_window=0;c->n.rx_available=c->n.tx_pending=0;c->n.mss=c->peer_mss=TX_CAP;
 c->rx_count=c->rx_head=c->rx_tail=c->tx_len=c->tx_flags=c->peer_fin=c->close_requested=c->rtt_init=0;c->rto=100;c->n.error=0;c->n.generation++;clear44(c->tx,TX_CAP);clear44(c->rx,RX_CAP);
 if(arp44_lookup(hop,c->mac)){c->n.state=T46_SYN_SENT;return track(SYN,0,0);}
 c->n.state=T46_ARP;c->arp_tries=1;c->n.deadline=c->n.ticks+100;if(!arp44_request(hop)){fail(T46_TX);return 0;}return 1;
}
static int readable(u64 p,u32 n,int write){
 if(p<0x1000||p>=0x200000||n>0x200000-p)return 0;
 for(u64 a=p&~4095ull;a<p+n;a+=4096){if(!kernel_buffer_page(a,write))return 0;}return 1;
}
static int send_impl(const u8 *p,u32 n){
 volatile struct Tcp46 *c=tcp();c->n.ticks=clock44();
 if((c->n.state!=T46_ESTABLISHED&&c->n.state!=T46_CLOSE_WAIT)||c->close_requested){c->n.error=T46_BUSY;return 0;}
 if(!n||n>c->peer_mss||n>TX_CAP||!readable((u64)p,n,0)){c->n.error=T46_ARGUMENT;return 0;}
 if(c->n.tx_pending){c->n.error=T46_BUSY;return 0;}if(n>c->n.peer_window){c->n.error=T46_WINDOW;return 0;}
 c->n.error=0;return track(ACK|PSH,p,n)?(int)n:0;
}
static int receive_impl(u8 *p,u32 n){
 volatile struct Tcp46 *c=tcp();if(n>c->rx_count)n=c->rx_count;if(!n)return 0;
 if(!readable((u64)p,n,1)){c->n.error=T46_RX_POINTER;return -1;}
 for(u32 i=0;i<n;i++){p[i]=c->rx[c->rx_head];c->rx_head=(c->rx_head+1)&(RX_CAP-1);}c->rx_count-=n;c->n.rx_available=c->rx_count;
 if(live_state(c->n.state))send_ack();return n;
}
static int close_impl(void){
 volatile struct Tcp46 *c=tcp();c->n.ticks=clock44();
 if(c->n.state==T46_CLOSED||c->n.state==T46_TIME_WAIT)return 1;
 if(c->n.state==T46_ARP||c->n.state==T46_SYN_SENT||c->n.state==T46_FAILED){c->n.state=T46_CLOSED;c->n.error=0;c->n.tx_pending=c->tx_flags=c->tx_len=0;return 1;}
 if(c->n.state!=T46_ESTABLISHED&&c->n.state!=T46_CLOSE_WAIT){c->n.error=T46_BUSY;return 0;}
 c->close_requested=1;if(!c->n.tx_pending)c->n.deadline=c->n.ticks+3000;c->n.error=0;close_ready();return c->n.state!=T46_FAILED;
}
void tcp46_tick(void){
 volatile struct Tcp46 *c=tcp();c->n.ticks=clock44();
 if(c->ip_generation!=net44()->n.generation){c->ip_generation=net44()->n.generation;clear44(c->tw,sizeof(c->tw));if(c->n.state!=T46_CLOSED&&c->n.state!=T46_FAILED)fail(T46_CANCEL);return;}
 for(u32 i=0;i<4;i++)if(c->tw[i].expires&&c->tw[i].expires<=c->n.ticks)c->tw[i].expires=0;
 if(c->n.state==T46_TIME_WAIT){if(c->n.ticks>=c->n.deadline)c->n.state=T46_CLOSED;return;}
 if(c->n.state==T46_CLOSED||c->n.state==T46_FAILED)return;
 if(!link44_ready()||!net44()->n.configured){fail(T46_DRIVER);return;}
 if(c->n.state==T46_ARP){
  if(arp44_lookup(c->hop,c->mac)){c->n.state=T46_SYN_SENT;track(SYN,0,0);return;}
  if(c->n.ticks<c->n.deadline)return;if(c->arp_tries>=3){count(T46_TIMEOUTS);fail(T46_ARP_TIMEOUT);return;}
  c->arp_tries++;c->n.deadline=c->n.ticks+100;if(!arp44_request(c->hop))fail(T46_TX);return;
 }
 close_ready();
 if(c->n.tx_pending&&c->n.ticks>=c->n.deadline){
  if(c->retries>=2){count(T46_TIMEOUTS);if(live_state(c->n.state))emit(c->n.snd_nxt,RST|ACK,0,0);fail(T46_RETRY_TIMEOUT);return;}
  if(c->rto<1600)c->rto*=2;if(c->rto>1600)c->rto=1600;pending_send(1);
 }else if(!c->n.tx_pending&&c->n.deadline&&c->n.ticks>=c->n.deadline&&(c->n.state==T46_FIN_WAIT2||c->close_requested)){count(T46_TIMEOUTS);emit(c->n.snd_nxt,RST|ACK,0,0);fail(T46_CLOSE_TIMEOUT);}
}

/* Internal upper-layer lease; callers already run on the protected protocol stack. */
int tcp46_claim(u32 owner){volatile struct Tcp46 *c=tcp();if(!owner||c->lease||(c->n.state!=T46_CLOSED&&c->n.state!=T46_FAILED&&c->n.state!=T46_TIME_WAIT))return 0;c->lease=owner;return 1;}
void tcp46_release(u32 owner){if(tcp()->lease==owner)tcp()->lease=0;}
int tcp46_owned_connect(u32 owner,u32 ip,u32 port){return tcp()->lease==owner?connect_impl(ip,port):0;}
int tcp46_owned_send(u32 owner,const u8 *p,u32 n){return tcp()->lease==owner?send_impl(p,n):0;}
int tcp46_owned_receive(u32 owner,u8 *p,u32 n){return tcp()->lease==owner?receive_impl(p,n):-1;}
int tcp46_owned_close(u32 owner){return tcp()->lease==owner?close_impl():0;}
int tcp46_owned_abort(u32 owner,u32 generation){
 volatile struct Tcp46 *c=tcp();if(c->lease!=owner||(u32)c->n.generation!=generation)return 0;
 if(c->n.state==T46_CLOSED||c->n.state==T46_TIME_WAIT||c->n.state==T46_FAILED)return 1;
 if(live_state(c->n.state)||c->n.state==T46_SYN_SENT)emit(c->n.snd_nxt,RST|(c->n.state==T46_SYN_SENT?0:ACK),0,0);
 fail(T46_CANCEL);return 1;
}
/* API entries share the reserved protocol stack, preserving IF and nesting. */
#define API_GATE(name,impl,args) __attribute__((naked)) static int name args {__asm__(N45_GATE(#impl));}
__attribute__((used,noinline)) static int api_connect_impl(u32 ip,u32 port){if(tcp()->lease){tcp()->n.error=T46_BUSY;return 0;}tcp46_tick();return connect_impl(ip,port);}
__attribute__((used,noinline)) static int api_send_impl(const u8 *p,u32 n){if(tcp()->lease){tcp()->n.error=T46_BUSY;return 0;}tcp46_tick();return send_impl(p,n);}
__attribute__((used,noinline)) static int api_receive_impl(u8 *p,u32 n){if(tcp()->lease){tcp()->n.error=T46_BUSY;return -1;}return receive_impl(p,n);}
__attribute__((used,noinline)) static int api_close_impl(void){if(tcp()->lease){tcp()->n.error=T46_BUSY;return 0;}return close_impl();}
API_GATE(api_connect,api_connect_impl,(u32 ip __attribute__((unused)),u32 port __attribute__((unused))))
API_GATE(api_send,api_send_impl,(const u8 *p __attribute__((unused)),u32 n __attribute__((unused))))
API_GATE(api_receive,api_receive_impl,(u8 *p __attribute__((unused)),u32 n __attribute__((unused))))
API_GATE(api_close,api_close_impl,(void))
static const volatile struct Tcp46Info *api_info(void){return &tcp()->n;}
void tcp46_init(void){volatile struct Tcp46 *c=tcp();if(c->n.magic==SYSAI_TCP46_MAGIC)return;clear44(c,sizeof(*c));c->n.magic=SYSAI_TCP46_MAGIC;c->n.version=1;c->n.size=256;c->ip_generation=net44()->n.generation;c->n.connect_api=(u64)api_connect;c->n.send_api=(u64)api_send;c->n.receive_api=(u64)api_receive;c->n.close_api=(u64)api_close;c->n.info_api=(u64)api_info;}
static void text(Output o,const char *s){while(*s)o(*s++);}static void number(Output o,u64 n){char b[24];u32 k=0;do{b[k++]='0'+n%10;n/=10;}while(n);while(k)o(b[--k]);}
void tcp46_show(Output o){volatile struct Tcp46Info *n=&tcp()->n;text(o,"TCP estado=");switch(n->state){case T46_CLOSED:text(o,"CLOSED");break;case T46_ARP:text(o,"ARP");break;case T46_SYN_SENT:text(o,"SYN_SENT");break;case T46_ESTABLISHED:text(o,"ESTABLISHED");break;case T46_FIN_WAIT1:text(o,"FIN_WAIT_1");break;case T46_FIN_WAIT2:text(o,"FIN_WAIT_2");break;case T46_CLOSING:text(o,"CLOSING");break;case T46_TIME_WAIT:text(o,"TIME_WAIT");break;case T46_CLOSE_WAIT:text(o,"CLOSE_WAIT");break;case T46_LAST_ACK:text(o,"LAST_ACK");break;default:text(o,"ERROR");}
 text(o," error=");number(o,n->error);text(o," remoto=");for(u32 i=0;i<4;i++){if(i)o('.');number(o,(n->remote_ip>>(24-i*8))&255);}o(':');number(o,n->remote_port);text(o," local=");number(o,n->local_port);text(o," RX=");number(o,n->rx_available);text(o," pendientes=");number(o,n->tx_pending);o('\n');
 text(o,"TCP segmentos TX/RX=");number(o,n->counter[T46_SEG_TX]);o('/');number(o,n->counter[T46_SEG_RX]);text(o," bytes TX/RX=");number(o,n->counter[T46_BYTES_TX]);o('/');number(o,n->counter[T46_BYTES_RX]);text(o," retx=");number(o,n->counter[T46_RETRANSMIT]);text(o," timeout=");number(o,n->counter[T46_TIMEOUTS]);text(o," errores checksum/longitud/seq/ack=");for(u32 i=T46_CHECKSUM;i<=T46_BAD_ACK;i++){if(i>T46_CHECKSUM)o('/');number(o,n->counter[i]);}o('\n');}
static int eq(const char *a,const char *b){while(*a&&*a==*b){a++;b++;}return *a==*b;}
static int parse_u32(const char **p,u32 limit,u32 *out){u32 n=0,digits=0;while(**p>='0'&&**p<='9'){u32 d=*(*p)++-'0';if(n>(limit-d)/10||d>limit)return 0;n=n*10+d;digits++;}if(!digits)return 0;*out=n;return 1;}
void tcp46_console(Output o,const char *line){
 if(eq(line,"tcp")){tcp46_show(o);return;}
 if(tcp()->lease){tcp()->n.error=T46_BUSY;tcp46_show(o);return;}
 if(eq(line,"tcp close")){close_impl();tcp46_show(o);return;}
 if(eq(line,"tcp recv")){u8 data[128];int n=receive_impl(data,128);text(o,"TCP recibido=");number(o,n>0?n:0);text(o," datos=");for(int i=0;i<n;i++)o(data[i]>=32&&data[i]<=126?data[i]:'.');o('\n');tcp46_show(o);return;}
 const char *prefix="tcp send ";u32 i=0;while(prefix[i]&&prefix[i]==line[i])i++;
 if(!prefix[i]){const char *s=line+i;u32 n=0;while(s[n]&&n<TX_CAP)n++;int sent=send_impl((const u8 *)s,n);text(o,"TCP envio aceptado=");number(o,sent>0?sent:0);o('\n');tcp46_show(o);return;}
 prefix="tcp connect ";i=0;while(prefix[i]&&prefix[i]==line[i])i++;
 if(!prefix[i]){const char *p=line+i;u32 ip=0,port=0,octet;for(u32 j=0;j<4;j++){if(!parse_u32(&p,255,&octet))goto usage;ip=(ip<<8)|octet;if(j<3&&*p++!='.')goto usage;}if(*p++!=' '||!parse_u32(&p,65535,&port)||*p)goto usage;connect_impl(ip,port);tcp46_show(o);return;}
 usage:tcp()->n.error=T46_ARGUMENT;text(o,"Uso: tcp connect IP PUERTO | tcp send TEXTO | tcp recv | tcp close | tcp\n");
}

