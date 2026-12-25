/* Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
 * Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
 * Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
 * Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE. */
/* LINUX.MOD: runs a Linux x86-64 program from the data disk, started with the console word "linux NAME [ARGS]"
 * (2026-11-21, user: Sistema IA Ñ must run outside programs, first step towards a second, complete browser).
 * The program is a static-pie ELF (musl, -mno-red-zone: the kernel's interrupts push on the current stack). It runs
 * in ring 0 like everything here; its "syscall" lands in lx_entry (LSTAR), which answers the Linux calls with
 * the kernel and DISCO.MOD: memory, the console, the data disk's files, the clock. The kernel is not touched. */
#include "../../include/kapi.h"
#include "../../include/cpu.h"
#include "../../include/disco.h"
#include "../../include/raton.h"
#include "../../include/audio.h"
#include "../../include/minimo.h"
#include "../../include/teclas.h"
#include "../../include/red.h"
#include "../../include/procesos.h"

const char mod_ayuda[] = "linux NOMBRE [ARGS]  Ejecuta un programa de Linux del disco de datos";

static const struct Kapi *K;
/* Milliseconds (2026-12-12): the kernel's clock stops while the program computes (it runs with interrupts
 * closed), so they come from the TSC, measured against the kernel's clock when the program starts. */
static u64 tsc0, tick_base, tsc_per_ms;
static u64 rdtsc_(void) { u32 lo, hi; __asm__ volatile("rdtsc" : "=a"(lo), "=d"(hi)); return (u64)hi << 32 | lo; }
static u64 lx_ticks(void) { return tsc_per_ms ? tick_base + (rdtsc_() - tsc0) / tsc_per_ms : K->ticks(); }
static u64 lx_frac(void) { return tsc_per_ms ? (rdtsc_() - tsc0) % tsc_per_ms * 999999 / tsc_per_ms : 0; }   /* ns inside the millisecond */
/* A time of Linux in milliseconds, rounded up as Linux does (2026-12-20: 0.67 ms became 0, and WebKit's compositor
 * asked poll 200000 times a second instead of sleeping). */
static u64 ts_ms(const u64 *t) { return t[0] * 1000 + (t[1] + 999999) / 1000000; }
static void tsc_start(void) {
	tsc_per_ms = 0; __asm__ volatile("sti");
	u64 t = K->ticks(); while (K->ticks() == t) __asm__ volatile("hlt");
	u64 a = rdtsc_(), t1 = K->ticks(); while (K->ticks() - t1 < 20) __asm__ volatile("hlt");
	u64 b = rdtsc_(), t2 = K->ticks();
	if (b > a && t2 > t1) { tsc_per_ms = (b - a) / (t2 - t1); tsc0 = b; tick_base = t2; }
}
static struct Disco *D;
typedef long i64;

static void zero(void *p, u64 n) { u8 *d = p; while (n--) *d++ = 0; }
static void move(void *p, const void *q, u64 n) { u8 *d = p; const u8 *s = q; if (d < s) while (n--) *d++ = *s++; else { d += n; s += n; while (n--) *--d = *--s; } }
static u64 len(const char *s) { u64 n = 0; while (s[n]) n++; return n; }
static int same(const char *a, const char *b) { while (*a && *a == *b) { a++; b++; } return *a == *b; }
/* Quiet runs (2026-12-13, coder's C lab on the HP): "linux >ARCHIVO [!SEGUNDOS] programa ..." keeps everything the
 * program and LINUX.MOD write in qbuf and leaves it in ARCHIVO at the end; no keyboard (stdin is empty, Esc/F12 are
 * the user's), and the program ends after SEGUNDOS (5 if not given). */
static u32 quiet, qn; static char qbuf[65536], qfile[96]; static u64 q_end;
static void q_add(const char *s, u64 n) { for (u64 i = 0; i < n && qn < sizeof qbuf - 40; i++) qbuf[qn++] = s[i]; }
static u64 len0(const char *s) { u64 n = 0; while (s[n]) n++; return n; }
static void text(const char *s) { if (quiet) q_add(s, len0(s)); else K->print(s); }
static void dec(u64 v) { if (!quiet) { K->print_dec(v); return; } char b[24]; u32 n = 0; do { b[n++] = (char)('0' + v % 10); v /= 10; } while (v); while (n) q_add(&b[--n], 1); }
static u64 rdmsr(u32 m) { u32 lo, hi; __asm__ volatile("rdmsr" : "=a"(lo), "=d"(hi) : "c"(m)); return (u64)hi << 32 | lo; }
static void wrmsr(u32 m, u64 v) { __asm__ volatile("wrmsr" :: "c"(m), "a"((u32)v), "d"((u32)(v >> 32))); }
static u64 rnd(void) { u64 v; if (cpu_rdrand()) for (u32 i = 0; i < 100; i++) { u8 ok; __asm__ volatile("rdrand %0; setc %1" : "=r"(v), "=qm"(ok)); if (ok) return v; } return lx_ticks() * 0x9E3779B97F4A7C15ull; }

/* ---- Entry and exit, and the syscall door ----
 * Each thread of the program has its own kernel stack (lx_ktop is the running thread's). A call keeps on it the
 * whole user state (LX_FRAME bytes): a new thread starts as a copy of its parent's frame (lx_child, rax 0), and
 * threads change places inside a call with lx_swap (2026-12-04, threads for Java). */
#define LX_FRAME 640
u64 lx_ursp, lx_ktop, lx_ksave, lx_tmp, lx_jmp, lx_old[256], lx_xsa;
/* Two IDTs for this CPU (2026-12-12): lx_kidtr while LINUX.MOD or the kernel run (the kernel's, with the faults
 * sent here), lx_uidtr while the program runs its own code: every interrupt and fault then comes on a stack of
 * its own (IST 1 of LINUX.MOD's TSS), so the program's red zone is never written, and the program can be
 * interrupted (the clock gives the other threads their turn while one computes). */
struct __attribute__((packed)) Idtr { u16 lim; u64 base; } lx_kidtr, lx_uidtr;
u8 lx_user;   /* 1 while the program runs its own code (2026-12-12: faults there become its signals) */
i64 lx_sys(i64 nr, i64 a1, i64 a2, i64 a3, i64 a4, i64 a5, i64 a6);
i64 lx_enter(u64 entry, u64 sp);
void lx_leave(i64 code) __attribute__((noreturn));
void lx_entry(void);
void lx_child(void);
void lx_swap(u64 *save, u64 sp);
__asm__(
	".text\n"
	".globl lx_entry\n.hidden lx_entry\nlx_entry:\n"
	"	movq %rsp, lx_ursp(%rip)\n"
	"	movq lx_ktop(%rip), %rsp\n"
	"	movb $0, lx_user(%rip)\n"
	"	pushq lx_ursp(%rip)\n	pushq %rcx\n	pushq %r11\n"
	"	pushq %rdi\n	pushq %rsi\n	pushq %rdx\n	pushq %r10\n	pushq %r8\n	pushq %r9\n"
	"	pushq %rbx\n	pushq %rbp\n	pushq %r12\n	pushq %r13\n	pushq %r14\n	pushq %r15\n"
	"	subq $520, %rsp\n	fxsave64 (%rsp)\n	lidt lx_kidtr(%rip)\n	sti\n"
	"	subq $8, %rsp\n	pushq %r9\n"
	"	movq %r8, %r9\n	movq %r10, %r8\n	movq %rdx, %rcx\n	movq %rsi, %rdx\n	movq %rdi, %rsi\n	movq %rax, %rdi\n"
	"	call lx_sys\n"
	"	addq $16, %rsp\n"
	"lx_back:\n"
	"	cli\n	fxrstor64 (%rsp)\n	addq $520, %rsp\n"
	"	popq %r15\n	popq %r14\n	popq %r13\n	popq %r12\n	popq %rbp\n	popq %rbx\n"
	"	popq %r9\n	popq %r8\n	popq %r10\n	popq %rdx\n	popq %rsi\n	popq %rdi\n"
	"	popq %r11\n	popq %rcx\n	lidt lx_uidtr(%rip)\n	movb $1, lx_user(%rip)\n	popq %rsp\n"
	"	pushq %r11\n	popfq\n"
	"	jmpq *%rcx\n"
	".globl lx_child\n.hidden lx_child\nlx_child:\n"
	"	xorl %eax, %eax\n	jmp lx_back\n"
	".globl lx_swap\n.hidden lx_swap\nlx_swap:\n"
	"	pushq %rbx\n	pushq %rbp\n	pushq %r12\n	pushq %r13\n	pushq %r14\n	pushq %r15\n"
	"	movq %rsp, (%rdi)\n	movq %rsi, %rsp\n"
	"	popq %r15\n	popq %r14\n	popq %r13\n	popq %r12\n	popq %rbp\n	popq %rbx\n	ret\n"
	".globl lx_enter\n.hidden lx_enter\nlx_enter:\n"
	"	pushq %rbx\n	pushq %rbp\n	pushq %r12\n	pushq %r13\n	pushq %r14\n	pushq %r15\n"
	"	movq %rsp, lx_ksave(%rip)\n"
	"	subq $8, %rsp\n	movl $0x1f80, (%rsp)\n	ldmxcsr (%rsp)\n	fninit\n"
	"	cli\n	movq %rsi, %rsp\n	xorl %ebp, %ebp\n	xorl %edx, %edx\n	xorl %eax, %eax\n"
	"	lidt lx_uidtr(%rip)\n	movb $1, lx_user(%rip)\n	pushq $0x202\n	popfq\n"
	"	jmpq *%rdi\n"
	".globl lx_leave\n.hidden lx_leave\nlx_leave:\n"
	"	cli\n	movb $0, lx_user(%rip)\n"
	"	movq lx_ksave(%rip), %rsp\n	movq %rdi, %rax\n"
	"	popq %r15\n	popq %r14\n	popq %r13\n	popq %r12\n	popq %rbp\n	popq %rbx\n	ret\n");

/* ---- Faults of the program (2026-12-12, Java without -Xint: its compiled code relies on them) ----
 * While the program runs, this CPU has an IDT of LINUX.MOD's: #DE, #BP, #UD, #GP, #PF, #MF, #AC and #XM in the
 * program's own code go onto its thread's kernel stack as a whole context (struct Ctx) and become its signals
 * (lx_fault); anywhere else they go to the kernel's own handler, except a #PF that LINUX.MOD can explain
 * (lx_kfault: page 0 touched by kernel code, or a bad pointer the program passed to a call). */
struct Ctx { u8 fx[512]; u64 r15, r14, r13, r12, rbp, rbx, r11, r10, r9, r8, rdi, rsi, rdx, rcx, rax, vec, err, rip, cs, rflags, rsp, ss; };
void lx_fault(struct Ctx *c) __attribute__((noreturn));
u64 lx_kfault(u64 *f);
void lx_resume(struct Ctx *c) __attribute__((noreturn));
void lx_irq(struct Ctx *c) __attribute__((noreturn));
void lx_callvec(u64 vec);
extern u8 lx_istubs[];
void lx_t0(void); void lx_t3(void); void lx_t6(void); void lx_t13(void); void lx_t14(void); void lx_t16(void); void lx_t17(void); void lx_t19(void);
#define LX_PUSH "	pushq %rax\n	pushq %rcx\n	pushq %rdx\n	pushq %rsi\n	pushq %rdi\n	pushq %r8\n	pushq %r9\n	pushq %r10\n	pushq %r11\n	pushq %rbx\n	pushq %rbp\n	pushq %r12\n	pushq %r13\n	pushq %r14\n	pushq %r15\n"
#define LX_POP "	popq %r15\n	popq %r14\n	popq %r13\n	popq %r12\n	popq %rbp\n	popq %rbx\n	popq %r11\n	popq %r10\n	popq %r9\n	popq %r8\n	popq %rdi\n	popq %rsi\n	popq %rdx\n	popq %rcx\n	popq %rax\n"
__asm__(
	".text\n"
	".globl lx_t0\n.hidden lx_t0\nlx_t0:\n	pushq $0\n	pushq $0\n	jmp lx_trap\n"
	".globl lx_t3\n.hidden lx_t3\nlx_t3:\n	pushq $0\n	pushq $3\n	jmp lx_trap\n"
	".globl lx_t6\n.hidden lx_t6\nlx_t6:\n	pushq $0\n	pushq $6\n	jmp lx_trap\n"
	".globl lx_t13\n.hidden lx_t13\nlx_t13:\n	pushq $13\n	jmp lx_trap\n"
	".globl lx_t14\n.hidden lx_t14\nlx_t14:\n	pushq $14\n	jmp lx_trap\n"
	".globl lx_t16\n.hidden lx_t16\nlx_t16:\n	pushq $0\n	pushq $16\n	jmp lx_trap\n"
	".globl lx_t17\n.hidden lx_t17\nlx_t17:\n	pushq $17\n	jmp lx_trap\n"
	".globl lx_t19\n.hidden lx_t19\nlx_t19:\n	pushq $0\n	pushq $19\n	jmp lx_trap\n"
	"lx_trap:\n"
	"	cmpb $0, lx_user(%rip)\n	je lx_ktrap\n"
	/* From the program: its thread's kernel stack is free; the CPU's frame (vector, error, rip, cs, rflags, rsp, ss) moves there. */
	"	movq %rax, lx_tmp(%rip)\n	movq %rsp, %rax\n	movq lx_ktop(%rip), %rsp\n"
	"	pushq 48(%rax)\n	pushq 40(%rax)\n	pushq 32(%rax)\n	pushq 24(%rax)\n	pushq 16(%rax)\n	pushq 8(%rax)\n	pushq (%rax)\n"
	"	movq lx_tmp(%rip), %rax\n	movb $0, lx_user(%rip)\n"
	LX_PUSH
	"	subq $512, %rsp\n	fxsave64 (%rsp)\n	lidt lx_kidtr(%rip)\n	movq %rsp, %rdi\n	cld\n	call lx_fault\n	ud2\n"
	/* An interrupt in the program's code: its whole state (and the vector registers' full state, XSAVE, at the
	 * bottom of the thread's kernel stack), then lx_irq. */
	".balign 16\n.globl lx_istubs\n.hidden lx_istubs\nlx_istubs:\n"
	".set lxv, 32\n.rept 224\n	pushq $0\n	pushq $lxv\n	jmp lx_irqent\n	.balign 16\n.set lxv, lxv+1\n.endr\n"
	"lx_irqent:\n"
	"	movq %rax, lx_tmp(%rip)\n	movq %rsp, %rax\n	movq lx_ktop(%rip), %rsp\n"
	"	pushq 48(%rax)\n	pushq 40(%rax)\n	pushq 32(%rax)\n	pushq 24(%rax)\n	pushq 16(%rax)\n	pushq 8(%rax)\n	pushq (%rax)\n"
	"	movq lx_tmp(%rip), %rax\n	movb $0, lx_user(%rip)\n"
	LX_PUSH
	"	subq $512, %rsp\n	fxsave64 (%rsp)\n	lidt lx_kidtr(%rip)\n"
	"	movq lx_xsa(%rip), %rcx\n	testq %rcx, %rcx\n	jz 1f\n	movl $-1, %eax\n	movl $-1, %edx\n	xsave64 (%rcx)\n"
	"1:	movq %rsp, %rdi\n	cld\n	call lx_irq\n	ud2\n"
	/* The kernel's own handler of a vector, as if the interrupt came now, here (interrupts closed). */
	".globl lx_callvec\n.hidden lx_callvec\nlx_callvec:\n"
	"	leaq lx_old(%rip), %rax\n	movq (%rax,%rdi,8), %rax\n	movq %rsp, %rcx\n	andq $-16, %rsp\n"
	"	movq %ss, %rdx\n	pushq %rdx\n	pushq %rcx\n	pushfq\n	movq %cs, %rdx\n	pushq %rdx\n	leaq 2f(%rip), %rdx\n	pushq %rdx\n	jmp *%rax\n"
	"2:	ret\n"
	"lx_ktrap:\n"
	LX_PUSH
	"	movq %rsp, %rdi\n	cld\n	call lx_kfault\n	movq %rax, lx_tmp(%rip)\n"
	LX_POP
	"	cmpq $0, lx_tmp(%rip)\n	je 1f\n	addq $16, %rsp\n	iretq\n"
	/* The kernel's handler, with the stack as the CPU left it (its error code only where the CPU gives one). */
	"1:	pushq %rax\n	pushq %rcx\n	movq 16(%rsp), %rcx\n	leaq lx_old(%rip), %rax\n	movq (%rax,%rcx,8), %rax\n	movq %rax, lx_jmp(%rip)\n	popq %rcx\n	popq %rax\n"
	"	cmpq $13, (%rsp)\n	je 2f\n	cmpq $14, (%rsp)\n	je 2f\n	cmpq $17, (%rsp)\n	je 2f\n	addq $8, %rsp\n"
	"2:	addq $8, %rsp\n	jmp *lx_jmp(%rip)\n"
	/* A whole context back: the program's own code again, interrupts closed as it always runs. */
	".globl lx_resume\n.hidden lx_resume\nlx_resume:\n"
	"	cli\n	movq %rdi, %rsp\n	fxrstor64 (%rsp)\n	addq $512, %rsp\n"
	LX_POP
	"	addq $16, %rsp\n	lidt lx_uidtr(%rip)\n	movb $1, lx_user(%rip)\n	iretq\n");

/* ---- Memory the program gets: every piece is noted, and all of it goes back at the end ---- */
#define MAX_REG 32768   /* 2026-12-15: musl's malloc in WebKit keeps thousands of small maps */
static struct { u64 at, pages; u32 own; } reg[MAX_REG];   /* own: the process (its pid) whose it is; 0 = shared */
static u32 nreg, cur_pid;
static void set_proc(u32 p);
static u32 xsave_on;
/* ---- Page protection (2026-12-12): mprotect and PROT_NONE for real, and page 0 absent (Java's null checks) ----
 * This CPU runs the program on tables of LINUX.MOD's (made once, published as "linux.tablas"): its own PML4 and
 * PDPT, and its own directory for the first GiB, where page 0 is; every other GiB is the kernel's own directory,
 * so what the kernel changes there (map_uncached) holds here too. A 2 MiB page with a protected 4 KiB page is
 * split into a table of LINUX.MOD's; only the program's memory is ever protected, and all of it goes back to
 * 2 MiB pages, as the kernel made them, when the program ends. */
#define MAX_SPLIT 2048
static u64 *pml4_me, *pdpt_me, *pd0_me, cr3_old, cr0_old;
static struct { u64 *pde, orig; } spl[MAX_SPLIT];
static u32 nspl, p0_open;
#define PADDR 0x000FFFFFFFFFF000ull
#define VBASE (1ull << 39)
#define VTOP (2ull << 39)
#define MAX_VR 4096
static struct { u64 at, len; u32 own; u8 mode; } vr[MAX_VR];
static u32 nvr; static u64 vnext, *vpdpt; static u64 vm_pages;
static void e9(const char *s);
static void invlpg(u64 a) { __asm__ volatile("invlpg (%0)" :: "r"(a) : "memory"); }
static void tlb_all(void) { u64 c; __asm__ volatile("mov %%cr3, %0; mov %0, %%cr3" : "=r"(c) :: "memory"); }
static u64 *pde_of(u64 a) {
	if (!pdpt_me || a >> 39) return 0;
	u64 e = pdpt_me[(a >> 30) & 511]; if (!(e & 1) || (e & 0x80)) return 0;
	return &((u64 *)(e & PADDR))[(a >> 21) & 511];
}
/* The 4 KiB entry of a; a 2 MiB page is split first when make is set (0 when it is not split). */
static u64 *pte_of(u64 a, int make) {
	u64 *d = pde_of(a); if (!d || !(*d & 1)) return 0;
	if (*d & 0x80) {
		if (!make || nspl == MAX_SPLIT) return 0;
		u64 *t = K->alloc(1); if (!t) return 0;
		u64 base = *d & 0x000FFFFFFFE00000ull, fl = (*d & 0x11F) | ((*d & 0x1000) ? 0x80 : 0);   /* P RW US PWT PCD G, and PAT */
		for (u32 i = 0; i < 512; i++) t[i] = (base + i * 4096ull) | fl;
		spl[nspl].pde = d; spl[nspl].orig = *d; nspl++;
		*d = (u64)t | (*d & 0x1F) | 3;
		tlb_all();
	}
	return &((u64 *)(*d & PADDR))[(a >> 12) & 511];
}
/* mode 0: no access (absent), 1: read only, 2: read and write. */
static void prot_set(u64 a, u64 pages, int mode) {
	for (u64 i = 0; i < pages; i++) {
		u64 x = a + i * 4096, *p;
		if (mode == 2) { u64 *d = pde_of(x); if (!d || (*d & 0x80)) { i += 511 - ((x >> 12) & 511); continue; } }
		p = pte_of(x, mode != 2); if (!p) continue;
		u64 v = (*p & ~3ull) | (mode == 0 ? 0 : mode == 1 ? 1 : 3);
		if (v != *p) { *p = v; invlpg(x); }
	}
}
static void prot_reset(u64 a, u64 pages) { if (nspl) prot_set(a, pages, 2); }
/* Page 0 absent again (kernel code that read it while the program waited in a call had it back for a moment). */
static void p0_close(void) { if (p0_open) { p0_open = 0; prot_set(0, 1, 0); } }
static void vm_end(void);
__attribute__((minsize)) static int pt_start(void) {
	u64 *tb = (u64 *)K->find("linux.tablas");
	if (!tb) { tb = K->alloc(3); if (!tb) return 0; K->publish("linux.tablas", (u64)tb); }
	pml4_me = tb; pdpt_me = tb + 512; pd0_me = tb + 1024;
	__asm__ volatile("mov %%cr3, %0; mov %%cr0, %1" : "=r"(cr3_old), "=r"(cr0_old));
	u64 *k4 = (u64 *)(cr3_old & PADDR), *k3 = (u64 *)(k4[0] & PADDR), *k2 = (u64 *)(k3[0] & PADDR);
	if (!(k4[0] & 1) || (k3[0] & 0x81) != 1) { pdpt_me = 0; return 0; }
	move(pml4_me, k4, 4096); move(pdpt_me, k3, 4096); move(pd0_me, k2, 4096);
	pml4_me[0] = (u64)pdpt_me | (k4[0] & 0xFFF); pdpt_me[0] = (u64)pd0_me | (k3[0] & 0xFFF);
	nspl = 0; p0_open = 0;
	nvr = 0; vnext = VBASE; vm_pages = 0; vpdpt = 0;
	if (!(k4[1] & 1)) { vpdpt = K->alloc(1); if (vpdpt) { zero(vpdpt, 4096); pml4_me[1] = (u64)vpdpt | 7; } }
	else e9("[linux: sin memoria virtual: la entrada 1 del PML4 ya es del nucleo]\n");
	__asm__ volatile("mov %0, %%cr3; mov %1, %%cr0" :: "r"((u64)pml4_me | (cr3_old & 0xFFF)), "r"(cr0_old | 0x10000) : "memory");   /* WP: read-only holds in ring 0 too */
	prot_set(0, 1, 0);
	return 1;
}
static void pt_end(void) {
	if (!pdpt_me) return;
	while (nspl) { nspl--; u64 t = *spl[nspl].pde & PADDR; *spl[nspl].pde = spl[nspl].orig; K->free((void *)t, 1); }
	__asm__ volatile("mov %0, %%cr3; mov %1, %%cr0" :: "r"(cr3_old), "r"(cr0_old) : "memory");
	vm_end();
	pdpt_me = 0;
}
static u64 mem_take(u64 pages, u32 own) {
	if (!pages || nreg == MAX_REG) return 0;
	u8 *p = K->alloc(pages); if (!p) return 0;
	reg[nreg].at = (u64)p; reg[nreg].pages = pages; reg[nreg].own = own; nreg++; return (u64)p;
}
static u64 mem_get(u64 pages) { return mem_take(pages, cur_pid); }   /* the running process's */
static u64 mem_get0(u64 pages) { return mem_take(pages, 0); }        /* shared: open files, pipes, kernel stacks */
/* All the memory of one process back (it ended, or it became another program). */
static void vm_proc_back(u32 own);
static void mem_proc_back(u32 own) { vm_proc_back(own); for (u32 i = 0; i < nreg;) { if (reg[i].own == own) { prot_reset(reg[i].at, reg[i].pages); K->free((void *)reg[i].at, reg[i].pages); reg[i] = reg[--nreg]; } else i++; } }
static int reg_of(u64 a) { for (u32 i = 0; i < nreg; i++) if (a >= reg[i].at && a < reg[i].at + reg[i].pages * 4096) return (int)i; return -1; }
/* Gives back [a, a + pages) of one noted piece: whole, its head, its tail or its middle. */
static int mem_put(u64 a, u64 pages) {
	int i = reg_of(a); if (i < 0) return -1;
	u64 s = reg[i].at, e = s + reg[i].pages * 4096, b = a + pages * 4096; if (b > e) b = e;
	prot_reset(a, (b - a) / 4096);
	K->free((void *)a, (b - a) / 4096);
	if (a == s && b == e) { reg[i] = reg[--nreg]; return 0; }
	if (a == s) { reg[i].at = b; reg[i].pages = (e - b) / 4096; return 0; }
	reg[i].pages = (a - s) / 4096;
	if (b < e && nreg < MAX_REG) { reg[nreg].at = b; reg[nreg].pages = (e - b) / 4096; reg[nreg].own = reg[i].own; nreg++; }
	return 0;
}

/* ---- Virtual memory (2026-12-15, for WebKit): big reservations that cost only the pages touched ----
 * JavaScriptCore reserves 4 GiB at once and uses little of it; the identity memory above has no room for that.
 * Such mmaps get addresses in [VBASE, VTOP) (PML4 slot 1, LINUX.MOD's own); a page gets memory the first time it
 * is touched (vm_fault, from the program or from a call of LINUX.MOD that touches it). Each piece keeps its own
 * access (0 none, 1 read, 2 read and write); a page kept while it has no access is marked with bit 9. */
static int vm_is(u64 a) { return vpdpt && a >= VBASE && a < VTOP; }
static int vm_find(u64 a) { for (u32 i = 0; i < nvr; i++) if (a >= vr[i].at && a < vr[i].at + vr[i].len) return (int)i; return -1; }
static u64 *vm_table(u64 *t, u32 i, int make) {
	if (!(t[i] & 1)) { if (!make) return 0; u64 *n = K->alloc(1); if (!n) return 0; zero(n, 4096); t[i] = (u64)n | 7; }
	return (u64 *)(t[i] & PADDR);
}
static u64 *vm_pte(u64 a, int make) {
	u64 *d = vm_table(vpdpt, (a >> 30) & 511, make); if (!d) return 0;
	u64 *t = vm_table(d, (a >> 21) & 511, make); if (!t) return 0;
	return &t[(a >> 12) & 511];
}
/* Lent pages (2026-12-20): bit 10 marks a page of the cache of files that a program sees without a copy. It is read
 * only whatever its piece allows; the first write gets a copy of its own (vm_fault), and it is never freed here. */
