/* Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
 * Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
 * Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
 * Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE. */
/* The other cores, started by IA.MOD itself (web5/ia/smp.h on nucleo2); the kernel stays single-core and is not told.
 * Once per boot: a real-mode trampoline goes into a free page below 1 MiB, INIT-SIPI-SIPI goes to every other
 * processor, and each one climbs to long mode straight onto the kernel's own tables (nucleo2 maps all the RAM
 * one to one, so no start-up tables are needed), and waits in ap_main() with interrupts off, forever, for
 * engine jobs. The cores only ever run engine code and touch the arena; they never call the kernel.
 * They wait with MONITOR/MWAIT when the processor has it, so idle cores do not burn. */
#ifndef SYSAI_IA_SMP_H
#define SYSAI_IA_SMP_H
#define SMP_MAGIC 0x31504d5341495341ull /* "ASIASMP1" */
#define SMP_MAX 16u
/* Stacks: core i (1..15) uses [IA_VA+i*64K, IA_VA+(i+1)*64K); the control block sits above them. */
#define SMP ((struct Smp *)IA_SMP_VA)
struct Gate {u16 lo,sel;u8 ist,type;u16 mid;u32 hi,zero;};
struct Smp {
 u64 magic;volatile u32 ready,threads,gen,left,mwait,jobn,x2apic,pad;
 void (*volatile fn)(void *,u32,u32);void *volatile arg;
 u64 gdt[4];struct Gate idt[32];
};
_Static_assert(sizeof(struct Smp)<4096,"control block in one page");
/* ---- Trampoline: 16-bit, then 32-bit, then 64-bit; copied to the low page, patched there ---- */
__asm__(
 ".section .text.tramp,\"ax\"\n.hidden tramp_start\n.hidden tramp_end\n.globl tramp_start\n.globl tramp_end\n"
 ".code16\ntramp_start:\ncli\ncld\nxorl %ebx,%ebx\nmovw %cs,%bx\nmovw %bx,%ds\nshll $4,%ebx\n"
 "lgdtl tr_gdtr-tramp_start\nmovl %cr0,%eax\norl $1,%eax\nmovl %eax,%cr0\nljmpl *(tr_far32-tramp_start)\n"
 ".code32\ntr_pm32:\nmovw $0x10,%ax\nmovw %ax,%ds\nmovw %ax,%es\nmovw %ax,%ss\n"
 "movl (tr_cr4-tramp_start)(%ebx),%eax\nmovl %eax,%cr4\nmovl (tr_cr3-tramp_start)(%ebx),%eax\nmovl %eax,%cr3\n"
 "movl $0xc0000080,%ecx\nmovl (tr_efer-tramp_start)(%ebx),%eax\nxorl %edx,%edx\nwrmsr\n"
 "movl (tr_cr0-tramp_start)(%ebx),%eax\nmovl %eax,%cr0\nljmpl *(tr_far64-tramp_start)(%ebx)\n"
 ".code64\ntr_lm64:\nmovl %ebx,%ebx\nmovq (tr_entry-tramp_start)(%rbx),%rax\nmovq (tr_kcr3-tramp_start)(%rbx),%rsi\n"
 "lgdt (tr_gdtr64-tramp_start)(%rbx)\nlidt (tr_idtr64-tramp_start)(%rbx)\nmovl $1,%edi\nlock xaddl %edi,(tr_count-tramp_start)(%rbx)\n"
 "jmpq *%rax\n"
 ".balign 8\ntr_gdt:\n.quad 0\n.quad 0x00cf9a000000ffff\n.quad 0x00cf92000000ffff\n.quad 0x00af9a000000ffff\n"
 "tr_gdtr:\n.word 31\n.long 0\n.balign 4\ntr_far32:\n.long 0\n.word 8\n.balign 4\ntr_far64:\n.long 0\n.word 0x18\n"
 ".balign 4\ntr_cr4:\n.long 0\ntr_cr3:\n.long 0\ntr_efer:\n.long 0\ntr_cr0:\n.long 0\n"
 ".balign 8\ntr_entry:\n.quad 0\ntr_kcr3:\n.quad 0\ntr_gdtr64:\n.word 0\n.quad 0\n.balign 8\ntr_idtr64:\n.word 0\n.quad 0\n"
 ".balign 4\ntr_count:\n.long 0\ntramp_end:\n"
 ".hidden tr_offsets\n.globl tr_offsets\n.balign 4\ntr_offsets:\n"
 ".long tr_gdt-tramp_start,tr_gdtr-tramp_start,tr_far32-tramp_start,tr_far64-tramp_start,tr_pm32-tramp_start,tr_lm64-tramp_start\n"
 ".long tr_cr4-tramp_start,tr_cr3-tramp_start,tr_efer-tramp_start,tr_cr0-tramp_start,tr_entry-tramp_start,tr_kcr3-tramp_start\n"
 ".long tr_gdtr64-tramp_start,tr_idtr64-tramp_start,tr_count-tramp_start\n"
 ".text\n");
