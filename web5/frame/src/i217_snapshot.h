/* Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
 * Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
 * Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
 * Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE. */
/* Observational snapshot storage uses only unused, supervisor ABI tails:
 * 0x88960..0x889ff (PchState tail) and 0x88a40..0x88aff (RX observer tail).
 * No allocation, no DMA address changes, no ICR access. */
_Static_assert(sizeof(struct Info)==2280,"extra snapshots overlap Info");
_Static_assert(sizeof(struct PchState)<=96,"snapshot overlaps PCH state");
_Static_assert(sizeof(struct SysaiRx44)==64,"snapshot overlaps RX observer");
static const u32 snap_regs[20]={0,8,0x18,0x100,0x400,0x410,0x1000,0x3800,0x3804,0x3808,0x3810,0x3818,0x3828,0x3928,0x3840,0x3940,0xf00,0x5b54,0x2810,0x2818};
static volatile u32 *snap_word(u32 n,u32 k){u32 i=n*28+k;return (void *)(i<40?0x88960ull+i*4:0x88a40ull+(i-40)*4);}
static volatile u32 *snap_meta(void){return (void *)0x88af0;}
/* Eight additional A/C words: Info tail (24 B) + final RX tail (8 B).
 * No DMA allocation or hardware configuration is added. */
static volatile u32 *snap_extra(u32 n,u32 k){u32 i=(n==2?4:0)+k;return (void *)(i<6?0x888e8ull+i*4:0x88af8ull+(i-6)*4);}
static u32 snap_value(u32 n,u32 k){return k<28?*snap_word(n,k):n==1?0xffffffffu:*snap_extra(n,k-28);}
static void snap_pci_ack(void){u32 old=in32(0xcf8);out32(0xcf8,0x80000004|(info()->bdf<<8));__asm__ volatile("outw %0,%1"::"a"((u16)0xf800),"d"((u16)0xcfe));out32(0xcf8,old);}
static void snap_capture(u32 n,u32 slot){
 volatile u32 *meta=snap_meta();
 if(n==0){meta[0]=0x50414e53;meta[1]=0;}else if(meta[0]!=0x50414e53||(meta[1]&(1u<<n)))return;
 u64 now=tsc();u32 rctl=rd(0x100);
 for(u32 j=0;j<20;j++)*snap_word(n,j)=j>=18&&!(rctl&2)?0xffffffffu:j==3?rctl:rd(snap_regs[j]);
 u32 pci=cfg(4);*snap_word(n,20)=pci&65535;*snap_word(n,21)=pci>>16;
 for(u32 j=0;j<3;j++){const u32 stat[3]={0x4074,0x4010,0x40a0};*snap_word(n,22+j)=n!=1&&(rctl&2)?rd(stat[j]):0xffffffffu;}
 *snap_word(n,25)=*(volatile u32 *)(info()->pa[1]+slot*16+12);
 *snap_word(n,26)=(u32)now;*snap_word(n,27)=(u32)(now>>32);
 if(n!=1){const u32 extra[4]={0x3410,0x3418,0x4080,0x40d4};for(u32 j=0;j<4;j++)*snap_extra(n,j)=rd(extra[j]);}
 if(n==0)snap_pci_ack(); /* A stores pre-clear Status; ack only bits11..15. */
 meta[1]|=1u<<n;
}
static void snap_hex(Output o,u32 v){for(u32 n=8;n;n--){u32 x=(v>>((n-1)*4))&15;o(x<10?'0'+x:'A'+x-10);}}
static void snap_row(Output o,const char *name,u32 k,u32 mask,u32 shift){
 str(o,name);o(' ');u32 v[3],valid=snap_meta()[1];
 for(u32 n=0;n<3;n++){v[n]=(snap_value(n,k)&mask)>>shift;if(valid&(1u<<n))snap_hex(o,v[n]);else str(o,"--------");o(' ');}
 if((k>=22&&k<=24)||k>=28){if((valid&5)==5&&v[0]!=0xffffffffu&&v[2]!=0xffffffffu&&v[0]!=v[2])str(o,"AC");o('\n');return;}
 if((valid&3)==3&&v[0]!=v[1])str(o,"AB ");
 if((valid&6)==6&&v[1]!=v[2])str(o,"BC");o('\n');
}
static u64 snap_time(u32 n){return ((u64)*snap_word(n,27)<<32)|*snap_word(n,26);}
static void snap_show(Output o,u32 page){
 if(snap_meta()[0]!=0x50414e53){str(o,"Sin instantanea A\n");return;}
 if(page>2)page=2; /* Legacy diag3 is an alias, not a third screen. */
 str(o,"DIAG");o('0'+page);str(o," HEX32 A B C | cambios\n");
 for(u32 j=page==1?0:16;j<(page==1?16:20);j++){o('R');snap_hex(o,snap_regs[j]);snap_row(o,"",j,~0u,0);}
 if(page==1){snap_row(o,"TDFH",28,~0u,0);snap_row(o,"TDFT",29,~0u,0);}
 else{
  snap_row(o,"PCI_CMD",20,~0u,0);snap_row(o,"PCI_ST",21,~0u,0);
  snap_row(o,"GPRC",22,~0u,0);snap_row(o,"MPC",23,~0u,0);snap_row(o,"RNBC",24,~0u,0);
  snap_row(o,"GPTC",30,~0u,0);snap_row(o,"TPT",31,~0u,0);snap_row(o,"DESC_ST",25,~0u,0);
  u64 rate=pch()->rate;if(!rate){u64 m=*(volatile u64 *)0x95a0;if(m>=0x100000&&m<0x200000)rate=*(volatile u64 *)(m+152);}
  if(rate){for(u32 n=1;n<3;n++)if(snap_meta()[1]&(1u<<n)){str(o,n==1?"DT_AB_MS=":"DT_AC_MS=");snap_hex(o,(u32)((snap_time(n)-snap_time(0))*1000/rate));str(o," S=");snap_hex(o,(u32)((snap_time(n)-snap_time(0))/rate));o('\n');}}
  str(o,"PA_RING RX=");snap_hex(o,(u32)info()->pa[0]);str(o," TX=");snap_hex(o,(u32)info()->pa[1]);o('\n');
  str(o,"PA_BUF RX=");snap_hex(o,(u32)info()->pa[2]);str(o," TX=");snap_hex(o,(u32)info()->pa[3]);o('\n');
  str(o,"FFFFFFFF=no leido; PCI_ST A antes F800\n");
 }
 str(o,"net diag1 | net diag2\n");
}
