/* Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
 * Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
 * Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
 * Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE. */
/* Ethernet/IPv4 ARP, eight bounded and expiring neighbor entries. */
#include "net44_internal.h"
int arp44_lookup(u32 ip,volatile u8 *mac){
 volatile struct Net44Context *c=net44();
 for(u32 i=0;i<8;i++)if(c->arp[i].ip==ip&&c->arp[i].expires>c->n.ticks){copy44(mac,c->arp[i].mac,6);return 1;}
 return 0;
}
static void learn(u32 ip,const volatile u8 *mac){
 volatile struct Net44Context *c=net44();if(!ip44_unicast(ip)||ip==c->n.ip||!mac44_valid(mac)||(ip&c->n.mask)!=(c->n.ip&c->n.mask))return;
 u32 pick=8;for(u32 i=0;i<8;i++)if(c->arp[i].ip==ip){pick=i;break;}
 if(pick==8)for(u32 i=0;i<8;i++)if(c->arp[i].expires<=c->n.ticks){pick=i;break;}
 if(pick==8)pick=c->victim++&7;
 c->arp[pick].ip=ip;copy44(c->arp[pick].mac,mac,6);c->arp[pick].expires=c->n.ticks+N44_CACHE_TTL;
}
static int arp_tx(u16 op,u32 target,const volatile u8 *mac){
 volatile struct Net44Context *c=net44();u8 f[60];clear44(f,60);
 for(u32 i=0;i<6;i++){f[i]=mac?mac[i]:255;f[6+i]=c->mac[i];}
 put16(f+12,0x0806);put16(f+14,1);put16(f+16,0x0800);f[18]=6;f[19]=4;put16(f+20,op);
 copy44(f+22,c->mac,6);put32(f+28,c->n.ip);if(mac)copy44(f+32,mac,6);put32(f+38,target);
 if(!tx44(f,60))return 0;count44(N44_ARP_TX);return 1;
}
int arp44_request(u32 target){return arp_tx(1,target,0);}
void arp44_input(const volatile u8 *f,u32 len){
 volatile struct Net44Context *c=net44();if(len<42){count44(N44_LENGTH_ERRORS);return;}
 if(be16(f+14)!=1||be16(f+16)!=0x0800||f[18]!=6||f[19]!=4||!equal44(f+22,f+6,6)||!mac44_valid(f+22)){count44(N44_ARP_ERRORS);return;}
 u16 op=be16(f+20);u32 src=be32(f+28),dst=be32(f+38);
 if((op!=1&&op!=2)||(src&&!ip44_unicast(src))){count44(N44_ARP_ERRORS);return;}
 count44(N44_ARP_RX);
 if(src==c->n.ip&&!equal44(f+22,c->mac,6)){count44(N44_CONFLICTS);return;}
 if(dst!=c->n.ip){count44(N44_IGNORED);return;}
 if(op==2&&!equal44(f+32,c->mac,6)){count44(N44_ARP_ERRORS);return;}
 if(src&&((src&c->n.mask)!=(c->n.ip&c->n.mask)||src==(c->n.ip&c->n.mask)||src==(c->n.ip|~c->n.mask))){count44(N44_ARP_ERRORS);return;}
 learn(src,f+22);
 if(op==1)arp_tx(2,src,f+22);
}