#define ADDR4K 0x000ffffffffff000ull
enum {O_GDT,O_GDTR,O_FAR32,O_FAR64,O_PM32,O_LM64,O_CR4,O_CR3,O_EFER,O_CR0,O_ENTRY,O_KCR3,O_GDTR64,O_IDTR64,O_COUNT};
extern const u8 tramp_start[] __attribute__((visibility("hidden")));
extern const u8 tramp_end[] __attribute__((visibility("hidden")));
extern const u32 tr_offsets[] __attribute__((visibility("hidden")));
/* ---- What a woken core runs ---- */
__attribute__((used)) void ap_main(u32 idx){
 struct Smp *s=SMP;if(s->pad)__asm__ volatile("wrmsr"::"c"(0x199),"a"(s->pad<<8),"d"(0));   /* Turbo Boost, as asked by the first core (turbo_ratio) */
__atomic_add_fetch(&s->ready,1,__ATOMIC_SEQ_CST);u32 seen=s->gen;
 for(;;){
  while(s->gen==seen){if(s->mwait){__asm__ volatile("monitor"::"a"(&s->gen),"c"(0),"d"(0));if(s->gen==seen)__asm__ volatile("mwait"::"a"(0),"c"(0));}else __asm__ volatile("pause");}
  seen=s->gen;
  u32 n=s->jobn;if(idx<n){u64 t0=tsc();s->fn(s->arg,idx,n);((volatile struct IaStatus *)IA_STATUS_VA)->busy[idx]+=tsc()-t0;__atomic_sub_fetch(&s->left,1,__ATOMIC_SEQ_CST);}
 }
}
/* Stack from the core's number (the arena's address is read from ia_arena), vector state on, then the job loop.
 * Cores past the limit stop. */
__attribute__((naked,used)) void ap_entry(void){__asm__(
 "movq %rsi,%cr3\ncmpl $15,%edi\nja 2f\nleal 1(%rdi),%eax\nshlq $16,%rax\nmovq ia_arena(%rip),%rsp\naddq %rax,%rsp\n"
 "xorl %ecx,%ecx\nxgetbv\norl $7,%eax\nxorl %ecx,%ecx\nxsetbv\ncld\ncall ap_main\n"
 "2: cli\nhlt\njmp 2b\n");}
__attribute__((naked,used)) void ap_halt(void){__asm__("1: cli\nhlt\njmp 1b\n");}
/* ---- Starting them ---- */
static u64 rdmsr(u32 r){u32 lo,hi;__asm__ volatile("rdmsr":"=a"(lo),"=d"(hi):"c"(r));return (u64)hi<<32|lo;}
static void wait_us(u64 us){u64 t=tsc()+S->tsc_hz/1000000*us;while(tsc()<t)__asm__ volatile("pause");}
static volatile u32 *apic_regs;
static int ipi(u32 low){
 if(SMP->x2apic){__asm__ volatile("wrmsr"::"c"(0x830),"a"(low),"d"(0));wait_us(50);return 1;}
 volatile u32 *a=apic_regs;a[0x310/4]=0;a[0x300/4]=low;
 for(u32 i=0;i<100000;i++){if(!(a[0x300/4]&(1u<<12)))return 1;__asm__ volatile("pause");}return 0;
}
/* A page below 1 MiB that the firmware calls usable RAM and nucleo2 does not use: not the boot data (0x5000-0xBFFF),
 * nor what the second stage left at 0x70000 (its tables, no longer used, but kept away from). */
static int low_usable(u64 p){
 if(*(volatile u32 *)0x5000!=0x30323845)return 0;u32 n=*(volatile u16 *)0x5004;if(!n||n>128)return 0;
 if(p<0x20000||(p>=0x70000&&p<0x78000))return 0;
 const volatile struct {u64 base,length;u32 type,attrs;} *e=(const void *)0x5010;int in=0;
 for(u32 i=0;i<n;i++){if(!e[i].length)continue;u64 b=e[i].base,t=b+e[i].length;if(t<=p||b>=p+4096)continue;if(e[i].type!=1)return 0;if(b<=p&&t>=p+4096)in=1;}
 return in;
}
static u64 find_low(void){for(u64 p=0x9e000;p>=0x20000;p-=4096)if(low_usable(p))return p;return 0;}
/* Turbo Boost (2026-12-13, measured on the HP with "procesos cpu": the BIOS allows it, but nobody asked for it, so the
 * i5-4570 stayed at x32 = 3.2 GHz; with all 4 cores at work it may go to x34). The highest turbo ratio, asked of every
 * core in IA32_PERF_CTL; the processor gives what its active cores allow. 0 when it cannot be asked: not an Intel of
 * the known desktop line (its registers could fault), no speed steps, or turbo off in the BIOS. */
