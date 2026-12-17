/* Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
 * Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
 * Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
 * Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE. */
#include <stdint.h>
#include "../include/ipc75.h"
struct Data75 {uint32_t mode,cpl;uint64_t physical;uint32_t clicks,keys,last,armed;int64_t tests[8];};
#define D ((volatile struct Data75 *)0x80001000ull)
#define E ((volatile struct Event75 *)0x80001100ull)
#define F ((volatile struct Frame75 *)0x80001200ull)
static int64_t ipc(uint64_t n,uint64_t p,uint64_t size){int64_t r;__asm__ volatile("int $0x81":"=a"(r):"a"(n),"D"(p),"S"(size):"memory","cc");return r;}
static void yield(void){ipc(8,0,0);}
__attribute__((section(".text.entry"),noreturn)) void client75_run(void){
 for(;;){if(ipc(6,(uint64_t)E,40)!=40){yield();continue;}
  if(E->message.type==CREATE74){uint16_t cs;__asm__ volatile("mov %%cs,%0":"=r"(cs));D->cpl=cs&3;
   if(D->mode==1)*(volatile uint8_t *)0x50000000ull=1;
   if(D->mode==2)*(volatile uint32_t *)0x9e00ull=0;
   if(D->mode==3)__asm__ volatile("outb %%al,$0xe9"::"a"(65));
   if(D->mode==4)__asm__ volatile("cli");
   if(D->mode==5)*(volatile uint8_t *)0x200000ull=0;
   if(D->mode==6)D->last=*(volatile uint8_t *)D->physical;
  }
  uint32_t actions=INVALIDATE74;const volatile struct Message74 *m=&E->message;
  int inside=m->x>=10&&m->x<154&&m->y>=36&&m->y<64;
  if(m->type==MOUSE74){if(m->phase==DOWN74){actions|=FOCUS74;if(inside){D->armed=1;actions|=CAPTURE74;}}
   if(m->phase==UP74){if(D->armed&&inside)D->clicks++;D->armed=0;actions|=RELEASE74;}
   if(m->phase==CANCEL74){D->armed=0;actions|=RELEASE74;}}
  if(m->type==KEY74){if(m->key==27||m->key==13)actions|=BLUR74;else{D->keys++;D->last=m->key;}}
  F->version=1;F->sequence=E->sequence;F->actions=actions;F->count=2;
  F->rect[0]=(struct Rect75){6,8,180,24,D->keys&1?0xffdd99:0x99ccee};
  F->rect[1]=(struct Rect75){10,36,144,28,D->armed?0x16344f:D->clicks&1?0x44aa77:0x3377aa};
  const char *s="CPL3 C0 K0";for(uint32_t i=0;i<20;i++)F->text[i]=0;for(uint32_t i=0;s[i];i++)F->text[i]=s[i];F->text[6]='0'+D->clicks%10;F->text[9]='0'+D->keys%10;F->text_x=6;F->text_y=76;
  if(D->mode==7&&m->type==CREATE74){D->tests[0]=ipc(6,0x9e00,40);D->tests[1]=ipc(6,(uint64_t)E,39);D->tests[2]=ipc(7,0x50000000,64);D->tests[3]=ipc(7,(uint64_t)F,65);
   F->count=3;D->tests[4]=ipc(7,(uint64_t)F,64);F->count=2;F->rect[0].w=65535;D->tests[5]=ipc(7,(uint64_t)F,64);F->rect[0].w=180;F->sequence++;D->tests[6]=ipc(7,(uint64_t)F,64);F->sequence--;}
  D->tests[7]=ipc(7,(uint64_t)F,64);
  /* Deliberate mutation after send proves there is no shared drawing buffer. */
  F->rect[0].rgb=0xdeadbeef;F->text[0]='?';
  if(m->type==CLOSE74){__asm__ volatile("int $0x80");for(;;)yield();}
  yield();
 }
}
