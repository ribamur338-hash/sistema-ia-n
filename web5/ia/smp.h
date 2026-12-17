/* Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
 * Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
 * Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
 * Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE. */
/* The other cores, started by IA.MOD itself; the kernel stays single-core and is not told.
 * Once per boot: a real-mode trampoline goes into a free page below 1 MiB, INIT-SIPI-SIPI goes to
 * every other processor, and each one climbs to long mode with page tables built here, takes the
 * kernel's CR3 and waits in ap_main() with interrupts off, forever, for engine jobs.
 * The cores only ever run engine code and touch the IA arena; they never call the kernel.
 * They wait with MONITOR/MWAIT when the processor has it, so idle cores do not burn. */
#ifndef SYSAI_IA_SMP_H
#define SYSAI_IA_SMP_H
#define SMP_MAGIC 0x31504d5341495341ull /* "ASIASMP1" */
#define SMP_MAX 16u
/* Stacks: core i (1..15) uses [IA_VA+i*64K, IA_VA+(i+1)*64K); the control block sits above them. */
#define SMP ((struct Smp *)IA_SMP_VA)
#define LOW_PT (*(volatile u64 *)0xd028)
#define APIC_SLOT 482u
#define TRAMP_SLOT 483u
#define SLOT_VA(i) (0x40000000ull+(u64)(i)*4096)
#define TMP_TABLES (BIG_KVA+0xfc000ull)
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
 /* Still on the start-up tables: the kernel's CR3 is loaded by ap_entry, in module code that both map. */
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
 struct Smp *s=SMP;__atomic_add_fetch(&s->ready,1,__ATOMIC_SEQ_CST);u32 seen=s->gen;
 for(;;){
  while(s->gen==seen){if(s->mwait){__asm__ volatile("monitor"::"a"(&s->gen),"c"(0),"d"(0));if(s->gen==seen)__asm__ volatile("mwait"::"a"(0),"c"(0));}else __asm__ volatile("pause");}
  seen=s->gen;
  u32 n=s->jobn;if(idx<n){u64 t0=tsc();s->fn(s->arg,idx,n);((volatile struct IaStatus *)IA_STATUS_VA)->busy[idx]+=tsc()-t0;__atomic_sub_fetch(&s->left,1,__ATOMIC_SEQ_CST);}
 }
}
/* Stack from the core's number, vector state on, then the job loop. Cores past the limit stop. */
__attribute__((naked,used)) void ap_entry(void){__asm__(
 "movq %rsi,%cr3\ncmpl $15,%edi\nja 2f\nleal 1(%rdi),%eax\nshlq $16,%rax\nmovabsq $0x8000000000,%rsp\naddq %rax,%rsp\n"
 "xorl %ecx,%ecx\nxgetbv\norl $7,%eax\nxorl %ecx,%ecx\nxsetbv\ncld\ncall ap_main\n"
 "2: cli\nhlt\njmp 2b\n");}
