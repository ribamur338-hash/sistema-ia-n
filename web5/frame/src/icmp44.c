/* Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
 * Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
 * Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
 * Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE. */
/* One asynchronous outgoing ping and one bounded pending Echo reply. */
#include "net44_internal.h"
static int transmit_ping(const volatile u8 *mac){
 volatile struct Net44Context *c=net44();u8 icmp[24];clear44(icmp,24);icmp[0]=8;put16(icmp+4,c->ping.ident);put16(icmp+6,c->ping.seq);copy44(icmp+8,c->ping.data,16);put16(icmp+2,checksum44(icmp,24));
 if(!ipv4_44_send(c->n.ping_target,mac,icmp,24)){c->n.ping_state=N44_FAILED;return 0;}
 count44(N44_ECHO_REQUEST_TX);c->n.ping_sent_tick=c->n.ticks;c->ping.deadline=c->n.ticks+N44_ECHO_WAIT;c->n.ping_state=N44_WAIT_ECHO;return 1;
}
int ping44_start(u32 dst){
 volatile struct Net44Context *c=net44();
 if(!c->n.configured){c->n.error=N44_CONFIG;return 0;}
 if(!link44_ready()){c->n.error=N44_DRIVER;return 0;}
 if(c->n.ping_state==N44_WAIT_ARP||c->n.ping_state==N44_WAIT_ECHO){count44(N44_BUSY);c->n.error=N44_PENDING;return 0;}
 u32 hop=route44(dst);if(!hop){count44(N44_NO_ROUTE);c->n.error=N44_ROUTE;return 0;}
 c->n.error=0;c->n.ping_target=dst;c->n.ping_next_hop=hop;c->n.last_rtt=0;
 c->ping.ident=0x5341;c->ping.seq=++c->ping_seq;for(u32 i=0;i<16;i++)c->ping.data[i]=(u8)(0x44+i+(c->ping.seq&255));
 if(dst==c->n.ip){c->n.ping_state=N44_REPLY;c->n.ping_sent_tick=c->n.ticks;return 1;}
 u8 mac[6];if(arp44_lookup(hop,mac))return transmit_ping(mac);
 c->n.ping_state=N44_WAIT_ARP;c->ping.attempts=1;c->ping.deadline=c->n.ticks+N44_RETRY;
 if(!arp44_request(hop)){c->n.ping_state=N44_FAILED;return 0;}return 1;
}
void icmp44_input(u32 src,const volatile u8 *p,u32 len){
 volatile struct Net44Context *c=net44();
 if(len<8){count44(N44_LENGTH_ERRORS);return;}if(checksum44(p,len)){count44(N44_ICMP_CHECKSUM);return;}
 if(p[1]){count44(N44_ICMP_ERRORS);return;}
 if(p[0]==0){
  if(c->n.ping_state==N44_WAIT_ECHO&&src==c->n.ping_target&&be16(p+4)==c->ping.ident&&be16(p+6)==c->ping.seq&&len==24&&equal44(p+8,c->ping.data,16)){
   c->n.ping_state=N44_REPLY;c->n.last_rtt=c->n.ticks-c->n.ping_sent_tick;c->n.error=0;count44(N44_ECHO_REPLY_RX);
  }else count44(N44_UNMATCHED_REPLY);return;
 }
 if(p[0]!=8){count44(N44_ICMP_ERRORS);return;}count44(N44_ECHO_REQUEST_RX);
 u32 hop=route44(src);if(!hop){count44(N44_NO_ROUTE);return;}
 if(c->reply.active){count44(N44_BUSY);return;}
 copy44(c->reply.body,p,len);c->reply.body[0]=0;put16(c->reply.body+2,0);put16(c->reply.body+2,checksum44(c->reply.body,len));
 c->reply.target=src;c->reply.hop=hop;c->reply.len=len;
 u8 mac[6];if(arp44_lookup(hop,mac)){if(ipv4_44_send(src,mac,c->reply.body,len))count44(N44_ECHO_REPLY_TX);return;}
 c->reply.active=1;c->reply.attempts=1;c->reply.deadline=c->n.ticks+N44_RETRY;if(!arp44_request(hop))c->reply.active=0;
}
static int retry(u32 hop,volatile u32 *attempts,volatile u64 *deadline){
 volatile struct Net44Context *c=net44();if(c->n.ticks<*deadline)return 1;
 if(*attempts>=3){count44(N44_ARP_TIMEOUTS);c->n.error=N44_ARP_TIMEOUT;return 0;}
 (*attempts)++;*deadline=c->n.ticks+N44_RETRY;return arp44_request(hop);
}
void icmp44_tick(void){
 volatile struct Net44Context *c=net44();u8 mac[6];
 if(c->n.ping_state==N44_WAIT_ARP){
  if(arp44_lookup(c->n.ping_next_hop,mac))transmit_ping(mac);
  else if(!retry(c->n.ping_next_hop,&c->ping.attempts,&c->ping.deadline))c->n.ping_state=c->n.error==N44_ARP_TIMEOUT?N44_TIMEOUT:N44_FAILED;
 }else if(c->n.ping_state==N44_WAIT_ECHO&&c->n.ticks>=c->ping.deadline){count44(N44_PING_TIMEOUTS);c->n.ping_state=N44_TIMEOUT;c->n.error=N44_ECHO_TIMEOUT;}
 if(c->reply.active){
  if(arp44_lookup(c->reply.hop,mac)){if(ipv4_44_send(c->reply.target,mac,c->reply.body,c->reply.len))count44(N44_ECHO_REPLY_TX);c->reply.active=0;}
  else if(!retry(c->reply.hop,&c->reply.attempts,&c->reply.deadline))c->reply.active=0;
 }
}
