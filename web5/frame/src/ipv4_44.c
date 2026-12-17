/* Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
 * Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
 * Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
 * Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE. */
/* Minimal unfragmented IPv4 host; no forwarding or IP options. */
#include "net44_internal.h"
u16 checksum44(const volatile u8 *p,u32 n){u32 sum=0;while(n>1){sum+=be16(p);p+=2;n-=2;}if(n)sum+=(u32)*p<<8;while(sum>>16)sum=(sum&65535)+(sum>>16);return (u16)~sum;}
int ip44_unicast(u32 ip){u32 a=ip>>24;return a&&a!=127&&a<224;}
u32 route44(u32 dst){
 volatile struct Net44Info *n=&net44()->n;
 if(!n->configured||!ip44_unicast(dst)||dst==(n->ip&n->mask)||dst==(n->ip|~n->mask))return 0;
 if((dst&n->mask)==(n->ip&n->mask))return dst;
 return n->gateway;
}
int ipv4_45_send_parts(u32 dst,const volatile u8 *mac,const volatile u8 *prefix,u32 prefix_len,const volatile u8 *body,u32 body_len,u8 protocol){
 u32 len=prefix_len+body_len;if(prefix_len>60||body_len>1480)return 0;
 volatile struct Net44Context *c=net44();if(len<(protocol==6?20u:8u)||len>1480||(protocol!=1&&protocol!=17&&protocol!=6))return 0;
 u8 frame[1514];clear44(frame,34);copy44(frame,mac,6);copy44(frame+6,c->mac,6);put16(frame+12,0x0800);
 u8 *ip=frame+14;ip[0]=0x45;put16(ip+2,20+len);put16(ip+4,++c->ip_ident);put16(ip+6,0x4000);ip[8]=64;ip[9]=protocol;
 put32(ip+12,c->n.ip);put32(ip+16,dst);put16(ip+10,checksum44(ip,20));copy44(frame+34,prefix,prefix_len);copy44(frame+34+prefix_len,body,body_len);
 if(!tx44(frame,34+len))return 0;count44(N44_IP_TX);return 1;
}
int ipv4_45_send(u32 dst,const volatile u8 *mac,const volatile u8 *body,u32 len,u8 protocol){return ipv4_45_send_parts(dst,mac,0,0,body,len,protocol);}
int ipv4_44_send(u32 dst,const volatile u8 *mac,const volatile u8 *body,u32 len){return ipv4_45_send(dst,mac,body,len,1);}
void ipv4_44_input(const volatile u8 *f,u32 len){
 volatile struct Net44Info *n=&net44()->n;
 if(len<34){count44(N44_LENGTH_ERRORS);return;}const volatile u8 *ip=f+14;
 u32 ihl=(ip[0]&15)*4,total=be16(ip+2);
 if((ip[0]>>4)!=4||ihl<20||ihl>60||ihl>len-14||total<ihl||total>len-14){count44(N44_LENGTH_ERRORS);return;}
 if(checksum44(ip,ihl)){count44(N44_IP_CHECKSUM);return;}
 if(be32(ip+16)!=n->ip){count44(N44_IGNORED);return;}
 u32 src=be32(ip+12);
 if(!ip44_unicast(src)||src==n->ip||src==(n->ip&n->mask)||src==(n->ip|~n->mask)||!ip[8]){count44(N44_PROTOCOL_DROPS);return;}
 if(be16(ip+6)&0xbfff){count44(N44_FRAGMENT_DROPS);return;}
 if(ihl!=20||(ip[9]!=1&&ip[9]!=17&&ip[9]!=6)){count44(N44_PROTOCOL_DROPS);return;}
 count44(N44_IP_RX);if(ip[9]==1)icmp44_input(src,ip+ihl,total-ihl);else if(ip[9]==17)udp45_input(src,ip+ihl,total-ihl);else tcp46_input(src,ip+ihl,total-ihl);
}