static u32 turbo_ratio(void){
 u32 r[4];__asm__ volatile("cpuid":"=a"(r[0]),"=b"(r[1]),"=c"(r[2]),"=d"(r[3]):"a"(0),"c"(0));
 if(!(r[1]==0x756e6547&&r[3]==0x49656e69&&r[2]==0x6c65746e))return 0;
 __asm__ volatile("cpuid":"=a"(r[0]),"=b"(r[1]),"=c"(r[2]),"=d"(r[3]):"a"(1),"c"(0));
 u32 fam=(r[0]>>8)&15,model=((r[0]>>4)&15)|(((r[0]>>16)&15)<<4);if(fam!=6||!(r[2]&(1u<<7)))return 0;
 static const u8 known[]={0x3C,0x3F,0x45,0x46,0x47,0x3D,0x4F,0x56,0x4E,0x5E,0x8E,0x9E,0xA5,0xA6};int ok=0;for(u32 i=0;i<sizeof(known);i++)if(model==known[i])ok=1;if(!ok)return 0;
 __asm__ volatile("cpuid":"=a"(r[0]),"=b"(r[1]),"=c"(r[2]),"=d"(r[3]):"a"(6),"c"(0));if(!(r[0]&2))return 0;
 {u64 m=rdmsr(0x1a0);if(!(m&(1ull<<16))||(m&(1ull<<38)))return 0;}
 u32 t=(u32)rdmsr(0x1ad)&255,base=((u32)rdmsr(0xce)>>8)&255;return t>base?t:0;
}
static void smp_start(void){
 struct Smp *s=SMP;
 {u32 t=turbo_ratio();if(t)__asm__ volatile("wrmsr"::"c"(0x199),"a"(t<<8),"d"(0));if(s->magic!=SMP_MAGIC)s->pad=t;}
 if(s->magic==SMP_MAGIC)return;
 u32 tr=s->pad;memset(s,0,sizeof(*s));s->threads=1;s->magic=SMP_MAGIC;s->pad=tr;
 u32 r[4];__asm__ volatile("cpuid":"=a"(r[0]),"=b"(r[1]),"=c"(r[2]),"=d"(r[3]):"a"(1),"c"(0));
 if(!(r[3]&(1u<<9))){text("IA: sin APIC, 1 nucleo\n");return;}
 s->mwait=(r[2]>>3)&1;
 u64 base=rdmsr(0x1b);if(!(base&(1u<<11))){text("IA: APIC apagado, 1 nucleo\n");return;}s->x2apic=(base>>10)&1;
 if(!s->x2apic){if(!K->map_uncached(base&ADDR4K,4096)){text("IA: sin acceso al APIC, 1 nucleo\n");return;}apic_regs=(volatile u32 *)(base&ADDR4K);}
 u64 low=find_low();if(!low){text("IA: sin pagina baja libre, 1 nucleo\n");return;}
 calibrate();
 /* Permanent tables for the cores, in the arena. */
 s->gdt[0]=0;s->gdt[1]=0x00cf9a000000ffffull;s->gdt[2]=0x00cf92000000ffffull;s->gdt[3]=0x00af9a000000ffffull;
 u64 h=(u64)ap_halt;for(u32 i=0;i<32;i++){struct Gate *g=&s->idt[i];g->lo=(u16)h;g->sel=0x18;g->ist=0;g->type=0x8e;g->mid=(u16)(h>>16);g->hi=(u32)(h>>32);g->zero=0;}
 u64 cr3,cr0,cr4;__asm__ volatile("mov %%cr3,%0\nmov %%cr0,%1\nmov %%cr4,%2":"=r"(cr3),"=r"(cr0),"=r"(cr4));
 if(cr3>=0x100000000ull){text("IA: tablas de paginas altas, 1 nucleo\n");return;}
 /* The trampoline, written straight into the low page: everything is mapped one to one. */
 u8 *w=(u8 *)low;u8 keep[4096];memcpy(keep,w,4096);u32 len=(u32)(tramp_end-tramp_start);
 memcpy(w,tramp_start,len);const u32 *o=tr_offsets;
 *(u32 *)(w+o[O_GDTR]+2)=(u32)low+o[O_GDT];*(u32 *)(w+o[O_FAR32])=(u32)low+o[O_PM32];*(u32 *)(w+o[O_FAR64])=(u32)low+o[O_LM64];
 *(u32 *)(w+o[O_CR4])=(u32)cr4;*(u32 *)(w+o[O_CR3])=(u32)cr3;*(u32 *)(w+o[O_EFER])=(u32)rdmsr(0xc0000080)&~(1u<<10);
 *(u32 *)(w+o[O_CR0])=((u32)cr0&~8u)|0x80000001u;*(u64 *)(w+o[O_ENTRY])=(u64)ap_entry;*(u64 *)(w+o[O_KCR3])=cr3;
 *(u16 *)(w+o[O_GDTR64])=31;*(u64 *)(w+o[O_GDTR64]+2)=(u64)s->gdt;*(u16 *)(w+o[O_IDTR64])=32*16-1;*(u64 *)(w+o[O_IDTR64]+2)=(u64)s->idt;
 *(volatile u32 *)(w+o[O_COUNT])=1;__asm__ volatile("wbinvd":::"memory");
 /* INIT, then two STARTUP, to every processor but this one. */
 int ok=ipi(0x000c4500u);wait_us(10000);
 if(ok)ok=ipi(0x000c4600u|(u32)(low>>12));wait_us(300);
 if(ok)ok=ipi(0x000c4600u|(u32)(low>>12));
 u32 got=0;for(u32 i=0;i<200;i++){wait_us(1000);u32 c=*(volatile u32 *)(w+o[O_COUNT])-1;if(c&&c==got&&s->ready==c&&i>20)break;got=c;}
 u32 cores=*(volatile u32 *)(w+o[O_COUNT])-1;
 for(u32 i=0;i<100&&s->ready<cores;i++)wait_us(1000);
 memcpy(w,keep,4096);
 u32 n=s->ready;if(n>SMP_MAX-1)n=SMP_MAX-1;s->threads=1+n;
 if(!ok)text("IA: el APIC no entrego la orden de arranque\n");
 text("IA: ");num(s->threads);text(s->threads==1?" nucleo":" nucleos");if(cores>n){text(" (");num(cores);text(" respondieron)");}put('\n');
}
/* On the laptop, at most half of the processor (user, 2026-12-22: "limitar su uso de cpu como maximo el 50%"): for each stretch the
 * engine works, all its cores rest as long (the woken ones in MWAIT, this one asleep: the others run). Counted here,
 * where all the engine's work goes through; the short serial pieces between two steps count too. */
