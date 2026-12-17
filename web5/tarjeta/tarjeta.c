/* Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
 * Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
 * Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
 * Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE. */
/* TARJETA.MOD: the network card from outside the kernel (user, 2026-11-12: "saca la tarjeta del nucleo").
 *   tarjeta              what the card really says: registers, counters, PHY.
 *   tarjeta reiniciar    stops the kernel's driver, power-cycles the I217's PHY from the chip (LANPHYPC),
 *                        as a plug pull does, takes the MAC out of SMBus mode and starts the driver again.
 * Step 1 of 2: step 2 puts a whole driver here, in the card's API pointers (frame/include/e1000_43.h).
 * Sequence after the public e1000e/ich8lan behaviour (toggle LANPHYPC, wait LPCD, unforce SMBus);
 * register numbers from the Intel datasheets. No NVM, flash or firmware writes. */
#pragma clang diagnostic ignored "-Wunused-function"
#include "../disco/core.h"
#include "../frame/include/e1000_43.h"
#define NIC ((volatile struct Info *)SYSAI_E1000_ADDRESS)
#define NVA 0x401c0000ull
#define I217 0x153a8086u
static u32 R(u32 r){return *(volatile u32 *)(NVA+r);}
static void W(u32 r,u32 v){*(volatile u32 *)(NVA+r)=v;}
static void us(u32 n){while(n--)__asm__ volatile("outb %%al,$0x80":::"memory");}
static void ms(u32 n){us(n*1000);}
static u64 tsc_now(void){u32 lo,hi;__asm__ volatile("rdtsc":"=a"(lo),"=d"(hi));return (u64)hi<<32|lo;}
#define PCH_RD(r) R(r)
#define PCH_WR(r,v) W(r,v)
#define PCH_DELAY(n) us(n)
#include "../frame/src/i217_packet.h"
static void hex(u32 v){for(int s=28;s>=0;s-=4)put((u8)"0123456789ABCDEF"[(v>>s)&15]);}
static void reg(const char *n,u32 r){text(n);text("=");hex(R(r));text(" ");}
/* ---- The card's registers through the driver's own 32 page-table slots ---- */
static volatile u64 *pt(void){return (void *)*(volatile u64 *)0xd028;}
static u32 card_id(void){return cfg(NIC->bdf,0);}
/* 0: not visible; 1: the kernel's mapping; 2: ours, to undo. */
static int map_card(void){
 if(*(volatile u32 *)0xd00c!=1)return 0;volatile u64 *t=pt();if((u64)t<0x1000||(u64)t>=0x200000)return 0;
 u64 bar=cfg(NIC->bdf,0x10)&~15ull;if(!bar||(bar&0x1ffff))return 0;
 /* Already there: the kernel's driver maps it the same way. */
 if((t[448]&0x000ffffffffff000ull)==bar)return 1;
 for(u32 i=0;i<32;i++)if(t[448+i])return 0;
 for(u32 i=0;i<32;i++){t[448+i]=bar+i*4096+0x800000000000001bull;__asm__ volatile("invlpg (%0)"::"r"(NVA+i*4096):"memory");}
 return 2;
}
static void unmap_card(int m){if(m!=2)return;volatile u64 *t=pt();for(u32 i=0;i<32;i++){t[448+i]=0;__asm__ volatile("invlpg (%0)"::"r"(NVA+i*4096):"memory");}}
/* The PHY answers its ID (I217: 0x0154 00Ax) over MDIO, or it is still in SMBus mode / powered down. */
static int phy_ok(volatile struct PchState *p){p->error=0;if(!pch_acquire(p))return 0;int ok=pch_read_id(p);pch_release(p);return ok;}
static void info_line(void){
 text("NIC estado=");num(NIC->state);text(" error=");num(NIC->error);text(" enlace=");num(NIC->link);
 text(" TX=");num(NIC->tx);text(" RX=");num(NIC->rx);text(" perdidos=");num(NIC->drops);text(" esperas=");num(NIC->timeouts);text("\n");
}
static void show(void){
 info_line();
 u32 id=card_id();text("PCI ");hex(id);text(" orden=");hex(cfg(NIC->bdf,4)&0xffff);text("\n");
 int m=map_card();if(!m){text("No puedo ver sus registros\n");return;}
 u32 st=R(8);
 reg("CTRL",0);reg("STATUS",8);reg("CTRL_EXT",0x18);text("\n");
 text("Enlace ");text(st&2?"si":"no");text(", ");text((st&0xc0)==0x80?"1000":(st&0xc0)==0x40?"100":"10");text(" Mb/s, ");text(st&1?"duplex":"semiduplex");text("\n");
 if(id==I217){reg("FWSM",0x5b54);reg("EXTCNF",0xf00);reg("PHY_CTRL",0xf10);text("\n");
  u32 f=R(0x5b54);text("ME ");text(f&0x8000?"activo":"inactivo");text(", reinicio del PHY ");text(f&0x40?"permitido":"bloqueado por el ME");
  text(", SMBus forzado ");text(R(0x18)&0x800?"si":"no");text("\n");}
 reg("RCTL",0x100);reg("TCTL",0x400);text("\n");
 reg("RDH",0x2810);reg("RDT",0x2818);reg("TDH",0x3810);reg("TDT",0x3818);text("\n");
 /* Statistics clear when read: these are the counts since the last look. */
 text("Recibidos ");num(R(0x4074));text(", enviados ");num(R(0x4080));text(", sin sitio ");num(R(0x4010));text(", sin descriptor ");num(R(0x40a0));text(", CRC mal ");num(R(0x4000));text("\n");
 if(id==I217){struct PchState ps;zero((void *)&ps,sizeof(ps));text("PHY ");
  if(phy_ok(&ps)){text("responde, id ");hex(ps.phy_id);}else{text("NO responde (error ");num(ps.error);text(")");}text("\n");}
 unmap_card(m);
}
/* As SERVICIO.MOD and MONDAT.BIN: a card from before a restart that kept the RAM leaves notes the driver refuses. */
static void forget(void){
 volatile struct Info *n=NIC;u16 c=(u16)cfg(n->bdf,4);cmdreg(n->bdf,(u16)(c&~4u));
 u64 give=*(volatile u64 *)0x8b050;
 for(u32 i=0;i<4;i++){if(n->handle[i]&&give)((u32(*)(u64))give)(n->handle[i]);n->handle[i]=0;n->pa[i]=0;}
 n->pins=0;n->pt=0;n->error=0;n->state=3;
}
static void restart_card(void){
 volatile struct Info *n=NIC;
 if(n->magic!=SYSAI_E1000_MAGIC||!n->init_api||!n->stop_api){text("El controlador de red no esta cargado\n");return;}
 text("1. Paro el controlador del nucleo\n");
 if(n->state==2||n->state==4)((int(*)(void))n->stop_api)();
 if(n->state!=3||n->pins||n->pt){text("   no se paro limpio (estado ");num(n->state);text(", error ");num(n->error);text("): olvido su estado\n");forget();}
 u32 id=card_id();
 if(id==I217){
  int m=map_card();if(!m){text("No puedo ver sus registros\n");return;}
  cmdreg(n->bdf,(u16)((cfg(n->bdf,4)|2)&~4u));
  W(0xd8,~0u);W(0x100,0);W(0x400,8);(void)R(8);ms(10);
  struct PchState ps;zero((void *)&ps,sizeof(ps));
  text("2. PHY antes: ");text(phy_ok(&ps)?"responde":"no responde");text("\n");
  if(!(R(0x5b54)&0x40))text("3. El ME no deja reiniciar el PHY: me lo salto\n");
  else{
   text("3. Apago y enciendo el PHY desde el chip (LANPHYPC)\n");
   W(0x3c,(R(0x3c)&~0x0c000000u)|0x08000000u);
   u32 c=R(0);c|=0x10000u;c&=~0x20000u;W(0,c);(void)R(8);us(20);c&=~0x10000u;W(0,c);(void)R(8);
   u32 k=20;while(!(R(0x18)&4)&&k--)ms(5);ms(30);
   text("   ");text(R(0x18)&4?"el PHY ha vuelto":"sin aviso de vuelta del PHY");text("\n");
  }
  W(0x18,R(0x18)&~0x800u);
  zero((void *)&ps,sizeof(ps));int ok=phy_ok(&ps);
  if(ok&&!(R(0x5b54)&0x8000)&&pch_acquire(&ps)){pch_rmw(&ps,769,23,1,0);pch_release(&ps);}
  text("4. PHY despues: ");text(ok?"responde":"NO responde");text("\n");
  unmap_card(m);
 }else text("2. No es una I217: solo reinicio el controlador\n");
 text("5. Arranco el controlador del nucleo\n");
 ((int(*)(void))n->init_api)();
 /* At most ~4 s even if the clock stops ticking: no hlt, which would never return without interrupts. */
 u64 until=*(volatile u64 *)0x8f020+400,t0=tsc_now();while(*(volatile u64 *)0x8f020<until&&!(n->state==2&&n->link)&&tsc_now()-t0<12000000000ull){if(n->state==2&&n->poll_api)((int(*)(void))n->poll_api)();__asm__ volatile("pause");}
 info_line();
 text(n->state==2?(n->link?"Tarjeta lista\n":"Tarjeta arrancada, sin enlace todavia: mira el cable\n"):"No arranco: apaga, quita el enchufe 15 s y enciende\n");
}
__attribute__((used,noinline)) static u64 tarjeta_impl(const char *line){
 const char *a=line;word(&a,"tarjeta");
 if(NIC->magic!=SYSAI_E1000_MAGIC){text("El controlador de red no esta cargado\n");return 1;}
 if(word(&a,"reiniciar"))restart_card();
 else if(!*a)show();
 else text("Uso: tarjeta | tarjeta reiniciar\n");
 return 1;
}
__attribute__((naked,section(".text.entry"))) u64 tarjeta_entry(const char *line __attribute__((unused))){__asm__(N45_GATE("tarjeta_impl"));}