__attribute__((naked,used)) void ap_halt(void){__asm__("1: cli\nhlt\njmp 1b\n");}
_Static_assert(IA_VA==0x8000000000ull,"ap_entry stack base");
/* ---- Starting them ---- */
static u64 rdmsr(u32 r){u32 lo,hi;__asm__ volatile("rdmsr":"=a"(lo),"=d"(hi):"c"(r));return (u64)hi<<32|lo;}
static void wait_us(u64 us){u64 t=tsc()+S->tsc_hz/1000000*us;while(tsc()<t)__asm__ volatile("pause");}
static int ipi(u32 low){
 if(SMP->x2apic){__asm__ volatile("wrmsr"::"c"(0x830),"a"(low),"d"(0));wait_us(50);return 1;}
 volatile u32 *a=(void *)SLOT_VA(APIC_SLOT);a[0x310/4]=0;a[0x300/4]=low;
 for(u32 i=0;i<100000;i++){if(!(a[0x300/4]&(1u<<12)))return 1;__asm__ volatile("pause");}return 0;
}
/* A page below 1 MiB that the firmware calls usable RAM and no kernel page maps. */
static int low_usable(u64 p){
 if(*(volatile u32 *)0x5000!=0x30323845)return 0;u32 n=*(volatile u16 *)0x5004;if(!n||n>128)return 0;
 const volatile struct {u64 base,length;u32 type,attrs;} *e=(const void *)0x5010;int in=0;
 for(u32 i=0;i<n;i++){if(!e[i].length)continue;u64 b=e[i].base,t=b+e[i].length;if(t<=p||b>=p+4096)continue;if(e[i].type!=1)return 0;if(b<=p&&t>=p+4096)in=1;}
 return in;
}
static u64 find_low(void){
 u64 cr3;__asm__ volatile("mov %%cr3,%0":"=r"(cr3));const volatile u64 *pml4=(void *)(cr3&ADDR4K),*pdpt=(void *)(pml4[0]&ADDR4K),*pd=(void *)(pdpt[0]&ADDR4K);
 if(!(pd[0]&1)||(pd[0]&0x80))return 0;const volatile u64 *pt=(void *)(pd[0]&ADDR4K);
 for(u64 p=0x9e000;p>=0x20000;p-=4096){
  if(!low_usable(p))continue;int used=0;for(u32 i=0;i<512;i++)if((pt[i]&1)&&(pt[i]&ADDR4K)==p){used=1;break;}
  if(!used)return p;}
 return 0;
}
static void slot_map(u32 i,u64 e){volatile u64 *pt=(void *)LOW_PT;pt[i]=e;__asm__ volatile("invlpg (%0)"::"r"(SLOT_VA(i)):"memory");}
static void smp_start(void){
 struct Smp *s=SMP;if(s->magic==SMP_MAGIC)return;
 memset(s,0,sizeof(*s));s->threads=1;s->magic=SMP_MAGIC;
 u32 r[4];__asm__ volatile("cpuid":"=a"(r[0]),"=b"(r[1]),"=c"(r[2]),"=d"(r[3]):"a"(1),"c"(0));
 if(!(r[3]&(1u<<9))){text("IA: sin APIC, 1 nucleo\n");return;}
 s->mwait=(r[2]>>3)&1;
 u64 base=rdmsr(0x1b);if(!(base&(1u<<11))){text("IA: APIC apagado, 1 nucleo\n");return;}s->x2apic=(base>>10)&1;
 volatile u64 *pt=(void *)LOW_PT;if((u64)pt<0x1000||(u64)pt>=0x200000||pt[APIC_SLOT]||pt[TRAMP_SLOT]){text("IA: sin hueco para el APIC, 1 nucleo\n");return;}
 u64 low=find_low();if(!low){text("IA: sin pagina baja libre, 1 nucleo\n");return;}
 calibrate();
 /* Permanent tables for the cores, in the arena. */
 s->gdt[0]=0;s->gdt[1]=0x00cf9a000000ffffull;s->gdt[2]=0x00cf92000000ffffull;s->gdt[3]=0x00af9a000000ffffull;
 u64 h=(u64)ap_halt;for(u32 i=0;i<32;i++){struct Gate *g=&s->idt[i];g->lo=(u16)h;g->sel=0x18;g->ist=0;g->type=0x8e;g->mid=(u16)(h>>16);g->hi=(u32)(h>>32);g->zero=0;}
 /* Start-up page tables: the kernel's, with the first 2 MiB identity mapped for the jump. */
 u64 cr3,cr0,cr4;__asm__ volatile("mov %%cr3,%0\nmov %%cr0,%1\nmov %%cr4,%2":"=r"(cr3),"=r"(cr0),"=r"(cr4));
 volatile u64 *t4=(void *)TMP_TABLES,*t3=(void *)(TMP_TABLES+4096),*t2=(void *)(TMP_TABLES+8192);
 const volatile u64 *k4=(void *)(cr3&ADDR4K),*k3=(void *)(k4[0]&ADDR4K);
 for(u32 i=0;i<512;i++){t4[i]=k4[i];t3[i]=k3[i];t2[i]=0;}
 t2[0]=0x83;t3[0]=(TMP_TABLES+8192-BIG_KVA+BIG_PA)|3;t4[0]=(TMP_TABLES+4096-BIG_KVA+BIG_PA)|3;
 /* The trampoline, written through a temporary window onto the low page. */
 slot_map(TRAMP_SLOT,low|3|(1ull<<63));u8 *w=(void *)SLOT_VA(TRAMP_SLOT);u32 len=(u32)(tramp_end-tramp_start);
 memcpy(w,tramp_start,len);const u32 *o=tr_offsets;
 *(u32 *)(w+o[O_GDTR]+2)=(u32)low+o[O_GDT];*(u32 *)(w+o[O_FAR32])=(u32)low+o[O_PM32];*(u32 *)(w+o[O_FAR64])=(u32)low+o[O_LM64];
 *(u32 *)(w+o[O_CR4])=(u32)cr4;*(u32 *)(w+o[O_CR3])=(u32)(TMP_TABLES-BIG_KVA+BIG_PA);*(u32 *)(w+o[O_EFER])=(u32)rdmsr(0xc0000080)&~(1u<<10);
 *(u32 *)(w+o[O_CR0])=((u32)cr0&~8u)|0x80000001u;*(u64 *)(w+o[O_ENTRY])=(u64)ap_entry;*(u64 *)(w+o[O_KCR3])=cr3;
 *(u16 *)(w+o[O_GDTR64])=31;*(u64 *)(w+o[O_GDTR64]+2)=(u64)s->gdt;*(u16 *)(w+o[O_IDTR64])=32*16-1;*(u64 *)(w+o[O_IDTR64]+2)=(u64)s->idt;
 *(volatile u32 *)(w+o[O_COUNT])=1;__asm__ volatile("mfence":::"memory");
 /* INIT, then two STARTUP, to every processor but this one. */
 if(!s->x2apic)slot_map(APIC_SLOT,(base&ADDR4K)|0x1b|(1ull<<63));
 int ok=ipi(0x000c4500u);wait_us(10000);
 if(ok)ok=ipi(0x000c4600u|(u32)(low>>12));wait_us(300);
 if(ok)ok=ipi(0x000c4600u|(u32)(low>>12));
 u32 got=0;for(u32 i=0;i<200;i++){wait_us(1000);u32 c=*(volatile u32 *)(w+o[O_COUNT])-1;if(c&&c==got&&s->ready==c&&i>20)break;got=c;}
 u32 cores=*(volatile u32 *)(w+o[O_COUNT])-1;
 for(u32 i=0;i<100&&s->ready<cores;i++)wait_us(1000);
 if(!s->x2apic)slot_map(APIC_SLOT,0);slot_map(TRAMP_SLOT,0);
 u32 n=s->ready;if(n>SMP_MAX-1)n=SMP_MAX-1;s->threads=1+n;
 if(!ok)text("IA: el APIC no entrego la orden de arranque\n");
 text("IA: ");num(s->threads);text(s->threads==1?" nucleo":" nucleos");if(cores>n){text(" (");num(cores);text(" respondieron)");}put('\n');
}
/* The engine's parallel step: core 0 is this one, the rest are woken by bumping gen. */
static void pal_parallel(void (*fn)(void *,u32,u32),void *arg){
 struct Smp *s=SMP;u32 n=s->magic==SMP_MAGIC?s->threads:1;if(n>S->m.threads)n=S->m.threads;
 if(n<=1){fn(arg,0,1);return;}
 s->fn=fn;s->arg=arg;s->jobn=n;s->left=n-1;__atomic_add_fetch(&s->gen,1,__ATOMIC_SEQ_CST);
 fn(arg,0,n);while(__atomic_load_n(&s->left,__ATOMIC_SEQ_CST))__asm__ volatile("pause");
}
#endif