#define LENT 0x400ull
static u64 vm_bits(u32 mode) { return mode == 2 ? 7 : mode == 1 ? 5 : 0x200; }
/* Frees the pages kept in [a, b) (the addresses stay reserved, empty again). */
static void vm_drop(u64 a, u64 b) {
	if (!vpdpt) return;   /* 2026-12-16: after vm_end (closing WebKit: memfd let go after the tables were gone, exception 13) */
	for (u64 x = a; x < b; x += 4096) {
		if (!(x & 0x1FFFFF) && b - x >= 0x200000) { u64 *d = vm_table(vpdpt, (x >> 30) & 511, 0); if (!d || !(d[(x >> 21) & 511] & 1)) { x += 0x200000 - 4096; continue; } }
		u64 *p = vm_pte(x, 0); if (!p || !(*p & 0x201)) continue;
		if (!(*p & LENT)) { K->free((void *)(*p & PADDR), 1); vm_pages--; } *p = 0; invlpg(x);
	}
}
/* Splits the pieces so that a and b are borders. */
static void vm_cut(u64 a) {
	int i = vm_find(a); if (i < 0 || vr[i].at == a || nvr == MAX_VR) return;
	vr[nvr] = vr[i]; vr[nvr].at = a; vr[nvr].len = vr[i].at + vr[i].len - a; vr[i].len = a - vr[i].at; nvr++;
}
/* Whether [a, b) is free of every piece. */
static int vm_free_at(u64 a, u64 b) { for (u32 i = 0; i < nvr; i++) if (vr[i].at < b && a < vr[i].at + vr[i].len) return 0; return 1; }
static u64 vm_new(u64 len, u32 mode) {
	len = (len + 4095) & ~4095ull;
	if (!vpdpt || nvr == MAX_VR || len > VTOP - VBASE) return 0;
	/* The lowest free room (pieces given back are used again: growing buffers moved by mremap ran out of room). */
	u64 a = VBASE;
	for (;;) {
		if (a + len > VTOP) return 0;
		u64 hit = 0; for (u32 i = 0; i < nvr; i++) if (vr[i].at < a + len && a < vr[i].at + vr[i].len && vr[i].at + vr[i].len > hit) hit = vr[i].at + vr[i].len;
		if (!hit) break;
		a = (hit + 0x1FFFFF) & ~0x1FFFFFull;
	}
	if (a + len > vnext) vnext = a + len; vr[nvr].at = a; vr[nvr].len = len; vr[nvr].own = cur_pid; vr[nvr].mode = (u8)mode; nvr++;
	return a;
}
static void vm_free(u64 a, u64 len) {
	u64 b = a + ((len + 4095) & ~4095ull); vm_cut(a); vm_cut(b); vm_drop(a, b);
	for (u32 i = 0; i < nvr;) if (vr[i].at >= a && vr[i].at + vr[i].len <= b) vr[i] = vr[--nvr]; else i++;
}
static int vm_covered(u64 a, u64 b) { while (a < b) { int i = vm_find(a); if (i < 0) return 0; a = vr[i].at + vr[i].len; } return 1; }
static void vm_mode(u64 a, u64 len, u32 mode) {
	if (!vpdpt) return;
	u64 b = a + ((len + 4095) & ~4095ull); vm_cut(a); vm_cut(b);
	for (u32 i = 0; i < nvr; i++) if (vr[i].at >= a && vr[i].at + vr[i].len <= b) vr[i].mode = (u8)mode;
	for (u64 x = a; x < b; x += 4096) {
		if (!(x & 0x1FFFFF) && b - x >= 0x200000) { u64 *d = vm_table(vpdpt, (x >> 30) & 511, 0); if (!d || !(d[(x >> 21) & 511] & 1)) { x += 0x200000 - 4096; continue; } }
		u64 *p = vm_pte(x, 0); if (!p || !(*p & 0x201)) continue;
		*p = (*p & PADDR) | (*p & LENT ? LENT | (vm_bits(mode) & ~2ull) : vm_bits(mode)); invlpg(x);
	}
}
/* A touched page: memory for it, or its access back. 0: the access is not allowed (a real fault). */
static int vm_fault(u64 a, int write) {
	if (!vm_is(a)) return 0;
	int i = vm_find(a); if (i < 0 || vr[i].mode == 0 || (write && vr[i].mode == 1)) return 0;
	u64 *p = vm_pte(a & ~4095ull, 1); if (!p) return 0;
	if ((*p & LENT) && (write || (*p & 1))) {
		if (vr[i].mode != 2) return 0;
		u8 *m = K->alloc(1); if (!m) { e9("[linux: sin memoria para una pagina]\n"); return 0; }
		u64 d = (u64)m, o = *p & PADDR, c = 512; __asm__ volatile("rep movsq" : "+D"(d), "+S"(o), "+c"(c) :: "memory");
		*p = (u64)m | 7; vm_pages++; invlpg(a & ~4095ull); return 1;
	}
	if (*p & 1) { if ((*p & 2) || vr[i].mode != 2) return 0; *p |= 2; invlpg(a); return 1; }
	if (!(*p & 0x200)) { u8 *m = K->alloc(1); if (!m) { e9("[linux: sin memoria para una pagina]\n"); return 0; } *p = (u64)m; vm_pages++; }
	*p = (*p & PADDR) | (*p & LENT ? LENT | (vm_bits(vr[i].mode) & ~2ull) : vm_bits(vr[i].mode)); invlpg(a & ~4095ull); return 1;
}
static int vm_lend(u64 at, u64 src, u64 bytes, u32 mode) {
	for (u64 x = 0; x < bytes; x += 4096) { u64 *p = vm_pte(at + x, 1); if (!p) return 0; *p = (src + x) | LENT | (vm_bits(mode) & ~2ull); }
	return 1;
}
static void vm_proc_back(u32 own) { for (u32 i = 0; i < nvr;) if (vr[i].own == own) { vm_drop(vr[i].at, vr[i].at + vr[i].len); vr[i] = vr[--nvr]; } else i++; }
static void shm_reset(void);
static void vm_end(void) {
	shm_reset();   /* its pieces go with the tables: none may be freed again later, nor found by the next program */
	if (!vpdpt) return;
	for (u32 i = 0; i < 512; i++) if (vpdpt[i] & 1) {
		u64 *d = (u64 *)(vpdpt[i] & PADDR);
		for (u32 j = 0; j < 512; j++) if (d[j] & 1) { u64 *t = (u64 *)(d[j] & PADDR); for (u32 k = 0; k < 512; k++) if ((t[k] & 0x201) && !(t[k] & LENT)) K->free((void *)(t[k] & PADDR), 1); K->free(t, 1); }
		K->free(d, 1);
	}
	K->free(vpdpt, 1); vpdpt = 0; nvr = 0; vm_pages = 0;
}
static volatile struct Teclas *SCAN; static u32 scan_tail; static volatile struct Raton *MOUSE; static u32 used_fb;
static u32 used_fb_now(void) { return used_fb; }
static u32 esc_tail, hidden;   /* hidden: the program is minimised */
static void mem_all_back(void) { while (nreg) { nreg--; K->free((void *)reg[nreg].at, reg[nreg].pages); } }

/* ---- Files: the data disk's, read whole at open; written whole at close ---- */
#define MAX_FD 256
#define F_CON 1
#define F_FILE 2
#define F_DIR 3
#define F_FB 4      /* /dev/fb0: the screen */
#define F_KEYS 5    /* /dev/systemai-teclado: raw set-1 bytes */
#define F_MOUSE 6   /* /dev/systemai-raton: x, y, buttons, packets */
#define F_NULL 7
#define F_DSP 40    /* /dev/dsp: the sound, by AUDIO.MOD (2026-12-23) */
static struct Audio *dsp(void);
#define F_RND 8
#define F_TCP 9     /* a TCP socket over RED.MOD */
#define F_UDP 10    /* a UDP socket: only DNS (port 53), answered here with RED's resolver */
#define F_PIPE 11   /* one end of a pipe, or of a socketpair (both ways) (2026-12-12) */
#define F_EVENT 12  /* eventfd: a counter */
#define F_EPOLL 13  /* epoll: its watched numbers in data */
struct F { u32 kind, write, dirty; u8 *data; u64 size, cap, pos; char name[256]; u32 dpos, ram;
	int sock; u32 nb, closed, ip, port; u8 peer[16]; u32 dlen[4], dn; volatile u32 busy, cerr; u32 refs, rp, wp, lport, lis, shm, unx; };   /* lport: bound port; lis: listening (2026-12-12) */   /* sockets: RED's number, no-wait, peer */
/* ---- Processes (2026-12-12, user: "hazlo todo"; Java starts programs: vfork, execve, wait) ----
 * Memory is one for all (no paging), so a new process is only vfork's: it runs on its parent's memory until execve
 * loads it a program of its own (fork without CLONE_VM cannot be). A descriptor is a process's number for an open
 * file (ofd): shared after dup, vfork and fork, as in Linux, and closed when its last number goes. */
#define MAX_OFD 1024
#define MAX_P 64   /* 2026-12-15: WebKit spawns more web processes */
static struct F ofd[MAX_OFD], nofile;
struct SA { u64 h, fl, rest, mask; };   /* rt_sigaction's: handler (0 default, 1 ignore), flags, restorer, mask */
static struct P { u32 used, pid, ppid, zombie, status, nth, chld, vf; u16 fdt[MAX_FD]; u8 cx[MAX_FD]; char exe[100]; u64 slo, sst; struct SA sa[65]; } pr[MAX_P];
static u32 cp;
static void set_proc(u32 p) { cp = p; cur_pid = pr[p].pid; }
static struct F *fdp(i64 i) { if (i >= 0 && i < MAX_FD && pr[cp].fdt[i]) return &ofd[pr[cp].fdt[i]]; zero(&nofile, sizeof nofile); return &nofile; }
#define FD(i) (*fdp(i))
#define prog_path pr[cp].exe
#define stack_lo pr[cp].slo
#define stack_start pr[cp].sst
#define PIPE_CAP 65536
/* rec (2026-12-15, AF_UNIX for WebKit): messages of a SOCK_SEQPACKET end (len) and descriptors passed with
 * SCM_RIGHTS (the open files, held until received), after the ring; at: the byte they came with. */
static u32 traza, traza_todo;
#define MAX_PIPE 128
#define PIPE_REC 256
struct Rec { u64 at; u32 len; u16 nfd; u16 o[7]; };
static struct Pipe { u8 *buf; u32 r, n, rd, wr; struct Rec *rec; u32 rh, rn; u64 wt, rt; } pp[MAX_PIPE];
/* A Linux path to a disk name: no leading or trailing '/', no '.' parts, '..' goes up, '//' is one (2026-11-21:
 * NetSurf asked for "/Navegador/"). Two buffers in turn, so two paths can be held at once. */
static u32 nofol;   /* the next path: not through a link at its very end (lstat, unlink, readlink...) */
static void links_follow(char *o, int all);
static void path_norm(char *o, const char *p) {
	u32 n = 0;
	while (*p) {
		while (*p == '/') p++;
		const char *s = p; while (*p && *p != '/') p++; u32 l = (u32)(p - s);
		if (!l || (l == 1 && s[0] == '.')) continue;
		if (l == 2 && s[0] == '.' && s[1] == '.') { while (n && o[n - 1] != '/') n--; if (n) n--; continue; }
		if (n + l + 2 >= 256) break;
		if (n) o[n++] = '/';
		move(o + n, s, l); n += l;
	}
	o[n] = 0;
}
static const char *path(const char *p) {
	static char buf[2][256]; static u32 turn; char *o = buf[turn ^= 1]; u32 all = !nofol; nofol = 0;
	path_norm(o, p); links_follow(o, (int)all); return o;
}
static int find(const char *n) { return (int)D->buscar(n);   /* DISCO_NADA is -1 */ }
/* A folder is any prefix "NAME/" of a file's name (the disk keeps names with their folders). */
static int is_dir(const char *n) {
	u64 k = len(n); if (!k) return 1;
	for (u32 i = 0; i < D->total; i++) { if (!D->dir[i].used) continue; const char *s = D->dir[i].name; u64 j = 0; while (j < k && s[j] == n[j]) j++; if (j == k && s[k] == '/') return 1; }
	return 0;
}
static int grow(struct F *f, u64 need) {
	if (need <= f->cap) return 1;
	if (f->shm) return 0;
	if (need < f->size) need = f->size;   /* lent by the cache (cap 0): all of it comes along */
	u64 cap = f->cap ? f->cap : 65536; while (cap < need) cap *= 2;
	u64 p = mem_get0(cap / 4096); if (!p) return 0;
	if (f->data) { move((void *)p, f->data, f->size); mem_put((u64)f->data, f->cap / 4096); }
	f->data = (u8 *)p; f->cap = cap; return 1;
}
/* Copies fast (rep movsb), for whole files. */
__attribute__((noinline)) static void bigmove(void *d, const void *s, u64 n) { __asm__ volatile("rep movsb" : "+D"(d), "+S"(s), "+c"(n) :: "memory"); }
/* Times (2026-12-16, "los tiempos de carga no son normales"): written to linux_tiempos.txt at the end of each run. */
static u64 tm_disk_ms, tm_disk_b, tm_disk_n, tm_hit_b, tm_hit_n, tm_conn_ms, tm_conn_n, tm_dns_ms, tm_dns_n, tm_rx_b, tm_t0;
/* What was read from the disk stays in RAM (2026-12-16, "no hace uso de la ram"): the next open of the same file
 * (WebKit's three processes load the same 100 MB of libraries, every time the browser opens) is a copy. An entry
 * holds while the disk keeps that name at that place with that size; LINUX.MOD drops it when it writes or deletes. */
#define MAX_DC 512
#define DC_MAX_BYTES (448ull << 20)
struct DC { char name[96]; u64 lba, bytes, pages; u8 *data; u32 hits; };
struct RF;
/* LINUX.MOD leaves memory when a program ends: what must last until the PC is turned off (these copies and the RAM
 * files) is in pages of their own, published as "linux.cache", and found again by the next run. */
struct Dns { char name[120]; u32 ip; u64 t; };
#define MAX_DNS 256
struct Cache { u64 magic; struct DC dc[MAX_DC]; u64 dc_bytes; struct RF *rf; u64 rf_bytes, links; struct Dns dns[MAX_DNS]; };
static struct Cache *CC;
#define dc (CC->dc)
#define dc_bytes (CC->dc_bytes)
#define rf (CC->rf)
#define rf_bytes (CC->rf_bytes)
static int cache_ready(void) {
	if (CC) return 1;
	CC = (struct Cache *)K->find("linux.cache");
	if (CC && CC->magic == 0x4548434143584C23ull) return 1;
	CC = K->alloc((sizeof(struct Cache) + 4095) / 4096); if (!CC) return 0;
	CC->magic = 0x4548434143584C23ull; K->publish("linux.cache", (u64)CC); return 1;
}
/* Files of 1 MiB or more are lent, not copied (2026-12-20: WebKit's three processes copied 2.3 GB of libraries at
 * each start): data points into the cache and cap is 0, so the first write (grow) makes a copy. What was lent stays
 * until the program ends, even if the file changes meanwhile: its entry only loses the name. */
#define LEND_MIN (1ull << 20)
static u8 dc_lent[MAX_DC];
static void dc_lend(struct F *f, u32 i) { if (f->data) mem_put((u64)f->data, f->cap / 4096); f->data = dc[i].data; f->cap = 0; f->size = dc[i].bytes; dc_lent[i] = 1; }
static void dc_free(u32 i) { K->free(dc[i].data, dc[i].pages); dc_bytes -= dc[i].pages * 4096; zero(&dc[i], sizeof dc[i]); }
static void dc_end(void) { if (CC) for (u32 i = 0; i < MAX_DC; i++) { dc_lent[i] = 0; if (dc[i].data && !dc[i].name[0]) dc_free(i); } }
__attribute__((noinline, minsize)) static void dc_drop_name(const char *n) { if (!cache_ready()) return; for (u32 i = 0; i < MAX_DC; i++) if (dc[i].data && same(dc[i].name, n)) { if (dc_lent[i]) { dc[i].name[0] = 0; dc[i].lba = ~0ull; } else dc_free(i); } }
__attribute__((minsize)) __attribute__((noinline)) static int load(struct F *f, int e) {
	u64 bytes = D->dir[e].bytes, lba = D->dir[e].lba;
	if (cache_ready()) for (u32 i = 0; i < MAX_DC; i++) if (dc[i].data && dc[i].lba == lba && dc[i].bytes == bytes && same(dc[i].name, D->dir[e].name)) {
		tm_hit_b += bytes; tm_hit_n++; dc[i].hits++; if (bytes >= LEND_MIN) { dc_lend(f, i); return 1; }
		if (!grow(f, (bytes + 4095) / 4096 * 4096 + 4096)) return 0;
		bigmove(f->data, dc[i].data, bytes); f->size = bytes; return 1; }
	u64 t0 = K->ticks(), sec = (bytes + 511) / 512;
	u64 pg = (bytes + 4095) / 4096; int fr = -1; u8 *to = 0;
	if (CC && bytes >= LEND_MIN && dc_bytes + pg * 4096 <= DC_MAX_BYTES) { for (u32 i = 0; i < MAX_DC && fr < 0; i++) if (!dc[i].data) fr = (int)i; if (fr >= 0) to = K->alloc(pg); }   /* straight into the cache, then lent */
	int lend = to != 0;
	if (!lend) { if (!grow(f, (bytes + 4095) / 4096 * 4096 + 4096)) return 0; to = f->data; }
	for (u64 s = 0; s < sec; s += 128) { u32 c = sec - s > 128 ? 128 : (u32)(sec - s); if (!D->leer(lba + s, to + s * 512, c)) { if (lend) K->free(to, pg); return 0; } }
	f->size = bytes; tm_disk_ms += K->ticks() - t0; tm_disk_b += bytes; tm_disk_n++;
	if (lend) { zero(to + bytes, pg * 4096 - bytes); dc[fr].data = to; dc[fr].pages = pg; dc[fr].lba = lba; dc[fr].bytes = bytes; move(dc[fr].name, D->dir[e].name, 96); dc_bytes += pg * 4096; dc_lend(f, (u32)fr); return 1; }
	if (CC && bytes >= 32768 && dc_bytes + pg * 4096 <= DC_MAX_BYTES) for (u32 i = 0; i < MAX_DC; i++) if (!dc[i].data) {
		u8 *m = K->alloc(pg); if (!m) break;
		bigmove(m, f->data, bytes); dc[i].data = m; dc[i].pages = pg; dc[i].lba = lba; dc[i].bytes = bytes; move(dc[i].name, D->dir[e].name, 96); dc_bytes += pg * 4096; break; }
	return 1;
}
/* ---- RAM files (2026-12-16): WebKit's cache and storage (wk/.cache, wk/.local) live in memory until the PC is
 * turned off. The data disk holds 4096 names of up to 95 characters; WebKit's cache makes one file per picture or
 * script, and its storage names are longer (LocalStorage could not be opened). ---- */
#define MAX_RF 4096
#define RF_MAX_BYTES (256ull << 20)
struct RF { char name[256]; u8 *data; u64 size, pages; u32 used, dir; u8 *xa; };   /* dir: 1 a folder, 2 a link (data: where to); xa: its attributes */
__attribute__((noinline)) static int pre(const char *p, const char *q) { while (*q) if (*p++ != *q++) return 0; return 1; }
__attribute__((noinline)) static int is_ram(const char *p) { return pre(p, "wk/.cache/") || pre(p, "wk/.local/") || same(p, "wk/.cache") || same(p, "wk/.local"); }
__attribute__((noinline)) static int rf_ready(void) { if (!cache_ready()) return 0; if (!rf) { rf = K->alloc((MAX_RF * sizeof(struct RF) + 4095) / 4096); } return rf != 0; }
__attribute__((noinline, minsize)) static int rf_find(const char *p) { if (!rf_ready()) return -1; for (u32 i = 0; i < MAX_RF; i++) if (rf[i].used && !rf[i].dir && same(rf[i].name, p)) return (int)i; return -1; }
__attribute__((noinline, minsize)) static int rf_isdir(const char *p) {
	if (!rf_ready()) return 0;   /* without it nothing is there, the folders neither (the callers then walk rf) */
	if (same(p, "wk/.cache") || same(p, "wk/.local")) return 1;
	u64 k = len(p);
	for (u32 i = 0; i < MAX_RF; i++) if (rf[i].used) { if (rf[i].dir == 1 && same(rf[i].name, p)) return 1; if (pre(rf[i].name, p) && rf[i].name[k] == '/') return 1; }
	return 0;
}
__attribute__((noinline, minsize)) static int rf_new(const char *p) { if (!rf_ready()) return -1; u64 n = len(p); if (n > 255) return -1; for (u32 i = 0; i < MAX_RF; i++) if (!rf[i].used) { zero(&rf[i], sizeof rf[i]); move(rf[i].name, p, n + 1); rf[i].used = 1; return (int)i; } return -1; }
__attribute__((noinline, minsize)) static void rf_del(int i) { if (rf[i].xa) { K->free(rf[i].xa, 1); rf_bytes -= 4096; } if (rf[i].dir == 2) CC->links--; if (rf[i].data) { K->free(rf[i].data, rf[i].pages); rf_bytes -= rf[i].pages * 4096; } zero(&rf[i], sizeof rf[i]); }
__attribute__((noinline, minsize)) static int rf_store(const char *p, const u8 *d, u64 n) {
	int i = rf_find(p); if (i < 0) i = rf_new(p); if (i < 0) return 0;
	u64 pg = (n + 4095) / 4096;
	if (pg > rf[i].pages) {
		if (rf_bytes - rf[i].pages * 4096 + pg * 4096 > RF_MAX_BYTES) return 0;
		u8 *m = K->alloc(pg); if (!m) return 0;
		if (rf[i].data) { K->free(rf[i].data, rf[i].pages); rf_bytes -= rf[i].pages * 4096; }
		rf[i].data = m; rf[i].pages = pg; rf_bytes += pg * 4096;
	}
	if (n) bigmove(rf[i].data, d, n); rf[i].size = n; return 1;
}
__attribute__((noinline, minsize)) static void rf_mkdir(const char *p) { if (!rf_isdir(p)) { int i = rf_new(p); if (i >= 0) rf[i].dir = 1; } }
static int flush(struct F *f) {
	if (f->kind != F_FILE || !f->dirty || f->shm) return 0;
	f->dirty = 0;
	if (f->ram) return rf_store(f->name, f->data ? f->data : (const u8 *)"", f->size) ? 0 : -28;
	dc_drop_name(f->name);
	/* DISCO.MOD writes from memory below 4 GiB. */
	if ((u64)f->data + f->size > 0x100000000ull) return -5;
	return D->escribir(f->name, f->data ? f->data : (const u8 *)"", f->size) ? 0 : -5;
}
/* The debug port, and a copy kept for linux_registro.txt (the HP has no port E9 to read). */
static char dbg[8192]; static u32 dbg_n;
static u64 st_keys, st_kbytes, st_mouse, st_mpk, st_try, st_calls, st_t0;
static void e9(const char *s) { while (*s) { if (dbg_n < sizeof dbg - 1) dbg[dbg_n++] = *s; __asm__ volatile("outb %0,$0xe9" :: "a"(*s++)); } }
static void e9n(u64 v) { char b[24]; u32 n = 0; do { b[n++] = (char)('0' + v % 10); v /= 10; } while (v); char o[24]; u32 k = 0; while (n) o[k++] = b[--n]; o[k] = 0; e9(o); }
static struct Red *R;
static i64 sys_sendto(i64 i, const u8 *b, u64 n, const u8 *sa);
static i64 sys_recvfrom(i64 i, u8 *b, u64 n, u64 flags, u8 *sa, u32 *sl);
static void pipe_recs_drop(struct Pipe *q);
/* memfd memory (2026-12-15): it lives while a number is open on it or a process has it mapped, as in Linux;
 * WebKit maps what another process sent and closes the number at once. */
#define MAX_SHM 512
static struct Shm { u64 at; u32 fds; u32 pid[16]; u16 n[16]; } shm_t[MAX_SHM];
static void shm_check(u32 k) {
	struct Shm *m = &shm_t[k]; if (!m->at || m->fds) return;
	for (u32 j = 0; j < 16; j++) if (m->n[j]) return;
	vm_free(m->at, 1ull << 30); zero(m, sizeof *m);
}
static void shm_reset(void) { zero(shm_t, sizeof shm_t); }
static int shm_of(u64 a) { for (u32 k = 0; k < MAX_SHM; k++) if (shm_t[k].at && a >= shm_t[k].at && a < shm_t[k].at + (1ull << 30)) return (int)k; return -1; }
static void shm_map(u32 k, u32 pid, int d) {
	struct Shm *m = &shm_t[k]; int fr = -1;
	for (u32 j = 0; j < 16; j++) { if (m->n[j] && m->pid[j] == pid) { if (d < 0) m->n[j]--; else m->n[j]++; shm_check(k); return; } if (!m->n[j] && fr < 0) fr = (int)j; }
	if (d > 0 && fr >= 0) { m->pid[fr] = pid; m->n[fr] = 1; }
}
static void shm_proc_gone(u32 pid) { for (u32 k = 0; k < MAX_SHM; k++) if (shm_t[k].at) { for (u32 j = 0; j < 16; j++) if (shm_t[k].n[j] && shm_t[k].pid[j] == pid) shm_t[k].n[j] = 0; shm_check(k); } }
/* A socket closed while a task of ours still opens its connection (or asks its DNS question) is put aside, and goes
 * when the task is done (2026-12-20: close waited for it, and with it every thread of every process, up to 15 s). */
#define F_GONE 14
static u32 gone;
static void ino_gone(struct F *f); static u32 locks_n; static void lock_off(u32 o); static void notify(const char *p, u32 mask);
static void ofd_release(struct F *f) {
	if (f->kind == 16) ino_gone(f);   /* F_INOT */
	if (locks_n) lock_off((u32)(f - ofd));
	if (f->kind == F_GONE) { while (f->busy) K->dormir(5); f->kind = f->wp; f->wp = 0; gone--; }
	else if (f->busy) { f->wp = f->kind; f->kind = F_GONE; f->refs = 1; gone++; return; }
	flush(f); if (f->kind == F_FILE && !f->shm) notify(f->name, f->write ? 8 : 16); if (f->kind == F_TCP && f->sock >= 0 && R) R->cerrar(f->sock);
	if (f->kind == F_TCP && f->lis && R) { R->dejar(f->lport); f->lis = 0; }
	if (f->kind == F_PIPE) for (u32 k = 0; k < 2; k++) { u32 x = k ? f->wp : f->rp; if (!x) continue; struct Pipe *q = &pp[x - 1]; if (k) q->wr--; else q->rd--; if (!q->rd && !q->wr) { pipe_recs_drop(q); mem_put((u64)q->buf, PIPE_CAP / 4096 + 2); zero(q, sizeof *q); } }
	if (f->kind == F_EPOLL && f->data) { mem_put((u64)f->data, f->cap / 4096); f->data = 0; }
	else if (f->shm) { u32 k = f->shm - 1; if (shm_t[k].fds) shm_t[k].fds--; shm_check(k); }
	else if (f->data) mem_put((u64)f->data, f->cap / 4096);
	zero(f, sizeof *f);
}
static void fd_close_in(u32 n, int i) { u16 o = pr[n].fdt[i]; if (!o) return; pr[n].fdt[i] = 0; pr[n].cx[i] = 0; if (ofd[o].refs > 1) { ofd[o].refs--; return; } ofd_release(&ofd[o]); }
static void fd_close(int i) { fd_close_in(cp, i); }
/* One hold on an open file let go (a descriptor passed with SCM_RIGHTS and never received). */
static void ofd_unref(u16 o) { if (!o || !ofd[o].kind) return; if (ofd[o].refs > 1) { ofd[o].refs--; return; } ofd_release(&ofd[o]); }
static void pipe_recs_drop(struct Pipe *q) { while (q->rn) { struct Rec *c = &q->rec[q->rh]; for (u32 k = 0; k < c->nfd; k++) ofd_unref(c->o[k]); q->rh = (q->rh + 1) % PIPE_REC; q->rn--; } }

