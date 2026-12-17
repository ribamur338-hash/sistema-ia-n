/* Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
 * Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
 * Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
 * Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE. */
/* IA.MOD entry, compiled without SIMD: it checks the processor, maps the memory above 1 GiB and
 * turns AVX on before any engine code runs. The kernel's own vector state is saved and restored. */
#include <stdint.h>
#include "ia.h"
#include "../ext/big.h"
typedef uint8_t u8;typedef uint16_t u16;typedef uint32_t u32;typedef uint64_t u64;
#define FRAME_ENTRY 0x25e1a0ull
#define GIB (1ull<<30)
#define ADDR 0x000ffffffffff000ull
struct E820 {u64 base,length;u32 type,attrs;};
static void say(const char *s){if(*(volatile u32 *)IA_QUIET_VA)return;while(*s){u32 c=(u8)*s++;__asm__ volatile("outb %%al,$0xe9"::"a"(c));((void(*)(u32,u64))FRAME_ENTRY)(1,c);}}
static void cpuid(u32 leaf,u32 sub,u32 *r){__asm__ volatile("cpuid":"=a"(r[0]),"=b"(r[1]),"=c"(r[2]),"=d"(r[3]):"a"(leaf),"c"(sub));}
/* Is every byte of [g,g+1GiB) usable RAM by the firmware's map? */
static int whole_gib(u64 g){
 if(*(volatile u32 *)0x5000!=0x30323845||*(volatile u16 *)0x5006!=1)return 0;
 u32 n=*(volatile u16 *)0x5004;if(!n||n>128)return 0;const volatile struct E820 *e=(const void *)0x5010;u64 covered=0;
 for(u32 i=0;i<n;i++){
  if(!(e[i].attrs&1)||!e[i].length)continue;u64 b=e[i].base,t=b+e[i].length;if(t<b)return 0;
  u64 lo=b>g?b:g,hi=t<g+GIB?t:g+GIB;if(lo>=hi)continue;
  if(e[i].type!=1)return 0;covered+=hi-lo;
 }
 return covered==GIB;
}
/* *fresh tells a new boot: the slot was empty, so whatever RAM still holds from before is stale. */
static u64 map_arena(int *fresh){
 u64 cr3;__asm__ volatile("mov %%cr3,%0":"=r"(cr3));volatile u64 *pml4=(void *)(cr3&ADDR);if((u64)pml4>=0x40000000)return 0;
 u64 e=pml4[IA_PML4_SLOT];
 volatile u64 *pdpt=(void *)(BIG_KVA+IA_PDPT_OFFSET);u64 page=BIG_PA+IA_PDPT_OFFSET;
 if(e&1){if((e&ADDR)!=page||pdpt[511]!=IA_PDPT_MARK)return 0;u64 n=0;while(n<511&&(pdpt[n]&1))n++;return n*GIB;}
 if(e)return 0;
 for(u32 i=0;i<512;i++)pdpt[i]=0;
 /* Above the kernel's managed GiB; physical addresses below 512 GiB. Present, writable, 1 GiB, no execute. */
 u64 n=0;for(u64 g=1;g<512&&n<511;g++)if(whole_gib(g*GIB))pdpt[n++]=(g*GIB)|0x83|(1ull<<63);
 if(!n)return 0;
 pdpt[511]=IA_PDPT_MARK;__asm__ volatile("mfence":::"memory");pml4[IA_PML4_SLOT]=page|3;
 __asm__ volatile("mov %%cr3,%%rax\nmov %%rax,%%cr3":::"rax","memory");
 *fresh=1;return n*GIB;
}
/* Returns the engine's stack top, or 0 after saying why it cannot run. */
__attribute__((used,noinline)) u64 ia_prepare(const char *line,u64 caller){
 /* "ia auto" (boot) and "ia inicio" come from the frame service, on its protocol stack: they run
  * quiet, on the AI's own stack, and never call back into the frame through its gate. */
 const char *l=line;int frame=l[0]=='i'&&l[1]=='a'&&l[2]==' '&&((l[3]=='a'&&l[4]=='u'&&l[5]=='t'&&l[6]=='o'&&!l[7])||(l[3]=='i'&&l[4]=='n'&&l[5]=='i'&&l[6]=='c'&&l[7]=='i'&&l[8]=='o'&&!l[9]));
 *(volatile u32 *)IA_QUIET_VA=(u32)frame;
 if(!frame&&((caller>=0x9c000&&caller<0x9d000)||(caller>=0x1f0000&&caller<0x200000))){say("IA: no disponible desde aqui\n");return 0;}
 u32 r[4],r7[4],x[4];cpuid(0,0,r);u32 top=r[0];cpuid(1,0,r);cpuid(0x80000000u,0,x);u32 xtop=x[0];
 if(top<7){say("IA: procesador demasiado antiguo\n");return 0;}cpuid(7,0,r7);
 int ok=(r[2]&(1u<<26))&&(r[2]&(1u<<28))&&(r[2]&(1u<<12))&&(r[2]&(1u<<29))&&(r7[1]&(1u<<5));
 if(!ok){say("IA: el procesador no tiene AVX2, FMA y F16C\n");return 0;}
 if(xtop<0x80000001u){say("IA: sin paginas de 1 GiB\n");return 0;}cpuid(0x80000001u,0,x);if(!(x[3]&(1u<<26))){say("IA: el procesador no admite paginas de 1 GiB\n");return 0;}
 int fresh=0;u64 bytes=map_arena(&fresh);if(!bytes){say("IA: no hay memoria libre por encima de 1 GiB\n");return 0;}
 volatile struct IaHead *h=(void *)IA_VA;
 /* A warm restart keeps RAM: a model and "cores running" from the last boot must not be believed. */
 if(fresh){h->magic=0;*(volatile u64 *)IA_SMP_VA=0;}
 if(h->magic!=IA_MAGIC){for(u32 i=0;i<2048;i++)((volatile u64 *)IA_VA)[i]=0;h->magic=IA_MAGIC;}
 h->arena_bytes=bytes;
 volatile struct IaStatus *st=(void *)IA_STATUS_VA;if(st->magic!=IA_STATUS_MAGIC){for(u32 i=0;i<sizeof(*st)/8;i++)((volatile u64 *)st)[i]=0;st->magic=IA_STATUS_MAGIC;}st->arena_bytes=bytes;
 return IA_STACK_TOP;
}
__attribute__((naked,section(".text.entry"))) u64 ia_entry(const char *line __attribute__((unused))){__asm__(
 "pushfq\ncli\npushq %rbx\npushq %rbp\npushq %r12\npushq %r13\n"
 "movq %rsp,%rbx\nmovq %rdi,%r12\nmovq %rsp,%rsi\ncld\ncall ia_prepare\ntestq %rax,%rax\njz 1f\n"
 "movq %rax,%rsp\nsubq $512,%rsp\nandq $-64,%rsp\nfxsave64 (%rsp)\nmovq %rsp,%r13\n"
 /* CR0: no emulation, monitor FPU, task-switched clear. CR4: OSXSAVE. XCR0: x87, SSE, AVX. */
 "movq %cr0,%rax\nandq $-5,%rax\norq $2,%rax\nmovq %rax,%cr0\nclts\n"
 "movq %cr4,%rax\norq $0x40000,%rax\nmovq %rax,%cr4\n"
 "xorl %ecx,%ecx\nxgetbv\norl $7,%eax\nxorl %ecx,%ecx\nxsetbv\n"
 "movq %r12,%rdi\ncall ia_main\nvzeroupper\nfxrstor64 (%r13)\n"
 "1: movq %rbx,%rsp\npopq %r13\npopq %r12\npopq %rbp\npopq %rbx\npopfq\nmovl $1,%eax\nret\n");}
