/* Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
 * Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
 * Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
 * Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE. */
/* SALIR.MOD: "salir reiniciar" and "salir apagar", also from the lama Salir (monitor/lama_link.h).
 * Disk writes are already flushed one by one, so there is nothing to save first.
 * Restart is the chipset's full reset: a warm one keeps the RAM and the kernel reuses stale state.
 * Power off follows ACPI: RSDP, RSDT, FADT, the _S5_ package of the DSDT, then PM1 control. */
#pragma clang diagnostic ignored "-Wunused-function"
#include "../disco/core.h"
#define WIN_SLOT 484u
#define WIN_VA (0x40000000ull+WIN_SLOT*4096ull)
#define WIN_FLAGS 0x800000000000001bull
struct Win {volatile u64 *pt;u64 page;};
static void out8(u16 p,u8 v){__asm__ volatile("outb %0,%1"::"a"(v),"Nd"(p));}
static void out16(u16 p,u16 v){__asm__ volatile("outw %0,%1"::"a"(v),"Nd"(p));}
static u16 in16(u16 p){u16 v;__asm__ volatile("inw %1,%0":"=a"(v):"Nd"(p));return v;}
static void pause_ms(u32 ms){for(u32 i=0;i<ms*1000;i++)__asm__ volatile("outb %%al,$0x80":::"memory");}
/* Physical memory through one page-table slot: the ACPI tables are not mapped. */
#define WIN_NONE (~0ull)
static void win_set(struct Win *w,u64 page){w->page=page;w->pt[WIN_SLOT]=page==WIN_NONE?0:page|WIN_FLAGS;__asm__ volatile("invlpg (%0)"::"r"(WIN_VA):"memory");}
static u8 rd8(struct Win *w,u64 pa){u64 page=pa&~4095ull;if(page!=w->page)win_set(w,page);return *(volatile u8 *)(WIN_VA+(pa&4095));}
static u32 rd32(struct Win *w,u64 pa){u32 v=0;for(u32 i=0;i<4;i++)v|=(u32)rd8(w,pa+i)<<(i*8);return v;}
static int is(struct Win *w,u64 pa,const char *t,u32 n){for(u32 i=0;i<n;i++)if(rd8(w,pa+i)!=(u8)t[i])return 0;return 1;}
static int sum_ok(struct Win *w,u64 pa,u32 n){u8 s=0;for(u32 i=0;i<n;i++)s=(u8)(s+rd8(w,pa+i));return !s;}
static u64 rsdp_in(struct Win *w,u64 from,u64 to){for(u64 p=from;p+20<=to;p+=16)if(is(w,p,"RSD PTR ",8)&&sum_ok(w,p,20))return p;return 0;}
/* A package element of _S5_: byte prefix, or the constants 0 and 1. */
static u32 element(struct Win *w,u64 *p){u8 b=rd8(w,*p);if(b==0x0a){u8 v=rd8(w,*p+1);*p+=2;return v;}*p+=1;return b;}
struct Sleep {u32 cnt_a,cnt_b,smi;u8 enable,typ_a,typ_b;};
static const char *acpi_find(struct Win *w,struct Sleep *s){
 u64 ebda=(u64)rd8(w,0x40e)|((u64)rd8(w,0x40f)<<8);ebda<<=4;
 u64 rsdp=ebda>=0x80000&&ebda<0xa0000?rsdp_in(w,ebda,ebda+1024):0;if(!rsdp)rsdp=rsdp_in(w,0xe0000,0x100000);
 if(!rsdp)return "no hay tablas ACPI";
 u64 rsdt=rd32(w,rsdp+16);if(!rsdt||!is(w,rsdt,"RSDT",4))return "no hay tabla RSDT";
 u32 len=rd32(w,rsdt+4);if(len<36||len>65536)return "tabla RSDT no valida";
 u64 fadt=0;for(u32 i=36;i+4<=len;i+=4){u64 t=rd32(w,rsdt+i);if(t&&is(w,t,"FACP",4)){fadt=t;break;}}
 if(!fadt)return "no hay tabla FADT";
 u64 dsdt=rd32(w,fadt+40);s->smi=rd32(w,fadt+48);s->enable=rd8(w,fadt+52);s->cnt_a=rd32(w,fadt+64);s->cnt_b=rd32(w,fadt+68);
 if(!s->cnt_a||s->cnt_a>0xffff||s->cnt_b>0xffff)return "sin registro de apagado";
 if(!dsdt||!is(w,dsdt,"DSDT",4))return "no hay tabla DSDT";
 u32 dl=rd32(w,dsdt+4);if(dl<40||dl>0x1000000)return "tabla DSDT no valida";
 for(u64 p=dsdt+36;p+12<dsdt+dl;p++){
  if(rd8(w,p)!='_'||!is(w,p,"_S5_",4))continue;
  u64 q=p+4;if(rd8(w,q)!=0x12)continue;q++;
  q+=(u32)(rd8(w,q)>>6)+1;q++;/* package length, element count */
  s->typ_a=(u8)element(w,&q);s->typ_b=(u8)element(w,&q);return 0;
 }
 return "el sistema no declara el apagado (_S5_)";
}
static void power_off(void){
 volatile u64 *pt=(void *)*(volatile u64 *)0xd028;if((u64)pt<0x1000||(u64)pt>=0x200000||pt[WIN_SLOT]){text("Apagar: ventana de memoria ocupada\n");return;}
 struct Win w={pt,WIN_NONE};struct Sleep s;zero(&s,sizeof(s));const char *err=acpi_find(&w,&s);win_set(&w,WIN_NONE);
 if(err){text("Apagar: ");text(err);text(". Mantén pulsado el boton de encendido\n");return;}
 if(!(in16((u16)s.cnt_a)&1)&&s.smi&&s.enable){out8((u16)s.smi,s.enable);for(u32 i=0;i<300&&!(in16((u16)s.cnt_a)&1);i++)pause_ms(10);}
 __asm__ volatile("wbinvd");
 out16((u16)s.cnt_a,(u16)((u16)s.typ_a<<10|1u<<13));if(s.cnt_b)out16((u16)s.cnt_b,(u16)((u16)s.typ_b<<10|1u<<13));
 pause_ms(5000);
 text("Apagar: el equipo no ha respondido. Mantén pulsado el boton de encendido\n");
}
static void restart(void){
 __asm__ volatile("wbinvd");
 out8(0xcf9,0x02);pause_ms(10);out8(0xcf9,0x0e);pause_ms(2000);
 /* Older boards: the keyboard controller's reset line. A warm one, better than none. */
 out8(0x64,0xfe);pause_ms(2000);
 text("Reiniciar: el equipo no ha respondido. Apagalo con el boton\n");
}
/* The network card and its driver's state outlive a restart, and even a power off while the plug is
 * in: the next boot then finds them broken (NIC state 4, error 9; pages fail with DNS). So the card is
 * stopped first, through the driver's own stop_api, as SERVICIO.MOD does. It used to be typed as
 * "net stop" on the console, whose lines then showed over the lamas just before the screen went dark
 * (the user's video, 2026-11-11). Now the screen is covered first and nothing goes through the console. */