/* ---- The console: lines typed with echo ---- */
static char line[512]; static u32 line_n, line_at;
static i64 con_read(u8 *b, u64 n) {
	if (quiet) return 0;   /* quiet run: nothing to read */
	if (line_at >= line_n) {
		line_n = line_at = 0;
		for (;;) {
			int c = K->getkey();
			if (c == 13) c = 10;
			if (c == 8 || c == 127) { if (line_n) { line_n--; K->putc(8); } continue; }
			if (c == 4 && !line_n) return 0;   /* Ctrl+D: end of input */
			if (c <= 0 || c > 255) continue;
			if (line_n < sizeof line - 1) { line[line_n++] = (char)c; K->putc(c); }
			if (c == 10) break;
		}
	}
	u64 k = 0; while (k < n && line_at < line_n) b[k++] = (u8)line[line_at++];
	return (i64)k;
}
static u32 used_fb_now(void);
static char tmk[6144]; static u32 tmk_n;
__attribute__((noinline, minsize)) static void tmk_add(const char *s) { while (*s && tmk_n < sizeof tmk - 1) tmk[tmk_n++] = *s++; }
__attribute__((noinline, minsize)) static void tmk_num(u64 v) { char b[24]; u32 k = 0; do { b[k++] = (char)('0' + v % 10); v /= 10; } while (v); while (k && tmk_n < sizeof tmk - 1) tmk[tmk_n++] = b[--k]; }
static void con_write(const u8 *b, u64 n) {
	if (n > 4 && b[0] == '[' && b[1] == 'w' && b[2] == 'k' && b[3] == ':' && tmk_n < sizeof tmk - 200) {   /* the browser's stages, with their time */
		tmk_num((K->ticks() - tm_t0) / 100); tmk_add(" ds "); for (u64 i = 0; i < n && i < 150 && tmk_n < sizeof tmk - 2; i++) tmk[tmk_n++] = (char)b[i]; if (tmk[tmk_n - 1] != '\n') tmk[tmk_n++] = '\n'; }
	if (quiet) { q_add((const char *)b, n); return; }
	/* A program that draws on the screen: its text only to the debug port (QEMU's log), not over its picture. */
	if (used_fb_now()) { for (u64 i = 0; i < n; i++) __asm__ volatile("outb %0,$0xe9" :: "a"(b[i])); return; }
	for (u64 i = 0; i < n; i++) {
		u8 c = b[i];
		/* UTF-8 to the console's CP437, the common letters only. */
		if (c == 0xC3 && i + 1 < n) {
			static const u8 from[] = {0xa1,0xa9,0xad,0xb3,0xba,0xb1,0x91,0xbc,0x9c,0xa7,0x87,0x89,0x81,0x8d,0x93,0x9a};
			static const u8 to[]   = {0xa0,0x82,0xa1,0xa2,0xa3,0xa4,0xa5,0x81,0x9a,0x87,0x80,0x90,'A', 'I', 'O', 'U'};
			u8 d = b[i + 1], o = '?'; for (u32 j = 0; j < sizeof from; j++) if (from[j] == d) o = to[j];
			K->putc(o); i++; continue;
		}
		if (c == 0xC2 && i + 1 < n) { u8 d = b[i + 1]; K->putc(d == 0xbf ? 0xa8 : d == 0xa1 ? 0xad : '?'); i++; continue; }
		if (c >= 0x80) { if (c >= 0xC0) K->putc('?'); continue; }
		if (c == 9) { K->print("    "); continue; }
		K->putc(c);
	}
}

/* ---- Time ---- */
static u64 epoch_ms0, tick0;
static u64 days(u64 y, u64 m, u64 d) { y -= m <= 2; u64 era = y / 400, yoe = y - era * 400, doy = (153 * (m + (m > 2 ? -3 : 9)) + 2) / 5 + d - 1, doe = yoe * 365 + yoe / 4 - yoe / 100 + doy; return era * 146097 + doe - 719468; }
static void clock_start(void) { u8 r[6]; K->rtc(r); tick0 = lx_ticks(); epoch_ms0 = (days(2000 + r[2], r[1], r[0]) * 86400 + r[3] * 3600ull + r[4] * 60ull + r[5]) * 1000; }
static u64 now_ms(void) { return epoch_ms0 + (lx_ticks() - tick0); }

/* ---- The calls ---- */
#define E(x) (-(i64)(x))
static void wait_a_bit(void);
#include "lx_enlaces.h"
enum { EPERM = 1, ENOENT = 2, EIO = 5, EBADF = 9, EAGAIN = 11, ENOMEM = 12, EFAULT = 14, EEXIST = 17, ENOTDIR = 20, EISDIR = 21, EINVAL = 22, EMFILE = 24, ENOTTY = 25, ESPIPE = 29, ERANGE = 34, ENOSYS = 38 };
static u8 told[64];
/* The lowest free number, with a new open file of its own (left as it is if the open fails: the number stays free). */
static int new_fd_from(int i) {
	if (gone) for (u32 o = 1; o < MAX_OFD; o++) if (ofd[o].kind == F_GONE && !ofd[o].busy) ofd_release(&ofd[o]);
	for (; i < MAX_FD; i++) {
		u16 o = pr[cp].fdt[i];
		if (o && ofd[o].kind) continue;
		if (!o) { for (o = 1; o < MAX_OFD && (ofd[o].refs || ofd[o].kind); o++) {} if (o == MAX_OFD) return -1; pr[cp].fdt[i] = o; }
		zero(&ofd[o], sizeof ofd[o]); ofd[o].refs = 1; pr[cp].cx[i] = 0; return i;
	}
	return -1;
}
static int new_fd(void) { return new_fd_from(0); }
/* Number to the open file of another (dup): j's old one closed first. */
static int fd_free_from(int i) { for (; i < MAX_FD; i++) if (!pr[cp].fdt[i] || !ofd[pr[cp].fdt[i]].kind) return i; return -1; }
static void fd_share(int i, int j, u32 cx) { if (pr[cp].fdt[j]) fd_close(j); pr[cp].fdt[j] = pr[cp].fdt[i]; ofd[pr[cp].fdt[i]].refs++; pr[cp].cx[j] = (u8)cx; }
static void stat_fill(u8 *st, u32 mode, u64 size, u64 ino) {
	zero(st, 144); *(u64 *)(st + 8) = ino; *(u64 *)(st + 16) = 1; *(u32 *)(st + 24) = mode; *(i64 *)(st + 48) = (i64)size;
	*(i64 *)(st + 56) = 4096; *(i64 *)(st + 64) = (i64)((size + 511) / 512);
	u64 t = now_ms() / 1000; *(u64 *)(st + 72) = t; *(u64 *)(st + 88) = t; *(u64 *)(st + 104) = t;
}
static u32 nlive; static int virt_kind(const char *p);
__attribute__((noinline, minsize)) static i64 stat_path(const char *p, u8 *st) {
	p = path(p);
	if (is_ram(p)) { int r = rf_find(p); if (r >= 0) { stat_fill(st, 0100644, rf[r].size, 200000 + (u64)r); return 0; } if ((r = rf_link(p)) >= 0) { stat_fill(st, 0120777, rf[r].size, 200000 + (u64)r); return 0; } if (rf_isdir(p)) { stat_fill(st, 040755, 4096, 1); return 0; } return E(ENOENT); }
	int e = find(p);
	if (e >= 0) { stat_fill(st, 0100644, D->dir[e].bytes, (u64)e + 2); return 0; }
	if (is_dir(p)) { stat_fill(st, 040755, 4096, 1); return 0; }
	if (virt_kind(p)) { stat_fill(st, 0100444, 0, 9000); return 0; }
	if (same(p, "proc") || same(p, "proc/self") || same(p, "sys/devices/system/cpu")) { stat_fill(st, 040555, 0, 9001); return 0; }
	if (p[0] == 'p' && p[1] == 'r' && p[2] == 'o' && p[3] == 'c' && p[4] == '/' && p[5] >= '0' && p[5] <= '9') { u32 v = 0; const char *q = p + 5; while (*q >= '0' && *q <= '9') v = v * 10 + (u32)(*q++ - '0'); if (!*q) for (u32 i = 0; i < MAX_P; i++) if (pr[i].used && !pr[i].zombie && (pr[i].pid == v || (v == 1 && i == 0))) { stat_fill(st, 040555, 0, 9001); return 0; } }
	return E(ENOENT);
}
__attribute__((noinline, minsize)) static i64 stat_fd(int i, u8 *st) {
	if (i < 0 || i >= MAX_FD || !FD(i).kind) return E(EBADF);
	if (FD(i).kind == F_PIPE) stat_fill(st, FD(i).rp && FD(i).wp ? 0140777 : 010600, 0, 5000 + FD(i).rp + FD(i).wp * 64); else if (FD(i).kind == F_CON || FD(i).kind >= F_FB) stat_fill(st, 020620, 0, 0); else if (FD(i).kind == F_DIR) stat_fill(st, 040755, 4096, 1); else { int e = find(FD(i).name); stat_fill(st, 0100644, FD(i).size, e >= 0 ? (u64)e + 2 : 1000 + (u64)i); }   /* the file's own number, as stat (2026-12-04: the loader tells libraries apart by it) */
	return 0;
}
/* ---- What Linux shows in /proc and /sys (2026-12-12, Java stage 4): made when opened, read-only ---- */
static char *vb; static u64 vn, vcap;
static void vs(const char *s) { while (*s && vn < vcap) vb[vn++] = *s++; }
static void vd(u64 v) { char b[24]; u32 n = 0; do { b[n++] = (char)('0' + v % 10); v /= 10; } while (v); while (n && vn < vcap) vb[vn++] = b[--n]; }
static void vx(u64 v, u32 w) { char b[16]; u32 n = 0; do { b[n++] = "0123456789abcdef"[v & 15]; v >>= 4; } while (v || n < w); while (n && vn < vcap) vb[vn++] = b[--n]; }
static void mem_pages(u64 *tot, u64 *fre) {
	*tot = 262144; *fre = 131072;
	if (KAPI_HAS(K, procesos) && K->procesos) { const struct ProcInfo *q = (const struct ProcInfo *)K->procesos(); if (q && q->pages_total) { *tot = *q->pages_total; *fre = *q->pages_free; } }
}
/* "proc/self/..." and "proc/1/..." are the same: the program is process 1. */
static u32 vproc;   /* the process the last /proc path named */
static const char *proc_self(const char *p) {
	vproc = cp;
	if (p[0] != 'p' || p[1] != 'r' || p[2] != 'o' || p[3] != 'c' || p[4] != '/') return 0;
	if (p[5] == 's' && p[6] == 'e' && p[7] == 'l' && p[8] == 'f' && p[9] == '/') return p + 10;
	u32 v = 0, k = 5; while (p[k] >= '0' && p[k] <= '9') v = v * 10 + (u32)(p[k++] - '0');
	if (k > 5 && p[k] == '/') { if (v == 1 && !cp) return p + k + 1; for (u32 i = 0; i < MAX_P; i++) if (pr[i].used && !pr[i].zombie && pr[i].pid == v) { vproc = i; return p + k + 1; } }   /* any living process */
	return 0;
}
enum { V_MAPS = 1, V_STAT, V_STATUS, V_MEMINFO, V_CPUINFO, V_CPUS };
static int virt_kind(const char *p) {
	const char *s = proc_self(p);
	if (s) return same(s, "maps") ? V_MAPS : same(s, "stat") ? V_STAT : same(s, "status") ? V_STATUS : 0;
	if (same(p, "proc/meminfo")) return V_MEMINFO;
	if (same(p, "proc/cpuinfo")) return V_CPUINFO;
	if (same(p, "sys/devices/system/cpu/online") || same(p, "sys/devices/system/cpu/possible") || same(p, "sys/devices/system/cpu/present")) return V_CPUS;
	return 0;
}
static const char *pname(void) { const char *e = pr[vproc].exe, *b = e; for (; *e; e++) if (*e == '/') b = e + 1; return b; }
static int virt_fill(int k, struct F *f) {
	if (!grow(f, (u64)(nreg + 64) * 64 + 8192)) return 0;
	vb = (char *)f->data; vn = 0; vcap = f->cap;
	u64 tot, fre; mem_pages(&tot, &fre);
	u64 vsz = 0; for (u32 i = 0; i < nreg; i++) vsz += reg[i].pages * 4096;
	if (k == V_MAPS) for (u32 i = 0; i < nreg; i++) {
		vx(reg[i].at, 8); vs("-"); vx(reg[i].at + reg[i].pages * 4096, 8); vs(" rwxp 00000000 00:00 0");
		if (reg[i].at == pr[vproc].slo) vs("                          [stack]");
		vs("\n");
	}
	if (k == V_STAT) {
		/* 52 fields; 28 is where the stack starts (the JVM looks for the first thread's stack there). */
		vd(pr[vproc].pid); vs(" ("); vs(pname()); vs(") R "); vd(pr[vproc].ppid); vs(" 1 1 0 -1 4194560 0 0 0 0 "); vd(lx_ticks() / 10); vs(" 0 0 0 20 0 "); vd(pr[vproc].nth); vs(" 0 0 ");
		vd(vsz); vs(" "); vd(vsz / 4096); vs(" 18446744073709551615 0 0 "); vd(pr[vproc].sst);
		for (u32 i = 29; i <= 52; i++) vs(" 0");
		vs("\n");
	}
	if (k == V_STATUS) { vs("Name:\t"); vs(pname()); vs("\nState:\tR (running)\nTgid:\t"); vd(pr[vproc].pid); vs("\nPid:\t"); vd(pr[vproc].pid); vs("\nPPid:\t"); vd(pr[vproc].ppid); vs("\nThreads:\t"); vd(pr[vproc].nth); vs("\nVmSize:\t"); vd(vsz / 1024); vs(" kB\nVmRSS:\t"); vd(vsz / 1024); vs(" kB\nCpus_allowed_list:\t0\n"); }
	if (k == V_MEMINFO) { vs("MemTotal:       "); vd(tot * 4); vs(" kB\nMemFree:        "); vd(fre * 4); vs(" kB\nMemAvailable:   "); vd(fre * 4); vs(" kB\nSwapTotal:      0 kB\nSwapFree:       0 kB\n"); }
	if (k == V_CPUINFO) {
		u32 r[12]; char name[49], vend[13];
		__asm__ volatile("cpuid" : "=a"(r[0]), "=b"(r[1]), "=c"(r[2]), "=d"(r[3]) : "a"(0), "c"(0));
		move(vend, &r[1], 4); move(vend + 4, &r[3], 4); move(vend + 8, &r[2], 4); vend[12] = 0;
		for (u32 i = 0; i < 3; i++) __asm__ volatile("cpuid" : "=a"(r[i * 4]), "=b"(r[i * 4 + 1]), "=c"(r[i * 4 + 2]), "=d"(r[i * 4 + 3]) : "a"(0x80000002 + i), "c"(0));
		move(name, r, 48); name[48] = 0;
		vs("processor\t: 0\nvendor_id\t: "); vs(vend); vs("\nmodel name\t: "); vs(name); vs("\ncpu cores\t: 1\nsiblings\t: 1\n\n");
	}
	if (k == V_CPUS) vs("0\n");
	f->size = vn; return 1;
}
/* readlink: /proc/self/exe is the program, /proc/self/fd/N the file open as N; nothing else is a link. */
static i64 sys_readlink(const char *p, char *b, i64 sz) {
	nofol = 1; p = path(p); { int l = rf_link(p); if (l >= 0) { if (sz <= 0) return E(EINVAL); i64 n = (i64)rf[l].size; if (n > sz) n = sz; move(b, rf[l].data, (u64)n); return n; } } const char *s = proc_self(p), *t = 0;
	if (s && same(s, "exe")) t = prog_path;
	else if (s && s[0] == 'f' && s[1] == 'd' && s[2] == '/') { i64 n = 0; for (s += 3; *s >= '0' && *s <= '9'; s++) n = n * 10 + (*s - '0'); if (*s || n >= MAX_FD || !FD(n).kind) return E(ENOENT); t = FD(n).kind == F_CON ? "dev/tty" : FD(n).name; }
	else return find(p) >= 0 || is_dir(p) || rf_find(p) >= 0 || rf_isdir(p) ? E(EINVAL) : E(ENOENT);
	if (sz <= 0) return E(EINVAL);
	i64 k = 0; b[k++] = '/'; while (*t && k < sz) b[k++] = *t++;
	return k;
}
/* getrlimit: the stack 8 MiB, as many files as there are numbers, the rest without limit. */
static void rlim(u64 res, u64 *o) { o[0] = o[1] = ~0ull; if (res == 3) o[0] = 8ull << 20; if (res == 7) o[0] = o[1] = MAX_FD; }
__attribute__((noinline, minsize)) static i64 sys_open2(const char *p, u64 flags) {
	nofol = (flags & 0400000) != 0 || (flags & 0300) == 0300; p = path(p); if (rf_link(p) >= 0) return E((flags & 0300) == 0300 ? EEXIST : 40); u32 acc = flags & 3; int i = new_fd(); if (i < 0) return E(EMFILE);
	struct F *f = &FD(i); u64 n = len(p);
	if (is_ram(p)) {
		if (n > 255) { fd_close(i); return E(36); }
		int r = rf_find(p);
		if (r < 0 && rf_isdir(p)) { if (acc) { fd_close(i); return E(EISDIR); } f->kind = F_DIR; f->ram = 1; move(f->name, p, n + 1); return i; }
		if (flags & 0200000) { fd_close(i); return E(ENOTDIR); }
		if (r < 0 && !(flags & 0100)) { fd_close(i); return E(ENOENT); }
		if (r >= 0 && (flags & 0100) && (flags & 0200)) { fd_close(i); return E(EEXIST); }
		f->kind = F_FILE; f->write = acc != 0; f->ram = 1; move(f->name, p, n + 1);
		if (r < 0) { if (!rf_store(p, (const u8 *)"", 0)) { fd_close(i); return E(28); } }   /* it exists from now on, as in Linux */
		else if (!(acc && (flags & 01000))) { if (!grow(f, rf[r].size + 4096)) { fd_close(i); return E(ENOMEM); } if (rf[r].size) bigmove(f->data, rf[r].data, rf[r].size); f->size = rf[r].size; }
		if (acc && (flags & 01000)) f->dirty = 1;
		if (flags & 02000) f->pos = f->size;
		return i;
	}
	if (n > 95) return E(EINVAL);
	int vk = virt_kind(p);
	if (vk) { if (acc) return E(EPERM); f->kind = F_FILE; move(f->name, p, n); if (!virt_fill(vk, f)) { fd_close(i); return E(ENOMEM); } return i; }
	if (p[0] == 'd' && p[1] == 'e' && p[2] == 'v' && p[3] == '/') {
		const char *d = p + 4;
		f->kind = same(d, "fb0") ? F_FB : same(d, "dsp") ? F_DSP : same(d, "systemai-teclado") ? F_KEYS : same(d, "systemai-raton") ? F_MOUSE : same(d, "null") || same(d, "zero") ? F_NULL : same(d, "urandom") || same(d, "random") ? F_RND : same(d, "tty") || same(d, "console") ? F_CON : 0;
		if (!f->kind) return E(ENOENT);
		if (f->kind == F_FB) used_fb = 1;
		if (f->kind == F_DSP && !dsp()) { fd_close(i); return E(ENOENT); }
		f->write = 1; return i;
	}
	int e = n ? find(p) : -1;
	if (e < 0 && is_dir(p)) { if (acc) return E(EISDIR); f->kind = F_DIR; move(f->name, p, n); return i; }
	if (flags & 0200000) return E(ENOTDIR);
	if (e < 0 && !(flags & 0100)) return E(ENOENT);
	if (e >= 0 && (flags & 0100) && (flags & 0200)) return E(EEXIST);
	f->kind = F_FILE; f->write = acc != 0; move(f->name, p, n);
	if (e >= 0 && !(acc && (flags & 01000))) { if (!load(f, e)) { fd_close(i); return E(EIO); } }
	if (e < 0 || (acc && (flags & 01000))) f->dirty = acc != 0;
	if (flags & 02000) f->pos = f->size;
	return i;
}
static i64 sys_open(const char *p, u64 flags) {
	if (!ino_n) return sys_open2(p, flags);
	int was = !stat_path(p, (u8 [144]){0}); i64 i = sys_open2(p, flags);
	if (i >= 0 && (FD(i).kind == F_FILE || FD(i).kind == F_DIR)) { u32 d = FD(i).kind == F_DIR ? 0x40000000 : 0; if (!was) notify(FD(i).name, 0x100); notify(FD(i).name, 0x20 | d); if (was && (flags & 01000) && (flags & 3)) notify(FD(i).name, 2); }
	return i;
}
static i64 pipe_read(struct F *f, u8 *b, u64 n);
static i64 ev_read(struct F *f, u8 *b, u64 n);
static i64 pipe_write(struct F *f, const u8 *b, u64 n);
static i64 sigfd_read(struct F *f, u8 *b, u64 n);
static i64 sys_read(int i, u8 *b, u64 n) {
	if (i < 0 || i >= MAX_FD || !FD(i).kind) return E(EBADF);
	struct F *f = &FD(i);
	if (f->kind == F_CON) return con_read(b, n);
	if (f->kind == F_PIPE) return f->rp ? pipe_read(f, b, n) : E(EBADF);
	if (f->kind == F_EVENT) return ev_read(f, b, n);
	if (f->kind == F_INOT) return ino_read(f, b, n);
	if (f->kind == F_TIMER) return timer_read(f, b, n);
	if (f->kind == F_SIGFD) return sigfd_read(f, b, n);
	if (f->kind == F_PIDFD || f->kind == F_EPOLL) return E(EINVAL);
	if (f->kind == F_DIR) return E(EISDIR);
	if (f->kind == F_TCP || f->kind == F_UDP) return sys_recvfrom(i, b, n, 0, 0, 0);
	if (f->kind == F_NULL || f->kind == F_FB) return 0;
	if (f->kind == F_RND) { for (u64 k = 0; k < n; k += 8) { u64 v = rnd(); for (u32 j = 0; j < 8 && k + j < n; j++) b[k + j] = (u8)(v >> (j * 8)); } return (i64)n; }
	if (hidden && (f->kind == F_KEYS || f->kind == F_MOUSE)) return E(EAGAIN);
	if (f->kind == F_KEYS) { u64 k = 0; if (SCAN) while (k < n && scan_tail != (SCAN->head & 63)) { b[k++] = SCAN->ring[scan_tail]; scan_tail = (scan_tail + 1) & 63; } st_keys++; st_kbytes += k; return (i64)k; }
	if (f->kind == F_MOUSE) { if (n < 16) return E(EINVAL); i64 *o = 0; (void)o; int *m = (int *)b; st_mouse++; if (MOUSE && MOUSE->packets != st_mpk) st_mpk = MOUSE->packets; if (MOUSE) { m[0] = MOUSE->x; m[1] = MOUSE->y; m[2] = (int)MOUSE->buttons; m[3] = (int)MOUSE->packets; } else { m[0] = m[1] = m[2] = m[3] = 0; }
		if (n >= 20) { m[4] = MOUSE ? (int)MOUSE->pad : 0; return 20; }   /* the wheel (2026-11-22) */
		return 16; }
	if (f->pos >= f->size) return 0;
	u64 k = f->size - f->pos; if (k > n) k = n; move(b, f->data + f->pos, k); f->pos += k; return (i64)k;
}
/* /dev/dsp (2026-12-23, user: YouTube's songs did not load): 48 kHz, 16 bits, stereo, as AUDIO.MOD plays it; GStreamer's osssink
 * converts to that. A write waits while a quarter of a second is queued, whatever O_NONBLOCK says (it would spin). */