#define IA_CPU_MAX 50   /* per cent */
static u64 cap_last;static int64_t cap_debt;static u32 cap_on;
static void cap_work(int end){
 u64 now=tsc(),ms=S->tsc_hz/1000,d=now-cap_last;cap_last=now;if(!ms)return;
 if(d>=20*ms&&!end)cap_on=K->find("bateria")!=0;   /* asked again after each wait */
 if(!cap_on)return;
 if(end||d<20*ms)cap_debt+=(int64_t)(d*(100-IA_CPU_MAX)/IA_CPU_MAX);   /* a longer gap was a wait, not work */
 if(!end||cap_debt<(int64_t)(10*ms))return;
 u64 t=(u64)cap_debt/ms;LET_IN(K->dormir(t));
 cap_last=tsc();cap_debt-=(int64_t)(cap_last-now);if(cap_debt<-(int64_t)(20*ms))cap_debt=-(int64_t)(20*ms);
}
/* The engine's parallel step: core 0 is this one, the rest are woken by bumping gen. */
static void pal_parallel(void (*fn)(void *,u32,u32),void *arg){
 struct Smp *s=SMP;u32 n=s->magic==SMP_MAGIC?s->threads:1;{u32 t=S->cur&&S->cur->threads?S->cur->threads:S->m.threads;if(n>t)n=t;}
 cap_work(0);
 if(n<=1){fn(arg,0,1);cap_work(1);return;}
 s->fn=fn;s->arg=arg;s->jobn=n;s->left=n-1;__atomic_add_fetch(&s->gen,1,__ATOMIC_SEQ_CST);
 fn(arg,0,n);while(__atomic_load_n(&s->left,__ATOMIC_SEQ_CST))__asm__ volatile("pause");
 cap_work(1);
}
#endif