#include "../frame/include/e1000_43.h"
#include "../frame/include/frame68.h"
#define NIC ((volatile struct Info *)SYSAI_E1000_ADDRESS)
static void nic_stop(void){
 if(NIC->magic==SYSAI_E1000_MAGIC&&NIC->stop_api&&(NIC->state==2||NIC->state==4))((int(*)(void))NIC->stop_api)();
}
/* The whole screen in the lamas' dark blue, with one centred line (the kernel's 8x16 font at 0xb000). */
static void cover(const char *t){
 const volatile struct Frame68Info *f=(const void *)SYSAI_FRAME68_ADDRESS;
 if(f->magic!=SYSAI_FRAME68_MAGIC||!f->ready||!f->rect_api)return;
 SysaiRect68 rect=(SysaiRect68)f->rect_api;rect(0,0,f->width,f->height,0x07101b);
 u32 n=0;while(t[n])n++;u32 x0=f->width>n*16?(f->width-n*16)/2:0,y0=f->height>32?(f->height-32)/2:0;
 for(u32 i=0;i<n;i++)for(u32 r=0;r<16;r++){u8 bits=*(const volatile u8 *)(0xb000ull+(u32)(u8)t[i]*16+r);
  for(u32 b=0;b<8;b++)if(bits&(128>>b))rect(x0+i*16+b*2,y0+r*2,2,2,0xe8f6ff);}
}
__attribute__((used,noinline)) static u64 salir_impl(const char *line){
 const char *a=line;word(&a,"salir");
 /* "ya" is still taken, from the old two-step order. */
 if(word(&a,"reiniciar")){word(&a,"ya");cover("Reiniciando...");nic_stop();restart();}
 else if(word(&a,"apagar")){word(&a,"ya");cover("Apagando...");nic_stop();power_off();}
 else text("Uso: salir reiniciar | salir apagar\n");
 return 1;
}
__attribute__((naked,section(".text.entry"))) u64 salir_entry(const char *line __attribute__((unused))){__asm__(N45_GATE("salir_impl"));}