static u32 dsp_frag = 4096;
static struct Audio *dsp(void) {
	struct Audio *a = (struct Audio *)K->find("audio"); if (!a) { K->run("audio", "inicio"); a = (struct Audio *)K->find("audio"); }
	return a && a->magic == AUDIO_MAGIC && a->listo ? a : 0;
}
__attribute__((noinline, minsize)) static i64 dsp_write(const u8 *b, u64 n) {
	struct Audio *a = dsp(); if (!a) return E(EIO);
	u64 done = 0; n &= ~3ull;
	while (done < n) {
		while (a->en_cola() > 250) wait_a_bit();
		u32 f = (u32)((n - done) / 4); if (f > 2400) f = 2400;
		u32 k = a->escribir((const short *)(b + done), f, 48000, 2); done += (u64)k * 4; if (!k) wait_a_bit();
	}
	return (i64)n;
}
__attribute__((noinline, minsize)) static i64 dsp_ioctl(u32 req, u32 *v) {
	struct Audio *a = dsp(); if (!a) return E(EIO);
	u32 q = a->en_cola() * 192, all = 65536;
	switch (req & 0xFFFF) {
	case 0x5000: a->vaciar(); return 0;                 /* RESET */
	case 0x5001: case 0x5008: return 0;                 /* SYNC, POST */
	case 0x5002: *v = 48000; return 0;                  /* SPEED */
	case 0x5003: *v = 1; return 0;                      /* STEREO */
	case 0x5004: *v = dsp_frag; return 0;               /* GETBLKSIZE */
	case 0x5005: case 0x500B: *v = 0x10; return 0;      /* SETFMT, GETFMTS: S16_LE */
	case 0x5006: *v = 2; return 0;                      /* CHANNELS */
	case 0x500A: { u32 s = *v & 0xFFFF; if (s < 9) s = 9; if (s > 14) s = 14; dsp_frag = 1u << s; return 0; }
	case 0x500C: v[2] = dsp_frag; v[1] = all / dsp_frag; v[3] = q < all ? all - q : 0; v[0] = v[3] / dsp_frag; return 0;   /* GETOSPACE */
	case 0x500F: *v = 0; return 0;
	case 0x5010: return 0;                              /* SETTRIGGER */
	case 0x5017: *v = q; return 0;                      /* GETODELAY */
	}
	return E(EINVAL);
}
static i64 sys_write(int i, const u8 *b, u64 n) {
	if (i < 0 || i >= MAX_FD || !FD(i).kind) return E(EBADF);
	struct F *f = &FD(i);
	if (f->kind == F_CON) { con_write(b, n); return (i64)n; }
	if (f->kind == F_DSP) return dsp_write(b, n);
	if (f->kind == F_PIPE) return f->wp ? pipe_write(f, b, n) : E(EBADF);
	if (f->kind == F_EVENT) { if (n < 8) return E(EINVAL); f->size += *(const u64 *)b; return 8; }
	if (f->kind == F_TCP || f->kind == F_UDP) return sys_sendto(i, b, n, 0);
	if (f->kind == F_INOT) return E(EBADF);
	if (f->kind == F_PIDFD || f->kind == F_TIMER || f->kind == F_SIGFD || f->kind == F_EPOLL) return E(EINVAL);
	if (f->kind >= F_FB) return (i64)n;
	if (f->kind != F_FILE || !f->write) return E(EBADF);
	if (!grow(f, f->pos + n)) return E(ENOMEM);
	if (f->pos > f->size) zero(f->data + f->size, f->pos - f->size);
	move(f->data + f->pos, b, n); f->pos += n; if (f->pos > f->size) f->size = f->pos; f->dirty = 1; if (!f->shm) notify(f->name, 2); return (i64)n;
}
/* getdents64: the names one level below the folder. */
__attribute__((noinline, minsize)) static i64 sys_getdents(int i, u8 *b, u64 n) {
	if (i < 0 || i >= MAX_FD || FD(i).kind != F_DIR) return E(ENOTDIR);
	struct F *f = &FD(i); u64 k = len(f->name), out = 0;
	if (f->ram) {   /* the names one level below, each folder once */
		if (!rf_ready()) return 0;
		for (; f->dpos < MAX_RF; f->dpos++) {
			if (!rf[f->dpos].used) continue; const char *s = rf[f->dpos].name;
			if (!pre(s, f->name) || s[k] != '/') continue; s += k + 1;
			u64 m = 0; while (s[m] && s[m] != '/') m++; int dir = s[m] == '/' || rf[f->dpos].dir == 1;
			int seen = 0; for (u32 q = 0; q < f->dpos && !seen; q++) { if (!rf[q].used) continue; const char *t = rf[q].name; if (!pre(t, f->name) || t[k] != '/') continue; t += k + 1; u64 r = 0; while (r < m && t[r] == s[r]) r++; if (r == m && (t[m] == '/' || !t[m])) seen = 1; }
			if (seen) continue;
			u64 rl = (19 + m + 1 + 7) & ~7ull; if (out + rl > n) break;
			u8 *d = b + out; zero(d, rl); *(u64 *)d = 200000 + f->dpos; *(i64 *)(d + 8) = (i64)(f->dpos + 1); *(u16 *)(d + 16) = (u16)rl; d[18] = dir ? 4 : rf[f->dpos].dir == 2 ? 10 : 8; move(d + 19, s, m);
			out += rl;
		}
		return (i64)out;
	}
	for (; f->dpos < D->total; f->dpos++) {
		const struct Entry *e = &D->dir[f->dpos]; if (!e->used) continue;
		const char *s = e->name; if (k) { u64 j = 0; while (j < k && s[j] == f->name[j]) j++; if (j < k || s[k] != '/') continue; s += k + 1; }
		u64 m = 0; while (s[m] && s[m] != '/') m++;
		int dir = s[m] == '/';
		/* A folder only once: at its first file. */
		if (dir) { int seen = 0; for (u32 q = (u32)f->dpos; q-- > 0 && !seen;) { const struct Entry *o = &D->dir[q]; if (!o->used) continue; const char *t = o->name; if (k) { u64 j = 0; while (j < k && t[j] == f->name[j]) j++; if (j < k || t[k] != '/') continue; t += k + 1; } u64 r = 0; while (r < m && t[r] == s[r]) r++; if (r == m && t[m] == '/') seen = 1; } if (seen) continue; }
		u64 rl = (19 + m + 1 + 7) & ~7ull; if (out + rl > n) break;
		u8 *d = b + out; zero(d, rl); *(u64 *)d = f->dpos + 2; *(i64 *)(d + 8) = (i64)(f->dpos + 1); *(u16 *)(d + 16) = (u16)rl; d[18] = dir ? 4 : 8; move(d + 19, s, m);
		out += rl;
	}
	return (i64)out;
}
static int prot_mode(u64 prot) { return !(prot & 3) ? 0 : !(prot & 2) ? 1 : 2; }
static int lent_fd(i64 f) { return FD(f).kind == F_FILE && !FD(f).cap && !FD(f).shm && FD(f).size >= LEND_MIN; }
static i64 sys_mmap(u64 addr, u64 n, u64 prot, u64 flags, i64 f, u64 off) {
	u64 pages = (n + 4095) / 4096; if (!pages) return E(EINVAL);
	u64 p;
	if ((flags & 0x10) && vm_is(addr)) {   /* fixed, inside a reservation: those pages new (and the file's data in) */
		if ((addr & 4095) || !vm_covered(addr, addr + pages * 4096)) return E(ENOMEM);
		vm_drop(addr, addr + pages * 4096); vm_mode(addr, pages * 4096, 2);
		if (!(flags & 0x20)) {
			if (f < 0 || f >= MAX_FD || FD(f).kind != F_FILE) return E(EBADF);
			if (off < FD(f).size) { u64 k = FD(f).size - off; if (k > n) k = n;
				if (lent_fd(f) && !(off & 4095)) { if (!vm_lend(addr, (u64)FD(f).data + off, k, prot_mode(prot))) return E(ENOMEM); } else {
				for (u64 x = 0; x < k; x += 4096) vm_fault(addr + x, 1); move((void *)addr, FD(f).data + off, k); } }
		}
		vm_mode(addr, pages * 4096, prot_mode(prot));
		return (i64)addr;
	}
	if (!(flags & 0x10) && (flags & 0x20) && vpdpt && pages >= 8192) {   /* 32 MiB or more, anonymous: a reservation */
		p = vm_new(pages * 4096, prot_mode(prot)); if (!p) return E(ENOMEM); return (i64)p;
	}
	if (!(flags & 0x30) && vpdpt && pages >= 256 && f >= 0 && f < MAX_FD && lent_fd(f) && !(off & 4095) && off < FD(f).size && (p = vm_new(pages * 4096, prot_mode(prot)))) {   /* a file of the cache: its pages, lent */
		u64 k = FD(f).size - off; if (k > n) k = n;
		if (!vm_lend(p, (u64)FD(f).data + off, k, prot_mode(prot))) { vm_free(p, pages * 4096); return E(ENOMEM); }
		return (i64)p;
	}
	if (flags & 0x10) { int r = reg_of(addr); if (r < 0 || addr + pages * 4096 > reg[r].at + reg[r].pages * 4096) return E(ENOMEM); p = addr; prot_reset(p, pages); zero((void *)p, pages * 4096); }
	else { p = mem_get(pages); if (!p) return E(ENOMEM); }
	/* A shared file to run code from (2026-12-23, ORC in GStreamer maps its own twice: once to write, once to run): here each
	 * mapping would be a copy of its own and it ran zeros. Refused, it takes plain memory. */
	if (!(flags & 0x20) && (flags & 1) && (prot & 4) && f >= 0 && f < MAX_FD && FD(f).kind == F_FILE && !FD(f).shm) return E(EPERM);
	if (!(flags & 0x20) && (flags & 1) && f >= 0 && f < MAX_FD && FD(f).shm && !(flags & 0x10)) {   /* memfd, shared: its own pages, the same for every process */
		mem_put(p, pages); if ((off & 4095) || off + n > FD(f).cap) return E(EINVAL);
		shm_map(FD(f).shm - 1, pr[cp].pid, 1); return (i64)(FD(f).data + off);
	}
	if (!(flags & 0x20) && f >= 0 && f < MAX_FD && FD(f).kind == F_FB) { if (!(flags & 0x10)) mem_put(p, pages); return (i64)K->boot_info()->framebuffer; }
	if (!(flags & 0x20)) {
		if (f < 0 || f >= MAX_FD || FD(f).kind != F_FILE) { if (!(flags & 0x10)) mem_put(p, pages); return E(EBADF); }
		if (off < FD(f).size) { u64 k = FD(f).size - off; if (k > n) k = n; move((void *)p, FD(f).data + off, k); }
	}
	if (prot_mode(prot) != 2) prot_set(p, pages, prot_mode(prot));   /* 2026-12-12: PROT_NONE and read-only hold */
	return (i64)p;
}
static i64 sys_mremap(u64 old, u64 on, u64 nn, u64 flags) {
	u64 op = (on + 4095) / 4096, np = (nn + 4095) / 4096;
	if (vm_is(old)) {   /* a reservation: its pages carried to a new one */
		int k = shm_of(old);   /* memfd: already all there, the same pages for every process (Wayland's pixel pools grow so: 2026-12-15) */
		if (k >= 0) return old + np * 4096 <= shm_t[k].at + (1ull << 30) ? (i64)old : E(ENOMEM);
		int i = vm_find(old); if (i < 0) return E(EFAULT);
		if (np <= op) { if (np < op) vm_free(old + np * 4096, (op - np) * 4096); return (i64)old; }
		if (vr[i].at + vr[i].len == old + op * 4096 && vm_free_at(old + op * 4096, old + np * 4096) && old + np * 4096 <= VTOP) { vr[i].len += (np - op) * 4096; return (i64)old; }   /* room after it: grows in place */
		if (!(flags & 1)) return E(ENOMEM);
		u32 mode = vr[i].mode; u64 p = vm_new(np * 4096, mode); if (!p) return E(ENOMEM);
		for (u64 k = 0; k < op; k++) { u64 *a = vm_pte(old + k * 4096, 0); if (!a || !(*a & 0x201)) continue; u64 *b = vm_pte(p + k * 4096, 1); if (!b) break; *b = *a; *a = 0; invlpg(old + k * 4096); }
		vm_free(old, op * 4096); return (i64)p;
	}
	if (reg_of(old) < 0) return E(EFAULT);
	if (np <= op) { if (np < op) mem_put(old + np * 4096, op - np); return (i64)old; }
	if (!(flags & 1)) return E(ENOMEM);
	u64 p = mem_get(np); if (!p) return E(ENOMEM);
	prot_reset(old, op); move((void *)p, (void *)old, op * 4096); mem_put(old, op); return (i64)p;
}
/* ---- Sockets: TCP over RED.MOD (at most RED_SOCKETS at once), DNS questions answered with its resolver ---- */
enum { EPIPE_ = 32, EAFNOSUPPORT = 97, EPROTONOSUPPORT = 93, ENETDOWN = 100, ENETUNREACH = 101, ENOTCONN = 107, ETIMEDOUT = 110, ECONNREFUSED = 111, ENOTSOCK = 88 };
static int red_ready(void) { if (!R) { R = (struct Red *)K->find("red"); if (!R) { K->run("red", ""); R = (struct Red *)K->find("red"); } } return R && R->magic == RED_MAGIC; }
static u16 sw16(u16 v) { return (u16)(v >> 8 | v << 8); }
static u32 sw32(u32 v) { return __builtin_bswap32(v); }
static void ipstr(u32 ip, char *o) { u32 k = 0; for (int s = 24; s >= 0; s -= 8) { u32 b = (ip >> s) & 255; if (b >= 100) o[k++] = (char)('0' + b / 100); if (b >= 10) o[k++] = (char)('0' + b / 10 % 10); o[k++] = (char)('0' + b % 10); if (s) o[k++] = '.'; } o[k] = 0; }
static struct F *sockf(i64 i) { return i >= 0 && i < MAX_FD && (FD(i).kind == F_TCP || FD(i).kind == F_UDP) ? &FD(i) : 0; }
static i64 sys_socket(i64 dom, i64 type) {
	if (dom != 2) return E(EAFNOSUPPORT);
	u32 t = (u32)type & 15; if (t != 1 && t != 2) return E(EPROTONOSUPPORT);
	if (!red_ready()) return E(ENETDOWN);
	int i = new_fd(); if (i < 0) return E(EMFILE);
	struct F *f = &FD(i); u64 p = mem_get0(16); if (!p) return E(ENOMEM);
	f->kind = t == 1 ? F_TCP : F_UDP; f->write = 1; f->data = (u8 *)p; f->cap = 65536; f->sock = -1; f->nb = (type & 04000) != 0;
	return i;
}
/* RED's waiting calls (connecting, resolving) go to tasks of their own (2026-11-21: without network the browser
 * froze 15 s at each try, keys and all); one at a time, as RED is shared. The program sees EINPROGRESS / EAGAIN. */
static volatile u32 helpers, net_lock;
/* 2026-12-16 (the HP: El Mundo's 98 connections took 78 s one after another): RED connects several at once (each
 * waits on its own state); up to 8 here. DNS questions stay one at a time: RED has one place for them. */
#define NET_AT_ONCE 8
static void net_take(void) { for (;;) { if (__atomic_add_fetch(&net_lock, 1u, __ATOMIC_ACQUIRE) <= NET_AT_ONCE) return; __atomic_sub_fetch(&net_lock, 1u, __ATOMIC_RELEASE); K->dormir(5); } }
static void net_give(void) { __atomic_sub_fetch(&net_lock, 1u, __ATOMIC_RELEASE); }
static volatile u32 dns_lock;
static void conn_task(void *arg) {
	struct F *f = arg; char host[16]; ipstr(f->ip, host);
	u64 tc = K->ticks(); net_take(); int s = R->conectar(host, f->port); net_give(); tm_conn_ms += K->ticks() - tc; tm_conn_n++;
	if (s < 0) { f->cerr = 111; e9("[linux: conectar "); e9(host); e9(": "); e9(R->error); e9("]\n"); } else f->sock = s;
	f->busy = 0; __atomic_sub_fetch(&helpers, 1, __ATOMIC_SEQ_CST);
}
static void wait_a_bit(void);
static i64 sys_connect(i64 i, const u8 *sa) {
	struct F *f = sockf(i); if (!f) return E(ENOTSOCK);
	if (*(const u16 *)sa != 2) return E(EAFNOSUPPORT);
	f->port = sw16(*(const u16 *)(sa + 2)); f->ip = sw32(*(const u32 *)(sa + 4)); move(f->peer, sa, 16);
	if (f->kind == F_UDP) return 0;
	if (f->sock >= 0) return 0;
	if (f->busy) return E(114);                                 /* EALREADY */
	if (f->nb) {                                                /* in a task: the program goes on meanwhile */
		/* No task free: the other threads go on until there is one (2026-12-25: connecting here stopped them all). */
		for (u64 t0 = lx_ticks(); lx_ticks() - t0 < 15000;) {
			f->busy = 1; f->cerr = 0; __atomic_add_fetch(&helpers, 1, __ATOMIC_SEQ_CST);
			if (K->tarea(conn_task, f, 16) >= 0) { e9("[linux: conectando en otra tarea]\n"); return E(115); }   /* EINPROGRESS */
			f->busy = 0; __atomic_sub_fetch(&helpers, 1, __ATOMIC_SEQ_CST);
			wait_a_bit(); if (sockf(i) != f || f->kind != F_TCP) return E(EBADF);
			if (f->sock >= 0) return 0;
			if (f->busy) return E(114);
		}
	}
	char host[16]; ipstr(f->ip, host);
	u64 tc = K->ticks(); net_take(); int s = R->conectar(host, f->port); net_give(); tm_conn_ms += K->ticks() - tc; tm_conn_n++;
	if (s < 0) { e9("[linux: conectar "); e9(host); e9(": "); e9(R->error); e9("]\n"); return E(ECONNREFUSED); }
	f->sock = s; return 0;
}
/* Servers (2026-12-12, RED version 4): bind keeps the port, listen asks RED to answer on it, accept takes the
 * connections that came in (waiting for one unless the socket does not wait). */
static void wait_a_bit(void);
static u32 next_lport = 50000;
static i64 sys_bind(i64 i, const u8 *sa) {
	struct F *f = sockf(i); if (!f) return E(ENOTSOCK);
	if (*(const u16 *)sa != 2) return E(EAFNOSUPPORT);
	u32 p = sw16(*(const u16 *)(sa + 2));
	if (p) for (u32 o = 1; o < MAX_OFD; o++) if (&ofd[o] != f && ofd[o].kind == f->kind && ofd[o].lport == p) return E(98);   /* EADDRINUSE */
	f->lport = p; return 0;
}
static i64 sys_listen(i64 i) {
	struct F *f = sockf(i); if (!f) return E(ENOTSOCK);
	if (f->kind != F_TCP || f->sock >= 0) return E(EINVAL);
	if (f->lis) return 0;
	if (R->version < 4 || !R->escuchar) { e9("[linux: RED no sabe escuchar]\n"); return E(95); }
	if (!f->lport) f->lport = next_lport++;
	if (R->escuchar(f->lport) < 0) return E(98);
	f->lis = 1; return 0;
}
__attribute__((minsize)) static i64 sys_accept(i64 i, u8 *sa, u32 *salen, u64 flags) {
	struct F *f = sockf(i); if (!f) return E(ENOTSOCK);
	if (!f->lis) return E(EINVAL);
	u32 ip = 0, rp = 0; int s;
	while ((s = R->aceptar(f->lport, 1, &ip, &rp)) < 0) { if (f->nb) return E(EAGAIN); wait_a_bit(); }
	int n = new_fd(); if (n < 0) { R->cerrar(s); return E(EMFILE); }
	struct F *c = &FD(n); u64 p = mem_get0(16); if (!p) { R->cerrar(s); fd_close(n); return E(ENOMEM); }
	f = &FD(i);
	c->kind = F_TCP; c->write = 1; c->data = (u8 *)p; c->cap = 65536; c->sock = s; c->nb = (flags & 04000) != 0; c->ip = ip; c->port = rp; c->lport = f->lport;
	zero(c->peer, 16); *(u16 *)c->peer = 2; *(u16 *)(c->peer + 2) = sw16((u16)rp); *(u32 *)(c->peer + 4) = sw32(ip);
	if (flags & 02000000) pr[cp].cx[n] = 1;
	if (sa && salen) { u32 k = *salen < 16 ? *salen : 16; move(sa, c->peer, k); *salen = 16; }
	return n;
}
static void tcp_fill(struct F *f) {
	if (f->sock < 0 || f->closed) return;
	if (f->pos == f->size) f->pos = f->size = 0;
	if (f->size < f->cap) { int r = R->recibir(f->sock, f->data + f->size, (u32)(f->cap - f->size)); if (r > 0) { f->size += (u64)r; tm_rx_b += (u64)r; } else if (r < 0) f->closed = 1; }
}
static int sock_in(struct F *f) { if (f->kind == F_TCP && f->lis) return R->aceptar(f->lport, 0, 0, 0) >= 0; if (f->kind == F_TCP) { tcp_fill(f); return f->pos < f->size || f->closed; } return f->dn > 0; }
static void escape_check(void);
/* ---- Threads (2026-12-04, for Java): all in this one kernel task, taking turns inside the calls ----
 * A thread gives way when it waits (futex, sleep, network, poll), at sched_yield, and at any call after 10 ms of
 * running. The kernel's tasks do not keep FS (the program's TLS), so the program's threads cannot be kernel tasks
 * until the kernel does (user: kernel last). */
#define MAX_TH 256   /* 2026-12-15: WebKit runs three processes with many threads each */
#define KST_PAGES 16
enum { T_FREE, T_READY, T_WAIT, T_SLEEP, T_DEAD };
static struct T { u32 state, tid, bits, p, ss_fl, sus; u64 mask, smask, pend, ss_sp, ss_size; u32 *fut; u64 ksp, ktop, kst, fs, ctid, until, t0; i64 res; } th[MAX_TH];
static u32 cur, last_tid;
/* One thread can ask to go first (fb0's ioctl 0x5304; 2026-12-25, the browser's pointer): when its sleep is over it runs at
 * once, a moment, and the turn goes back to the one it interrupted, with the time that one had already used. */
static u32 hur, hur_tid, hur_back; static u64 hur_t0, keep_t0;
static void go(u32 i) {
	struct T *o = &th[cur], *n = &th[i];
	cur = i; set_proc(n->p); lx_ktop = n->ktop; lx_xsa = xsave_on ? n->kst : 0; wrmsr(0xC0000100, n->fs); n->t0 = keep_t0 ? keep_t0 : lx_ticks(); keep_t0 = 0;
	lx_swap(&o->ksp, n->ksp);
}
static void th_timeouts(void) {
	u64 now = lx_ticks();
	for (u32 i = 0; i < MAX_TH; i++) { struct T *t = &th[i]; if ((t->state == T_WAIT || t->state == T_SLEEP) && t->until && now >= t->until) { t->res = t->state == T_WAIT ? E(ETIMEDOUT) : 0; t->state = T_READY; t->fut = 0; } }
}
static int th_other(void) { for (u32 k = 1; k < MAX_TH; k++) { u32 i = (cur + k) % MAX_TH; if (th[i].state == T_READY) return (int)i; } return -1; }
static int hur_due(void) {
	struct T *t = &th[hur]; if (!hur_tid) return 0;
	if (t->tid != hur_tid || t->state == T_FREE || t->state == T_DEAD) { hur_tid = hur_back = 0; return 0; }
	if (cur == hur) return 0;
	if (t->state == T_SLEEP && t->until && lx_ticks() >= t->until) { t->res = 0; t->fut = 0; t->state = T_READY; }
	return t->state == T_READY;
}
static void hur_go(void) { hur_back = cur + 1; hur_t0 = th[cur].t0; go(hur); }
/* The running thread has stopped (waiting, sleeping or ended): another runs, or the CPU rests until one can. */
static void th_block(void) {
	for (;;) {
		th_timeouts();
		if (th[cur].state == T_READY) return;
		if (hur_tid && cur == hur && hur_back) { u32 b = hur_back - 1; hur_back = 0; if (th[b].state == T_READY) { keep_t0 = hur_t0; go(b); return; } }
		int i = th_other(); if (hur_due()) { hur_back = i >= 0 ? (u32)i + 1 : 0; hur_t0 = 0; i = (int)hur; }
		if (i >= 0) { go((u32)i); return; }
		K->dormir(1); escape_check();
	}
}
/* The running thread can go on, but another ready one goes first: 1 if one ran. */
static int th_yield(void) { if (nlive < 2) return 0; th_timeouts(); if (hur_due()) { hur_go(); return 1; } int i = th_other(); if (i < 0) return 0; go((u32)i); return 1; }
static i64 futex_wake(u32 *ua, u32 n, u32 bits) {
	i64 k = 0;
	for (u32 i = 0; i < MAX_TH && (u64)k < n; i++) { struct T *t = &th[i]; if (t->state == T_WAIT && t->fut == ua && (t->bits & bits)) { t->state = T_READY; t->res = 0; t->fut = 0; k++; } }
	return k;
}
static i64 sys_futex(u32 *ua, u32 op, u32 val, i64 a4, u32 *ua2, u32 val3) {
	u32 cmd = op & 127;
	if (cmd == 0 || cmd == 9) {                                      /* WAIT, WAIT_BITSET */
		if (cmd == 9 && !val3) return E(EINVAL);
		if (__atomic_load_n(ua, __ATOMIC_SEQ_CST) != val) return E(EAGAIN);
		u64 until = 0; const u64 *ts = (const u64 *)a4;
		if (ts) {
			u64 ms = ts[0] * 1000 + (ts[1] + 999999) / 1000000;
			if (cmd == 0) until = lx_ticks() + ms;                       /* relative */
			else if (op & 256) { u64 now = now_ms(); until = lx_ticks() + (ms > now ? ms - now : 0); }   /* absolute, realtime */
			else until = ms;                                             /* absolute, monotonic (= ticks) */
			if (!until) until = 1;
		}
		if (nlive < 2 && !until) return E(EAGAIN);                       /* alone: nobody could wake it (as before threads) */
		struct T *t = &th[cur]; t->fut = ua; t->bits = cmd == 9 ? val3 : ~0u; t->until = until; t->res = 0; t->state = T_WAIT;
		th_block(); return t->res;
	}
	if (cmd == 1 || cmd == 10) return futex_wake(ua, val, cmd == 10 ? val3 : ~0u);   /* WAKE, WAKE_BITSET */
	if (cmd == 3 || cmd == 4) {                                      /* REQUEUE, CMP_REQUEUE */
		if (cmd == 4 && __atomic_load_n(ua, __ATOMIC_SEQ_CST) != val3) return E(EAGAIN);
		i64 n = futex_wake(ua, val, ~0u), moved = 0; u64 lim = (u64)a4;
		for (u32 i = 0; i < MAX_TH && (u64)moved < lim; i++) if (th[i].state == T_WAIT && th[i].fut == ua) { th[i].fut = ua2; moved++; }
		return cmd == 4 ? n + moved : n;
	}
	if (cmd == 5) {                                                  /* WAKE_OP */
		u32 o = (val3 >> 28) & 15, c = (val3 >> 24) & 15, arg = (u32)((int)(val3 << 8) >> 20); int ca = (int)(val3 << 20) >> 20;   /* both signed, as Linux */
		if (o & 8) arg = 1u << (arg & 31);
		int old = (int)*ua2; u32 nv = (u32)old;
		switch (o & 7) { case 0: nv = arg; break; case 1: nv += arg; break; case 2: nv |= arg; break; case 3: nv &= ~arg; break; case 4: nv ^= arg; break; default: return E(ENOSYS); }
		*ua2 = nv;
		i64 n = futex_wake(ua, val, ~0u);
		int ok = c == 0 ? old == ca : c == 1 ? old != ca : c == 2 ? old < ca : c == 3 ? old <= ca : c == 4 ? old > ca : c == 5 ? old >= ca : 0;
		if (ok) n += futex_wake(ua2, (u32)a4, ~0u);
		return n;
	}
	return E(ENOSYS);
}
/* clone: a thread (CLONE_VM | CLONE_THREAD), or a process on the same memory (CLONE_VM, or vfork: the parent waits
 * until the child runs another program or ends). The child returns 0 on its own stack (or its parent's, vfork). */
__attribute__((minsize)) static i64 sys_clone(u64 flags, u64 sp, u32 *ptid, u32 *ctid, u64 tls) {
	int thread = (flags & 0x10100) == 0x10100;
	if (!thread && !(flags & 0x100)) return E(ENOSYS);              /* fork: the memory cannot be copied */
	u32 np = cp;
	if (!thread) { np = 1; while (np < MAX_P && pr[np].used) np++; if (np == MAX_P) { text("[linux: sin hueco de proceso]\n"); return E(EAGAIN); } }
	u32 i = 0; while (i < MAX_TH && th[i].state != T_FREE && th[i].state != T_DEAD) i++;
	if (i == MAX_TH) return E(EAGAIN);
	struct T *t = &th[i];
	if (!t->kst) { t->kst = mem_get0(KST_PAGES); if (!t->kst) return E(ENOMEM); }
	u64 top = t->kst + KST_PAGES * 4096;
	move((void *)(top - LX_FRAME), (void *)(lx_ktop - LX_FRAME), LX_FRAME);
	if (sp) *(u64 *)(top - 8) = sp;
	u64 *s = (u64 *)(top - LX_FRAME); *--s = (u64)lx_child; for (u32 k = 0; k < 6; k++) *--s = 0;
	t->ksp = (u64)s; t->ktop = top; t->tid = ++last_tid; t->fs = (flags & 0x80000) ? tls : th[cur].fs;
	t->ctid = (flags & 0x200000) ? (u64)ctid : 0; t->until = 0; t->fut = 0; t->res = 0; t->bits = 0;
	t->mask = th[cur].mask; t->sus = 0; t->pend = 0; t->ss_sp = t->ss_size = 0; t->ss_fl = 0;
	if (flags & 0x100000) *ptid = t->tid;
	if (flags & 0x1000000) *ctid = t->tid;
	t->p = np;
	if (!thread) {
		struct P *c = &pr[np], *me = &pr[cp];
		zero(c, sizeof *c); c->used = 1; c->pid = t->tid; c->ppid = me->pid;
		move(c->fdt, me->fdt, sizeof c->fdt); move(c->cx, me->cx, sizeof c->cx); move(c->exe, me->exe, sizeof c->exe); c->slo = me->slo; c->sst = me->sst; move(c->sa, me->sa, sizeof c->sa);
		for (u32 k = 0; k < MAX_FD; k++) if (c->fdt[k]) ofd[c->fdt[k]].refs++;
		c->vf = (flags & 0x4000) != 0;
	}
	pr[np].nth++;
	t->state = T_READY; nlive++;
	if (!thread && pr[np].vf) { struct T *me = &th[cur]; me->fut = &pr[np].vf; me->bits = ~0u; me->until = 0; me->res = 0; me->state = T_WAIT; while (pr[np].vf) { me->state = T_WAIT; me->fut = &pr[np].vf; th_block(); } }
	return t->tid;
}
/* exit of one thread while others go on: its tid word cleared and its joiner woken (CLONE_CHILD_CLEARTID). */
static void th_exit(void) {
	struct T *t = &th[cur];
	if (t->ctid && reg_of(t->ctid) >= 0) { *(u32 *)t->ctid = 0; futex_wake((u32 *)t->ctid, 1, ~0u); }
	t->state = T_DEAD; nlive--; pr[cp].nth--;
	th_block();
}
/* Threads waiting in poll and the like stay ready and look again at each turn. When a whole round found nothing (no
 * call began and no program ran since: idle_run), the CPU rests until the next interrupt (2026-12-20). */
static u32 idle_run;
static void wait_a_bit(void) {
	if (++idle_run > 3) { u32 n = 0; for (u32 i = 0; i < MAX_TH; i++) n += th[i].state == T_READY; if (idle_run > n) { idle_run = 0; K->dormir(1); } }
	if (!th_yield()) K->dormir(1);
	escape_check();
}
static i64 exit_code;
/* A process ends (exit, or a signal: wstatus as wait gives it): its threads, files and memory go, its parent is told.
 * The first one is the program itself: then everything ends. */
static void sig_post_proc(u32 n, int sig); static int sig_held(u32 n, int sig);
static void proc_gone(u32 n, u32 ws) {
	struct P *p = &pr[n];
	for (u32 i = 0; i < MAX_TH; i++) if (i != cur && th[i].p == n && th[i].state != T_FREE && th[i].state != T_DEAD) { th[i].state = T_DEAD; nlive--; }
	p->nth = 0;
	for (int i = 0; i < MAX_FD; i++) fd_close_in(n, i);
	mem_proc_back(p->pid); shm_proc_gone(p->pid);
	p->zombie = 1; p->status = ws;
	if (p->vf) { p->vf = 0; futex_wake(&p->vf, 1, ~0u); }
	int par = -1; for (u32 i = 0; i < MAX_P; i++) if (pr[i].used && !pr[i].zombie && pr[i].pid == p->ppid) par = (int)i;
	for (u32 i = 1; i < MAX_P; i++) if (pr[i].used && pr[i].ppid == p->pid) { if (pr[i].zombie) zero(&pr[i], sizeof pr[i]); else pr[i].ppid = 0; }   /* its children: nobody waits for them */
	if (par < 0) zero(p, sizeof *p);
	else { futex_wake(&pr[par].chld, MAX_TH, ~0u); if (pr[par].sa[17].h > 1 || sig_held((u32)par, 17)) sig_post_proc((u32)par, 17); }   /* SIGCHLD (2026-12-20) */
}
static void proc_end(u32 n, u32 ws) __attribute__((noreturn));
static void proc_end(u32 n, u32 ws) {
	if (n == 0) { exit_code = (ws & 127) ? 128 + (ws & 127) : (ws >> 8) & 255; lx_leave(exit_code); }
	proc_gone(n, ws);
	if (th[cur].p == n && th[cur].state != T_DEAD) { th[cur].state = T_DEAD; nlive--; }
	for (;;) th_block();
}
/* A signal for a thread (or a process: the first thread of it that does not block it) is kept as pending; a
 * thread waiting in a call wakes with EINTR. It is delivered when the thread next leaves a call (sig_async). */
