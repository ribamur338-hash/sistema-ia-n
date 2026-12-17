/* Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
 * Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
 * Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
 * Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE. */
/* PCI configuration-space diagnostics only. Never accesses the NIC MMIO BAR,
 * PHY, DMA engines, NVM or firmware. CF8 selection is restored by cfg(). */
static int probe_select(void){
 volatile struct Info *s=info();if(s->pins||s->pt||s->state==2)return 0;
 const volatile u8 *n=(void *)0x8f400;if(*(const volatile u64 *)n!=0x54454e4941535953ull||*(const volatile u32 *)(n+8)!=0x00800001)return 0;
 u32 count=*(const volatile u32 *)(n+16);if(count>16)return 0;u32 found=0;
 for(u32 i=0;i<count;i++){const volatile u8 *r=n+128+i*176;u32 id=*(const volatile u32 *)(r+4);if(id==0x153a8086||(!found&&id==0x100e8086)){s->bdf=*(const volatile u32 *)r;pch()->pci=id;found=1;if(id==0x153a8086)break;}}
 return found&&cfg(0)==pch()->pci;
}
static void probe_hex(Output o,u32 n){for(u32 i=8;i;i--){u32 d=(n>>((i-1)*4))&15;o(d<10?'0'+d:'A'+d-10);}}
static void probe_field(Output o,const char *name,u32 n){str(o,name);probe_hex(o,n);}
__attribute__((unused)) static void pci_probe(Output o){
 str(o,"PCI PROBE v1: solo lectura, sin MMIO ni DMA\n");
 if(!probe_select()){str(o,"No disponible: NIC ausente o ya activa.\n");return;}
 volatile struct Info *s=info();u32 status=cfg(4),pm=~0u,pmcsr=~0u,msi=~0u,pcie=~0u,cap_error=0;u64 seen=0;
 probe_field(o,"BDF=",s->bdf);probe_field(o," ID=",cfg(0));str(o,"\n");
 probe_field(o,"CMD/STATUS=",status);probe_field(o," CLASS/REV=",cfg(8));str(o,"\n");
 for(u32 i=0;i<6;i++){str(o,"BAR");o('0'+i);o('=');probe_hex(o,cfg(0x10+i*4));o(i&1?'\n':' ');}
 if(status&(1u<<20)){u32 at=cfg(0x34)&255;for(u32 i=0;at&&i<48;i++){
  if(at<0x40||at>0xfc||(at&3)||(seen&(1ull<<(at>>2)))){cap_error=1;break;}seen|=1ull<<(at>>2);u32 v=cfg(at),id=v&255;
  if(id==1&&at<=0xf8){pm=at;pmcsr=cfg(at+4)&65535;}if(id==5)msi=v>>16;if(id==16&&at<=0xf4)pcie=cfg(at+8);at=(v>>8)&255;if(i==47&&at)cap_error=1;
 }}
 probe_field(o,"PMCAP=",pm);probe_field(o," PMCSR=",pmcsr);str(o,"\n");
 probe_field(o,"MSI=",msi);probe_field(o," PCIE_CTL=",pcie);probe_field(o," CAPERR=",cap_error);str(o,"\n");
 probe_field(o,"IRQ=",cfg(0x3c));probe_field(o," SUBSYS=",cfg(0x2c));str(o,"\n");
 u64 pt=*(volatile u64 *)0xd028;probe_field(o,"VMM_PT=",(u32)pt);u32 valid=pt>=0x1000&&pt<0x200000&&!(pt&4095);probe_field(o," VALID=",valid);str(o,"\n");
 if(valid){u64 pte=((volatile u64 *)pt)[448];probe_field(o,"PTE448_HI=",(u32)(pte>>32));probe_field(o," LO=",(u32)pte);str(o,"\n");}
 u32 a=1,b,c,d;__asm__ volatile("cpuid":"+a"(a),"=b"(b),"=c"(c),"=d"(d));if(d&(1u<<16)){u32 lo,hi;__asm__ volatile("rdmsr":"=a"(lo),"=d"(hi):"c"(0x277));probe_field(o,"PAT_HI=",hi);probe_field(o," LO=",lo);str(o,"\n");}
 u64 mon=*(volatile u64 *)0x95a0;probe_field(o,"MON=",(u32)mon);if(mon>=0x100000&&mon<0x200000){u64 hz=*(volatile u64 *)(mon+152);probe_field(o," TSC_HI=",(u32)(hz>>32));probe_field(o," LO=",(u32)hz);}str(o,"\nFIN. Red sin activar. F4 vuelve a lamas.\n");
}
