/* Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
 * Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
 * Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
 * Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE. */
/* Only this adapter knows the e1000/timer ABI. Protocol modules do not. */
#include "net44_internal.h"
#include "kernel_buffer.h"
#include "../include/e1000_43.h"
#include "../include/e1000_rx44.h"
static volatile struct Info *nic(void){return (void *)SYSAI_E1000_ADDRESS;}
static int valid(void){return nic()->magic==SYSAI_E1000_MAGIC&&nic()->version==1&&nic()->size==2280;}
int link44_ready(void){return valid()&&nic()->state==2&&nic()->mac[6];}
void link44_mac(volatile u8 *p){for(u32 i=0;i<6;i++)p[i]=nic()->mac[i];}
int link44_send(const u8 *p,u32 n){if(!valid()||!nic()->send_api||n<14||n>1514)return 0;u64 bounce=nic()->pa[3];if(bounce<0x100000||bounce>0x200000-n||!kernel_buffer_page(bounce&~4095ull,1))return 0;copy44((void *)bounce,p,n);return ((SysaiNetSend)nic()->send_api)((void *)bounce,n);}
int link44_poll(void){return valid()&&nic()->poll_api?((SysaiNetPoll)nic()->poll_api)():0;}
int link44_bind(void (*f)(const volatile u8 *,u32)){
 volatile struct SysaiRx44 *x=(void *)SYSAI_RX44_ADDRESS;
 return valid()&&x->magic==SYSAI_RX44_MAGIC&&x->version==1&&x->size==64&&x->bind_api&&((int(*)(SysaiRxObserver))x->bind_api)(f);
}
u64 clock44(void){return *(volatile u64 *)0x8f020;}