#define SIGBIT(s) (1ull << ((s) - 1))
#define UNBLOCKABLE (SIGBIT(9) | SIGBIT(19))
static void sig_post(u32 i, int sig) {
	struct T *t = &th[i]; t->pend |= SIGBIT(sig);
	if ((t->state == T_WAIT || t->state == T_SLEEP) && !(t->mask & SIGBIT(sig))) { t->state = T_READY; t->fut = 0; t->res = E(4); }
}
static void sig_post_proc(u32 n, int sig) {
	int first = -1;
	for (u32 i = 0; i < MAX_TH; i++) if (th[i].p == n && th[i].state != T_FREE && th[i].state != T_DEAD) { if (first < 0) first = (int)i; if (!(th[i].mask & SIGBIT(sig))) { sig_post(i, sig); return; } }
	if (first >= 0) th[first].pend |= SIGBIT(sig);
}
static int proc_of(i64 pid) { for (u32 i = 0; i < MAX_P; i++) if (pr[i].used && !pr[i].zombie && (i64)pr[i].pid == pid) return (int)i; return -1; }
/* kill: the default action of the signal (no handlers run yet): most end the process; a few are ignored. */
static int sig_held(u32 n, int sig) { for (u32 i = 0; i < MAX_TH; i++) if (th[i].p == n && th[i].state != T_FREE && th[i].state != T_DEAD && !(th[i].mask & SIGBIT(sig))) return 0; return 1; }   /* every thread blocks it */
static i64 sys_kill(i64 pid, i64 sig) {
	int n = pid == 0 || pid == -1 ? (int)cp : proc_of(pid);
	if (n < 0) return E(3);                                           /* ESRCH */
	if (sig < 0 || sig > 64) return E(EINVAL);
	if (!sig) return 0;                                               /* only asks if it lives */
	if (sig != 9 && sig != 19 && sig_held((u32)n, (int)sig)) { sig_post_proc((u32)n, (int)sig); return 0; }   /* blocked: it waits, whatever its action (2026-12-20, signalfd) */
	if (sig != 9 && pr[n].sa[sig].h == 1) return 0;                   /* ignored */
	if (sig != 9 && pr[n].sa[sig].h > 1) { sig_post_proc((u32)n, (int)sig); return 0; }   /* its handler, at its next call */
	if (sig == 17 || sig == 18 || sig == 23 || sig == 28 || (sig >= 19 && sig <= 22)) return 0;   /* ignored / stops by default */
	if ((u32)n == cp || n == 0) proc_end((u32)n, (u32)sig);
	proc_gone((u32)n, (u32)sig);                                     /* another process: this thread goes on */
	return 0;
}
/* wait4 and waitid: a child that ended (pid -1 or 0: any). WNOHANG 1; waitid: WNOWAIT keeps it to be asked again. */
static i64 sys_wait(i64 pid, u32 *wst, u64 opt, u8 *info, int keep) {
	for (;;) {
		int any = 0;
		for (u32 i = 1; i < MAX_P; i++) {
			struct P *c = &pr[i];
			if (!c->used || c->ppid != pr[cp].pid || (pid > 0 && (i64)c->pid != pid)) continue;
			any = 1; if (!c->zombie) continue;
			i64 r = c->pid;
			if (wst) *wst = c->status;
			if (info) { zero(info, 128); *(u32 *)info = 17; *(u32 *)(info + 8) = (c->status & 127) ? 2 : 1; *(u32 *)(info + 16) = c->pid; *(u32 *)(info + 24) = (c->status & 127) ? c->status & 127 : (c->status >> 8) & 255; }
			if (!keep) zero(c, sizeof *c);
			return r;
		}
		if (!any) return E(10);                                           /* ECHILD */
		if (opt & 1) { if (info) zero(info, 128); return 0; }
		struct T *me = &th[cur]; me->fut = &pr[cp].chld; me->bits = ~0u; me->until = 0; me->res = 0; me->state = T_WAIT; th_block();
	}
}
/* pipe2: a 64 KiB ring; reading waits while it is empty and someone can still write; writing, while it is full. */
static int pipe_new(void) {
	u32 q = 0; while (q < MAX_PIPE && pp[q].buf) q++;
	if (q == MAX_PIPE) return -1;
	u64 b = mem_get0(PIPE_CAP / 4096 + 2); if (!b) return -1;
	zero(&pp[q], sizeof pp[q]); pp[q].buf = (u8 *)b; pp[q].rec = (struct Rec *)(b + PIPE_CAP); return (int)q;
}
/* Two numbers on two new open files; on failure, nothing is left. */
static int two_fds(int *r, int *w) {
	*r = new_fd(); if (*r < 0) return 0;
	FD(*r).kind = F_NULL;                                              /* holds the number while the other is taken */
	*w = new_fd(); if (*w < 0) { fd_close(*r); return 0; }
	return 1;
}
static i64 sys_pipe(int *v, u64 flags) {
	int r, w; if (!two_fds(&r, &w)) return E(EMFILE);
	int q = pipe_new(); if (q < 0) { fd_close(r); fd_close(w); return E(ENOMEM); }
	pp[q].rd = pp[q].wr = 1;
	struct F *fr = &FD(r), *fw = &FD(w);
	fr->kind = fw->kind = F_PIPE; fr->rp = fw->wp = (u32)q + 1; fw->write = 1; fr->nb = fw->nb = (flags & 04000) != 0;
	if (flags & 02000000) pr[cp].cx[r] = pr[cp].cx[w] = 1;
	v[0] = r; v[1] = w; return 0;
}
/* socketpair (2026-12-12, Java's NIO): two pipes crossed, each end reads one and writes the other. */
static i64 sys_socketpair(i64 dom, i64 type, int *v) {
	if (dom != 1) return E(97);
	int x, y; if (!two_fds(&x, &y)) return E(EMFILE);
	int a = pipe_new(), b = a >= 0 ? pipe_new() : -1;
	if (b < 0) { if (a >= 0) { mem_put((u64)pp[a].buf, PIPE_CAP / 4096 + 2); zero(&pp[a], sizeof pp[a]); } fd_close(x); fd_close(y); return E(ENOMEM); }
	pp[a].rd = pp[a].wr = pp[b].rd = pp[b].wr = 1;
	struct F *f = &FD(x), *g = &FD(y);
	f->kind = g->kind = F_PIPE; f->rp = g->wp = (u32)a + 1; f->wp = g->rp = (u32)b + 1; f->write = g->write = 1; f->nb = g->nb = (type & 04000) != 0;
	f->unx = g->unx = ((u32)type & 15) ? ((u32)type & 15) : 1;
	if (type & 02000000) pr[cp].cx[x] = pr[cp].cx[y] = 1;
	v[0] = x; v[1] = y; return 0;
}
static int pipe_in(struct F *f) { struct Pipe *q = &pp[f->rp - 1]; return q->n > 0 || !q->wr; }
static int pipe_out(struct F *f) { struct Pipe *q = &pp[f->wp - 1]; return q->n < PIPE_CAP || !q->rd; }
/* AF_UNIX: what is written goes with its descriptors; a SOCK_SEQPACKET end keeps each message whole. */
static i64 unx_write(struct F *f, const u8 *b, u64 n, const u16 *o, u32 no) {
	struct Pipe *q = &pp[f->wp - 1];
	int msg = f->unx != 1;
	if (msg && n > PIPE_CAP) return E(90);                               /* EMSGSIZE */
	for (;;) {
		if (!q->rd) { for (u32 k = 0; k < no; k++) ofd_unref(o[k]); return E(32); }
		if ((!msg || q->n + n <= PIPE_CAP) && q->rn < PIPE_REC && (q->n < PIPE_CAP || !n)) break;
		if (f->nb) { for (u32 k = 0; k < no; k++) ofd_unref(o[k]); return E(EAGAIN); }
		wait_a_bit();
	}
	u64 k = 0; while (k < n && q->n < PIPE_CAP) { q->buf[(q->r + q->n) % PIPE_CAP] = b[k++]; q->n++; }
	if (msg || no) { struct Rec *c = &q->rec[(q->rh + q->rn) % PIPE_REC]; zero(c, sizeof *c); c->at = q->wt; c->len = (u32)k; c->nfd = (u16)no; for (u32 j = 0; j < no; j++) c->o[j] = o[j]; q->rn++; }
	q->wt += k;
	return (i64)k;
}
static i64 unx_read(struct F *f, u8 *b, u64 n, u16 *o, u32 *no, u32 *trunc) {
	struct Pipe *q = &pp[f->rp - 1]; *no = 0; *trunc = 0;
	int msg = f->unx != 1;
	while (msg ? !q->rn : !q->n) { if (!q->wr) return 0; if (f->nb) return E(EAGAIN); wait_a_bit(); }
	u64 want = n, k = 0;
	if (msg) { struct Rec *c = &q->rec[q->rh]; want = c->len; }
	u64 take = want < n ? want : n;
	while (k < take && q->n) { b[k++] = q->buf[q->r]; q->r = (q->r + 1) % PIPE_CAP; q->n--; }
	if (msg) { u64 rest = want - k; if (rest) *trunc = 1; while (rest && q->n) { q->r = (q->r + 1) % PIPE_CAP; q->n--; rest--; } q->rt += want; }
	else q->rt += k;
	while (q->rn) {   /* the descriptors that came with what was read */
		struct Rec *c = &q->rec[q->rh];
		if (!msg && c->at >= q->rt) break;
		for (u32 j = 0; j < c->nfd; j++) { if (*no < 16) o[(*no)++] = c->o[j]; else ofd_unref(c->o[j]); }
		q->rh = (q->rh + 1) % PIPE_REC; q->rn--;
		if (msg) break;
	}
	return (i64)k;
}
static i64 pipe_read(struct F *f, u8 *b, u64 n) {
	if (f->unx) { u16 o[16]; u32 no, t; i64 r = unx_read(f, b, n, o, &no, &t); for (u32 j = 0; j < no; j++) ofd_unref(o[j]); return r; }
	struct Pipe *q = &pp[f->rp - 1];
	while (!q->n) { if (!q->wr) return 0; if (f->nb) return E(EAGAIN); wait_a_bit(); }
	u64 k = 0; while (k < n && q->n) { b[k++] = q->buf[q->r]; q->r = (q->r + 1) % PIPE_CAP; q->n--; }
	return (i64)k;
}
static i64 pipe_write(struct F *f, const u8 *b, u64 n) {
	if (f->unx) return unx_write(f, b, n, 0, 0);
	struct Pipe *q = &pp[f->wp - 1]; u64 k = 0;
	for (;;) {
		if (!q->rd) return k ? (i64)k : E(32);                          /* EPIPE */
		while (k < n && q->n < PIPE_CAP) { q->buf[(q->r + q->n) % PIPE_CAP] = b[k++]; q->n++; }
		if (k == n) return (i64)k;
		if (f->nb) return k ? (i64)k : E(EAGAIN);
		wait_a_bit();
	}
}
/* eventfd: reading takes the whole count (waiting while it is 0), writing adds to it. */
static i64 ev_read(struct F *f, u8 *b, u64 n) {
	if (n < 8) return E(EINVAL);
	while (!f->size) { if (f->nb) return E(EAGAIN); wait_a_bit(); }
	*(u64 *)b = f->size; f->size = 0; return 8;
}
static i64 tcp_send(struct F *f, const u8 *b, u64 n) {
	if (f->busy) return E(EAGAIN);
	if (f->sock < 0) return E(ENOTCONN);
	u64 done = 0, t = lx_ticks();
	while (done < n) {
		int r = R->enviar(f->sock, b + done, (u32)(n - done > 0x10000 ? 0x10000 : n - done));
		if (r < 0) return done ? (i64)done : E(EPIPE_);
		done += (u64)r;
		if (done == n || (f->nb && done)) break;
		if (f->nb) return E(EAGAIN);
		if (lx_ticks() - t > 30000) return done ? (i64)done : E(ETIMEDOUT);
		wait_a_bit();
	}
	return (i64)done;
}
static i64 tcp_recv(struct F *f, u8 *b, u64 n, u32 peek) {
	u64 t = lx_ticks();
	for (;;) {
		tcp_fill(f);
		if (f->pos < f->size) { u64 k = f->size - f->pos; if (k > n) k = n; move(b, f->data + f->pos, k); if (!peek) f->pos += k; return (i64)k; }
		if (f->busy) { if (f->nb) return E(EAGAIN); wait_a_bit(); continue; }
		if (f->closed || f->sock < 0) return 0;
		if (f->nb) return E(EAGAIN);
		if (lx_ticks() - t > 60000) return E(ETIMEDOUT);
		wait_a_bit();
	}
}
/* A DNS question to port 53: the answer, made here (A records from RED's resolver; others empty). */
__attribute__((minsize)) static void dns_answer(struct F *f, const u8 *q, u64 n) {
	if (n < 17 || n > 900 || f->dn >= 4) return;
	u8 rbuf[1024];
	char name[256]; u32 k = 0; u64 at = 12;
	while (at < n && q[at]) { u32 l = q[at++]; if (at + l > n || k + l + 2 > sizeof name) return; if (k) name[k++] = '.'; move(name + k, q + at, l); k += l; at += l; }
	name[k] = 0; at++; if (at + 4 > n) return;
	u32 qtype = (u32)q[at] << 8 | q[at + 1]; at += 4;
	u8 *r = rbuf; move(r, q, at);
	r[2] = 0x81; r[3] = 0x80; r[6] = r[7] = r[8] = r[9] = r[10] = r[11] = 0;
	u64 m = at;
	if (qtype == 1) {
		/* Answers kept 5 minutes (2026-12-16: 144 questions for some 60 names), and asked one at a time. */
		u32 ip = 0; u64 now = K->ticks(); int slot = -1; u64 oldest = ~0ull;
		if (cache_ready()) for (u32 i = 0; i < MAX_DNS; i++) { struct Dns *d = &CC->dns[i];
			if (d->ip && same(d->name, name) && now - d->t < 300000) { ip = d->ip; break; }
			if (d->t < oldest) { oldest = d->t; slot = (int)i; } }
		if (!ip) {
			u64 td = K->ticks();
			while (__atomic_exchange_n(&dns_lock, 1u, __ATOMIC_ACQUIRE)) K->dormir(2);
			if (CC) for (u32 i = 0; i < MAX_DNS; i++) if (CC->dns[i].ip && same(CC->dns[i].name, name) && K->ticks() - CC->dns[i].t < 300000) { ip = CC->dns[i].ip; break; }   /* another thread asked meanwhile */
			if (!ip) { ip = R->resolver(name); tm_dns_n++; if (ip && CC && slot >= 0 && len(name) < 120) { struct Dns *d = &CC->dns[slot]; move(d->name, name, len(name) + 1); d->ip = ip; d->t = K->ticks(); } }
			__atomic_store_n(&dns_lock, 0u, __ATOMIC_RELEASE);
			tm_dns_ms += K->ticks() - td;
		}
		if (ip) { static const u8 a[] = {0xc0, 0x0c, 0, 1, 0, 1, 0, 0, 0, 60, 0, 4}; move(r + m, a, 12); m += 12; r[m++] = (u8)(ip >> 24); r[m++] = (u8)(ip >> 16); r[m++] = (u8)(ip >> 8); r[m++] = (u8)ip; r[7] = 1; }
		else { r[3] = 0x83; e9("[linux: DNS sin respuesta: "); e9(name); e9("]\n"); }
	}
	u64 fl; __asm__ volatile("pushfq\npopq %0\ncli" : "=r"(fl) :: "memory");
	if (f->dn < 4) { move(f->data + f->dn * 1024, r, m); f->dlen[f->dn++] = (u32)m; }
	if (fl & 0x200) __asm__ volatile("sti" ::: "memory");
}
static struct DnsJob { struct F *f; u8 q[912]; u32 n; volatile u32 used; } jobs[8];
static void dns_task(void *arg) {
	struct DnsJob *j = arg;
	net_take(); dns_answer(j->f, j->q, j->n); net_give();
	__atomic_sub_fetch(&j->f->busy, 1, __ATOMIC_SEQ_CST); j->used = 0; __atomic_sub_fetch(&helpers, 1, __ATOMIC_SEQ_CST);
}
static i64 sys_sendto(i64 i, const u8 *b, u64 n, const u8 *sa) {
	struct F *f = sockf(i); if (!f) return E(ENOTSOCK);
	if (f->kind == F_TCP) return tcp_send(f, b, n);
	if (sa) move(f->peer, sa, 16);
	if (sw16(*(const u16 *)(f->peer + 2)) != 53) return E(ENETUNREACH);
	for (u64 t0 = lx_ticks(); n <= 900 && lx_ticks() - t0 < 15000;) {   /* no place or no task free: the other threads go on meanwhile (2026-12-25) */
	for (u32 k = 0; k < 8; k++) if (!jobs[k].used) {
		struct DnsJob *j = &jobs[k]; j->used = 1; j->f = f; j->n = (u32)n; move(j->q, b, n);
		__atomic_add_fetch(&f->busy, 1, __ATOMIC_SEQ_CST); __atomic_add_fetch(&helpers, 1, __ATOMIC_SEQ_CST);
		if (K->tarea(dns_task, j, 16) >= 0) return (i64)n;
		__atomic_sub_fetch(&f->busy, 1, __ATOMIC_SEQ_CST); __atomic_sub_fetch(&helpers, 1, __ATOMIC_SEQ_CST); j->used = 0; break;
	}
	wait_a_bit(); if (sockf(i) != f || f->kind != F_UDP) return E(EBADF);
	}
	net_take(); dns_answer(f, b, n); net_give(); return (i64)n;
}
static i64 sys_recvfrom(i64 i, u8 *b, u64 n, u64 flags, u8 *sa, u32 *sl) {
	struct F *f = sockf(i); if (!f) return E(ENOTSOCK);
	if (f->kind == F_TCP) { i64 r = tcp_recv(f, b, n, (flags & 2) != 0); if (r >= 0 && sa && sl && *sl >= 16) { move(sa, f->peer, 16); *sl = 16; } return r; }
	if (!f->dn) return E(EAGAIN);
	u64 k = f->dlen[0]; if (k > n) k = n; move(b, f->data, k);
	f->dn--; for (u32 j = 0; j < f->dn; j++) { move(f->data + j * 1024, f->data + (j + 1) * 1024, f->dlen[j + 1]); f->dlen[j] = f->dlen[j + 1]; }
	if (sa && sl && *sl >= 16) { move(sa, f->peer, 16); *sl = 16; }
	return (i64)k;
}
static short fd_ready(struct F *f, short ev);
/* An epoll number is readable when one of the numbers it watches is ready for what it watches (2026-12-15:
 * glib polls the epoll of the Wayland server WPE runs, and never saw its messages). */
static int ep_any(struct F *f, int depth) {
	struct EpE { int fd; u32 ev; u64 data; } *t = (void *)f->data;
	if (depth > 3 || !t) return 0;
	for (u64 i = 0; i < f->size; i++) {
		if (t[i].fd < 0 || t[i].fd >= MAX_FD || !FD(t[i].fd).kind || !(t[i].ev & 0x3FFFFFFF)) continue;
		struct F *g = &FD(t[i].fd);
		short r = g->kind == 13 ? (ep_any(g, depth + 1) ? 1 : 0) : fd_ready(g, (short)(t[i].ev & 5));
		if (r & (short)(t[i].ev | 8 | 16)) return 1;
	}
	return 0;
}
/* What an open file is ready for, as poll's revents (IN 1, OUT 4, ERR 8, HUP 16) for the events asked. */
static int sig_waits(u64 set);
static short fd_ready(struct F *f, short ev) {
	short rv = 0;
	if (f->kind == F_TCP || f->kind == F_UDP) { if ((ev & 1) && sock_in(f)) rv |= 1; if ((ev & 4) && (f->kind == F_UDP || f->sock >= 0)) rv |= 4; if (f->kind == F_TCP && !f->busy && f->cerr) rv |= 8 | (ev & 4); if (f->kind == F_TCP && f->closed && f->pos >= f->size) rv |= 16; }
	else if (f->kind == F_CON) { if ((ev & 1) && line_at < line_n) rv |= 1; rv |= ev & 4; }
	else if (f->kind == F_PIPE) { if (f->rp && pipe_in(f)) rv |= pp[f->rp - 1].n ? (ev & 1) : 16 | (ev & 1); if (f->wp && pipe_out(f)) rv |= pp[f->wp - 1].rd ? (ev & 4) : 8; }
	else if (f->kind == F_EVENT) rv = (f->size ? ev & 1 : 0) | (ev & 4);
	else if (f->kind == F_INOT) rv = ((struct Ino *)f->data)->qn ? ev & 1 : 0;
	else if (f->kind == F_TIMER) rv = f->pos && lx_ticks() >= f->pos ? ev & 1 : 0;
	else if (f->kind == F_SIGFD) rv = sig_waits(f->size) >= 0 ? ev & 1 : 0;
	else if (f->kind == F_PIDFD) rv = pid_there((u32)f->size) == 1 ? 0 : ev & 1;
	else if (f->kind == F_EPOLL) rv = (ev & 1) && ep_any(f, 0) ? 1 : 0;
	else rv = ev & 5;
	return rv;
}
/* epoll (2026-12-12, Java's NIO selectors): watched numbers with their events and data, asked as poll does
 * (level-triggered; EPOLLONESHOT turns one off after it fires). */
struct EpE { int fd; u32 ev; u64 data; };
static i64 sys_epoll_ctl(int ep, int op, int fd, const u8 *e) {
	if (ep < 0 || ep >= MAX_FD || FD(ep).kind != F_EPOLL) return E(EINVAL);
	if (fd < 0 || fd >= MAX_FD || !FD(fd).kind) return E(EBADF);
	struct F *f = &FD(ep); struct EpE *t = (struct EpE *)f->data; u64 n = f->size, k = 0;
	while (k < n && t[k].fd != fd) k++;
	if (op == 1) { if (k < n) return E(EEXIST); if (n >= f->cap / sizeof *t) return E(ENOMEM); t[n].fd = fd; t[n].ev = *(const u32 *)e; t[n].data = *(const u64 *)(e + 4); f->size = n + 1; return 0; }
	if (k == n) return E(ENOENT);
	if (op == 2) { t[k] = t[n - 1]; f->size = n - 1; return 0; }
	if (op == 3) { t[k].ev = *(const u32 *)e; t[k].data = *(const u64 *)(e + 4); return 0; }
	return E(EINVAL);
}
static i64 sys_epoll_wait(int ep, u8 *out, i64 max, i64 ms) {
	if (ep < 0 || ep >= MAX_FD || FD(ep).kind != F_EPOLL) return E(EINVAL);
	if (max <= 0) return E(EINVAL);
	u64 s = lx_ticks();
	for (;;) {
		struct F *f = &FD(ep); struct EpE *t = (struct EpE *)f->data; i64 k = 0;
		for (u64 i = 0; i < f->size && k < max;) {
			if (t[i].fd < 0 || t[i].fd >= MAX_FD || !FD(t[i].fd).kind) { t[i] = t[f->size - 1]; f->size--; continue; }   /* closed: no longer watched */
			short r = (t[i].ev & 0x3FFFFFFF) ? fd_ready(&FD(t[i].fd), (short)(t[i].ev & 5)) : 0;
			r &= (short)(t[i].ev | 8 | 16);
			if (r) { *(u32 *)(out + k * 12) = (u32)r; *(u64 *)(out + k * 12 + 4) = t[i].data; k++; if (t[i].ev & (1u << 30)) t[i].ev &= 1u << 30; }
			i++;
		}
		if (k || ms == 0 || (ms > 0 && lx_ticks() - s >= (u64)ms)) return k;
		wait_a_bit();
	}
}
/* rename (2026-12-12): the disk has no renaming, so the file is written under the new name and the old one
 * goes; files open by the old name follow it. Folders are not moved (EXDEV, as across disks). */
__attribute__((noinline, minsize)) static i64 sys_rename2(const char *a, const char *b) {
	{ nofol = 1; const char *x = path(a); nofol = 1; const char *y = path(b); int ra = is_ram(x), rb = is_ram(y);
	  if (ra || rb) {
		if (ra != rb) return E(18);   /* EXDEV */
		static char p[256], q[256]; move(p, x, len(x) + 1); move(q, y, len(y) + 1);
		if (same(p, q)) return 0;
		for (u32 o = 1; o < MAX_OFD; o++) if (ofd[o].kind == F_FILE && ofd[o].ram && same(ofd[o].name, p)) flush(&ofd[o]);
		int e = rf_find(p); if (e < 0) e = rf_link(p);
		if (e < 0) {   /* a folder: every name under it */
			if (!rf_isdir(p)) return E(ENOENT);
			u64 k = len(p), m = len(q);
			for (u32 i = 0; i < MAX_RF; i++) if (rf[i].used && (same(rf[i].name, p) || (pre(rf[i].name, p) && rf[i].name[k] == '/'))) {
				u64 rest = len(rf[i].name + k); if (m + rest > 255) continue; char t[256]; move(t, q, m); move(t + m, rf[i].name + k, rest + 1); move(rf[i].name, t, m + rest + 1); }
			return 0;
		}
		int old = rf_find(q); if (old < 0) old = rf_link(q); if (old >= 0) rf_del(old);
		move(rf[e].name, q, len(q) + 1);
		for (u32 o = 1; o < MAX_OFD; o++) if (ofd[o].kind == F_FILE && ofd[o].ram && same(ofd[o].name, p)) move(ofd[o].name, q, len(q) + 1);
		return 0;
	  } }
	char p[100], q[100]; const char *x = path(a); u64 n = len(x); if (n > 95) return E(36); move(p, x, n + 1);
	const char *y = path(b); u64 m = len(y); if (m > 95) return E(36); move(q, y, m + 1);
	if (same(p, q)) return 0;
	for (u32 o = 1; o < MAX_OFD; o++) if (ofd[o].kind == F_FILE && same(ofd[o].name, p)) flush(&ofd[o]);
	int e = find(p); if (e < 0) return is_dir(p) ? E(18) : E(ENOENT);
	struct F t; zero(&t, sizeof t); if (!load(&t, e)) { if (t.data) mem_put((u64)t.data, t.cap / 4096); return E(EIO); }
	dc_drop_name(p); dc_drop_name(q);
	int ok = (u64)t.data + t.size <= 0x100000000ull && D->escribir(q, t.data, t.size) && D->borrar(p);
	mem_put((u64)t.data, t.cap / 4096);
	if (!ok) return E(EIO);
	for (u32 o = 1; o < MAX_OFD; o++) if (ofd[o].kind == F_FILE && same(ofd[o].name, p)) move(ofd[o].name, q, m + 1);
	return 0;
}
COLD i64 sys_rename(const char *a, const char *b) {
	i64 r = sys_rename2(a, b); if (r || !ino_n) return r;
	char p[256]; nofol = 1; const char *x = path(a); move(p, x, len(x) + 1); nofol = 1; x = path(b);
	u32 d = rf_isdir(x) ? 0x40000000 : 0; ino_cookie++; notify2(p, 0x40 | d, ino_cookie); notify2(x, 0x80 | d, ino_cookie); return 0;
}
static i64 sys_poll(u8 *p, i64 nfds, i64 timeout_ms) {
	u64 s = lx_ticks();
	for (;;) {
		i64 ready = 0;
		for (i64 k = 0; k < nfds; k++) {
			int i = *(int *)(p + k * 8); short ev = *(short *)(p + k * 8 + 4), rv = 0;
			if (i >= 0 && i < MAX_FD && FD(i).kind) {
				rv = fd_ready(&FD(i), ev);
			} else if (i >= 0) rv = 32;
			*(short *)(p + k * 8 + 6) = rv; if (rv) ready++;
		}
		if (ready || timeout_ms == 0 || (timeout_ms > 0 && lx_ticks() - s >= (u64)timeout_ms)) return ready;
		wait_a_bit();
	}
}
/* Minimising (2026-12-23, user: the browser only had the X). The program goes on (its music too) without the screen, the keys
 * or the mouse, which are then of whoever is in front: fb0's ioctls 0x5301 (can it?), 0x5302 (put away), 0x5303 (in front?). */
