/* Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
 * Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
 * Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
 * Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE. */
/* Staged stop/reset and PHY-link diagnosis. No packet DMA or ring configuration. */
static u64 quiet_tsc(void){u32 a,d;__asm__ volatile("lfence;rdtsc":"=a"(a),"=d"(d)::"memory");return ((u64)d<<32)|a;}
static int quiet_steps(Output o){
 str(o,"\nQ0: reloj\n");u64 mon=*(volatile u64 *)0x95a0;
 if(mon<0x100000||mon>=0x200000){str(o,"RECHAZADO reloj\n");return 0;}
 u64 rate=*(volatile u64 *)(mon+152);if(rate<1000000||rate>10000000000ull){str(o,"RECHAZADO frecuencia\n");return 0;}
 str(o,"Q1: IMC\n");wr(0xd8,~0u);
 str(o,"Q2: RCTL off\n");wr(0x100,0);
 str(o,"Q3: TCTL off\n");wr(0x400,8);
 str(o,"Q4: STATUS\n");probe_field(o,"STATUS=",rd(8));
 str(o,"\nQ5: espera 10ms\n");u64 start=quiet_tsc();u32 limit=1000000;
 while(quiet_tsc()-start<rate/100&&--limit)__asm__ volatile("pause");
 if(!limit){str(o,"TIMEOUT reloj\n");return 0;}
 str(o,"Q6: GIO disable\n");wr(0,rd(0)|4);
 str(o,"Q7: espera GIO 100ms\n");start=quiet_tsc();limit=1000000;u32 status;
 do{status=rd(8);if(!(status&(1u<<19)))break;__asm__ volatile("pause");}while(--limit&&quiet_tsc()-start<rate/10);
 probe_field(o,"STATUS_FINAL=",status);str(o,(status&(1u<<19))?"\nTIMEOUT GIO\n":"\nGIO detenido\n");
 return !(status&(1u<<19));
}
/* Bounded page-independent PHY transactions. Writes only in net link. */
static int phy_xfer(Output o,u64 rate,u32 reg,u32 value,u32 write,u32 *result){
 str(o,write?"MDIC escribir reg=":"MDIC leer reg=");num(o,reg);str(o,"\n");
 wr(0x20,(2u<<21)|(reg<<16)|(write?1u<<26:2u<<26)|(write?value&65535:0));
 u64 start=quiet_tsc();u32 limit=1000000,v;
 do{v=rd(0x20);if(v&(1u<<28))break;__asm__ volatile("pause");}while(--limit&&quiet_tsc()-start<rate/100);
 probe_field(o,"MDIC=",v);str(o,"\n");
 if(!(v&(1u<<28))||(v&(1u<<30))||((v>>16)&31)!=reg||((v>>21)&31)!=2){str(o,"ERROR MDIC\n");return 0;}
 *result=v&65535;return 1;
}
static int link_config(Output o,u64 rate,u32 id,u32 ctl){
 if((id&0xfffffff0u)!=0x015400a0u){str(o,"RECHAZADO PHY ID\n");return 0;}
 u32 adv,gig,value;
 str(o,"L1: leer anuncios\n");if(!phy_xfer(o,rate,4,0,0,&adv)||!phy_xfer(o,rate,9,0,0,&gig))return 0;
 u32 want_adv=(adv&~0xfffu)|0x1e1u,want_gig=(gig&~0x300u)|0x200u;
 probe_field(o,"ADV=",adv);probe_field(o," GIG=",gig);str(o,"\nL2: anuncios\n");
 if(want_adv!=adv&&!phy_xfer(o,rate,4,want_adv,1,&value))return 0;
 if(want_gig!=gig&&!phy_xfer(o,rate,9,want_gig,1,&value))return 0;
 if(!phy_xfer(o,rate,4,0,0,&value)||value!=want_adv){str(o,"ERROR ADV readback\n");return 0;}
 if(!phy_xfer(o,rate,9,0,0,&value)||value!=want_gig){str(o,"ERROR GIG readback\n");return 0;}
 str(o,"L3: autonegociacion\n");ctl=(ctl&~0xec40u)|0x1200u;
 if(!phy_xfer(o,rate,0,ctl,1,&value)||!phy_xfer(o,rate,0,0,0,&value))return 0;
 probe_field(o,"BMCR_FINAL=",value);str(o,"\n");
 if((value&0xec40u)||!(value&0x1000u)){str(o,"ERROR BMCR readback\n");return 0;}
 pch()->step=200;str(o,"LINK configurado. Espera y usa net check.\n");return 1;
}
static void phy_steps(Output o,u64 rate,u32 configure){
 str(o,"P0: semaforo PHY\n");u64 start=quiet_tsc();u32 limit=1000000,owned=0;
 do{u32 e=rd(0xf00);if(!(e&32)&&!(rd(0x5b54)&1)){
  wr(0xf00,e|32);owned=1;e=rd(0xf00);if((e&32)&&!(e&64)&&!(rd(0x5b54)&1))break;
  wr(0xf00,rd(0xf00)&~32u);(void)rd(8);owned=0;
 }__asm__ volatile("pause");}while(--limit&&quiet_tsc()-start<rate/10);
 if(!owned){str(o,"TIMEOUT SEM PHY\n");return;}
 u32 id=0,ctl=0,v=0;
 for(u32 i=0;i<5;i++){
  u32 reg=i<2?i+2:i==2?0:1;
  if(!phy_xfer(o,rate,reg,0,0,&v))goto done_phy;
  if(i<2){id=(id<<16)|v;if(i==1)probe_field(o,"PHY_ID=",id);}
  else{if(i==2)ctl=v;probe_field(o,i==2?"BMCR=":"BMSR=",v);}
  str(o,"\n");
 }
 str(o,"PHY lecturas completas\n");
 if(configure)link_config(o,rate,id,ctl);
 else{str(o,(v&4)?"ENLACE arriba\n":"ENLACE abajo\n");str(o,(v&32)?"AUTONEG completa\n":"AUTONEG pendiente\n");}
done_phy:
 str(o,"P2: liberar PHY\n");wr(0xf00,rd(0xf00)&~32u);(void)rd(8);
}
/* Caller has completed GIO stop. Leaves PCI bus mastering disabled. */
static void reset_steps(Output o,u32 read_phy){
 if(!is_pch()){str(o,"S0: solo I217\n");return;}
 u32 completed=0;str(o,"S1: PCI DMA off\n");command((u16)cfg(4)&~4u);
 if(cfg(4)&4){str(o,"ERROR PCI\n");return;}
 u64 mon=*(volatile u64 *)0x95a0,rate=*(volatile u64 *)(mon+152),start=quiet_tsc();u32 limit=1000000,owned=0;
 str(o,"S2: semaforo firmware 100ms\n");
 do{
  u32 e=rd(0xf00);
  if(!(e&32)&&!(rd(0x5b54)&1)){
   wr(0xf00,e|32);owned=1;e=rd(0xf00);
   if((e&32)&&!(e&64)&&!(rd(0x5b54)&1))break;
   wr(0xf00,rd(0xf00)&~32u);(void)rd(8);owned=0;
  }
  __asm__ volatile("pause");
 }while(--limit&&quiet_tsc()-start<rate/10);
 if(!owned){str(o,"TIMEOUT SEM\n");return;}
 str(o,"S3: guardar MAC\n");u32 lo=rd(0x5400),hi=rd(0x5404);
 str(o,"S4: CTRL reset\n");wr(0,(rd(0)&~(1u<<31))|(1u<<26));
 str(o,"S5: espera reset 10ms\n");start=quiet_tsc();limit=1000000;u32 ctrl;
 do{ctrl=rd(0);if(!(ctrl&(1u<<26)))break;__asm__ volatile("pause");}while(--limit&&quiet_tsc()-start<rate/100);
 probe_field(o,"CTRL_FINAL=",ctrl);
 if(ctrl&(1u<<26)){str(o,"\nTIMEOUT RESET\n");goto release_sem;}
 str(o,"\nS6: espera 20ms medida\n");start=quiet_tsc();u64 target=rate/50,elapsed=0,at1m=0;u32 loops=0;
 do{elapsed=quiet_tsc()-start;if(elapsed>=target)break;__asm__ volatile("pause");loops++;if(loops==1000000)at1m=elapsed;}while(loops<8000000);
 str(o,"TSC_HZ=");num(o,rate);str(o,"\nTICKS_META=");num(o,target);
 str(o,"\nTICKS_1M=");num(o,at1m);str(o,"\nTICKS_REAL=");num(o,elapsed);str(o,"\nVUELTAS=");num(o,loops);str(o,"\n");
 if(elapsed<target){str(o,"LIMITE espera\n");goto release_sem;}
 str(o,"S7: MAC\n");if(!(rd(0x5404)&0x80000000u)&&(hi&0x80000000u)){wr(0x5400,lo);wr(0x5404,hi);}
 completed=1;str(o,"RESET completado\n");
release_sem:
 str(o,"S8: liberar semaforo\n");wr(0xf00,rd(0xf00)&~32u);(void)rd(8);
 if(read_phy&&completed)phy_steps(o,rate,read_phy==2);
}
/* Temporary supervisor NX UC mappings; always removed on normal return. */
static void mmio_probe(Output o,u32 extended){
 str(o,extended>=2?"QUIET: parada por etapas.\nR0: seleccion PCI\n":"REGS2 RO.\nR0: seleccion PCI\n");
 if(!probe_select()){str(o,"RECHAZADO: NIC ausente o activa.\n");return;}
 u32 bar=cfg(0x10),cmd=cfg(4),pm=cfg(0xc8),power=cfg(0xcc);
 if((bar&15)||bar<0x200000||(bar&0x1ffff)||!(cmd&2)||
    (is_pch()&&((pm&255)!=1||(power&3)))){str(o,"RECHAZADO: BAR, memoria o energia.\n");return;}
 u64 pt=*(volatile u64 *)0xd028;
 if(*(volatile u32 *)0xd00c!=1||pt<0x1000||pt>=0x200000||(pt&4095)){
  str(o,"RECHAZADO: tabla de paginas.\n");return;
 }
 volatile u64 *entry=(volatile u64 *)(pt+448*8);
 if(*entry||(extended&&entry[5])){str(o,"RECHAZADO: pagina ocupada.\n");return;}
 u32 ec=*(volatile u16 *)0x5004;if(!ec||ec>128){str(o,"RECHAZADO: E820.\n");return;}
 for(u32 i=0;i<ec;i++){
  volatile u8 *e=(void *)(0x5010ull+i*24);u64 b=*(volatile u64 *)e,l=*(volatile u64 *)(e+8);
  if(*(volatile u32 *)(e+16)==1&&l&&b<bar+(extended?0x6000ull:4096ull)&&(b+l<b||b+l>bar)){
   str(o,"RECHAZADO: coincide con RAM.\n");return;
  }
 }
 str(o,extended>=2?"R1: mapa RW NX UC\n":"R1: mapear pagina RO NX UC\n");
 *entry=bar|0x8000000000000019ull|(extended>=2?2ull:0);
 __asm__ volatile("invlpg (%0)"::"r"(VA):"memory");
 if(extended){entry[5]=(bar+0x5000ull)|0x8000000000000019ull|(extended>=3?2ull:0);
 __asm__ volatile("invlpg (%0)"::"r"(VA+0x5000):"memory");}
 str(o,"R2: leer STATUS\n");u32 status=rd(8);
 probe_field(o,"STATUS=",status);str(o,"\nR3: leer CTRL\n");u32 ctrl=rd(0);
 probe_field(o,"CTRL=",ctrl);
 if(extended==6){
  u64 mon=*(volatile u64 *)0x95a0;
  if(pch()->step!=200||(cfg(4)&4)||mon<0x100000||mon>=0x200000)str(o,"RECHAZADO: usa net link primero\n");
  else{u64 rate=*(volatile u64 *)(mon+152);if(rate>=1000000&&rate<=10000000000ull)phy_steps(o,rate,0);}
 }else if(extended>=2){pch()->step=0;int stopped=quiet_steps(o);if(extended>=3&&stopped)reset_steps(o,extended==5?2:extended==4);}
 str(o,"\nR4: retirar pagina\n");
 *entry=0;__asm__ volatile("invlpg (%0)"::"r"(VA):"memory");
 if(extended){entry[5]=0;__asm__ volatile("invlpg (%0)"::"r"(VA+0x5000):"memory");str(o,extended==5?"FIN LINK.\n":extended==6?"FIN CHECK.\n":extended==4?"FIN PHY.\n":extended==3?"FIN RESET.\n":extended==2?"FIN QUIET.\n":"FIN REGS2.\n");return;}
 str(o,"FIN REGS. Red sin activar. F4 vuelve a lamas.\n");
}
