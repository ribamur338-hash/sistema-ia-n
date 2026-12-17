/* Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
 * Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
 * Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
 * Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE. */
/* PIT0 is already running at divisor 11932 in mode 2 during protocol calls.
 * IRQs stay masked: latch the hardware counter, never wait on software ticks.
 * Each iteration issues only status/timer reads, never a command retry. */
struct Write61 {u32 phase,reason,status,polls,elapsed_clocks;};
_Static_assert(sizeof(struct Http47)<=4000,"diagnostic tail stays separate");
#define W ((volatile struct Write61 *)((volatile u8 *)http47()+4000))
#define WAIT61_DIVISOR 11932u
#define WAIT61_CLOCKS (5u*1193182u)
static u32 counter61(void){out57(0x43,0);u32 lo=in57(0x40);return lo|((u32)in57(0x40)<<8);}
static int wait57(u32 drq){
 u32 previous=counter61(),elapsed=0;
 if(previous>WAIT61_DIVISOR){W->reason=5;return 0;}
 for(u32 i=0;i<20000000u;i++){
  u8 s=in57(0x3f6);W->status=s;W->polls=i+1;W->elapsed_clocks=elapsed;
  if(!s||s==255){W->reason=1;return 0;}
  if(!(s&128)){if(s&0x21){W->reason=2;return 0;}if(drq?!!(s&8):!(s&8))return 1;}
  u32 now=counter61();if(now>WAIT61_DIVISOR){W->reason=5;return 0;}
  elapsed+=previous>=now?previous-now:previous+WAIT61_DIVISOR-now;previous=now;
  if(elapsed>=WAIT61_CLOCKS){W->elapsed_clocks=elapsed;W->reason=3;return 0;}
 }
 W->reason=5;return 0; /* Hardware timer stalled: bounded fail-closed guard. */
}