static struct MinimoVentana *my_window(void) {
	struct Minimo *m = (struct Minimo *)K->find("ventana.min"); int t = K->tarea_actual();
	if (m && m->magic == MINIMO_MAGIC) for (u32 i = 0; i < MINIMO_MAX; i++) if (m->v[i].estado && m->v[i].tarea == t) return &m->v[i];
	return 0;
}
__attribute__((noinline, minsize)) static i64 min_ioctl(u64 req) {
	struct MinimoVentana *w = my_window(); if (!w) return req == 0x5303;
	if (req == 0x5302) { hidden = 1; K->publish("linux.escondido", 1); w->estado = 2; return 1; }
	if (req == 0x5303 && hidden) {
		if (w->estado != 1) return 0;
		while (K->trykey() >= 0) {}
		if (SCAN) scan_tail = esc_tail = SCAN->head & 63;
		hidden = 0; K->publish("linux.escondido", 0);
	}
	return 1;
}
/* Linux's fbdev: the size and layout of the screen (32-bit xRGB). */
static i64 fb_ioctl(u64 req, u8 *a) {
	const struct BootInfo *bi = K->boot_info();
	if (req >= 0x5301 && req <= 0x5303) return min_ioctl(req);
	if (req == 0x5304) { hur = cur; hur_tid = th[cur].tid; hur_back = 0; return 1; }
	if (req == 0x4600) { u32 *v = (u32 *)a; zero(v, 160); v[0] = v[2] = bi->width; v[1] = v[3] = bi->height; v[6] = bi->bpp; v[8] = 16; v[9] = 8; v[11] = 8; v[12] = 8; v[14] = 0; v[15] = 8; v[17] = 24; return 0; }
	if (req == 0x4602) { zero(a, 80); move(a, "Sistema IA", 10); *(u64 *)(a + 16) = bi->framebuffer; *(u32 *)(a + 24) = bi->pitch * bi->height; *(u32 *)(a + 36) = 2; *(u32 *)(a + 48) = bi->pitch; return 0; }
	if (req == 0x4601 || req == 0x4606 || req == 0x4611) return 0;
	return E(EINVAL);
}
/* ---- Delivering a signal: Linux's frame on the program's stack (2026-12-12) ----
 * Below the red zone (or on the thread's alternate stack, SA_ONSTACK): the FPU state, then the return address
 * (the restorer, which calls rt_sigreturn), ucontext_t and siginfo_t; the handler gets (sig, &info, &uc) and may
 * change uc's registers, which rt_sigreturn then takes as they are (Java moves the pc to its stubs that way). */
static u64 lx_cs, lx_ss, st_faults;
static struct Ctx rctx __attribute__((aligned(16)));
static void fx_clean(u8 *fx) { zero(fx, 512); *(u16 *)fx = 0x37F; *(u32 *)(fx + 24) = 0x1F80; }
__attribute__((minsize)) static int sig_deliver(struct Ctx *c, int sig, int code, u64 addr, int forced) {
	struct SA *a = &pr[cp].sa[sig]; struct T *t = &th[cur];
	if (a->h <= 1 || (forced && (t->mask & SIGBIT(sig)))) return 0;   /* a fault with no handler, or blocked: fatal */
	u64 sp = c->rsp - 128;
	int onalt = t->ss_sp && c->rsp > t->ss_sp && c->rsp <= t->ss_sp + t->ss_size;
	if ((a->fl & 0x08000000) && t->ss_sp && !onalt) sp = t->ss_sp + t->ss_size;
	sp = (sp - 512) & ~63ull; u8 *fx = (u8 *)sp; move(fx, c->fx, 512);
	sp = ((sp - (8 + 936 + 128)) & ~15ull) - 8;
	u64 *ret = (u64 *)sp; u8 *uc = (u8 *)(sp + 8), *si = uc + 936;
	zero(uc, 936 + 128);
	*ret = (a->fl & 0x04000000) ? a->rest : 0;
	*(u64 *)(uc + 16) = t->ss_sp; *(u32 *)(uc + 24) = onalt ? 1 : t->ss_sp ? 0 : 2; *(u64 *)(uc + 32) = t->ss_size;
	u64 *g = (u64 *)(uc + 40);
	g[0] = c->r8; g[1] = c->r9; g[2] = c->r10; g[3] = c->r11; g[4] = c->r12; g[5] = c->r13; g[6] = c->r14; g[7] = c->r15;
	g[8] = c->rdi; g[9] = c->rsi; g[10] = c->rbp; g[11] = c->rbx; g[12] = c->rdx; g[13] = c->rax; g[14] = c->rcx; g[15] = c->rsp;
	g[16] = c->rip; g[17] = c->rflags; g[18] = 0x33 | 0x2bull << 48; g[19] = c->err; g[20] = c->vec; g[21] = t->sus ? t->smask : t->mask; g[22] = c->vec == 14 ? addr : 0;
	*(u64 *)(uc + 224) = (u64)fx; *(u64 *)(uc + 296) = t->sus ? t->smask : t->mask; t->sus = 0;
	*(u32 *)si = (u32)sig; *(u32 *)(si + 8) = (u32)code; *(u64 *)(si + 16) = addr;
	if (!code && !forced) { *(u32 *)(si + 16) = 0; *(u32 *)(si + 20) = 0; }   /* SI_USER: who sent it */
	t->mask |= a->mask | ((a->fl & 0x40000000) ? 0 : SIGBIT(sig)); t->mask &= ~UNBLOCKABLE;
	u64 h = a->h; if (a->fl & 0x80000000) a->h = 0;   /* SA_RESETHAND */
	c->rip = h; c->rsp = sp; c->rdi = (u64)sig; c->rsi = (u64)si; c->rdx = (u64)uc; c->rax = 0; c->rflags &= ~0x500ull;
	fx_clean(c->fx);
	return 1;
}
/* A pending signal not blocked, as the thread leaves a call: its handler runs first (the call's result in rax). */
/* The first pending signal not blocked, on context c: 1 if c now runs its handler. */
static int sig_pick(struct Ctx *c) {
	struct T *t = &th[cur]; u64 m = t->pend & ~t->mask; if (!m) return 0;
	int sig = 1; while (!(m & 1)) { m >>= 1; sig++; }
	t->pend &= ~SIGBIT(sig);
	struct SA *a = &pr[cp].sa[sig];
	if (a->h == 1) return 0;
	if (a->h == 0) { if (sig == 17 || sig == 18 || sig == 23 || sig == 28 || (sig >= 19 && sig <= 22)) return 0; proc_end(cp, (u32)sig); }
	return sig_deliver(c, sig, 0, 0, 0);
}
static void sig_async(i64 r) {
	struct T *t = &th[cur]; if (!(t->pend & ~t->mask)) return;
	struct Ctx *c = &rctx; u64 *k = (u64 *)lx_ktop;
	c->rsp = k[-1]; c->rip = k[-2]; c->rflags = k[-3]; c->rdi = k[-4]; c->rsi = k[-5]; c->rdx = k[-6]; c->r10 = k[-7]; c->r8 = k[-8]; c->r9 = k[-9];
	c->rbx = k[-10]; c->rbp = k[-11]; c->r12 = k[-12]; c->r13 = k[-13]; c->r14 = k[-14]; c->r15 = k[-15]; c->rax = (u64)r; c->rcx = c->rip; c->r11 = c->rflags;
	move(c->fx, (void *)(lx_ktop - LX_FRAME), 512); c->cs = lx_cs; c->ss = lx_ss; c->vec = c->err = 0;
	if (!sig_pick(c)) return;
	__asm__ volatile("cli"); p0_close(); lx_resume(c);
}
/* An interrupt while the program computed: the kernel's handler, then what a call would do (F12/Esc, the other
 * threads' turn after 10 ms, a pending signal), and the program goes on with all its registers. */
void lx_irq(struct Ctx *c) {
	lx_callvec(c->vec); idle_run = 0;
	__asm__ volatile("sti");
	escape_check();
	if (nlive > 1 && (hur_due() || lx_ticks() - th[cur].t0 >= 10)) th_yield();
	int h = th[cur].pend ? sig_pick(c) : 0;
	__asm__ volatile("cli");
	if (lx_xsa && !h) __asm__ volatile("xrstor64 (%0)" :: "r"(lx_xsa), "a"(-1), "d"(-1) : "memory");
	p0_close(); lx_resume(c);
}
/* rt_sigreturn: the registers, FPU state and mask of the ucontext the handler leaves (at the stack pointer). */
static void sig_return(void) __attribute__((noreturn));
static void sig_return(void) {
	u8 *uc = (u8 *)*(u64 *)(lx_ktop - 8); const u64 *g = (const u64 *)(uc + 40); struct Ctx *c = &rctx;
	c->r8 = g[0]; c->r9 = g[1]; c->r10 = g[2]; c->r11 = g[3]; c->r12 = g[4]; c->r13 = g[5]; c->r14 = g[6]; c->r15 = g[7];
	c->rdi = g[8]; c->rsi = g[9]; c->rbp = g[10]; c->rbx = g[11]; c->rdx = g[12]; c->rax = g[13]; c->rcx = g[14]; c->rsp = g[15];
	c->rip = g[16]; c->rflags = (g[17] & 0xCD5) | 0x202; c->cs = lx_cs; c->ss = lx_ss; c->vec = c->err = 0;
	const u8 *fp = *(u8 *const *)(uc + 224); if (fp) { move(c->fx, fp, 512); *(u32 *)(c->fx + 24) &= 0xFFFF; } else fx_clean(c->fx);
	th[cur].mask = *(const u64 *)(uc + 296) & ~UNBLOCKABLE;
	__asm__ volatile("cli"); p0_close(); lx_resume(c);
}
static void say_hex(u64 v) { char b[19]; b[0] = '0'; b[1] = 'x'; for (int i = 0; i < 16; i++) b[2 + i] = "0123456789ABCDEF"[(v >> (60 - 4 * i)) & 15]; b[18] = 0; text(b); }
/* A fault in the program's own code: its handler, or the end of its process with that signal. */
void lx_fault(struct Ctx *c) {
	u64 cr2; __asm__ volatile("mov %%cr2, %0" : "=r"(cr2));
	int sig = 11, code = 0x80; u64 addr = 0;
	switch (c->vec) {
	case 14: code = (c->err & 1) ? 2 : 1; addr = cr2; c->err |= 4; break;   /* SEGV_ACCERR / SEGV_MAPERR, as from user mode */
	case 0: sig = 8; code = 1; addr = c->rip; break;                         /* FPE_INTDIV */
	case 16: case 19: sig = 8; code = 7; addr = c->rip; break;               /* FPE_FLTINV */
	case 6: sig = 4; code = 2; addr = c->rip; break;                         /* ILL_ILLOPN */
	case 3: sig = 5; break;
	case 17: sig = 7; code = 1; addr = cr2; break;                           /* SIGBUS, BUS_ADRALN */
	}
	if (c->vec == 14 && vm_fault(cr2, (c->err & 2) != 0)) { p0_close(); lx_resume(c); }
	st_faults++;
	if (sig_deliver(c, sig, code, addr, 1)) { p0_close(); lx_resume(c); }
	text("[linux: senal "); dec((u64)sig); text(" pid "); dec((u64)pr[cp].pid); text(" en "); say_hex(c->rip); text(", direccion "); say_hex(addr); text("]\n");
	{ u64 sp = c->rsp; e9("[pila");   /* for whoever studies it: the words on the stack (2026-12-15) */
	  for (u32 k = 0; k < 64; k++) { u64 x = sp + k * 8; if (!((reg_of(x) >= 0) || (vm_is(x) && vm_find(x) >= 0))) break; u64 *p = vm_is(x) ? vm_pte(x, 0) : (u64 *)1; if (!p || !(*p & 1)) break; e9(" "); e9n(*(u64 *)x); }
	  e9("]\n"); }
	__asm__ volatile("sti");
	proc_end(cp, (u32)sig);
}
/* A #PF outside the program's code: kernel code reading page 0 gets it back until the program runs again; the
 * program's protected memory touched inside a call (a bad pointer it passed) ends it with SIGSEGV. */
u64 lx_kfault(u64 *f) {
	if (f[15] != 14 || !pdpt_me) return 0;
	u64 a; __asm__ volatile("mov %%cr2, %0" : "=r"(a));
	if (a < 4096) { if (p0_open) return 0; p0_open = 1; prot_set(0, 1, 2); return 1; }
	if (vm_fault(a, 1) || vm_fault(a, 0)) return 1;
	if (reg_of(a) >= 0) { text("[linux: puntero no valido en una llamada: "); say_hex(a); text("]\n"); __asm__ volatile("sti"); proc_end(cp, 11); }
	return 0;
}
/* LINUX.MOD's IDT for this CPU while the program runs: the kernel's, with the faults above sent here. */
static u8 idt_me[4096] __attribute__((aligned(16))), idt_user[4096] __attribute__((aligned(16))), gdt_me[4096] __attribute__((aligned(16)));
static u8 tss_me[104] __attribute__((aligned(16))), ist_me[16384] __attribute__((aligned(16)));
static struct Idtr idtr_old, idtr_new, gdtr_old, gdtr_new; static u32 gdt_on;
__attribute__((minsize)) static void idt_start(void) {
	__asm__ volatile("sidt %0" : "=m"(idtr_old));
	u32 n = idtr_old.lim + 1u; if (n > 4096) n = 4096;
	move(idt_me, (void *)idtr_old.base, n);
	static const u8 vs[8] = {0, 3, 6, 13, 14, 16, 17, 19};
	void (*fs[8])(void) = {lx_t0, lx_t3, lx_t6, lx_t13, lx_t14, lx_t16, lx_t17, lx_t19};
	for (u32 i = 0; i < 8; i++) {
		const u8 *o = (const u8 *)idtr_old.base + vs[i] * 16; u8 *g = idt_me + vs[i] * 16; u64 h = (u64)fs[i];
		lx_old[vs[i]] = *(const u16 *)o | (u64)*(const u16 *)(o + 6) << 16 | (u64)*(const u32 *)(o + 8) << 32;
		*(u16 *)g = (u16)h; *(u16 *)(g + 6) = (u16)(h >> 16); *(u32 *)(g + 8) = (u32)(h >> 32); g[4] = 0; g[5] = 0x8E;
	}
	idtr_new.lim = (u16)(n - 1); idtr_new.base = (u64)idt_me;
	lx_kidtr = idtr_new; lx_uidtr = idtr_new;
	/* The program's IDT: the same, with the faults and every interrupt (32-255) on IST 1. Needs a TSS: a GDT of
	 * LINUX.MOD's (the kernel's, plus the TSS) while the program runs. */
	__asm__ volatile("sgdt %0" : "=m"(gdtr_old));
	u32 gn = gdtr_old.lim + 1u; if (gn > 4096 - 16) goto only_kernel;
	move(gdt_me, (void *)gdtr_old.base, gn);
	u32 sel = (gn + 7) & ~7u; u64 b = (u64)tss_me;
	zero(tss_me, sizeof tss_me); *(u64 *)(tss_me + 36) = (u64)(ist_me + sizeof ist_me); *(u16 *)(tss_me + 102) = 104;
	*(u64 *)(gdt_me + sel) = 103 | (b & 0xFFFF) << 16 | ((b >> 16) & 0xFF) << 32 | 0x89ull << 40 | ((b >> 24) & 0xFF) << 56;
	*(u64 *)(gdt_me + sel + 8) = b >> 32;
	gdtr_new.lim = (u16)(sel + 15); gdtr_new.base = (u64)gdt_me;
	__asm__ volatile("lgdt %0; ltr %w1" :: "m"(gdtr_new), "r"((u16)sel) : "memory");
	move(idt_user, idt_me, 4096);
	for (u32 i = 0; i < 8; i++) idt_user[vs[i] * 16 + 4] = 1;
	for (u32 v = 32; v < 256; v++) {
		const u8 *o = (const u8 *)idtr_old.base + v * 16; u8 *g = idt_user + v * 16; u64 h = (u64)(lx_istubs + (v - 32) * 16);
		if (v * 16 + 15 >= n) break;
		lx_old[v] = *(const u16 *)o | (u64)*(const u16 *)(o + 6) << 16 | (u64)*(const u32 *)(o + 8) << 32;
		*(u16 *)g = (u16)h; *(u16 *)(g + 6) = (u16)(h >> 16); *(u32 *)(g + 8) = (u32)(h >> 32); g[4] = 1; g[5] = 0x8E;
	}
	lx_uidtr.base = (u64)idt_user; gdt_on = 1;
	__asm__ volatile("lidt %0" :: "m"(lx_kidtr));
	return;
only_kernel:
	e9("[linux: sin TSS, el programa corre sin interrupciones]\n");
	__asm__ volatile("lidt %0" :: "m"(lx_kidtr));
}
static void idt_end(void) { if (gdt_on) { __asm__ volatile("lgdt %0" :: "m"(gdtr_old)); gdt_on = 0; } __asm__ volatile("lidt %0" :: "m"(idtr_old)); }

/* F12 ends the program, whatever it is doing (2026-11-21: NetSurf without keys left the HP with no way out). */
static void itm_run(void); static u64 itm_next;
static void escape_check(void) {
	if (itm_next && lx_ticks() >= itm_next) itm_run();
	if (quiet) { if (lx_ticks() > q_end) { e9("[linux: tiempo agotado]\n"); text("\n[linux: tiempo agotado, programa detenido]\n"); exit_code = 124; lx_leave(124); } return; }
	if (hidden) return;   /* minimised: the keys are of the program in front */
	long c = K->trykey(); if (c >= 0) { st_try++; if (c == 27) { e9("[linux: Esc, fin]\n"); exit_code = 130; lx_leave(130); } }
	if (!SCAN) return;
	while (esc_tail != (SCAN->head & 63)) { u8 c = SCAN->ring[esc_tail]; esc_tail = (esc_tail + 1) & 63; if (c == 0x58) { e9("[linux: F12, fin]\n"); exit_code = 130; lx_leave(130); } }
}
static i64 sys_execve(const char *p, const char *const *av, const char *const *ev);
/* unlink, rmdir, mkdir and link (2026-12-16, with the RAM files), out of the big switch. */
__attribute__((noinline, minsize)) static i64 files_call2(i64 nr, i64 a1, i64 a2, i64 a3) {
	i64 a4 = a3;
	switch (nr) {
	case 87: case 263: { nofol = 1; const char *p = path((const char *)(nr == 87 ? a1 : a2));
		if (is_ram(p)) { int r = rf_find(p); if (r < 0) r = rf_link(p); if (r >= 0) { rf_del(r); return 0; } if (nr == 263 && (a3 & 0x200) && rf_isdir(p)) { for (u32 i = 0; i < MAX_RF; i++) if (rf[i].used && rf[i].dir == 1 && same(rf[i].name, p)) rf_del((int)i); return 0; } return E(ENOENT); }
		if (find(p) < 0) return E(ENOENT); dc_drop_name(p); return D->borrar(p) ? 0 : E(EIO); }
	case 84: { const char *p = path((const char *)a1); if (is_ram(p) && rf_ready()) { for (u32 i = 0; i < MAX_RF; i++) if (rf[i].used && rf[i].dir == 1 && same(rf[i].name, p)) rf_del((int)i); return 0; } return 0; }   /* rmdir */
	case 83: case 258: { const char *p = path((const char *)(nr == 83 ? a1 : a2)); if (is_ram(p)) rf_mkdir(p); return 0; }   /* mkdir: on the disk folders are part of the names */
	case 86: case 265: {   /* link: the disk has no hard links (sqlite then works without them); a RAM file is copied (WebKit's cache) */
		const char *x = path((const char *)(nr == 86 ? a1 : a2)); static char p[256]; move(p, x, len(x) + 1);
		const char *q = path((const char *)(nr == 86 ? a2 : a4));
		if (!is_ram(p) || !is_ram(q)) return E(EPERM);
		int r = rf_find(p); if (r < 0) return E(ENOENT); if (rf_find(q) >= 0) return E(EEXIST);
		return rf_store(q, rf[r].data ? rf[r].data : (const u8 *)"", rf[r].size) ? 0 : E(28); }
	}
	return E(ENOSYS);
}
#include "lx_mas.h"
COLD i64 files_call(i64 nr, i64 a1, i64 a2, i64 a3) {
	if (!ino_n) return files_call2(nr, a1, a2, a3);
	const char *n = (const char *)(nr == 87 || nr == 83 || nr == 84 ? a1 : nr == 86 ? a2 : nr == 265 ? a3 : a2); u32 mk = nr == 83 || nr == 258, d = mk || nr == 84 || (nr == 263 && (a3 & 0x200)) ? 0x40000000 : 0;
	nofol = 1; int was = !stat_path(n, (u8 [144]){0}); i64 r = files_call2(nr, a1, a2, a3);
	if (!r && mk == !was) { nofol = 1; notify(path(n), (mk || nr == 86 || nr == 265 ? 0x100 : 0x200) | d); }
	return r;
}
static i64 lx_sys2(i64 nr, i64 a1, i64 a2, i64 a3, i64 a4, i64 a5, i64 a6);
   /* LXTRAZA=1 before the program: every failed call to the debug port (2026-12-15, WebKit) */
