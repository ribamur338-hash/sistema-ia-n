/* Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
 * Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
 * Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
 * Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE. */
/* UDP/IPv4: bounded datagrams, mandatory TX checksum, optional IPv4 RX checksum. */
#include "net44_internal.h"
static u16 udp_sum(u32 src,u32 dst,const volatile u8 *p,u32 n){
 u32 sum=(src>>16)+(src&65535)+(dst>>16)+(dst&65535)+17+n;
 while(n>1){sum+=be16(p);p+=2;n-=2;}if(n)sum+=(u32)*p<<8;
 while(sum>>16)sum=(sum&65535)+(sum>>16);return (u16)~sum;
}
int udp45_send(u32 dst,const volatile u8 *mac,u16 sport,u16 dport,const volatile u8 *body,u32 len){
 if(!sport||!dport||len>1472){count45(D45_UDP_LENGTH);return 0;}
 u8 header[8];put16(header,sport);put16(header+2,dport);put16(header+4,8+len);put16(header+6,0);
 u32 src=net44()->n.ip,sum=(src>>16)+(src&65535)+(dst>>16)+(dst&65535)+17+8+len;
 for(u32 i=0;i<8;i+=2)sum+=be16(header+i);
 for(u32 i=0;i<len;i+=2)sum+=i+1<len?be16(body+i):(u32)body[i]<<8;
 while(sum>>16)sum=(sum&65535)+(sum>>16);u16 folded=(u16)~sum;put16(header+6,folded?folded:65535);
 if(!ipv4_45_send_parts(dst,mac,header,8,body,len,17))return 0;count45(D45_UDP_TX);return 1;
}
void udp45_input(u32 src,const volatile u8 *p,u32 len){
 if(len<8||be16(p+4)!=len||!be16(p+2)){count45(D45_UDP_LENGTH);return;}
 if(be16(p+6)){if(udp_sum(src,net44()->n.ip,p,len)){count45(D45_UDP_CHECKSUM);return;}}
 else count45(D45_UDP_ZERO_CHECKSUM);
 count45(D45_UDP_RX);dns45_input(src,be16(p),be16(p+2),p+8,len-8);
}