i64 lx_sys(i64 nr, i64 a1, i64 a2, i64 a3, i64 a4, i64 a5, i64 a6) {
	i64 r = lx_sys2(nr, a1, a2, a3, a4, a5, a6);
	if (traza_todo && (pr[cp].pid != 1 || nr == 46 || nr == 47 || nr == 53 || nr == 2 || nr == 257 || nr == 9) && nr != 202 && nr != 24 && nr != 228 && !(nr == 25 && r == -12) && !((nr == 271 || nr == 7) && r == 0) && traza < 400000) { traza++; e9("[T "); e9n((u64)pr[cp].pid); e9(" "); e9n((u64)nr); e9(" = "); if (r < 0) e9("-"); e9n((u64)(r < 0 ? -r : r)); e9(" "); e9n((u64)a1); if (nr == 9) { e9(" len "); e9n((u64)a2); e9(" fd "); e9n((u64)(a5 & 0xFFFF)); } if ((nr == 2 || nr == 257) && r >= 0) { e9(" "); e9((const char *)(nr == 2 ? a1 : a2)); } e9("]\n"); }
	else if (traza && r < 0 && r > -4096 && r != -11 && traza < 4000 && !(nr == 25 && r == -12 && !(a4 & 1))) { traza++; e9("[t "); e9n((u64)pr[cp].pid); e9(" "); e9n((u64)nr); e9(" -"); e9n((u64)-r); e9(" "); e9n((u64)a1); if (nr == 9) { e9(" len "); e9n((u64)a2 >> 20); e9(" MiB"); } e9("]\n"); }
	if (th[cur].pend) sig_async(r);
	if (th[cur].sus) { th[cur].mask = th[cur].smask; th[cur].sus = 0; }   /* rt_sigsuspend with nothing delivered */
	__asm__ volatile("cli"); p0_close();   /* (lx_back closes them anyway) */
	return r;
}
static i64 lx_sys2(i64 nr, i64 a1, i64 a2, i64 a3, i64 a4, i64 a5, i64 a6) {
	escape_check(); st_calls++; idle_run = 0;
	if (nlive > 1 && (hur_due() || lx_ticks() - th[cur].t0 >= 10)) th_yield();   /* 10 ms running: the others' turn */
	switch (nr) {
	case 0: return sys_read((int)a1, (u8 *)a2, (u64)a3);
	case 1: return sys_write((int)a1, (const u8 *)a2, (u64)a3);
	case 19: case 20: { /* readv, writev */
		const u64 *v = (const u64 *)a2; i64 t = 0;
		for (i64 k = 0; k < a3; k++) {
			if (!v[k * 2 + 1]) continue;
			i64 r = nr == 19 ? sys_read((int)a1, (u8 *)v[k * 2], v[k * 2 + 1]) : sys_write((int)a1, (const u8 *)v[k * 2], v[k * 2 + 1]);
			if (r < 0) return t ? t : r;
			t += r; if (nr == 19 && (u64)r < v[k * 2 + 1]) break;
		}
		return t;
	}
	case 17: case 18: { /* pread64, pwrite64 */
		if (a1 < 0 || a1 >= MAX_FD || FD(a1).kind != F_FILE) return E(ESPIPE);
		u64 keep = FD(a1).pos; FD(a1).pos = (u64)a4;
		i64 r = nr == 17 ? sys_read((int)a1, (u8 *)a2, (u64)a3) : sys_write((int)a1, (const u8 *)a2, (u64)a3);
		FD(a1).pos = keep; return r;
	}
	case 2: case 257: { const char *p = (const char *)(nr == 2 ? a1 : a2); u64 fl = (u64)(nr == 2 ? a2 : a3); i64 r = sys_open(p, fl); if (r < 0) { e9("[linux: open "); e9(p); e9(" falla]\n"); } else if (fl & 02000000) pr[cp].cx[r] = 1; return r; }
	case 3: if (a1 < 0 || a1 >= MAX_FD || !FD(a1).kind) return E(EBADF); fd_close((int)a1); return 0;
	case 8: { /* lseek */
		if (a1 < 0 || a1 >= MAX_FD || !FD(a1).kind) return E(EBADF);
		if (FD(a1).kind != F_FILE) return E(ESPIPE);
		i64 b = a3 == 0 ? 0 : a3 == 1 ? (i64)FD(a1).pos : a3 == 2 ? (i64)FD(a1).size : -1;
		if (b < 0 || b + a2 < 0) return E(EINVAL);
		FD(a1).pos = (u64)(b + a2); return (i64)FD(a1).pos;
	}
	case 6: nofol = 1; __attribute__((fallthrough));
	case 4: { i64 r = stat_path((const char *)a1, (u8 *)a2); if (r < 0) { e9("[linux: stat "); e9((const char *)a1); e9(" falla]\n"); } return r; }
	case 5: return stat_fd((int)a1, (u8 *)a2);
	case 262: { const char *p = (const char *)a2; if (!p[0] && (a4 & 0x1000)) return stat_fd((int)a1, (u8 *)a3); nofol = (a4 & 0x100) != 0; return stat_path(p, (u8 *)a3); }
	case 21: return stat_path((const char *)a1, (u8 [144]){0}) ? E(ENOENT) : 0;                       /* access */
	case 269: case 439: return stat_path((const char *)a2, (u8 [144]){0}) ? E(ENOENT) : 0;           /* faccessat(2) */
	case 217: return sys_getdents((int)a1, (u8 *)a2, (u64)a3);
	case 87: case 263: case 84: case 83: case 258: return files_call(nr, a1, a2, a3);
	case 74: case 75: if (a1 >= 0 && a1 < MAX_FD) return flush(&FD(a1)); return E(EBADF);   /* fsync */
	case 77: if (a1 < 0 || a1 >= MAX_FD || FD(a1).kind != F_FILE) return E(EBADF);
		if (FD(a1).shm) { if ((u64)a2 > FD(a1).cap) return E(ENOMEM); if ((u64)a2 < FD(a1).size) vm_drop(((u64)FD(a1).data + (u64)a2 + 4095) & ~4095ull, (u64)FD(a1).data + FD(a1).cap); FD(a1).size = (u64)a2; return 0; } if (!grow(&FD(a1), (u64)a2)) return E(ENOMEM); if ((u64)a2 > FD(a1).size) zero(FD(a1).data + FD(a1).size, (u64)a2 - FD(a1).size); FD(a1).size = (u64)a2; FD(a1).dirty = 1; return 0;
	case 32: { if (a1 < 0 || a1 >= MAX_FD || !FD(a1).kind) return E(EBADF); int j = fd_free_from(0); if (j < 0) return E(EMFILE); fd_share((int)a1, j, 0); return j; }   /* dup: one open file, two numbers (2026-12-12) */
	case 33: case 292: { if (a1 < 0 || a1 >= MAX_FD || !FD(a1).kind || a2 < 0 || a2 >= MAX_FD) return E(EBADF); if (a1 == a2) return nr == 292 ? E(EINVAL) : a2; fd_share((int)a1, (int)a2, nr == 292 && (a3 & 02000000)); return a2; }
	case 72: /* fcntl: F_DUPFD(_CLOEXEC), F_GETFD/SETFD (close-on-exec), F_GETFL/SETFL */
		if (a1 < 0 || a1 >= MAX_FD || !FD(a1).kind) return E(EBADF);
		if (a2 == 0 || a2 == 1030) { if (a3 < 0 || a3 >= MAX_FD) return E(EINVAL); int j = fd_free_from((int)a3); if (j < 0) return E(EMFILE); fd_share((int)a1, j, a2 == 1030); return j; }
		if (a2 == 1) return pr[cp].cx[a1]; if (a2 == 2) { pr[cp].cx[a1] = (u8)(a3 & 1); return 0; }
		if (a2 == 3) return (FD(a1).write ? 2 : 0) | (FD(a1).nb ? 04000 : 0); if (a2 == 4) FD(a1).nb = (a3 & 04000) != 0;
		/* F_GETLK, F_OFD_GETLK (2026-12-20): nobody holds a lock (F_SETLK always succeeds), and it has to be said: with l_type
		 * left as asked, SQLite took its WAL for locked by another, and every page using localStorage waited for ever. */
		if (a2 == 5 || a2 == 36) *(u16 *)a3 = 2;
		return 0;
	case 16: /* ioctl */
		if (a1 < 0 || a1 >= MAX_FD || !FD(a1).kind) return E(EBADF);
		if (FD(a1).kind == F_FB) return fb_ioctl((u64)a2, (u8 *)a3);
		if (FD(a1).kind == F_DSP) return dsp_ioctl((u32)a2, (u32 *)a3);
		if (sockf(a1)) { if (a2 == 0x5421) { FD(a1).nb = *(int *)a3 != 0; return 0; } if (a2 == 0x541B) { struct F *s = &FD(a1); if (s->kind == F_TCP) tcp_fill(s); *(int *)a3 = (int)(s->kind == F_TCP ? s->size - s->pos : s->dn ? s->dlen[0] : 0); return 0; } return E(ENOTTY); }
		if (FD(a1).kind == F_PIPE) { if (a2 == 0x541B) { *(int *)a3 = FD(a1).rp ? (int)pp[FD(a1).rp - 1].n : 0; return 0; } if (a2 == 0x5421) { FD(a1).nb = *(int *)a3 != 0; return 0; } return E(ENOTTY); }   /* FIONREAD, FIONBIO */
		if (FD(a1).kind != F_CON) return E(ENOTTY);
		if (a2 == 0x5413) { const struct BootInfo *bi = K->boot_info(); u16 *w = (u16 *)a3; w[0] = (u16)(bi->height / 16); w[1] = (u16)(bi->width / 8); w[2] = (u16)bi->width; w[3] = (u16)bi->height; return 0; }
		if (a2 == 0x5401) { zero((void *)a3, 60); return 0; }   /* TCGETS: it is a terminal */
		return 0;
	case 9: return sys_mmap((u64)a1, (u64)a2, (u64)a3, (u64)a4, a5, (u64)a6);
	case 11: { if (a1 & 4095) return E(EINVAL); u64 p = ((u64)a2 + 4095) / 4096;
		if (vm_is((u64)a1)) { int k = shm_of((u64)a1); if (k >= 0) { shm_map((u32)k, pr[cp].pid, -1); return 0; } }   /* memfd: the memory stays while others hold it */
		if (vm_is((u64)a1)) { vm_free((u64)a1, p * 4096); return 0; } return mem_put((u64)a1, p) ? 0 : 0; }
	case 25: return sys_mremap((u64)a1, (u64)a2, (u64)a3, (u64)a4);
	case 12: return 0;                                  /* brk: none, musl's malloc then uses mmap */
	case 10: { /* mprotect (2026-12-12): only on the program's own memory */
		if (a1 & 4095) return E(EINVAL);
		u64 pg = ((u64)a2 + 4095) / 4096; if (!pg) return 0;
		if (vm_is((u64)a1)) { if (!vm_covered((u64)a1, (u64)a1 + pg * 4096)) return E(ENOMEM); vm_mode((u64)a1, pg * 4096, prot_mode((u64)a3)); return 0; }
		if (reg_of((u64)a1) < 0 || reg_of((u64)a1 + pg * 4096 - 1) < 0) return E(ENOMEM);
		prot_set((u64)a1, pg, prot_mode((u64)a3)); return 0;
	}
	case 28:   /* madvise: DONTNEED empties the pages, as Linux (allocators count on zeros after it: 2026-12-15) */
		if (a3 == 4 && !(a1 & 4095)) {
			u64 e = (u64)a1 + (((u64)a2 + 4095) & ~4095ull);
			if (vm_is((u64)a1)) vm_drop((u64)a1, e);
			else for (u64 x = (u64)a1; x < e; x += 4096) { int i = reg_of(x); if (i >= 0) { u64 *p = pte_of(x, 0); if (!p || (*p & 2)) zero((void *)x, 4096); } }
		}
		return 0;
	case 158: /* arch_prctl */
		if (a1 == 0x1002) { th[cur].fs = (u64)a2; wrmsr(0xC0000100, th[cur].fs); return 0; }
		if (a1 == 0x1003) { *(u64 *)a2 = th[cur].fs; return 0; }
		return E(EINVAL);
	case 218: th[cur].ctid = (u64)a1; return th[cur].tid;   /* set_tid_address */
	case 186: return th[cur].tid;                           /* gettid */
	case 39: return pr[cp].pid;
	case 110: return cp ? pr[cp].ppid : 1;
	case 111: case 112: case 124: return 1;   /* getpgrp, setsid, getsid */
	case 102: case 104: case 107: case 108: return 0;   /* uids and gids: root */
	case 13: { /* rt_sigaction */
		if (a1 < 1 || a1 > 64 || ((a1 == 9 || a1 == 19) && a2)) return E(EINVAL);
		struct SA *x = &pr[cp].sa[a1], n; if (a2) move(&n, (const void *)a2, sizeof n);
		if (a3) move((void *)a3, x, sizeof *x);
		if (a2) *x = n;
		return 0;
	}
	case 14: { /* rt_sigprocmask */
		struct T *t = &th[cur]; u64 old = t->mask;
		if (a2) { u64 m = *(const u64 *)a2; if (a1 == 0) t->mask |= m; else if (a1 == 1) t->mask &= ~m; else if (a1 == 2) t->mask = m; else return E(EINVAL); t->mask &= ~UNBLOCKABLE; }
		if (a3) *(u64 *)a3 = old;
		return 0;
	}
	case 127: *(u64 *)a1 = th[cur].pend; return 0;      /* rt_sigpending */
	case 130: { /* rt_sigsuspend (2026-12-15, WebKit): wait with this mask for a signal; its handler returns to the old mask */
		struct T *t = &th[cur]; u64 old = t->mask; t->mask = *(const u64 *)a1 & ~UNBLOCKABLE;
		while (!(t->pend & ~t->mask)) { t->fut = 0; t->bits = 0; t->until = 0; t->res = 0; t->state = T_WAIT; th_block(); }
		t->smask = old; t->sus = 1; return E(4);
	}
	case 131: { /* sigaltstack */
		struct T *t = &th[cur];
		if (a2) { u64 *o = (u64 *)a2; o[0] = t->ss_sp; o[1] = t->ss_sp ? 0 : 2; o[2] = t->ss_size; }
		if (a1) { const u64 *n = (const u64 *)a1; if ((int)n[1] & 2) t->ss_sp = t->ss_size = 0; else { if (n[2] < 2048) return E(ENOMEM); t->ss_sp = n[0]; t->ss_size = n[2]; } }
		return 0;
	}
	case 15: sig_return();                              /* rt_sigreturn: back where the signal came */
	case 24: th_yield(); return 0;                      /* sched_yield */
	case 202: return sys_futex((u32 *)a1, (u32)a2, (u32)a3, a4, (u32 *)a5, (u32)a6);
	case 324: return a1 == 0 ? 1 | 8 | 16 : 0;          /* membarrier: the threads take turns on one CPU, so every barrier holds already */
	case 56: return sys_clone((u64)a1, (u64)a2, (u32 *)a3, (u32 *)a4, (u64)a5);
	case 60: if (pr[cp].nth > 1) th_exit(); proc_end(cp, (u32)(a1 & 255) << 8);   /* exit: the thread; the last one ends its process */
	case 231: proc_end(cp, (u32)(a1 & 255) << 8);
	case 200: case 234: { /* tkill, tgkill: a caught signal goes to that very thread */
		i64 tid = nr == 234 ? a2 : a1, sig = nr == 234 ? a3 : a2;
		for (u32 i = 0; i < MAX_TH; i++) if (th[i].tid == tid && th[i].state != T_FREE && th[i].state != T_DEAD) {
			if (sig > 0 && sig <= 64 && sig != 9 && pr[th[i].p].sa[sig].h > 1) { sig_post(i, (int)sig); return 0; }
			return sys_kill(pr[th[i].p].pid, sig);
		}
		return E(3);
	}
	case 62: return sys_kill(a1, a2);
	case 57: return E(ENOSYS);                         /* fork: the memory cannot be copied (vfork can) */
	case 58: return sys_clone(0x4111, 0, 0, 0, 0);     /* vfork */
	case 59: return sys_execve((const char *)a1, (const char *const *)a2, (const char *const *)a3);
	case 322: return sys_execve((const char *)a2, (const char *const *)a3, (const char *const *)a4);   /* execveat */
	case 61: { i64 r = sys_wait(a1, (u32 *)a2, (u64)a3, 0, 0); if (r > 0 && a4) zero((void *)a4, 144); return r; }   /* wait4 */
	case 247: { if (!(a4 & 4)) return E(EINVAL); a1 = (int)a1; if (a1 == 3 && (a2 < 0 || a2 >= MAX_FD || FD(a2).kind != F_PIDFD)) return E(EBADF); i64 r = sys_wait(a1 == 1 ? a2 : a1 == 3 ? (i64)FD(a2).size : -1, 0, (u64)a4, (u8 *)a3, (a4 & 0x1000000) != 0); if (r > 0 && a5) zero((void *)a5, 144); return r < 0 ? r : 0; }   /* waitid */
	case 22: return sys_pipe((int *)a1, 0);
	case 53: return sys_socketpair(a1, a2, (int *)a4);
	case 284: case 290: { int i = new_fd(); if (i < 0) return E(EMFILE); FD(i).kind = F_EVENT; FD(i).size = (u64)(u32)a1; FD(i).write = 1; if (nr == 290) { FD(i).nb = (a2 & 04000) != 0; if (a2 & 02000000) pr[cp].cx[i] = 1; } return i; }   /* eventfd */
	case 213: case 291: { int i = new_fd(); if (i < 0) return E(EMFILE); u64 b = mem_get0(4); if (!b) { fd_close(i); return E(ENOMEM); } struct F *f = &FD(i); f->kind = F_EPOLL; f->data = (u8 *)b; f->cap = 4 * 4096; f->size = 0; if (nr == 291 && (a1 & 02000000)) pr[cp].cx[i] = 1; return i; }   /* epoll_create */
	case 233: return sys_epoll_ctl((int)a1, (int)a2, (int)a3, (const u8 *)a4);
	case 232: case 281: return sys_epoll_wait((int)a1, (u8 *)a2, a3, a4);
	case 441: { const u64 *ts = (const u64 *)a4; return sys_epoll_wait((int)a1, (u8 *)a2, a3, ts ? (i64)ts_ms(ts) : -1); }
	case 34: case 36: case 37: case 38: case 40: case 73: case 76: case 85: case 103: case 105: case 106: case 109: case 113: case 114: case 115: case 116: case 117: case 118: case 119: case 120: case 121: case 122: case 123:
	case 128: case 133: case 140: case 141: case 162: case 165: case 166: case 172: case 173: case 259: case 272: case 275: case 276: case 282: case 283: case 285: case 286: case 287: case 289: case 295: case 296: case 299: case 306: case 307: case 308: case 326: case 436:
		return mas_call(nr, a1, a2, a3, a4, a5, a6);
	case 88: return sys_symlink((const char *)a1, (const char *)a2);
	case 266: return sys_symlink((const char *)a1, (const char *)a3);
	case 188: case 189: case 190: case 191: case 192: case 193: case 194: case 195: case 196: case 197: case 198: case 199: return xattr_call(nr, (nr - 188) % 3 == 2 ? (int)a1 : a1, a2, a3, a4, (u32)a5);
	case 253: case 254: case 255: case 294: return inotify_call(nr, (int)a1, nr == 255 ? (int)a2 : a2, (u32)a3);   /* ints in Linux: the upper half may hold anything */
	case 424: case 434: return pidfd_call(nr, (int)a1, (int)a2, (u32)a4);
	case 142: case 143: case 144: case 145: return sched_call(nr, (int)a1, nr == 144 ? (i64)(u32)a2 : a2, a3);
	case 82: return sys_rename((const char *)a1, (const char *)a2);
	case 264: case 316: return sys_rename((const char *)a2, (const char *)a4);   /* renameat, renameat2 */
	case 90: case 91: case 92: case 93: case 94: case 260: case 268: case 280: case 132: case 235: return 0;   /* chmod, chown, utimes...: the disk keeps no owners, modes or times */
	case 332: return E(ENOSYS);
	case 319: {   /* memfd_create (2026-12-15): 1 GiB reserved, pages as they are touched, shared by its mmaps */
		if (!vpdpt) return E(ENOMEM);
		int i = new_fd(); if (i < 0) return E(EMFILE);
		u32 s = 0; while (s < MAX_SHM && shm_t[s].at) s++;
		if (s == MAX_SHM) { fd_close(i); return E(ENOMEM); }
		struct F *f = &FD(i); u64 a = vm_new(1ull << 30, 2); if (!a) { fd_close(i); return E(ENOMEM); }
		for (u32 k = 0; k < nvr; k++) if (vr[k].at == a) vr[k].own = 0;
		shm_t[s].at = a; shm_t[s].fds = 1;
		f->kind = F_FILE; f->write = 1; f->shm = s + 1; f->data = (u8 *)a; f->cap = 1ull << 30; f->size = 0; move(f->name, "memfd", 6);
		if (a2 & 1) pr[cp].cx[i] = 1;
		return i;
	}                       /* statx: callers fall back to stat */
	case 293: return sys_pipe((int *)a1, (u64)a2);
	case 228: case 96: case 201: { /* clock_gettime, gettimeofday, time */
		int mono = nr == 228 && a1 != 0 && a1 != 5 && a1 != 8 && a1 != 11; u64 ms, ns;
		do { ms = mono ? lx_ticks() : now_ms(); ns = lx_frac(); } while (ms != (mono ? lx_ticks() : now_ms()));   /* both of the same millisecond */
		if (nr == 201) { if (a1) *(u64 *)a1 = ms / 1000; return (i64)(ms / 1000); }
		u64 *t = (u64 *)(nr == 228 ? a2 : a1); if (!t) return 0;
		t[0] = ms / 1000; t[1] = (ms % 1000 * 1000000 + ns) / (nr == 228 ? 1 : 1000); return 0;
	}
	case 229: { u64 *t = (u64 *)a2; if (t) { t[0] = 0; t[1] = tsc_per_ms ? 1000 : 1000000; } return 0; }   /* clock_getres */
	case 35: case 230: { /* nanosleep, clock_nanosleep */
		const u64 *t = (const u64 *)(nr == 35 ? a1 : a3);
		u64 ms = ts_ms(t), s = lx_ticks();
		if (nr == 230 && (a2 & 1)) { u64 now = a1 == 0 ? now_ms() : lx_ticks(); ms = ms > now ? ms - now : 0; }
		if (!ms) { th_yield(); return 0; }
		(void)s; th[cur].until = lx_ticks() + ms; th[cur].state = T_SLEEP; th_block();
		return 0;
	}
	case 63: { /* uname */
		char *u = (char *)a1; zero(u, 65 * 6);
		move(u, "Linux", 5); move(u + 65, "sistemaia", 9); move(u + 130, "6.1.0-sistemaia", 15); move(u + 195, "#1 Sistema IA", 13); move(u + 260, "x86_64", 6);
		return 0;
	}
	case 318: { u8 *b = (u8 *)a1; for (i64 k = 0; k < a2; k += 8) { u64 v = rnd(); for (u32 j = 0; j < 8 && k + j < a2; j++) b[k + j] = (u8)(v >> (j * 8)); } return a2; }
	case 79: { if (a2 < 2) return E(ERANGE); char *b = (char *)a1; b[0] = '/'; b[1] = 0; return 2; }
	case 80: case 81: return 0;                         /* chdir, fchdir */
	case 89: return sys_readlink((const char *)a1, (char *)a2, a3);   /* readlink: /proc/self/exe and /proc/self/fd/N (2026-12-12) */
	case 267: return sys_readlink((const char *)a2, (char *)a3, a4);
	case 137: case 138: { /* statfs, fstatfs (2026-12-12): the data partition, its size and what its files take */
		if (nr == 138 && (a1 < 0 || a1 >= MAX_FD || !FD(a1).kind)) return E(EBADF);
		if (nr == 137 && stat_path((const char *)a1, (u8 [144]){0})) return E(ENOENT);
		u64 *o = (u64 *)a2, tot = D->sectors > DATA_LBA ? (D->sectors - DATA_LBA) / 8 : 0, left = D->libre() / 8, nf = 0;
		for (u32 i = 0; i < D->total; i++) if (D->dir[i].used) nf++;
		zero(o, 120); o[0] = 0xEF53; o[1] = 4096; o[2] = tot; o[3] = o[4] = left; o[5] = nf + left; o[6] = left; o[8] = 95; o[9] = 4096;
		return 0;
	}
	case 95: return 022;                                /* umask */
	case 97: rlim((u64)a1, (u64 *)a2); return 0;      /* getrlimit */
	case 302: if (a4) rlim((u64)a2, (u64 *)a4); return 0;   /* prlimit64: the new limit is taken and kept nowhere */
	case 160: return 0;                                /* setrlimit */
	case 204: { if (a2 < 8) return E(EINVAL); u8 *m = (u8 *)a3; zero(m, 8); m[0] = 1; return 8; }   /* sched_getaffinity: one CPU (the threads take turns) */
	case 203: return 0;                                /* sched_setaffinity */
	case 309: if (a1) *(u32 *)a1 = 0; if (a2) *(u32 *)a2 = 0; return 0;   /* getcpu */
	case 99: { u8 *o = (u8 *)a1; u64 tot, fre; mem_pages(&tot, &fre); zero(o, 112); *(u64 *)o = lx_ticks() / 1000; *(u64 *)(o + 32) = tot * 4096; *(u64 *)(o + 40) = fre * 4096; *(u16 *)(o + 80) = 1; *(u32 *)(o + 104) = 1; return 0; }   /* sysinfo */
	case 98: zero((void *)a2, 144); return 0;         /* getrusage */
	case 100: if (a1) zero((void *)a1, 32); return (i64)(lx_ticks() / 10);   /* times */
	case 157: return 0;                                /* prctl: names and such, nothing to do */
	case 26: case 149: case 150: case 221: return 0;   /* msync, mlock, munlock, fadvise */
	case 146: case 147: return 0;   /* sched_get_priority_max/min: one level, as SCHED_OTHER (2026-12-15) */
	case 86: case 265: return files_call(nr, a1, a2, a4);
	case 27: {   /* mincore: ENOMEM where nothing is mapped (the first pages, a hole of the virtual memory), as Linux;
	              * Mesa asks it whether a pointer can be read (2026-12-15) */
		if (a1 & 4095) return E(EINVAL);
		u64 n = ((u64)a2 + 4095) / 4096; u8 *v = (u8 *)a3;
		for (u64 j = 0; j < n; j++) { u64 x = (u64)a1 + j * 4096; if (x < 0x10000 || (vm_is(x) && vm_find(x) < 0) || x >= VTOP) return E(ENOMEM); }
		for (u64 j = 0; j < n; j++) v[j] = 1;
		return 0; }
	case 7: return sys_poll((u8 *)a1, a2, a3);
	case 271: { const u64 *ts = (const u64 *)a3; return sys_poll((u8 *)a1, a2, ts ? (i64)ts_ms(ts) : -1); }
	case 23: case 270: { /* select, pselect6: the sets, through the same readiness as poll */
		u64 *rs = (u64 *)a2, *ws = (u64 *)a3, *es = (u64 *)a4; i64 ms = -1;
		if (a5) { const u64 *tv = (const u64 *)a5; ms = (i64)(tv[0] * 1000 + (nr == 23 ? (tv[1] + 999) / 1000 : (tv[1] + 999999) / 1000000)); }
		if (a1 > MAX_FD) a1 = MAX_FD;
		u64 rin = rs ? rs[0] : 0, win = ws ? ws[0] : 0, s = lx_ticks();
		for (;;) {
			u64 ro = 0, wo = 0; i64 n = 0;
			for (int i = 0; i < a1; i++) {
				u64 bit = 1ull << i; if (!((rin | win) & bit)) continue;
				struct F *f = &FD(i); if (!f->kind) return E(EBADF);
				int in = 0, out = 0;
				if (f->kind == F_TCP || f->kind == F_UDP) { in = sock_in(f); out = f->kind == F_UDP || f->sock >= 0 || (!f->busy && f->cerr); } else if (f->kind == F_CON) { in = line_at < line_n; out = 1; } else if (f->kind == F_PIPE || f->kind == F_EVENT || f->kind == F_INOT || f->kind == F_PIDFD || f->kind == F_TIMER || f->kind == F_SIGFD) { short r = fd_ready(f, 5); in = (r & 17) != 0; out = (r & 12) != 0; } else in = out = 1;
				if ((rin & bit) && in) { ro |= bit; n++; } if ((win & bit) && out) { wo |= bit; n++; }
			}
			if (n || ms == 0 || (ms > 0 && lx_ticks() - s >= (u64)ms)) { if (rs) rs[0] = ro; if (ws) ws[0] = wo; if (es) es[0] = 0; return n; }
			wait_a_bit();
		}
	}	case 41: { i64 r = sys_socket(a1, a2); if (r >= 0 && (a2 & 02000000)) pr[cp].cx[r] = 1; return r; }
	case 42: return sys_connect(a1, (const u8 *)a2);
	case 43: return sys_accept(a1, (u8 *)a2, (u32 *)a3, 0);
	case 288: return sys_accept(a1, (u8 *)a2, (u32 *)a3, a4);
	case 49: return sys_bind(a1, (const u8 *)a2);
	case 50: return sys_listen(a1);
	case 44: if (a1 >= 0 && a1 < MAX_FD && FD(a1).kind == F_PIPE && FD(a1).unx) return unx_write(&FD(a1), (const u8 *)a2, (u64)a3, 0, 0);
		return sys_sendto(a1, (const u8 *)a2, (u64)a3, (const u8 *)a5);
	case 45: if (a1 >= 0 && a1 < MAX_FD && FD(a1).kind == F_PIPE && FD(a1).unx) { u16 o[16]; u32 no, tr; if (a4 & 0x40) FD(a1).nb++; i64 rr = unx_read(&FD(a1), (u8 *)a2, (u64)a3, o, &no, &tr); if (a4 & 0x40) FD(a1).nb--; for (u32 j = 0; j < no; j++) ofd_unref(o[j]); if (a6) *(u32 *)a6 = 0; return rr; }
		return sys_recvfrom(a1, (u8 *)a2, (u64)a3, (u64)a4, (u8 *)a5, (u32 *)a6);
	case 46: case 47: { /* sendmsg, recvmsg: the pieces gathered or spread */
		u8 *m = (u8 *)a2; const u64 *iov = *(const u64 **)(m + 16); u64 niov = *(u64 *)(m + 24); u8 *name = *(u8 **)m;
		u64 tot = 0;
		if (a1 >= 0 && a1 < MAX_FD && FD(a1).kind == F_PIPE && FD(a1).unx) {   /* AF_UNIX (2026-12-15), with SCM_RIGHTS */
			struct F *f = &FD(a1); u8 *ctl = *(u8 **)(m + 32); u64 cl = *(u64 *)(m + 40);
			if (nr == 46) {
				u16 o[16]; u32 no = 0;
				for (u64 at = 0; ctl && at + 16 <= cl;) {
					u64 l = *(u64 *)(ctl + at); if (l < 16) break;
					if (*(int *)(ctl + at + 8) == 1 && *(int *)(ctl + at + 12) == 1)
						for (u64 j = 16; j + 4 <= l && no < 16; j += 4) { int d = *(int *)(ctl + at + j); if (d < 0 || d >= MAX_FD || !pr[cp].fdt[d] || !FD(d).kind) { for (u32 k = 0; k < no; k++) ofd_unref(o[k]); return E(EBADF); } o[no] = pr[cp].fdt[d]; ofd[o[no]].refs++; no++; }
					at += (l + 7) & ~7ull;
				}
				/* A buffer of this call's own: the shared tmp could be filled by another thread while this one waits
				 * for room (2026-12-15: WebKit's first message arrived spoilt). */
				u8 *bf = K->alloc(16); if (!bf) { for (u32 k = 0; k < no; k++) ofd_unref(o[k]); return E(ENOMEM); }
				for (u64 k = 0; k < niov && tot < 65536; k++) { u64 l = iov[k * 2 + 1]; if (l > 65536 - tot) l = 65536 - tot; move(bf + tot, (void *)iov[k * 2], l); tot += l; }
				i64 rw = unx_write(f, bf, tot, o, no); K->free(bf, 16); return rw;
			}
			u64 room = 0; for (u64 k = 0; k < niov; k++) room += iov[k * 2 + 1]; if (room > 65536) room = 65536;
			u16 o[16]; u32 no, tr; if (a3 & 0x40) f->nb++;   /* MSG_DONTWAIT */
			u8 *bf = K->alloc(16); if (!bf) { if (a3 & 0x40) f->nb--; return E(ENOMEM); }
			i64 rr = unx_read(f, bf, room, o, &no, &tr); if (a3 & 0x40) f->nb--;
			if (rr < 0) { K->free(bf, 16); return rr; }
			for (u64 k = 0, at = 0; k < niov && at < (u64)rr; k++) { u64 l = iov[k * 2 + 1]; if (l > (u64)rr - at) l = (u64)rr - at; move((void *)iov[k * 2], bf + at, l); at += l; }
			K->free(bf, 16);
			int fl = tr ? 0x20 : 0; u64 used = 0;
			if (no) {
				u64 need = 16 + 4ull * no;
				if (ctl && cl >= need) {
					*(u64 *)ctl = need; *(int *)(ctl + 8) = 1; *(int *)(ctl + 12) = 1;
					for (u32 j = 0; j < no; j++) {
						int d = fd_free_from(0); if (d < 0) { ofd_unref(o[j]); *(int *)(ctl + 16 + 4 * j) = -1; continue; }
						if (pr[cp].fdt[d]) fd_close(d);
						pr[cp].fdt[d] = o[j]; pr[cp].cx[d] = (a3 & 0x40000000) ? 1 : 0; *(int *)(ctl + 16 + 4 * j) = d;
					}
					used = (need + 7) & ~7ull;
				} else { for (u32 j = 0; j < no; j++) ofd_unref(o[j]); fl |= 8; }   /* MSG_CTRUNC */
			}
			*(u64 *)(m + 40) = used; *(int *)(m + 48) = fl; if (name) *(u32 *)(m + 8) = 0;
			return rr;
		}
		u8 *tmp = K->alloc(16); if (!tmp) return E(ENOMEM);   /* this call's own (see above) */
		if (nr == 46) { for (u64 k = 0; k < niov && tot < 65536; k++) { u64 l = iov[k * 2 + 1]; if (l > 65536 - tot) l = 65536 - tot; move(tmp + tot, (void *)iov[k * 2], l); tot += l; } i64 rs = sys_sendto(a1, tmp, tot, name); K->free(tmp, 16); return rs; }
		u32 sl = *(u32 *)(m + 8); u64 room = 0; for (u64 k = 0; k < niov; k++) room += iov[k * 2 + 1]; if (room > 65536) room = 65536;
		i64 r = sys_recvfrom(a1, tmp, room, (u64)a3, name, name ? &sl : 0); if (r <= 0) { K->free(tmp, 16); return r; }
		for (u64 k = 0, at = 0; k < niov && at < (u64)r; k++) { u64 l = iov[k * 2 + 1]; if (l > (u64)r - at) l = (u64)r - at; move((void *)iov[k * 2], tmp + at, l); at += l; }
		K->free(tmp, 16);
		if (name) *(u32 *)(m + 8) = sl; *(u64 *)(m + 40) = 0; *(int *)(m + 48) = 0; return r;
	}	case 48: case 54: return sockf(a1) || (FD(a1).kind == F_PIPE && FD(a1).rp && FD(a1).wp) ? 0 : E(ENOTSOCK);   /* shutdown, bind, listen, setsockopt */
	case 55: { if (a1 >= 0 && a1 < MAX_FD && FD(a1).kind == F_PIPE && FD(a1).unx) { int v = 0; if (a2 == 1 && a3 == 3) v = FD(a1).unx; else if (a2 == 1 && a3 == 39) v = 1; else if (a2 == 1 && (a3 == 7 || a3 == 8)) v = PIPE_CAP; *(int *)a4 = v; *(u32 *)a5 = 4; return 0; }   /* AF_UNIX: SO_TYPE, SO_DOMAIN, buffers */
		if (!sockf(a1)) return E(ENOTSOCK); *(int *)a4 = a2 == 1 && a3 == 3 ? (FD(a1).kind == F_TCP ? 1 : 2) : a2 == 1 && a3 == 4 ? (int)FD(a1).cerr : 0; *(u32 *)a5 = 4; return 0; }   /* getsockopt: SO_ERROR 0 */
	case 51: case 52: if (a1 >= 0 && a1 < MAX_FD && FD(a1).kind == F_PIPE && FD(a1).unx) { zero((u8 *)a2, 2); *(u16 *)a2 = 1; *(u32 *)a3 = 2; return 0; }
	{ struct F *s = sockf(a1); if (!s) return E(ENOTSOCK); u8 *o = (u8 *)a2; zero(o, 16); *(u16 *)o = 2; if (nr == 52) move(o, s->peer, 16); else { *(u32 *)(o + 4) = sw32(R->ip); *(u16 *)(o + 2) = sw16((u16)s->lport); } *(u32 *)a3 = 16; return 0; }
	}
	if (nr >= 0 && nr < 512 && !(told[nr / 8] & (1 << (nr % 8)))) { told[nr / 8] |= (u8)(1 << (nr % 8)); e9("[linux: llamada "); e9n((u64)nr); e9(" sin hacer]\n"); }
	return E(ENOSYS);
}

/* ---- Loading the program ---- */
struct Ehdr { u8 ident[16]; u16 type, machine; u32 version; u64 entry, phoff, shoff; u32 flags; u16 ehsize, phentsize, phnum, shentsize, shnum, shstrndx; };
struct Phdr { u32 type, flags; u64 offset, vaddr, paddr, filesz, memsz, align; };
/* An ELF of the data disk into memory (position-independent: static-pie, a program with a loader, or the loader
 * itself): where it went, its program headers, its entry, and the loader it names (or ""). 0, or what is wrong. */
__attribute__((minsize)) static const char *elf_load(int e, u64 *base, u64 *phdr, u64 *entry, u32 *phnum, char *interp) {
	struct F img; zero(&img, sizeof img); interp[0] = 0; *phdr = 0;
	if (!load(&img, e)) return "error de lectura";
	const struct Ehdr *h = (const struct Ehdr *)img.data;
	const char *bad = 0;
	if (img.size < 64 || *(const u32 *)h->ident != 0x464c457f || h->ident[4] != 2 || h->machine != 62) bad = "no es un programa de Linux x86-64";
	else if (h->type != 3) bad = "ha de estar compilado sin direccion fija (pie o static-pie)";
	u64 span = 0;
	for (u32 i = 0; !bad && i < h->phnum; i++) {
		const struct Phdr *p = (const struct Phdr *)(img.data + h->phoff + i * h->phentsize);
		if (p->type == 1 && p->vaddr + p->memsz > span) span = p->vaddr + p->memsz;
		if (p->type == 3) { if (p->filesz >= 96 || p->offset + p->filesz > img.size) bad = "nombre del cargador no valido"; else { move(interp, img.data + p->offset, p->filesz); interp[p->filesz] = 0; } }
	}
	if (!bad && !(*base = mem_get((span + 4095) / 4096))) bad = "no hay memoria para el programa";
	for (u32 i = 0; !bad && i < h->phnum; i++) {
		const struct Phdr *p = (const struct Phdr *)(img.data + h->phoff + i * h->phentsize);
		if (p->type == 1) { move((void *)(*base + p->vaddr), img.data + p->offset, p->filesz); if (!*phdr && h->phoff >= p->offset && h->phoff < p->offset + p->filesz) *phdr = *base + p->vaddr + (h->phoff - p->offset); }
		if (p->type == 6) *phdr = *base + p->vaddr;
	}
	if (!bad) { *entry = *base + h->entry; *phnum = h->phnum; }
	mem_put((u64)img.data, img.cap / 4096);
	return bad;
}

/* The program of disk entry e, and the loader it names (PT_INTERP, 2026-12-04: programs with libraries, for Java;
 * the loader then maps the libraries itself through open and mmap), with a stack of 8 MiB: at its top the
 * strings, then argc, argv, envp and the aux vector. Where to start and the stack pointer; 0, or what is wrong. */
static char img_err[160];
__attribute__((minsize)) static const char *image(int e, const char *const *av, u32 na, const char *const *ev, u32 ne, u64 *pc, u64 *psp) {
	u64 base, phdr, entry, ibase = 0, ientry = 0; u32 phnum; char interp[96];
	const char *err = elf_load(e, &base, &phdr, &entry, &phnum, interp);
	if (!err && interp[0]) {
		int ie = find(path(interp));
		if (ie < 0) { const char *m = "falta su cargador en el disco de datos: ", *q = path(interp); u32 n = 0; while (*m) img_err[n++] = *m++; while (*q && n < sizeof img_err - 1) img_err[n++] = *q++; img_err[n] = 0; return img_err; }
		u64 ip; u32 in; char none[96];
		err = elf_load(ie, &ibase, &ip, &ientry, &in, none);
	}
	if (err) return err;
	const u64 STACK_PAGES = 2048; u64 st = mem_get(STACK_PAGES);
	if (!st) return "no hay memoria para la pila";
	u64 top = st + STACK_PAGES * 4096; stack_lo = st;
	u64 sp = top - 64; u64 rnd_at = sp; ((u64 *)rnd_at)[0] = rnd(); ((u64 *)rnd_at)[1] = rnd();
	u64 ap[64], ep[64];
	for (u32 i = 0; i < na; i++) { u64 n = len(av[i]) + 1; sp -= n; move((void *)sp, av[i], n); ap[i] = sp; }
	for (u32 i = 0; i < ne; i++) { u64 n = len(ev[i]) + 1; sp -= n; move((void *)sp, ev[i], n); ep[i] = sp; }
	sp -= 16; move((void *)sp, "x86_64\0\0", 8); u64 plat = sp;
	u64 aux[] = {3, phdr, 4, 56, 5, phnum, 6, 4096, 7, ibase, 8, 0, 9, entry, 11, 0, 12, 0, 13, 0, 14, 0, 23, 0, 25, rnd_at, 15, plat, 16, 0, 0, 0};
	{ u32 a, b, c, d; __asm__ volatile("cpuid" : "=a"(a), "=b"(b), "=c"(c), "=d"(d) : "a"(1), "c"(0)); aux[29] = d; }
	u64 words_n = 1 + na + 1 + ne + 1 + sizeof aux / 8;
	sp = (sp - words_n * 8) & ~15ull; stack_start = sp;
	u64 *q = (u64 *)sp; *q++ = na; for (u32 i = 0; i < na; i++) *q++ = ap[i]; *q++ = 0; for (u32 i = 0; i < ne; i++) *q++ = ep[i]; *q++ = 0;
	move(q, aux, sizeof aux);
	*pc = interp[0] ? ientry : entry; *psp = sp; return 0;
}
/* execve (2026-12-12): this process becomes the program of the disk (or the interpreter its "#!" line names): its
 * other threads end, its close-on-exec files close, its memory goes only once the new program is in, and the call
 * "returns" at the new program's start. A vfork parent goes on from here. */
#define OLD_OWN 0xFFFFFFFFu
__attribute__((minsize)) static i64 sys_execve(const char *p, const char *const *av, const char *const *ev) {
	static char xb[32768]; static const char *xa[64], *xe[64]; u64 xn = 0; u32 na = 0, ne = 0;
	char prog[100]; { const char *q = path(p); u64 n = len(q); if (n > 95) return E(36); move(prog, q, n + 1); }
	int e = find(prog); if (e < 0) return is_dir(prog) ? E(13) : E(ENOENT);
	#define XPUT(dst, str) do { const char *s_ = (str); u64 n_ = len(s_) + 1; if (xn + n_ > sizeof xb) return E(7); move(xb + xn, s_, n_); dst = xb + xn; xn += n_; } while (0)
	u8 sec[512]; char ip[96]; ip[0] = 0; const char *iarg = 0;
	if (D->dir[e].bytes >= 3 && D->leer(D->dir[e].lba, sec, 1) && sec[0] == '#' && sec[1] == '!') {   /* a script */
		u32 k = 2, n = 0; while (sec[k] == ' ') k++;
		while (k < 512 && sec[k] != ' ' && sec[k] != '\n' && n < 95) ip[n++] = (char)sec[k++]; ip[n] = 0;
		while (k < 512 && sec[k] == ' ') k++;
		static char ia[96]; u32 m = 0; while (k < 512 && sec[k] != '\n' && m < 95) ia[m++] = (char)sec[k++]; while (m && ia[m - 1] == ' ') m--; ia[m] = 0; if (m) iarg = ia;
		e = find(path(ip)); if (e < 0) return E(ENOENT);
		XPUT(xa[na], ip); na++; if (iarg) { XPUT(xa[na], iarg); na++; }
		XPUT(xa[na], p); na++;
		if (av && av[0]) av++;
	}
	for (; av && *av && na < 63; av++) { XPUT(xa[na], *av); na++; }
	for (; ev && *ev && ne < 63; ev++) { XPUT(xe[ne], *ev); ne++; }
	#undef XPUT
	u32 me = cur_pid;
	for (u32 i = 0; i < nreg; i++) if (reg[i].own == me) reg[i].own = OLD_OWN;
	for (u32 i = 0; i < nvr; i++) if (vr[i].own == me) vr[i].own = OLD_OWN;
	u64 pc, sp; char keep_exe[100]; move(keep_exe, prog_path, sizeof keep_exe); u64 keep_lo = stack_lo, keep_st = stack_start;
	move(prog_path, ip[0] ? path(ip) : prog, len(ip[0] ? path(ip) : prog) + 1);
	const char *err = image(e, xa, na, xe, ne, &pc, &sp);
	if (err) {
		mem_proc_back(me); for (u32 i = 0; i < nreg; i++) if (reg[i].own == OLD_OWN) reg[i].own = me;
		for (u32 i = 0; i < nvr; i++) if (vr[i].own == OLD_OWN) vr[i].own = me;
		move(prog_path, keep_exe, sizeof keep_exe); stack_lo = keep_lo; stack_start = keep_st;
		e9("[linux: execve "); e9(prog); e9(": "); e9(err); e9("]\n"); return E(8);   /* ENOEXEC */
	}
	for (u32 i = 0; i < MAX_TH; i++) if (i != cur && th[i].p == cp && th[i].state != T_FREE && th[i].state != T_DEAD) { th[i].state = T_DEAD; nlive--; }
	pr[cp].nth = 1;
	for (u32 i = 1; i <= 64; i++) if (pr[cp].sa[i].h > 1) zero(&pr[cp].sa[i], sizeof(struct SA));   /* caught signals: default again */
	th[cur].pend = 0; th[cur].ss_sp = th[cur].ss_size = 0;
	for (int i = 0; i < MAX_FD; i++) if (pr[cp].cx[i]) fd_close(i);
	mem_proc_back(OLD_OWN);
	th[cur].fs = 0; th[cur].ctid = 0; wrmsr(0xC0000100, 0);
	u64 *fr = (u64 *)(lx_ktop - 120); zero(fr, 120); fr[14] = sp; fr[13] = pc; fr[12] = 0x202;   /* user rsp, rip, rflags (interrupts open: 2026-12-12) */
	u8 *fx = (u8 *)(lx_ktop - LX_FRAME); zero(fx, 512); *(u16 *)fx = 0x37F; *(u32 *)(fx + 24) = 0x1F80;
	if (pr[cp].vf) { pr[cp].vf = 0; futex_wake(&pr[cp].vf, 1, ~0u); }
	return 0;
}

static u64 run_main(const struct Kapi *k, const char *args);
/* One program at a time (2026-12-13: coder's lab runs it from its own task, the user from the console): LINUX.MOD's
 * state is all static, so a second run waits for nothing and is refused before it touches any of it. */
__attribute__((minsize)) u64 mod_main(const struct Kapi *k, const char *args) {
	if (k->find("linux.ocupado")) {
		const char *a = args; while (*a == ' ') a++;
		if (*a != '>') k->print("linux: ya hay un programa de Linux en marcha\n");
		return 0;
	}
	k->publish("linux.ocupado", 1);
	u64 r = run_main(k, args);
	if (quiet) {   /* what it wrote, to its file, whatever way the run ended */
		struct Disco *d = (struct Disco *)k->find("disco");
		if (d && d->magic == DISCO_MAGIC && d->abrir()) { d->escribir(qfile, (const u8 *)qbuf, qn); d->cerrar(); }
		quiet = 0;
	}
	k->publish("linux.ocupado", 0);
	return r;
}
static u64 run_main(const struct Kapi *k, const char *args) {
	K = k; quiet = 0; qn = 0; hur_tid = hur_back = 0; keep_t0 = 0; tsc_start(); nreg = 0; zero(ofd, sizeof ofd); zero(pr, sizeof pr); zero(pp, sizeof pp); pr[0].used = 1; pr[0].pid = 1; pr[0].nth = 1; set_proc(0); zero(told, sizeof told); line_n = line_at = 0; exit_code = 0; zero(th, sizeof th); cur = 0; nlive = 1; last_tid = 1;
	while (*args == ' ') args++;
	/* ">ARCHIVO" and then "!SEGUNDOS": a quiet run (see quiet). */
	u64 qsecs = 5;
	if (*args == '>') {
		u32 n = 0; args++; while (*args && *args != ' ' && n < sizeof qfile - 1) qfile[n++] = *args++; qfile[n] = 0;
		while (*args == ' ') args++;
		if (*args == '!') { qsecs = 0; args++; while (*args >= '0' && *args <= '9') qsecs = qsecs * 10 + (u64)(*args++ - '0'); if (!qsecs) qsecs = 5; if (qsecs > 600) qsecs = 600; while (*args == ' ') args++; }
		if (n) quiet = 1;
	}
	if (!*args) { text("Uso: linux NOMBRE [ARGUMENTOS]  (un programa de Linux del disco de datos)\n"); return 0; }
	D = (struct Disco *)k->find("disco"); if (!D) { k->run("disco", ""); D = (struct Disco *)k->find("disco"); }
	if (!D || D->magic != DISCO_MAGIC) { text("linux: no hay disco de datos\n"); return 0; }
	if (!D->abrir()) { text("linux: "); text(D->error); text("\n"); return 0; }
	/* argv from the line: words split at spaces. */
	char words[512]; u32 nw = 0; u64 wl = 0; const char *argv0 = words; u32 starts[32];
	for (const char *a = args; *a && wl < sizeof words - 1 && nw < 32;) { while (*a == ' ') a++; if (!*a) break; starts[nw++] = (u32)wl; while (*a && *a != ' ' && wl < sizeof words - 1) words[wl++] = *a++; words[wl++] = 0; }
	/* Words NAME=VALUE before the program are its environment, as in a shell (2026-12-12: Java's launcher wants
	 * LD_LIBRARY_PATH set, or it runs itself again with execve). */
	u32 skip = 0, nx = 0; u64 xs[8];
	while (skip < nw && nx < 8) { const char *w = words + starts[skip]; u32 j = 0; while (w[j] && w[j] != '=' && w[j] != '/') j++; if (!j || w[j] != '=') break; xs[nx++] = starts[skip]; skip++; }
	traza = traza_todo = 0; for (u32 i = 0; i < nx; i++) { const char *w = words + xs[i]; if (w[0]=='L'&&w[1]=='X'&&w[2]=='T'&&w[3]=='R'&&w[4]=='A'&&w[5]=='Z'&&w[6]=='A'&&w[7]=='=') { traza = 1; traza_todo = w[8] == '2'; } }
	if (skip == nw) { text("linux: falta el programa\n"); D->cerrar(); return 0; }
	for (u32 i = skip; i < nw; i++) starts[i - skip] = starts[i];
	nw -= skip; argv0 = words + starts[0];
	/* "linux java ..." (2026-12-12): Java of the data disk (java/, made with jlink), with what its launcher needs
	 * (LD_LIBRARY_PATH exactly so, or it runs itself again with execve) and the options of java/opciones. */
	if (same(argv0, "java")) {
		/* java/opciones2 (2026-12-12): without -Xint, now that the compiled code has its signals; else java/opciones. */
		const char *jo = find("java/opciones2") >= 0 ? "@java/opciones2" : "@java/opciones";
		/* jdk/ (2026-12-12): the full runtime, if it is there; the classes stay in /java (-cp of the options). */
		int full = find("jdk/bin/java") >= 0;
		const char *jx[] = {full ? "jdk/bin/java" : "java/bin/java", full ? "LD_LIBRARY_PATH=/jdk/lib/server:/jdk/lib:/java/../lib" : "LD_LIBRARY_PATH=/java/lib/server:/java/lib:/java/../lib", jo};
		u32 at[3]; int ok = 1;
		for (u32 j = 0; j < 3; j++) { u64 n = len(jx[j]) + 1; if (wl + n > sizeof words) { ok = 0; break; } at[j] = (u32)wl; move(words + wl, jx[j], n); wl += n; }
		if (ok) {
			starts[0] = at[0];
			if (nx < 8) xs[nx++] = at[1];
			if (find(jo + 1) >= 0 && nw < 32) { for (u32 i = nw; i > 1; i--) starts[i] = starts[i - 1]; starts[1] = at[2]; nw++; }
			argv0 = words + starts[0];
		}
	}
	/* Java's tools (2026-12-12): javac, jshell, jar, keytool, jwebserver from java/bin, with what the launcher
	 * needs and JVM options of their own (_JAVA_OPTIONS: the defaults would reserve GiBs, and here a reservation is
	 * real memory); jshell runs its snippets in its own JVM (--execution local: no second process over a socket). */
	if (!same(argv0, "java") && (same(argv0, "javac") || same(argv0, "jshell") || same(argv0, "jar") || same(argv0, "keytool") || same(argv0, "jwebserver"))) {
		static char tp[32]; u32 n = 0; const char *q = find("jdk/bin/java") >= 0 ? "jdk/bin/" : "java/bin/"; while (*q) tp[n++] = *q++; q = argv0; while (*q && n < 31) tp[n++] = *q++; tp[n] = 0;
		const char *tx[] = {tp, tp[1] == 'd' ? "LD_LIBRARY_PATH=/jdk/lib/server:/jdk/lib:/java/../lib" : "LD_LIBRARY_PATH=/java/lib/server:/java/lib:/java/../lib", "_JAVA_OPTIONS=-XX:+UseSerialGC -Xmx128m -XX:ReservedCodeCacheSize=16m -XX:CompressedClassSpaceSize=32m -XX:TieredStopAtLevel=1", "--execution", "local"};
		int js = same(argv0, "jshell"); u32 at[5], m = js ? 5 : 3; int ok = 1;
		for (u32 j = 0; j < m; j++) { u64 k = len(tx[j]) + 1; if (wl + k > sizeof words) { ok = 0; break; } at[j] = (u32)wl; move(words + wl, tx[j], k); wl += k; }
		if (ok) {
			starts[0] = at[0];
			if (nx < 7) { xs[nx++] = at[1]; xs[nx++] = at[2]; }
			if (js && nw + 2 <= 32) { for (u32 i = nw + 1; i > 2; i--) starts[i] = starts[i - 2]; starts[1] = at[3]; starts[2] = at[4]; nw += 2; }
			argv0 = words + starts[0];
		}
	}
	int e = find(path(argv0));
	{ const char *pp = path(argv0); u64 n = len(pp); if (n > sizeof prog_path - 1) n = sizeof prog_path - 1; move(prog_path, pp, n); prog_path[n] = 0; }
	if (e < 0) { text("linux: no existe en el disco de datos: "); text(argv0); text("\n"); D->cerrar(); return 0; }
	u64 kst = mem_get0(16);
	if (!kst) { text("linux: no hay memoria para la pila\n"); mem_all_back(); D->cerrar(); return 0; }
	lx_ktop = kst + 16 * 4096;
	th[0].state = T_READY; th[0].tid = 1; th[0].kst = kst; th[0].ktop = lx_ktop; th[0].t0 = lx_ticks();
	static const char *env[] = {"HOME=/", "PATH=/", "TERM=dumb", "LANG=C.UTF-8", "USER=systemai"};
	const char *av[32], *ev[16]; u32 ne = 0;
	for (u32 i = 0; i < nw; i++) av[i] = words + starts[i];
	for (u32 i = 0; i < sizeof env / sizeof env[0]; i++) ev[ne++] = env[i];
	for (u32 i = 0; i < nx; i++) ev[ne++] = words + xs[i];
	u64 pc, sp;
	const char *err = image(e, av, nw, ev, ne, &pc, &sp);
	if (err) { text("linux: "); text(err); text("\n"); mem_all_back(); D->cerrar(); return 0; }
	for (int i = 0; i < 3; i++) { new_fd(); FD(i).kind = F_CON; FD(i).write = i > 0; }
	if (!k->find("usb.buscar")) k->run("usb", "");
	SCAN = (volatile struct Teclas *)k->find("teclas.scan"); MOUSE = (volatile struct Raton *)k->find("raton"); used_fb = hidden = 0;
	if (SCAN) scan_tail = esc_tail = SCAN->head & 63;
	e9(SCAN ? "[linux: teclado si]" : "[linux: teclado NO]"); e9(MOUSE ? "[linux: raton si]\n" : "[linux: raton NO]\n");
	q_end = lx_ticks() + qsecs * 1000; clock_start(); dbg_n = 0; st_keys = st_kbytes = st_mouse = st_mpk = st_try = st_calls = 0; st_t0 = lx_ticks();
	tm_disk_ms = tm_disk_b = tm_disk_n = tm_hit_b = tm_hit_n = tm_conn_ms = tm_conn_n = tm_dns_ms = tm_dns_n = tm_rx_b = 0; tm_t0 = K->ticks(); tmk_n = 0;
	/* The door, then the program; everything as it was afterwards. */
	u64 efer = rdmsr(0xC0000080), star = rdmsr(0xC0000081), lstar = rdmsr(0xC0000082), fmask = rdmsr(0xC0000084), fsb = rdmsr(0xC0000100);
	u16 cs; __asm__ volatile("mov %%cs,%0" : "=r"(cs));
	wrmsr(0xC0000081, (u64)cs << 32); wrmsr(0xC0000082, (u64)lx_entry); wrmsr(0xC0000084, 0x700);   /* syscall closes interrupts */ wrmsr(0xC0000080, efer | 1);
	{ u16 ss; __asm__ volatile("mov %%ss,%0" : "=r"(ss)); lx_cs = cs; lx_ss = ss; }
	/* Faults and page protection (2026-12-12): this CPU's IDT and tables, LINUX.MOD's while the program runs. */
	{ u64 cr4; __asm__ volatile("mov %%cr4, %0" : "=r"(cr4)); u32 a, b, c, d; __asm__ volatile("cpuid" : "=a"(a), "=b"(b), "=c"(c), "=d"(d) : "a"(0xD), "c"(0));
	  xsave_on = (cr4 & (1u << 18)) && b && b <= 4096; lx_xsa = xsave_on ? th[0].kst : 0; }
	st_faults = 0; __asm__ volatile("cli"); idt_start(); if (!pt_start()) e9("[linux: sin proteccion de memoria]\n");
	i64 code = lx_enter(pc, sp);
	pt_end(); idt_end();
	__asm__ volatile("sti");
	wrmsr(0xC0000080, efer); wrmsr(0xC0000081, star); wrmsr(0xC0000082, lstar); wrmsr(0xC0000084, fmask); wrmsr(0xC0000100, fsb);
	{ u64 tw = lx_ticks(); while (helpers && lx_ticks() - tw < 30000) k->dormir(10); }
	set_proc(0); for (u32 o = 1; o < MAX_OFD; o++) if (ofd[o].kind) ofd_release(&ofd[o]);
	e9("llamadas "); e9n(st_calls); e9(", lecturas de teclado "); e9n(st_keys); e9(" ("); e9n(st_kbytes); e9(" bytes), lecturas de raton "); e9n(st_mouse); e9(", paquetes del raton "); e9n(MOUSE ? MOUSE->packets : 0); e9(", teclas de consola "); e9n(st_try); e9(", fallos "); e9n(st_faults); e9(", virtual "); e9n(vm_pages / 256); e9(" MiB, "); e9n((lx_ticks() - st_t0) / 1000); e9(" s, codigo "); e9n((u64)code); e9("\n");
	if (!quiet) D->escribir("linux_registro.txt", (const u8 *)dbg, dbg_n);
	if (!quiet) {   /* linux_tiempos.txt: where the time went (ds: tenths of a second since the start) */
		u32 m = tmk_n; tmk_add("\ntotal "); tmk_num((K->ticks() - tm_t0) / 100); tmk_add(" ds\ndisco: "); tmk_num(tm_disk_n); tmk_add(" archivos, "); tmk_num(tm_disk_b >> 20); tmk_add(" MiB en "); tmk_num(tm_disk_ms); tmk_add(" ms\nRAM: ");
		tmk_num(tm_hit_n); tmk_add(" archivos, "); tmk_num(tm_hit_b >> 20); tmk_add(" MiB (copia en RAM: "); tmk_num(CC ? dc_bytes >> 20 : 0); tmk_add(" MiB; archivos en RAM: "); tmk_num(CC ? rf_bytes >> 20 : 0); tmk_add(" MiB)\nconexiones: ");
		tmk_num(tm_conn_n); tmk_add(" en "); tmk_num(tm_conn_ms); tmk_add(" ms\nDNS: "); tmk_num(tm_dns_n); tmk_add(" en "); tmk_num(tm_dns_ms); tmk_add(" ms\nrecibido: "); tmk_num(tm_rx_b >> 10); tmk_add(" KiB\n");
		(void)m;
		if (CC) for (u32 r = 0; r < 10; r++) {   /* the files copied most (opens x size), counted since the PC started */
			int b = -1; u64 bv = 0; for (u32 i = 0; i < MAX_DC; i++) if (dc[i].data && !(dc[i].hits & 0x80000000u) && (u64)dc[i].hits * dc[i].bytes > bv) { bv = (u64)dc[i].hits * dc[i].bytes; b = (int)i; }
			if (b < 0) break; tmk_add("  "); tmk_num(dc[b].hits); tmk_add(" x "); tmk_num(dc[b].bytes >> 10); tmk_add(" KiB "); tmk_add(dc[b].name); tmk_add("\n"); dc[b].hits |= 0x80000000u; }
		if (CC) for (u32 i = 0; i < MAX_DC; i++) if (dc[i].hits & 0x80000000u) dc[i].hits &= 0x7FFFFFFFu;
		D->escribir("linux_tiempos.txt", (const u8 *)tmk, tmk_n);
	}
	mem_all_back(); dc_end();
	D->cerrar();
	/* What was typed for the program does not reach the console; a program that drew leaves it clean. */
	if (hidden) { hidden = 0; k->publish("linux.escondido", 0); return 0; }   /* it ended minimised: the screen is another's */
	if (!quiet) { while (k->trykey() >= 0) {} if (used_fb) k->cls(); }
	text("[programa terminado, codigo "); dec((u64)code); text("]\n");
	return 0;
}
