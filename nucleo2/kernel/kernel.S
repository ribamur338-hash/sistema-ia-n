/* Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
 * Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
 * Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
 * Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE. */
/* Sistema IA Ñ nucleo2: the kernel, in x86-64 assembly (user, 2026-11-14: "el nucleo nuevo solo", "codigo
 * maquina"). Only kernel work: interrupts and exceptions, the clock, memory, the keyboard, a text screen,
 * the console and the module loader. Everything else (appearance, drivers, network, programs) is a module.
 *
 * Modules never use kernel addresses: the loader hands each one a pointer to the link table (KAPI, see
 * include/kapi.h) in RDI and its arguments in RSI. Every kernel function follows the SysV ABI: arguments in
 * RDI, RSI; RAX returns; RBX, RBP, R12-R15 kept.
 *
 * Loaded by boot/stage2.S at 1 MiB with RDI = boot info (0x6000): +8 framebuffer, +16 pitch, +20 width,
 * +24 height, +56 pack address, +64 pack bytes. 4 GiB are identity-mapped with 2 MiB pages. */
.code64
.text
.global _start
_start:
	.ascii "SAIKRN2\0"
	.long _image_end - _start
	.long kentry - _start

.set FONT, 0xB000
.set E820, 0x5000
.set COLOR_BG, 0x061323
.set COLOR_FG, 0xE4DCC8
.set COLOR_HI, 0xE8CA85
.set COLOR_ERR, 0xFF7B6B
.set KEY_F1, 5                  /* the code F1 gives (a control code no letter uses) */
.set RESERVED_PAGES, 8192       /* 0..32 MiB: kernel, boot data, pack */
.set MAX_PAGES, 16777216        /* 64 GiB: the most RAM the kernel maps and counts */
.set MAX_GIB, 64

/* ------------------------------------------------------------------ entry */
kentry:
	cli
	movq %rdi, boot_info(%rip)
	leaq _bss_start(%rip), %rdi
	leaq _bss_end(%rip), %rcx
	subq %rdi, %rcx
	xorl %eax, %eax
	rep stosb
	leaq kstack_top(%rip), %rsp
	lgdt gdtr(%rip)
	movw $0x10, %ax
	movw %ax, %ds
	movw %ax, %es
	movw %ax, %ss
	leaq 1f(%rip), %rax
	pushq $0x08
	pushq %rax
	lretq
1:	call fpu_init
	call idt_init
	call pic_init
	call con_init
	call mem_init
	call sched_init
	call con_shadow_init
	sti
	movl $COLOR_HI, con_fg(%rip)
	leaq s_banner(%rip), %rdi
	call k_print
	movl $COLOR_FG, con_fg(%rip)
	call cmd_ver
	leaq s_hint(%rip), %rdi
	call k_print
	call boot_list
	call shell
2:	hlt
	jmp 2b

/* Floating point and vectors for modules: x87 and SSE always (x86-64 has them); AVX when the processor
 * and XSAVE allow it (the AI engine uses AVX2). The kernel itself uses none of them. */
fpu_init:
	pushq %rbx
	movq %cr0, %rax
	andq $~0x0C, %rax           /* EM and TS off */
	orq $0x22, %rax             /* MP, NE */
	movq %rax, %cr0
	fninit
	movq %cr4, %rax
	orq $0x600, %rax            /* OSFXSR, OSXMMEXCPT */
	movq %rax, %cr4
	movl $1, %eax
	cpuid
	btl $26, %ecx               /* XSAVE */
	jnc 1f
	btl $28, %ecx               /* AVX */
	jnc 1f
	movq %cr4, %rax
	orq $0x40000, %rax          /* OSXSAVE */
	movq %rax, %cr4
	xorl %ecx, %ecx
	movl $7, %eax               /* x87, SSE, AVX */
	xorl %edx, %edx
	xsetbv
	movb $1, have_avx(%rip)
1:	popq %rbx
	ret

/* ------------------------------------------------------------------ interrupts */
.macro ISR_NOERR n
isr\n:	pushq $0
	pushq $\n
	jmp isr_common
.endm
.macro ISR_ERR n
isr\n:	pushq $\n
	jmp isr_common
.endm
.irp n, 0,1,2,3,4,5,6,7,9,15,16,18,19,20,22,23,24,25,26,27,28,31
ISR_NOERR \n
.endr
.irp n, 8,10,11,12,13,14,17,21,29,30
ISR_ERR \n
.endr
.irp n, 32,33,34,35,36,37,38,39,40,41,42,43,44,45,46,47
ISR_NOERR \n
.endr
isr_switch:                     /* int $49: to another task now (2026-12-20) */
	pushq $0
	pushq $49
	jmp isr_common
isr_other:
	pushq $0
	pushq $255
	jmp isr_common

isr_common:
	pushq %rax
	pushq %rcx
	pushq %rdx
	pushq %rbx
	pushq %rbp
	pushq %rsi
	pushq %rdi
	pushq %r8
	pushq %r9
	pushq %r10
	pushq %r11
	pushq %r12
	pushq %r13
	pushq %r14
	pushq %r15
	cld
	movq %rsp, %rdi
	call isr_dispatch
	testq %rax, %rax            /* another task's frame: continue there */
	jz 1f
	movq %rax, %rsp
1:	popq %r15
	popq %r14
	popq %r13
	popq %r12
	popq %r11
	popq %r10
	popq %r9
	popq %r8
	popq %rdi
	popq %rsi
	popq %rbp
	popq %rbx
	popq %rdx
	popq %rcx
	popq %rax
	addq $16, %rsp
	iretq

/* Frame: r15 +0 ... rax +112, vector +120, error +128, rip +136, cs +144, rflags +152, rsp +160. */
isr_dispatch:
	movq 120(%rdi), %rax
	cmpq $32, %rax
	jb exception
	cmpq $32, %rax
	jne 1f
	incq ticks(%rip)
	movb $0x20, %al
	outb %al, $0x20
	pushq %rdi
	call account_tick           /* 2026-11-28: whose was the last millisecond (process manager) */
	call run_timers             /* interrupts stay closed: no nesting */
	rdtsc                       /* the timers' time is theirs, not the interrupted code's */
	shlq $32, %rdx
	orq %rdx, %rax
	movq %rax, last_tsc(%rip)
	popq %rdi
	jmp sched_tick
1:	cmpq $49, %rax
	je sched_now
	cmpq $33, %rax
	jne 2f
	pushq %rdi
	call kbd_irq
	popq %rdi
	jmp eoi_master
2:	cmpq $48, %rax
	jae 3f
	cmpq $40, %rax
	jb eoi_master
	movb $0x20, %al
	outb %al, $0xA0
eoi_master:
	movb $0x20, %al
	outb %al, $0x20
3:	xorl %eax, %eax
	ret

/* An exception in the kernel or a module: the facts on screen, then stop. */
exception:
	movq %rdi, %rbx
	movl $COLOR_ERR, con_fg(%rip)
	leaq s_exc(%rip), %rdi
	call k_print
	movq 120(%rbx), %rdi
	call k_print_dec
	leaq s_exc_err(%rip), %rdi
	call k_print
	movq 128(%rbx), %rdi
	call k_print_hex
	leaq s_exc_rip(%rip), %rdi
	call k_print
	movq 136(%rbx), %rdi
	call k_print_hex
	leaq s_exc_cr2(%rip), %rdi
	call k_print
	movq %cr2, %rdi
	call k_print_hex
	leaq s_exc_rsp(%rip), %rdi
	call k_print
	movq 160(%rbx), %rdi
	call k_print_hex
	leaq s_exc_end(%rip), %rdi
	call k_print
1:	cli
	hlt
	jmp 1b

idt_init:
	leaq idt(%rip), %rdi
	xorl %ecx, %ecx
1:	cmpl $48, %ecx
	jae 2f
	leaq isr_table(%rip), %rax
	movq (%rax,%rcx,8), %rax
	jmp 3f
2:	leaq isr_other(%rip), %rax
	cmpl $49, %ecx
	jne 3f
	leaq isr_switch(%rip), %rax
3:	movw %ax, (%rdi)
	movw $0x08, 2(%rdi)
	movw $0x8E00, 4(%rdi)
	shrq $16, %rax
	movw %ax, 6(%rdi)
	shrq $16, %rax
	movl %eax, 8(%rdi)
	movl $0, 12(%rdi)
	addq $16, %rdi
	incl %ecx
	cmpl $256, %ecx
	jb 1b
	lidt idtr(%rip)
	ret

/* PIC at vectors 32..47 with only the clock and the keyboard; PIT at 1000 Hz. */
pic_init:
	movb $0x11, %al
	outb %al, $0x20
	outb %al, $0xA0
	movb $0x20, %al
	outb %al, $0x21
	movb $0x28, %al
	outb %al, $0xA1
	movb $4, %al
	outb %al, $0x21
	movb $2, %al
	outb %al, $0xA1
	movb $1, %al
	outb %al, $0x21
	outb %al, $0xA1
	movb $0xFC, %al
	outb %al, $0x21
	movb $0xFF, %al
	outb %al, $0xA1
	movb $0x34, %al
	outb %al, $0x43
	movb $0xA9, %al             /* 1193182 / 1193 = 1000 Hz */
	outb %al, $0x40
	movb $0x04, %al
	outb %al, $0x40
	ret

/* ------------------------------------------------------------------ keyboard (PS/2 set 1, Spanish) */
kbd_irq:
	inb $0x60, %al
	movzbl %al, %eax
kb_scan:                            /* EAX = one set-1 byte, from PS/2 or from a module (k_key_scan) */
	cmpl $0xE0, %eax
	jne 1f
	movb $1, kb_e0(%rip)
	ret
1:	movl %eax, %edx
	andl $0x80, %edx            /* release */
	andl $0x7F, %eax
	cmpb $0, kb_e0(%rip)
	je 3f
	movb $0, kb_e0(%rip)
	cmpl $0x38, %eax            /* right Alt = AltGr */
	jne 2f
	testl %edx, %edx
	setz kb_altgr(%rip)
	ret
2:	cmpl $0x1C, %eax            /* keypad Enter */
	jne 9f
	testl %edx, %edx
	jnz 9f
	movl $10, %edi
	jmp kb_push
3:	cmpl $0x2A, %eax
	je 4f
	cmpl $0x36, %eax
	jne 5f
4:	testl %edx, %edx
	setz kb_shift(%rip)
	ret
5:	testl %edx, %edx
	jnz 9f
	cmpl $0x3A, %eax            /* Caps Lock */
	jne 6f
	xorb $1, kb_caps(%rip)
	ret
6:	cmpl $0x59, %eax
	jae 9f
	leaq kb_altgr_map(%rip), %rcx
	cmpb $0, kb_altgr(%rip)
	jne 7f
	leaq kb_norm(%rip), %rcx
	movzbl (%rcx,%rax), %edi
	movb kb_shift(%rip), %r8b
	call kb_is_letter
	testl %esi, %esi
	jz 8f
	xorb kb_caps(%rip), %r8b
8:	testb %r8b, %r8b
	jz 10f
	leaq kb_shift_map(%rip), %rcx
7:	movzbl (%rcx,%rax), %edi
10:	testl %edi, %edi
	jz 9f
	cmpl $1, %edi               /* dead acute */
	jne 11f
	movb $1, kb_dead(%rip)
	ret
11:	cmpb $0, kb_dead(%rip)
	je kb_push
	movb $0, kb_dead(%rip)
	leaq kb_vowels(%rip), %rcx
	xorl %eax, %eax
12:	movzbl (%rcx,%rax,2), %edx
	testl %edx, %edx
	jz kb_push
	cmpl %edx, %edi
	je 13f
	incl %eax
	jmp 12b
13:	movzbl 1(%rcx,%rax,2), %edi
kb_push:
	movl kb_head(%rip), %eax
	leal 1(%rax), %edx
	andl $63, %edx
	cmpl kb_tail(%rip), %edx
	je 9f
	leaq kb_ring(%rip), %rcx
	movb %dil, (%rcx,%rax)
	movl %edx, kb_head(%rip)
9:	ret

/* k_key_scan: DIL = one byte of PS/2 scan code set 1. A keyboard driver module (USB) hands its keys here,
 * so every keyboard goes through the same Spanish layout, Caps Lock, AltGr and dead keys. */
k_key_scan:
	pushfq
	cli
	movzbl %dil, %eax
	call kb_scan
	popfq
	ret

/* k_map_uncached: RDI = physical address, RSI = bytes. Device registers must not be cached: the 2 MiB pages
 * that cover them get PCD and PWT (the old kernel mapped the xHCI that way, flags 0x9b). RAX = 1, or 0 if the
 * range is not mapped. */
k_map_uncached:
	testq %rsi, %rsi
	jz 3f
	leaq -1(%rdi,%rsi), %rsi    /* last byte */
	shrq $21, %rdi
	shrq $21, %rsi
	movq mapped_gib(%rip), %rax
	shlq $9, %rax               /* 2 MiB pages mapped */
	cmpq %rax, %rsi
	jae 3f
	leaq pt_pd(%rip), %rcx
1:	orq $0x18, (%rcx,%rdi,8)
	movq %rdi, %rax
	shlq $21, %rax
	invlpg (%rax)
	incq %rdi
	cmpq %rsi, %rdi
	jbe 1b
	movl $1, %eax
	ret
3:	xorl %eax, %eax
	ret

/* k_mapear: RDI = physical address, RSI = bytes of device registers; RAX = the address to use, 0 if it cannot.
 * 2026-12-18 (other PCs): UEFI puts devices above the RAM the kernel maps (0xC000000000...). What is inside the map
 * stays where it is, as k_map_uncached leaves it (the HP: always); the rest gets 2 MiB slots of a 1 GiB window in
 * the last entry of the PML4, whose tables exist from the start, so LINUX.MOD's copies of the PML4 share them. */
k_mapear:
	testq %rsi, %rsi
	jz 2f
	movq %rdi, %rax
	addq %rsi, %rax
	jc 2f
	decq %rax
	shrq $30, %rax
	cmpq mapped_gib(%rip), %rax
	jae 1f
	pushq %rdi
	call k_map_uncached
	popq %rdi
	testl %eax, %eax
	jz 2f
	movq %rdi, %rax
	ret
1:	movl $0x9B, %edx            /* present, writable, 2 MiB, not cached */
	jmp win_map
2:	xorl %eax, %eax
	ret

/* win_map: RDI = physical address, RSI = bytes, RDX = page flags; RAX = address in the window, or 0. The same
 * stretch asked for again gets the same slots. */
.set WINDOW, 0xFFFFFF8000000000
win_map:
	movq %rdi, %rax
	shrq $52, %rax
	jnz 9f
	pushfq
	cli
	leaq -1(%rdi,%rsi), %rsi
	movq %rdi, %r8
	shrq $21, %r8               /* first 2 MiB page */
	shrq $21, %rsi
	subq %r8, %rsi
	incq %rsi                   /* pages */
	shlq $21, %r8
	orq %rdx, %r8               /* the first slot's entry */
	movl win_used(%rip), %r9d
	leaq win_pd(%rip), %r10
	xorl %ecx, %ecx
1:	leaq (%rcx,%rsi), %rax
	cmpq %r9, %rax
	ja 3f
	cmpq %r8, (%r10,%rcx,8)
	jne 2f
	leaq -1(%rsi), %r11
	shlq $21, %r11
	addq %r8, %r11
	cmpq %r11, -8(%r10,%rax,8)
	je 5f
2:	incq %rcx
	jmp 1b
3:	movq %r9, %rcx              /* new slots */
	leaq (%rcx,%rsi), %rax
	cmpq $512, %rax
	ja 8f
	movl %eax, win_used(%rip)
4:	movq %r8, (%r10,%r9,8)
	addq $0x200000, %r8
	incq %r9
	cmpq %rax, %r9
	jb 4b
5:	movq %rcx, %rax
	shlq $21, %rax
	andl $0x1FFFFF, %edi
	orq %rdi, %rax
	movabsq $WINDOW, %rdx
	orq %rdx, %rax
	popfq
	ret
8:	popfq
9:	xorl %eax, %eax
	ret

/* k_timer_add: RDI = function, RSI = period in ms (at least 1). The function runs from the clock interrupt,
 * with interrupts closed: it must be short and never wait. RAX = 1, or 0 when the 8 places are taken. */
k_timer_add:
	testq %rsi, %rsi
	jnz 1f
	movl $1, %esi
1:	leaq timers(%rip), %rcx
	movl $8, %edx
2:	cmpq $0, (%rcx)
	je 3f
	addq $24, %rcx
	decl %edx
	jnz 2b
	xorl %eax, %eax
	ret
3:	pushfq
	cli
	movq %rsi, 8(%rcx)
	movq ticks(%rip), %rax
	addq %rsi, %rax
	movq %rax, 16(%rcx)
	movq %rdi, (%rcx)
	popfq
	movl $1, %eax
	ret

/* run_timers: from the clock interrupt. Modules may use SSE: their vector registers are saved around them. */
run_timers:
	pushq %rbx
	pushq %r12
	pushq %r13
	pushq %r14
	pushq %rbp
	movq %rsp, %rbp
	andq $-16, %rsp
	subq $512, %rsp
	fxsave64 (%rsp)
	leaq timers(%rip), %rbx
	movl $8, %r12d
1:	movq (%rbx), %rax
	testq %rax, %rax
	jz 2f
	movq 16(%rbx), %rcx
	cmpq ticks(%rip), %rcx
	ja 2f
	addq 8(%rbx), %rcx
	movq %rcx, 16(%rbx)
	movq %rax, %r13             /* 2026-11-28: each timer's time goes to its module */
	rdtsc
	shlq $32, %rdx
	orq %rdx, %rax
	movq %rax, %r14
	call *%r13
	rdtsc
	shlq $32, %rdx
	orq %rdx, %rax
	subq %r14, %rax
	movq %rax, %r14
	movq %r13, %rdi
	call owner_of
	call add_cycles
2:	addq $24, %rbx
	decl %r12d
	jnz 1b
	fxrstor64 (%rsp)
	movq %rbp, %rsp
	popq %rbp
	popq %r14
	popq %r13
	popq %r12
	popq %rbx
	ret

/* ------------------------------------------------------------------ process manager (2026-11-28)
 * User: "el administrador de procesos para ver que procesos estan usando la cpu y la ram, y poder detenerlos".
 * Each module run gets a place in mods (64 bytes: name 16, base, end, cycles, image pages u32, state u8 at 44
 * (0 free, 1 running, 2 resident, 3 stopped), pages asked for at 48). Each clock tick gives the time since the
 * last one (TSC) to whoever was interrupted: idle when it was a hlt, the module whose pages hold the RIP, or
 * the kernel. Timers are timed one by one. k_alloc and k_free count pages for the module that calls them. */
.set MAX_MODS, 32
/* owner_of: RDI = an address; EAX = the module's place, or -1. RAX, RCX, R8 change. */
owner_of:
	leaq mods(%rip), %r8
	xorl %ecx, %ecx
1:	cmpb $0, 44(%r8)
	je 2f
	cmpq 16(%r8), %rdi
	jb 2f
	cmpq 24(%r8), %rdi
	jae 2f
	movl %ecx, %eax
	ret
2:	addq $64, %r8
	incl %ecx
	cmpl $MAX_MODS, %ecx
	jb 1b
	movl $-1, %eax
	ret
/* add_cycles: EAX = place or -1, R14 = cycles. RAX, RCX change. */
add_cycles:
	cmpl $-1, %eax
	jne 1f
	addq %r14, kernel_cycles(%rip)
	ret
1:	shlq $6, %rax
	leaq mods(%rip), %rcx
	addq %r14, 32(%rcx,%rax)
	ret
/* account_tick: RDI = the interrupted frame (rip at +136). */
account_tick:
	pushq %r14
	pushq %rbx
	movq %rdi, %rbx
	rdtsc
	shlq $32, %rdx
	orq %rdx, %rax
	movq last_tsc(%rip), %rdx
	movq %rax, last_tsc(%rip)
	testq %rdx, %rdx
	jz 9f
	subq %rdx, %rax
	movq %rax, %r14
	movq 136(%rbx), %rdi
	cmpb $0xF4, -1(%rdi)        /* stopped in a hlt: nobody's */
	jne 1f
	addq %r14, idle_cycles(%rip)
	jmp 9f
1:	call owner_of
	call add_cycles
9:	movq %rbx, %rdi
	popq %rbx
	popq %r14
	ret
/* k_procesos: RAX = proc_info (include/procesos.h). */
k_procesos:
	leaq proc_info(%rip), %rax
	ret
/* k_parar: RDI = a module's place. Its tasks (not the calling one) are paused (state 5: never run, never
 * reused) and its timers put aside (timers_paused), so k_reanudar can give them back (user, 2026-11-28: "no hay
 * como reanudarla"); a resident one is marked stopped (its pages stay: others may still point into it).
 * EAX = how many were stopped, -1 if that place is empty. */
k_parar:
	cmpq $MAX_MODS, %rdi
	jae 8f
	pushfq
	cli
	movq %rdi, %rax
	shlq $6, %rax
	leaq mods(%rip), %r8
	addq %rax, %r8
	cmpb $0, 44(%r8)
	je 7f
	xorl %r9d, %r9d
	leal 1(%rdi), %r10d
	movl $1, %ecx
1:	leaq task_owner(%rip), %rax
	cmpb %r10b, (%rax,%rcx)
	jne 2f
	cmpl cur_task(%rip), %ecx
	je 2f
	leaq task_state(%rip), %rax
	movb (%rax,%rcx), %dl
	cmpb $1, %dl
	je 3f
	cmpb $2, %dl
	jne 2f
3:	movb $5, (%rax,%rcx)
	incl %r9d
2:	incl %ecx
	cmpl $MAX_TASKS, %ecx
	jb 1b
	leaq timers(%rip), %rcx
	leaq timers_paused(%rip), %r11
	movl $8, %edx
4:	movq (%rcx), %rax
	testq %rax, %rax
	jz 5f
	cmpq 16(%r8), %rax
	jb 5f
	cmpq 24(%r8), %rax
	jae 5f
	movq %rax, (%r11)
	movq $0, (%rcx)
	incl %r9d
5:	addq $24, %rcx
	addq $8, %r11
	decl %edx
	jnz 4b
	cmpb $2, 44(%r8)
	jne 6f
	movb $3, 44(%r8)
6:	popfq
	movl %r9d, %eax
	ret
7:	popfq
8:	movl $-1, %eax
	ret
/* k_reanudar: RDI = a module's place. What k_parar paused runs again: its paused tasks are ready, its timers
 * back where they were (from now on). EAX = how many, -1 if that place is empty. */
k_reanudar:
	cmpq $MAX_MODS, %rdi
	jae 8f
	pushfq
	cli
	movq %rdi, %rax
	shlq $6, %rax
	leaq mods(%rip), %r8
	addq %rax, %r8
	cmpb $0, 44(%r8)
	je 7f
	xorl %r9d, %r9d
	leal 1(%rdi), %r10d
	movl $1, %ecx
1:	leaq task_owner(%rip), %rax
	cmpb %r10b, (%rax,%rcx)
	jne 2f
	leaq task_state(%rip), %rax
	cmpb $5, (%rax,%rcx)
	jne 2f
	movb $1, (%rax,%rcx)
	incl %r9d
2:	incl %ecx
	cmpl $MAX_TASKS, %ecx
	jb 1b
	leaq timers(%rip), %rcx
	leaq timers_paused(%rip), %r11
	movl $8, %edx
4:	movq (%r11), %rax
	testq %rax, %rax
	jz 5f
	cmpq 16(%r8), %rax
	jb 5f
	cmpq 24(%r8), %rax
	jae 5f
	cmpq $0, (%rcx)             /* its slot taken meanwhile: it waits */
	jne 5f
	movq ticks(%rip), %rsi
	addq 8(%rcx), %rsi
	movq %rsi, 16(%rcx)
	movq %rax, (%rcx)
	movq $0, (%r11)
	incl %r9d
5:	addq $24, %rcx
	addq $8, %r11
	decl %edx
	jnz 4b
	cmpb $3, 44(%r8)
	jne 6f
	movb $2, 44(%r8)
6:	popfq
	movl %r9d, %eax
	ret
7:	popfq
8:	movl $-1, %eax
	ret


/* ------------------------------------------------------------------ tasks (2026-11-21)
 * Multitasking on this core (user: "que cuando algo está funcionando no paralice lo demás"): up to 16 tasks,
 * each with its own stack and its own vector state (XSAVE with AVX, else FXSAVE). The clock switches every
 * SLICE_MS to the next ready task; a sleeping task wakes at its time. Task 0 is what started (the console, the
 * interface). Code that closes interrupts is not switched away from. The keep flag of mod_run is per task. */
.set MAX_TASKS, 16
.set SLICE_MS, 10
sched_init:
	movl $1, %edi
	call k_alloc
	movq %rax, task_xsave(%rip)
	movw $0x037F, (%rax)
	movl $0x1F80, 24(%rax)
	movb $1, task_state(%rip)
	movl $0, cur_task(%rip)
	movl $SLICE_MS, slice_left(%rip)
	movb $1, sched_on(%rip)
	ret

/* save_vec / load_vec: R11 = the task's area (a page). EAX, EDX change. */
save_vec:
	cmpb $0, have_avx(%rip)
	je 1f
	movl $7, %eax
	xorl %edx, %edx
	xsave64 (%r11)
	ret
1:	fxsave64 (%r11)
	ret
load_vec:
	cmpb $0, have_avx(%rip)
	je 1f
	movl $7, %eax
	xorl %edx, %edx
	xrstor64 (%r11)
	ret
1:	fxrstor64 (%r11)
	ret

/* sched_now: from int $49 (k_dormir, k_tarea_fin), RDI = the calling task's frame. Before 2026-12-20 a task that went
 * to sleep kept the CPU in a hlt until the next tick: 8 connections being opened took half of the browser's time. */
sched_now:
	cmpb $0, sched_on(%rip)
	je 1f
	leaq task_state(%rip), %r8
	movl cur_task(%rip), %eax
	jmp sched_next
1:	xorl %eax, %eax
	ret
/* sched_tick: from the clock, RDI = the interrupted task's frame. RAX = the frame to continue in, or 0. */
sched_tick:
	cmpb $0, sched_on(%rip)
	je 9f
	leaq task_state(%rip), %r8
	leaq task_wake(%rip), %r9
	movq ticks(%rip), %rdx
	xorl %ecx, %ecx
1:	cmpb $2, (%r8,%rcx)         /* sleepers whose time has come */
	jne 2f
	cmpq (%r9,%rcx,8), %rdx
	jb 2f
	movb $1, (%r8,%rcx)
2:	incl %ecx
	cmpl $MAX_TASKS, %ecx
	jb 1b
	movl cur_task(%rip), %eax
	cmpb $1, (%r8,%rax)         /* still ready: switched only when its slice is over */
	jne 3f
	movq 136(%rdi), %r10        /* 2026-12-02: waiting in a hlt, it gives up the rest of its slice: */
	cmpb $0xF4, -1(%r10)        /* the console waiting for a key took half of the AI's time */
	je 3f
	decl slice_left(%rip)
	jg 9f
3:
sched_next:
	movl $SLICE_MS, slice_left(%rip)
	movl %eax, %ecx
	movl $MAX_TASKS, %edx
4:	incl %ecx
	cmpl $MAX_TASKS, %ecx
	jb 5f
	xorl %ecx, %ecx
5:	cmpb $1, (%r8,%rcx)
	je 6f
	decl %edx
	jnz 4b
	jmp 9f                      /* no other is ready: this one goes on */
6:	cmpl %eax, %ecx
	je 9f
	movl %ecx, %esi             /* the next one */
	leaq task_rsp(%rip), %r9
	movq %rdi, (%r9,%rax,8)
	movzbl mod_keep(%rip), %edx
	leaq task_keep(%rip), %r10
	movb %dl, (%r10,%rax)
	leaq task_xsave(%rip), %r10
	movq (%r10,%rax,8), %r11
	call save_vec
	movl %esi, cur_task(%rip)
	leaq task_keep(%rip), %r10
	movb (%r10,%rsi), %dl
	movb %dl, mod_keep(%rip)
	leaq task_xsave(%rip), %r10
	movq (%r10,%rsi,8), %r11
	call load_vec
	leaq task_rsp(%rip), %r9
	movq (%r9,%rsi,8), %rax
	ret
9:	xorl %eax, %eax
	ret

/* k_tarea: RDI = function (called with RSI), RSI = its argument, RDX = stack pages (0 = 16, 64 KiB).
 * EAX = the task's number, or -1. The task ends when the function returns. */
k_tarea:
	pushq %rbx
	pushq %r12
	pushq %r13
	pushq %r14
	pushq %r15
	movq %rdi, %r12
	movq %rsi, %r13
	movq %rdx, %r14
	testq %r14, %r14
	jnz 1f
	movl $16, %r14d
1:	pushfq
	cli
	leaq task_state(%rip), %r8
	movl $1, %ebx
2:	cmpb $0, (%r8,%rbx)
	je 3f
	cmpb $3, (%r8,%rbx)
	je 3f
	incl %ebx
	cmpl $MAX_TASKS, %ebx
	jb 2b
	popfq
	movl $-1, %eax
	jmp 9f
3:	movb (%r8,%rbx), %r15b      /* 3: a finished one, whose pages go back first */
	movb $4, (%r8,%rbx)         /* taken while it is being made */
	popfq
	cmpb $3, %r15b
	jne 4f
	leaq task_stack(%rip), %rax
	movq (%rax,%rbx,8), %rdi
	leaq task_pages(%rip), %rax
	movq (%rax,%rbx,8), %rsi
	call k_free
	leaq task_xsave(%rip), %rax
	movq (%rax,%rbx,8), %rdi
	movl $1, %esi
	call k_free
4:	movl $1, %edi
	call k_alloc
	testq %rax, %rax
	jz 8f
	leaq task_xsave(%rip), %rcx
	movq %rax, (%rcx,%rbx,8)
	movw $0x037F, (%rax)
	movl $0x1F80, 24(%rax)
	movq %r14, %rdi
	call k_alloc
	testq %rax, %rax
	jz 7f
	leaq task_stack(%rip), %rcx
	movq %rax, (%rcx,%rbx,8)
	leaq task_pages(%rip), %rcx
	movq %r14, (%rcx,%rbx,8)
	movq %r14, %rcx
	shlq $12, %rcx
	addq %rax, %rcx             /* the top */
	leaq -176(%rcx), %rdx       /* a frame as if interrupted: 15 registers, vector, error, iret */
	movq %r12, 64(%rdx)         /* rdi */
	movq %r13, 72(%rdx)         /* rsi */
	leaq task_start(%rip), %rax
	movq %rax, 136(%rdx)
	movq $0x08, 144(%rdx)
	movq $0x202, 152(%rdx)
	movq %rcx, 160(%rdx)
	movq $0x10, 168(%rdx)
	leaq task_rsp(%rip), %rcx
	movq %rdx, (%rcx,%rbx,8)
	leaq task_keep(%rip), %rcx
	movb $0, (%rcx,%rbx)
	movq 40(%rsp), %rdi         /* 2026-11-28: the module that asked for it (0 = the kernel) */
	call owner_of
	incl %eax
	leaq task_owner(%rip), %rcx
	movb %al, (%rcx,%rbx)
	leaq task_state(%rip), %rcx
	movb $1, (%rcx,%rbx)        /* ready */
	movl %ebx, %eax
	jmp 9f
7:	leaq task_xsave(%rip), %rcx
	movq (%rcx,%rbx,8), %rdi
	movl $1, %esi
	call k_free
8:	leaq task_state(%rip), %rcx
	movb $0, (%rcx,%rbx)
	movl $-1, %eax
9:	popq %r15
	popq %r14
	popq %r13
	popq %r12
	popq %rbx
	ret
task_start:
	andq $-16, %rsp
	movq %rdi, %rax
	movq %rsi, %rdi
	call *%rax
	call k_tarea_fin

/* k_tarea_fin: the calling task ends (its pages go back when its place is taken again). Not for task 0. */
k_tarea_fin:
	cli
	movl cur_task(%rip), %ecx
	testl %ecx, %ecx
	jz 2f
	leaq task_state(%rip), %rax
	movb $3, (%rax,%rcx)
	sti
	int $49
1:	hlt
	jmp 1b
2:	sti
	ret

/* k_ceder: the rest of this slice to the others (nothing when interrupts are closed). */
k_ceder:
	pushfq
	popq %rax
	testl $0x200, %eax
	jz 1f
	movl $1, slice_left(%rip)
	hlt
1:	ret

/* k_dormir: RDI = milliseconds; the others run meanwhile. With interrupts closed it waits on the clock. */
k_dormir:
	pushfq
	popq %rax
	testl $0x200, %eax
	jz 3f
	cli
	movl cur_task(%rip), %ecx
	movq ticks(%rip), %rdx
	addq %rdi, %rdx
	leaq task_wake(%rip), %rax
	movq %rdx, (%rax,%rcx,8)
	leaq task_state(%rip), %rax
	movb $2, (%rax,%rcx)
	sti
	int $49                     /* another ready task now; if there is none, the CPU rests */
1:	movl cur_task(%rip), %ecx
	leaq task_state(%rip), %rax
	cmpb $2, (%rax,%rcx)
	jne 3f
	hlt
	jmp 1b
3:	ret

/* k_tarea_actual: EAX = the number of the calling task (0 = the first). */
k_tarea_actual:
	movl cur_task(%rip), %eax
	ret

/* k_run: RDI = module name (as typed), RSI = arguments. How the interface and the AI call other modules. */
k_run:
	jmp run_named

/* k_keep: the module that calls it stays in memory when it returns (drivers, services). */
k_keep:
	movb $1, mod_keep(%rip)
	ret

/* ESI = 1 when the byte in EDI is a letter that Caps Lock turns (a-z, n tilde, c cedilla). */
kb_is_letter:
	xorl %esi, %esi
	cmpl $'a', %edi
	jb 1f
	cmpl $'z', %edi
	jbe 2f
1:	cmpl $0xA4, %edi
	je 2f
	cmpl $0x87, %edi
	jne 3f
2:	movl $1, %esi
3:	ret

/* k_getkey: waits for a key; RAX = the character (CP437). */
k_getkey:
1:	cli
	movl kb_tail(%rip), %eax
	cmpl kb_head(%rip), %eax
	jne 2f
	sti
	hlt
	jmp 1b
2:	leaq kb_ring(%rip), %rcx
	movzbl (%rcx,%rax), %edx
	incl %eax
	andl $63, %eax
	movl %eax, kb_tail(%rip)
	sti
	movl %edx, %eax
	ret

/* ------------------------------------------------------------------ screen */
con_init:
	movq boot_info(%rip), %rax
	movq 8(%rax), %rcx
	movq %rcx, con_fb(%rip)
	testq %rcx, %rcx
	jz 1f
	movl 16(%rax), %ecx
	movq %rcx, con_pitch(%rip)
	movl 20(%rax), %ecx
	movl %ecx, con_w(%rip)
	shrl $3, %ecx
	movl %ecx, con_cols(%rip)
	movl 24(%rax), %ecx
	movl %ecx, con_h(%rip)
	shrl $4, %ecx
	movl %ecx, con_rows(%rip)
	jmp 2f
1:	movb $1, con_text(%rip)     /* no VBE: VGA text 80x25 */
	movq $0xB8000, con_fb(%rip)
	movl $80, con_cols(%rip)
	movl $25, con_rows(%rip)
2:	movl $COLOR_FG, con_fg(%rip)
	movl $COLOR_BG, con_bg(%rip)
	jmp k_cls

/* The scroll copies from a picture of the screen in RAM: reading video memory is slow on real machines. */
con_shadow_init:
	cmpb $0, con_text(%rip)
	jne 1f
	movl con_w(%rip), %eax
	shll $2, %eax
	movq %rax, con_spitch(%rip)
	imull con_h(%rip), %eax
	addl $4095, %eax
	shrl $12, %eax
	movl %eax, %edi
	call k_alloc
	testq %rax, %rax
	jz 1f
	movq %rax, con_shadow(%rip)
	call k_cls
1:	ret

k_cls:
	cmpb $0, con_text(%rip)
	je 1f
	movq con_fb(%rip), %rdi
	movl $80*25, %ecx
	movw $0x1F20, %ax
	rep stosw
	jmp 3f
1:	movl con_bg(%rip), %eax
	movq %rax, %rdx
	shlq $32, %rdx
	orq %rdx, %rax
	xorl %r8d, %r8d
2:	cmpl con_h(%rip), %r8d
	jae 4f
	movq %r8, %rdi
	imulq con_pitch(%rip), %rdi
	addq con_fb(%rip), %rdi
	movl con_w(%rip), %ecx
	shrl $1, %ecx
	rep stosq
	incl %r8d
	jmp 2b
4:	movq con_shadow(%rip), %rdi
	testq %rdi, %rdi
	jz 3f
	movq con_spitch(%rip), %rcx
	imull con_h(%rip), %ecx
	shrl $3, %ecx
	rep stosq
3:	movl $0, con_x(%rip)
	movl $0, con_y(%rip)
	ret

/* con_glyph: EDI = character, ESI = column, EDX = row. */
con_glyph:
	cmpb $0, con_text(%rip)
	je 1f
	imull $80, %edx, %eax
	addl %esi, %eax
	movq con_fb(%rip), %rcx
	movb %dil, (%rcx,%rax,2)
	movb $0x1F, 1(%rcx,%rax,2)
	ret
1:	pushq %rbx
	pushq %r12
	pushq %r13
	pushq %r14
	movzbl %dil, %eax
	shll $4, %eax
	addl $FONT, %eax
	movq %rax, %r8              /* font rows */
	shll $4, %edx
	movl %edx, %r9d             /* first pixel row */
	shll $3, %esi
	movl %esi, %r10d            /* first pixel column */
	xorl %r11d, %r11d           /* row 0..15 */
2:	movzbl (%r8,%r11), %ebx
	leal (%r9,%r11), %eax
	movq %rax, %r12
	imulq con_pitch(%rip), %r12
	addq con_fb(%rip), %r12
	leaq (%r12,%r10,4), %r12
	xorl %r13d, %r13d
	movq con_shadow(%rip), %r14
	testq %r14, %r14
	jz 3f
	imulq con_spitch(%rip), %rax
	addq %rax, %r14
	leaq (%r14,%r10,4), %r13
3:	movl $8, %ecx
4:	movl con_bg(%rip), %eax
	testb $0x80, %bl
	jz 5f
	movl con_fg(%rip), %eax
5:	movl %eax, (%r12)
	testq %r13, %r13
	jz 6f
	movl %eax, (%r13)
	addq $4, %r13
6:	addq $4, %r12
	shlb $1, %bl
	decl %ecx
	jnz 4b
	incl %r11d
	cmpl $16, %r11d
	jb 2b
	popq %r14
	popq %r13
	popq %r12
	popq %rbx
	ret

con_scroll:
	cmpb $0, con_text(%rip)
	je 1f
	movq con_fb(%rip), %rdi
	leaq 160(%rdi), %rsi
	movl $80*24, %ecx
	rep movsw
	movl $80, %ecx
	movw $0x1F20, %ax
	rep stosw
	ret
1:	pushq %rbx
	movq con_shadow(%rip), %rbx
	testq %rbx, %rbx
	jz 5f
	movq con_spitch(%rip), %rax
	shlq $4, %rax
	leaq (%rbx,%rax), %rsi
	movq %rbx, %rdi
	movl con_h(%rip), %ecx
	subl $16, %ecx
	imulq con_spitch(%rip), %rcx
	shrq $3, %rcx
	rep movsq
	movl con_bg(%rip), %eax
	movq %rax, %rdx
	shlq $32, %rdx
	orq %rdx, %rax
	movq con_spitch(%rip), %rcx
	shlq $1, %rcx               /* 16 rows in qwords */
	rep stosq
	xorl %r8d, %r8d             /* the whole picture to the screen */
2:	cmpl con_h(%rip), %r8d
	jae 4f
	movq %r8, %rsi
	imulq con_spitch(%rip), %rsi
	addq %rbx, %rsi
	movq %r8, %rdi
	imulq con_pitch(%rip), %rdi
	addq con_fb(%rip), %rdi
	movl con_w(%rip), %ecx
	shrl $1, %ecx
	rep movsq
	incl %r8d
	jmp 2b
4:	popq %rbx
	ret
5:	xorl %r8d, %r8d             /* no picture yet: straight on the screen */
6:	movl con_h(%rip), %eax
	subl $16, %eax
	cmpl %eax, %r8d
	jae 7f
	movq %r8, %rdi
	imulq con_pitch(%rip), %rdi
	addq con_fb(%rip), %rdi
	leaq 16(%r8), %rsi
	imulq con_pitch(%rip), %rsi
	addq con_fb(%rip), %rsi
	movl con_w(%rip), %ecx
	shrl $1, %ecx
	rep movsq
	incl %r8d
	jmp 6b
7:	movl con_bg(%rip), %eax
	movq %rax, %rdx
	shlq $32, %rdx
	orq %rdx, %rax
8:	cmpl con_h(%rip), %r8d
	jae 4b
	movq %r8, %rdi
	imulq con_pitch(%rip), %rdi
	addq con_fb(%rip), %rdi
	movl con_w(%rip), %ecx
	shrl $1, %ecx
	rep stosq
	incl %r8d
	jmp 8b

/* k_putc: DIL = character. Also to port 0xE9 (QEMU's debug console). */
k_putc:
	pushfq                      /* the cursor is shared by the tasks */
	cli
	call k_putc_raw
	popfq
	ret
k_putc_raw:
	pushq %rbx
	movzbl %dil, %ebx
	movl %ebx, %eax
	outb %al, $0xE9
	cmpl $10, %ebx
	jne 1f
	movl $0, con_x(%rip)
	incl con_y(%rip)
	jmp 4f
1:	cmpl $13, %ebx
	jne 2f
	movl $0, con_x(%rip)
	jmp 5f
2:	cmpl $8, %ebx
	jne 3f
	cmpl $0, con_x(%rip)
	je 5f
	decl con_x(%rip)
	movl $' ', %edi
	movl con_x(%rip), %esi
	movl con_y(%rip), %edx
	call con_glyph
	jmp 5f
3:	movl %ebx, %edi
	movl con_x(%rip), %esi
	movl con_y(%rip), %edx
	call con_glyph
	incl con_x(%rip)
	movl con_x(%rip), %eax
	cmpl con_cols(%rip), %eax
	jb 5f
	movl $0, con_x(%rip)
	incl con_y(%rip)
4:	movl con_y(%rip), %eax
	cmpl con_rows(%rip), %eax
	jb 5f
	call con_scroll
	movl con_rows(%rip), %eax
	decl %eax
	movl %eax, con_y(%rip)
5:	popq %rbx
	ret

/* k_print: RDI = text ending in 0. */
k_print:
	pushq %rbx
	movq %rdi, %rbx
1:	movzbl (%rbx), %edi
	testl %edi, %edi
	jz 2f
	call k_putc
	incq %rbx
	jmp 1b
2:	popq %rbx
	ret

/* k_print_hex: RDI = number, as 0x... without leading zeros. */
k_print_hex:
	pushq %rbx
	pushq %r12
	movq %rdi, %rbx
	movl $'0', %edi
	call k_putc
	movl $'x', %edi
	call k_putc
	movl $60, %r12d
	xorl %ecx, %ecx
1:	movq %rbx, %rax
	movl %r12d, %ecx
	shrq %cl, %rax
	andl $15, %eax
	testl %r12d, %r12d
	jz 2f
	testl %eax, %eax
	jnz 2f
	cmpb $0, hex_started(%rip)
	je 4f
2:	movb $1, hex_started(%rip)
	leaq s_hexdigits(%rip), %rdx
	movzbl (%rdx,%rax), %edi
	call k_putc
4:	subl $4, %r12d
	jns 1b
	movb $0, hex_started(%rip)
	popq %r12
	popq %rbx
	ret

/* k_print_dec: RDI = number, in decimal. */
k_print_dec:
	pushq %rbx
	subq $32, %rsp
	movq %rdi, %rax
	leaq 31(%rsp), %rbx
	movb $0, (%rbx)
	movl $10, %ecx
1:	xorl %edx, %edx
	divq %rcx
	addb $'0', %dl
	decq %rbx
	movb %dl, (%rbx)
	testq %rax, %rax
	jnz 1b
	movq %rbx, %rdi
	call k_print
	addq $32, %rsp
	popq %rbx
	ret

/* ------------------------------------------------------------------ memory: one bit per 4 KiB page, all the RAM up to 64 GiB
 * (user, 2026-11-14: the HP has 16 GB and the first version only saw the 3.4 GB below 4 GiB). */
mem_init:
	pushq %rbx
	pushq %r12
	pushq %r13
	leaq page_map(%rip), %rdi
	movl $MAX_PAGES/8, %ecx
	movb $0xFF, %al
	rep stosb
	movzwl E820+4, %r12d        /* entries */
	movl $E820+16, %ebx
1:	testl %r12d, %r12d
	jz 4f
	cmpl $1, 16(%rbx)           /* usable RAM */
	jne 3f
	movq (%rbx), %rax           /* first whole page */
	addq $4095, %rax
	shrq $12, %rax
	movq (%rbx), %r13
	addq 8(%rbx), %r13
	shrq $12, %r13              /* end page */
	cmpq $MAX_PAGES, %r13
	jbe 7f
	movq $MAX_PAGES, %r13
7:	cmpq page_limit(%rip), %r13 /* the end of the highest RAM */
	jbe 2f
	movq %r13, page_limit(%rip)
2:	cmpq %r13, %rax
	jae 3f
	btrq %rax, page_map(%rip)
	incq pages_total(%rip)
	incq %rax
	jmp 2b
3:	addl $24, %ebx
	decl %r12d
	jmp 1b
4:	xorl %eax, %eax             /* the first 32 MiB stay the kernel's */
5:	btsq %rax, page_map(%rip)
	jc 6f
	decq pages_total(%rip)
6:	incl %eax
	cmpl $RESERVED_PAGES, %eax
	jb 5b
	movq pages_total(%rip), %rax
	movq %rax, pages_free(%rip)
	call paging_init
	popq %r13
	popq %r12
	popq %rbx
	ret

/* paging_init: the kernel's own tables, identity with 2 MiB pages from 0 to the end of the RAM (at least
 * 4 GiB, so the screen and the devices below 4 GiB stay reachable; at most 64 GiB). Replaces the 4 GiB
 * that the second stage mapped. */
paging_init:
	movq page_limit(%rip), %rax
	addq $262143, %rax          /* pages -> GiB, rounded up */
	shrq $18, %rax
	cmpq $4, %rax
	jae 1f
	movl $4, %eax
1:	cmpq $MAX_GIB, %rax
	jbe 2f
	movl $MAX_GIB, %eax
2:	movq %rax, mapped_gib(%rip)
	leaq pt_pd(%rip), %rdi      /* the directories: 512 entries of 2 MiB per GiB */
	movq %rax, %rcx
	shlq $9, %rcx
	movl $0x83, %edx            /* present, writable, 2 MiB */
3:	movq %rdx, (%rdi)
	addq $0x200000, %rdx
	addq $8, %rdi
	decq %rcx
	jnz 3b
	leaq pt_pdpt(%rip), %rdi
	leaq pt_pd(%rip), %rdx
	orq $3, %rdx
	movq %rax, %rcx
4:	movq %rdx, (%rdi)
	addq $4096, %rdx
	addq $8, %rdi
	decq %rcx
	jnz 4b
	leaq pt_pdpt(%rip), %rdx
	orq $3, %rdx
	movq %rdx, pt_pml4(%rip)
	leaq win_pd(%rip), %rdx     /* the devices' window (k_mapear) */
	orq $3, %rdx
	movq %rdx, win_pdpt(%rip)
	leaq win_pdpt(%rip), %rdx
	orq $3, %rdx
	movq %rdx, pt_pml4+4088(%rip)
	leaq pt_pml4(%rip), %rax
	movq %rax, %cr3
	/* A screen above the map (some UEFI PCs) moves to the window, write-combining (PAT entry 4, only then). */
	cmpb $0, con_text(%rip)
	jne 5f
	movq con_fb(%rip), %rdi
	movl con_h(%rip), %esi
	imulq con_pitch(%rip), %rsi
	leaq -1(%rdi,%rsi), %rax
	shrq $30, %rax
	cmpq mapped_gib(%rip), %rax
	jb 5f
	movl $0x277, %ecx
	rdmsr
	movb $1, %dl
	wrmsr
	movl $0x1083, %edx
	call win_map
	testq %rax, %rax
	jz 5f
	movq %rax, con_fb(%rip)
	movq boot_info(%rip), %rdx
	movq %rax, 8(%rdx)
5:	ret

/* k_alloc: RDI = pages; RAX = address of that many contiguous zeroed pages, or 0. */
/* 2026-11-28: the pages are counted for the module that asks (process manager). */
k_alloc:
	movq (%rsp), %r10
	pushq %rdi
	pushq %r10
	call k_alloc_raw
	popq %rdi
	popq %r11
	testq %rax, %rax
	jz 9f
	pushq %rax
	pushfq
	cli
	call owner_of
	cmpl $-1, %eax
	je 8f
	shlq $6, %rax
	leaq mods(%rip), %rcx
	addq %r11, 48(%rcx,%rax)
8:	popfq
	popq %rax
9:	ret
k_alloc_raw:
	pushfq                      /* the page map is shared by the tasks */
	cli
	testq %rdi, %rdi
	jz 9f
	/* 2026-12-20: the same first hole as before, but from the first free page (page_first: all below it is used)
	 * and 64 pages at a look. One by one from the start took 72 % of the CPU with WebKit, interrupts closed. */
	movq page_first(%rip), %rax
	movl $RESERVED_PAGES, %ecx
	cmpq %rcx, %rax
	cmovbq %rcx, %rax
	movq $-1, %r11              /* the first free page seen */
1:	leaq (%rax,%rdi), %rdx      /* the next free page from RAX */
	cmpq page_limit(%rip), %rdx
	ja 8f
	movq %rax, %rdx
	shrq $6, %rdx
	movq page_map(,%rdx,8), %r8
	notq %r8
	movl %eax, %ecx
	shrq %cl, %r8               /* CL counts modulo 64; by 0 it leaves the flags */
	testq %r8, %r8
	jnz 2f
	orq $63, %rax
	incq %rax
	jmp 1b
2:	bsfq %r8, %r8
	addq %r8, %rax              /* candidate start */
	leaq (%rax,%rdi), %rdx
	cmpq page_limit(%rip), %rdx
	ja 8f
	cmpq $-1, %r11
	cmoveq %rax, %r11
	movq %rax, %r10
3:	movq %r10, %rdx             /* the next used page from R10 */
	shrq $6, %rdx
	movq page_map(,%rdx,8), %r8
	movl %r10d, %ecx
	shrq %cl, %r8
	testq %r8, %r8
	jz 6f
	bsfq %r8, %r8
	addq %r8, %r10
	movq %r10, %rdx
	subq %rax, %rdx
	cmpq %rdi, %rdx
	jae 7f
	movq %r10, %rax             /* too small a hole: on from its end */
	jmp 1b
6:	orq $63, %r10
	incq %r10
	movq %r10, %rdx
	subq %rax, %rdx
	cmpq %rdi, %rdx
	jb 3b
7:	leaq (%rax,%rdi), %rdx
	cmpq %rax, %r11             /* the first free ones taken: the next search starts after them */
	cmoveq %rdx, %r11
	movq %r11, page_first(%rip)
4:	xorl %ecx, %ecx
5:	leaq (%rax,%rcx), %rdx
	btsq %rdx, page_map(%rip)
	incq %rcx
	cmpq %rdi, %rcx
	jb 5b
	subq %rdi, pages_free(%rip)
	popfq                       /* the zeroing may take long: tasks run meanwhile */
	movq %rax, %rdx
	shlq $12, %rdx
	pushq %rdx
	movq %rdx, %r8
	movq %rdi, %rcx
	shlq $9, %rcx               /* qwords */
	movq %r8, %rdi
	xorl %eax, %eax
	rep stosq
	popq %rax
	ret
8:	cmpq $-1, %r11
	je 9f
	movq %r11, page_first(%rip)
9:	popfq
	xorl %eax, %eax
	ret

/* k_free: RDI = address from k_alloc, RSI = pages. */
k_free:
	movq (%rsp), %r10
	pushfq
	cli
	pushq %rsi
	pushq %r10
	call k_free_raw
	popq %rdi
	call owner_of
	popq %r11
	cmpl $-1, %eax
	je 1f
	shlq $6, %rax
	leaq mods(%rip), %rcx
	subq %r11, 48(%rcx,%rax)
1:	popfq
	ret
k_free_raw:
	shrq $12, %rdi
	testq %rsi, %rsi
	jz 2f
1:	cmpq $RESERVED_PAGES, %rdi
	jb 3f
	cmpq $MAX_PAGES, %rdi
	jae 2f
	btrq %rdi, page_map(%rip)
	jnc 3f
	incq pages_free(%rip)
	cmpq page_first(%rip), %rdi
	jae 3f
	movq %rdi, page_first(%rip)
3:	incq %rdi
	decq %rsi
	jnz 1b
2:	ret

/* k_ticks: RAX = milliseconds since start. */
k_ticks:
	movq ticks(%rip), %rax
	ret

/* k_boot_info: RAX = the boot info (screen, pack). */
k_boot_info:
	movq boot_info(%rip), %rax
	ret

/* ------------------------------------------------------------------ services: modules link to each other by name */
/* k_publish: RDI = name (up to 31 letters), RSI = value (usually a function or a table). Same name again
 * replaces it; RSI = 0 removes it. RAX = 1 done, 0 when the 64 places are full or the name is too long. */
k_publish:
	pushfq
	cli
	call k_publish_raw
	popfq
	ret
k_publish_raw:
	pushq %rbx
	pushq %r12
	pushq %r13
	movq %rdi, %r12
	movq %rsi, %r13
	movq %rdi, %rcx             /* length below 32 */
1:	cmpb $0, (%rcx)
	je 2f
	incq %rcx
	jmp 1b
2:	subq %rdi, %rcx
	jz 8f
	cmpq $32, %rcx
	jae 8f
	call k_find_slot
	testq %rax, %rax
	jnz 4f
	testq %r13, %r13            /* removing what is not there */
	jz 7f
	leaq services(%rip), %rax   /* a free place */
	movl $64, %ecx
3:	cmpb $0, (%rax)
	je 5f
	addq $40, %rax
	decl %ecx
	jnz 3b
	jmp 8f
5:	movq %rax, %rbx
	movq %r12, %rsi
	movq %rbx, %rdi
6:	movb (%rsi), %dl
	movb %dl, (%rdi)
	incq %rsi
	incq %rdi
	testb %dl, %dl
	jnz 6b
	movq %rbx, %rax
4:	movq %r13, 32(%rax)
	testq %r13, %r13
	jnz 7f
	movb $0, (%rax)
7:	movl $1, %eax
	jmp 9f
8:	xorl %eax, %eax
9:	popq %r13
	popq %r12
	popq %rbx
	ret

/* k_find: RDI = name; RAX = its value, 0 when nobody published it. */
k_find:
	pushfq
	cli
	call k_find_raw
	popfq
	ret
k_find_raw:
	call k_find_slot
	testq %rax, %rax
	jz 1f
	movq 32(%rax), %rax
1:	ret

/* k_find_slot: RDI = name; RAX = its place (32-byte name, 8-byte value) or 0. Keeps RDI. */
k_find_slot:
	pushq %rbx
	leaq services(%rip), %rbx
	movl $64, %r8d
1:	cmpb $0, (%rbx)
	je 3f
	xorl %ecx, %ecx
2:	movb (%rdi,%rcx), %al
	cmpb (%rbx,%rcx), %al
	jne 3f
	testb %al, %al
	jz 4f
	incl %ecx
	cmpl $32, %ecx
	jb 2b
3:	addq $40, %rbx
	decl %r8d
	jnz 1b
	xorl %eax, %eax
	popq %rbx
	ret
4:	movq %rbx, %rax
	popq %rbx
	ret

/* boot_list: the pack entry ARRANQUE is plain text, one console line per line; each runs at start as if
 * typed (user, 2026-11-14: "el nucleo llama al interface y aparece Sistema IA Ñ"). What starts, and in which
 * order, is decided by that list, never by the kernel. Without it, the console. */
boot_list:
	pushq %rbx
	pushq %r12
	pushq %r13
	pushq %r14
	pushq %r15
	subq $8, %rsp
	call pack_count
	movl %eax, %r12d
	testl %r12d, %r12d
	jz 9f
	movq boot_info(%rip), %rax
	movq 56(%rax), %r13
	leaq 64(%r13), %rbx
1:	movq %rbx, %rdi
	leaq s_arranque(%rip), %rsi
	call name12_eq
	testl %eax, %eax
	jnz 2f
	addq $20, %rbx
	decl %r12d
	jnz 1b
	jmp 9f
2:	movl 12(%rbx), %r14d        /* text */
	addq %r13, %r14
	movl 16(%rbx), %r15d        /* bytes left */
3:	testl %r15d, %r15d
	jz 9f
	leaq line_buf(%rip), %rdi
	xorl %ecx, %ecx
4:	testl %r15d, %r15d
	jz 6f
	movb (%r14), %al
	incq %r14
	decl %r15d
	cmpb $10, %al
	je 6f
	cmpb $13, %al
	je 4b
	cmpl $126, %ecx
	jae 4b
	movb %al, (%rdi,%rcx)
	incl %ecx
	jmp 4b
6:	movb $0, (%rdi,%rcx)
	testl %ecx, %ecx
	jz 3b
	cmpb $'#', (%rdi)           /* a note, not a line to run */
	je 3b
	call execute
	jmp 3b
9:	addq $8, %rsp
	popq %r15
	popq %r14
	popq %r13
	popq %r12
	popq %rbx
	ret

/* ------------------------------------------------------------------ console */
shell:
	subq $8, %rsp               /* never returns; keeps calls 16-byte aligned */
	movl $COLOR_HI, con_fg(%rip)
	leaq s_prompt(%rip), %rdi
	call k_print
	movl $COLOR_FG, con_fg(%rip)
	call read_line
	call execute
	addq $8, %rsp
	jmp shell

/* read_line: the typed line into line_buf, ending in 0. */
read_line:
	pushq %rbx
	xorl %ebx, %ebx
1:	call k_getkey
	cmpl $KEY_F1, %eax          /* F1 on an empty line: the boot list again (the interface, the AI) */
	jne 4f
	testl %ebx, %ebx
	jnz 1b
	movl $10, %edi
	call k_putc
	call boot_list
	movl $COLOR_HI, con_fg(%rip)
	leaq s_prompt(%rip), %rdi
	call k_print
	movl $COLOR_FG, con_fg(%rip)
	jmp 1b
4:	cmpl $10, %eax
	je 3f
	cmpl $8, %eax
	jne 2f
	testl %ebx, %ebx
	jz 1b
	decl %ebx
	movl $8, %edi
	call k_putc
	jmp 1b
2:	cmpl $32, %eax
	jb 1b
	cmpl $126, %ebx
	jae 1b
	leaq line_buf(%rip), %rcx
	movb %al, (%rcx,%rbx)
	incl %ebx
	movl %eax, %edi
	call k_putc
	jmp 1b
3:	leaq line_buf(%rip), %rcx
	movb $0, (%rcx,%rbx)
	movl $10, %edi
	call k_putc
	popq %rbx
	ret

/* execute: the first word of line_buf picks a command or a module; the rest are its arguments. */
execute:
	pushq %rbx
	pushq %r12
	leaq line_buf(%rip), %rbx
1:	cmpb $' ', (%rbx)
	jne 2f
	incq %rbx
	jmp 1b
2:	cmpb $0, (%rbx)
	je 9f
	movq %rbx, %r12             /* end of the word -> 0, arguments after */
3:	movb (%r12), %al
	testb %al, %al
	jz 4f
	cmpb $' ', %al
	je 5f
	cmpb $'A', %al              /* lower case */
	jb 6f
	cmpb $'Z', %al
	ja 6f
	addb $32, %al
	movb %al, (%r12)
6:	incq %r12
	jmp 3b
5:	movb $0, (%r12)
	incq %r12
	jmp 7f
4:	/* no arguments: R12 points at the 0 */
7:	leaq commands(%rip), %rcx
8:	movq (%rcx), %rsi
	testq %rsi, %rsi
	jz 10f
	movq %rbx, %rdi
	pushq %rcx
	call str_eq
	popq %rcx
	testl %eax, %eax
	jnz 11f
	addq $16, %rcx
	jmp 8b
11:	movq %r12, %rdi
	call *8(%rcx)
	jmp 9f
10:	movq %rbx, %rdi
	movq %r12, %rsi
	call run_named
9:	popq %r12
	popq %rbx
	ret

/* str_eq: RDI, RSI; EAX = 1 when equal. */
str_eq:
	xorl %eax, %eax
1:	movb (%rdi), %dl
	cmpb (%rsi), %dl
	jne 2f
	testb %dl, %dl
	jz 3f
	incq %rdi
	incq %rsi
	jmp 1b
3:	movl $1, %eax
2:	ret

/* help: the kernel's own commands, then every nucleo2 module in the pack with its own line (its header's
 * offset 28 points at mod_ayuda). A new module shows up here by itself: help is never rewritten. */
cmd_help:
	pushq %rbx
	pushq %r12
	pushq %r13
	leaq s_help(%rip), %rdi
	call k_print
	call pack_count
	movl %eax, %r12d
	testl %r12d, %r12d
	jz 9f
	leaq s_help_mods(%rip), %rdi
	call k_print
	movq boot_info(%rip), %rax
	movq 56(%rax), %r13
	leaq 64(%r13), %rbx
1:	movl 12(%rbx), %edi
	addq %r13, %rdi
	call mod_is_new
	testl %eax, %eax
	jz 8f
	xorl %ecx, %ecx             /* the name in lower case, without .MOD, in 15 columns */
2:	movzbl (%rbx,%rcx), %edi
	testl %edi, %edi
	jz 4f
	cmpl $'.', %edi
	je 4f
	cmpl $'A', %edi
	jb 3f
	cmpl $'Z', %edi
	ja 3f
	addl $32, %edi
3:	pushq %rcx
	pushq %rcx
	call k_putc
	popq %rcx
	popq %rcx
	incl %ecx
	cmpl $12, %ecx
	jb 2b
4:	cmpl $15, %ecx
	jae 5f
	pushq %rcx
	pushq %rcx
	movl $' ', %edi
	call k_putc
	popq %rcx
	popq %rcx
	incl %ecx
	jmp 4b
5:	movl 12(%rbx), %eax         /* module data */
	leaq (%r13,%rax), %rdx
	movl 28(%rdx), %eax         /* mod_ayuda offset */
	testl %eax, %eax
	jz 7f
	cmpl 12(%rdx), %eax         /* inside the image */
	jae 7f
	leaq (%rdx,%rax), %rdi
	call k_print
7:	movl $10, %edi
	call k_putc
8:	addq $20, %rbx
	decl %r12d
	jnz 1b
9:	popq %r13
	popq %r12
	popq %rbx
	ret

cmd_cls:
	jmp k_cls

cmd_ver:
	leaq s_ver(%rip), %rdi
	call k_print
	cmpb $0, con_text(%rip)
	je 1f
	leaq s_textmode(%rip), %rdi
	call k_print
	jmp 2f
1:	leaq s_screen(%rip), %rdi
	call k_print
	movl con_w(%rip), %edi
	call k_print_dec
	movl $'x', %edi
	call k_putc
	movl con_h(%rip), %edi
	call k_print_dec
	movl $10, %edi
	call k_putc
2:	leaq s_pack(%rip), %rdi
	call k_print
	call pack_count
	movq %rax, %rdi
	call k_print_dec
	leaq s_modules(%rip), %rdi
	jmp k_print

cmd_mem:
	leaq s_mem_total(%rip), %rdi
	call k_print
	movq pages_total(%rip), %rdi
	shrq $8, %rdi
	call k_print_dec
	leaq s_mem_free(%rip), %rdi
	call k_print
	movq pages_free(%rip), %rdi
	shrq $8, %rdi
	call k_print_dec
	leaq s_mib(%rip), %rdi
	call k_print
	leaq s_mapped(%rip), %rdi
	call k_print
	movq mapped_gib(%rip), %rdi
	call k_print_dec
	leaq s_gib(%rip), %rdi
	jmp k_print

/* k_rtc: RDI = 6 bytes for day, month, year (00-99), hour, minute, second of the PC's clock. */
k_rtc:
	pushq %rbx
1:	movb $0x0A, %al             /* wait until the clock is not updating */
	outb %al, $0x70
	inb $0x71, %al
	testb $0x80, %al
	jnz 1b
	leaq rtc_regs(%rip), %rbx
	xorl %ecx, %ecx
2:	movzbl (%rbx,%rcx), %eax
	outb %al, $0x70
	inb $0x71, %al
	movb %al, (%rdi,%rcx)
	incl %ecx
	cmpl $6, %ecx
	jb 2b
	movb $0x0B, %al
	outb %al, $0x70
	inb $0x71, %al
	testb $4, %al               /* binary already? */
	jnz 4f
	xorl %ecx, %ecx             /* BCD -> binary */
3:	movzbl (%rdi,%rcx), %eax
	movl %eax, %r8d
	andl $15, %r8d
	shrl $4, %eax
	imull $10, %eax
	addl %r8d, %eax
	movb %al, (%rdi,%rcx)
	incl %ecx
	cmpl $6, %ecx
	jb 3b
4:	popq %rbx
	ret

/* k_trykey: RAX = the next key, or -1 at once when none is waiting. */
k_trykey:
	cli
	movl kb_tail(%rip), %eax
	cmpl kb_head(%rip), %eax
	jne 1f
	sti
	movq $-1, %rax
	ret
1:	leaq kb_ring(%rip), %rcx
	movzbl (%rcx,%rax), %edx
	incl %eax
	andl $63, %eax
	movl %eax, kb_tail(%rip)
	sti
	movl %edx, %eax
	ret

cmd_hora:
	pushq %rbx
	leaq rtc_vals(%rip), %rdi
	call k_rtc
	leaq rtc_vals(%rip), %rbx   /* day, month, year, hour, minute, second */
	movzbl 0(%rbx), %edi
	call print2
	movl $'/', %edi
	call k_putc
	movzbl 1(%rbx), %edi
	call print2
	leaq s_y20(%rip), %rdi
	call k_print
	movzbl 2(%rbx), %edi
	call print2
	movl $' ', %edi
	call k_putc
	movzbl 3(%rbx), %edi
	call print2
	movl $':', %edi
	call k_putc
	movzbl 4(%rbx), %edi
	call print2
	movl $':', %edi
	call k_putc
	movzbl 5(%rbx), %edi
	call print2
	leaq s_rtc(%rip), %rdi
	call k_print
	popq %rbx
	ret

/* print2: EDI = 0..99 with two digits. */
print2:
	movl %edi, %eax
	xorl %edx, %edx
	movl $10, %ecx
	divl %ecx
	pushq %rdx
	leal '0'(%rax), %edi
	call k_putc
	popq %rdx
	leal '0'(%rdx), %edi
	jmp k_putc

/* Restart as the old SALIR.MOD learned on the HP: a full chipset reset first (0xCF9 = 0x0E), so no old RAM
 * or network card state survives; the keyboard controller's warm reset only if that does nothing. */
cmd_reiniciar:
	leaq s_reboot(%rip), %rdi
	call k_print
	cli
	movb $0x0E, %al
	movw $0xCF9, %dx
	outb %al, %dx
	movl $1000000, %ecx
5:	pause
	decl %ecx
	jnz 5b
	movl $100000, %ecx
1:	inb $0x64, %al
	testb $2, %al
	jz 2f
	decl %ecx
	jnz 1b
2:	movb $0xFE, %al
	outb %al, $0x64
	movl $1000000, %ecx
3:	pause
	decl %ecx
	jnz 3b
	movb $0x06, %al
	movw $0xCF9, %dx
	outb %al, %dx
	lidt null_idtr(%rip)
	int3
4:	hlt
	jmp 4b

/* ------------------------------------------------------------------ module pack and loader */
/* pack_count: RAX = entries in the pack, 0 without one. */
pack_count:
	movq boot_info(%rip), %rax
	movl 64(%rax), %ecx
	testl %ecx, %ecx
	jz 1f
	movq 56(%rax), %rax
	movl 16(%rax), %eax
	ret
1:	xorl %eax, %eax
	ret

cmd_mods:
	pushq %rbx
	pushq %r12
	pushq %r13
	call pack_count
	movl %eax, %r12d
	testl %r12d, %r12d
	jnz 1f
	leaq s_nopack(%rip), %rdi
	call k_print
	jmp 9f
1:	movq boot_info(%rip), %rax
	movq 56(%rax), %r13         /* pack */
	leaq 64(%r13), %rbx         /* entries */
2:	testl %r12d, %r12d
	jz 9f
	movq %rbx, %rsi             /* name: 12 bytes, may lack its 0 */
	movl $12, %ecx
3:	movzbl (%rsi), %edi
	testl %edi, %edi
	jz 4f
	pushq %rsi
	pushq %rcx
	call k_putc
	popq %rcx
	popq %rsi
	incq %rsi
	decl %ecx
	jnz 3b
4:	movl $' ', %edi
	call k_putc
	movl 16(%rbx), %edi
	call k_print_dec
	leaq s_bytes(%rip), %rdi
	call k_print
	movq %rbx, %rdi
	leaq s_arranque(%rip), %rsi
	call name12_eq
	leaq s_bootlist(%rip), %rdi
	testl %eax, %eax
	jnz 5f
	movl 12(%rbx), %eax
	leaq (%r13,%rax), %rdi
	call mod_is_new
	leaq s_old(%rip), %rdi
	testl %eax, %eax
	jz 5f
	leaq s_new(%rip), %rdi
5:	call k_print
	addq $20, %rbx
	decl %r12d
	jmp 2b
9:	popq %r13
	popq %r12
	popq %rbx
	ret

/* mod_is_new: RDI = module data; EAX = 1 when it has the nucleo2 header "SAIMOD2". */
mod_is_new:
	xorl %eax, %eax
	movabsq $0x0032444F4D494153, %rdx
	cmpq %rdx, (%rdi)
	jne 1f
	movl $1, %eax
1:	ret

/* run_named: RDI = word typed (lower case), RSI = arguments. Looks for WORD.MOD in the pack. */
run_named:
	pushq %rbx
	pushq %r12
	pushq %r13
	pushq %r14
	movq %rsi, %r14
	pushfq                      /* mod_name is shared: no task switch until the module is found */
	cli
	leaq mod_name(%rip), %rdx   /* WORD.MOD in upper case, at most 8 letters */
	xorl %ecx, %ecx
1:	movb (%rdi,%rcx), %al
	testb %al, %al
	jz 3f
	cmpl $8, %ecx
	jae 8f
	cmpb $'a', %al
	jb 2f
	cmpb $'z', %al
	ja 2f
	subb $32, %al
2:	movb %al, (%rdx,%rcx)
	incl %ecx
	jmp 1b
3:	testl %ecx, %ecx
	jz 8f
	movl $0x444F4D2E, (%rdx,%rcx)   /* ".MOD" */
	movb $0, 4(%rdx,%rcx)
	call pack_count
	movl %eax, %r12d
	movq boot_info(%rip), %rax
	movq 56(%rax), %r13
	leaq 64(%r13), %rbx
4:	testl %r12d, %r12d
	jz 8f
	movq %rbx, %rdi
	leaq mod_name(%rip), %rsi
	call name12_eq
	testl %eax, %eax
	jnz 5f
	addq $20, %rbx
	decl %r12d
	jmp 4b
5:	movq %rbx, run_name(%rip)   /* 2026-11-28: its name, for the process manager */
	popfq
	movl 12(%rbx), %edi
	addq %r13, %rdi
	movl 16(%rbx), %esi
	movq %r14, %rdx
	call mod_run
	/* 2026-11-27: what was typed inside the program (the editor's text, its Intro) was the program's, not an
	 * order: the console drops it instead of running it when the program gives the screen back. */
	movl kb_head(%rip), %eax
	movl %eax, kb_tail(%rip)
	jmp 9f
8:	popfq
	leaq s_unknown(%rip), %rdi
	call k_print
9:	popq %r14
	popq %r13
	popq %r12
	popq %rbx
	ret

/* name12_eq: RDI = 12-byte pack name, RSI = text; EAX = 1 when equal. */
name12_eq:
	xorl %ecx, %ecx
1:	movb (%rsi,%rcx), %al
	cmpb (%rdi,%rcx), %al
	jne 3f
	testb %al, %al
	jz 2f
	incl %ecx
	cmpl $12, %ecx
	jb 1b
	cmpb $0, (%rsi,%rcx)
	jne 3f
2:	movl $1, %eax
	ret
3:	xorl %eax, %eax
	ret

/* mod_run: RDI = module data, ESI = its bytes, RDX = arguments.
 * Header (include/kapi.h): "SAIMOD2\0", u32 entry, u32 image bytes, u32 memory bytes, u32 relocation table
 * offset, u32 relocation count. Each relocation is a u32 offset of a 64-bit word that gets the load address
 * added. The module runs in fresh pages that are freed when it returns. */
mod_run:
	pushq %rbx
	pushq %r12
	pushq %r13
	pushq %r14
	pushq %r15
	pushq run_name(%rip)        /* +8 after the slot: the pack entry (its name) */
	movq $0, run_name(%rip)
	pushq $-1                   /* its place in mods, once it has one */
	movq %rdi, %rbx
	movl %esi, %r12d
	movq %rdx, %r15
	call mod_is_new
	testl %eax, %eax
	jnz 1f
	leaq s_oldmod(%rip), %rdi
	call k_print
	jmp 9f
1:	movl 12(%rbx), %eax         /* image bytes */
	cmpl %r12d, %eax
	ja 8f
	movl 16(%rbx), %ecx         /* memory bytes */
	cmpl %eax, %ecx
	jb 8f
	cmpl $0x4000000, %ecx       /* 64 MiB at most */
	ja 8f
	movl 8(%rbx), %edx          /* entry */
	cmpl %eax, %edx
	jae 8f
	movl 20(%rbx), %edx         /* relocations inside the file */
	movl 24(%rbx), %esi
	leaq (%rdx,%rsi,4), %rsi
	cmpq %r12, %rsi
	ja 8f
	addl $4095, %ecx
	shrl $12, %ecx
	movl %ecx, %r13d            /* pages */
	movl %ecx, %edi
	call k_alloc
	testq %rax, %rax
	jnz 2f
	leaq s_nomem(%rip), %rdi
	call k_print
	jmp 9f
2:	movq %rax, %r14             /* base */
	movq %rbx, %rsi
	movq %r14, %rdi
	movl 12(%rbx), %ecx
	rep movsb
	movl 20(%rbx), %esi         /* relocations */
	addq %rbx, %rsi
	movl 24(%rbx), %ecx
	movl 12(%rbx), %r8d
3:	testl %ecx, %ecx
	jz 4f
	movl (%rsi), %eax
	leal 8(%rax), %edx
	cmpl %r8d, %edx             /* the word must lie in the image */
	ja 7f
	addq %r14, (%r14,%rax)
	addq $4, %rsi
	decl %ecx
	jmp 3b
4:	pushfq                      /* 2026-11-28: a place in mods for the process manager */
	cli
	leaq mods(%rip), %r8
	xorl %ecx, %ecx
10:	cmpb $0, 44(%r8)
	je 11f
	addq $64, %r8
	incl %ecx
	cmpl $MAX_MODS, %ecx
	jb 10b
	jmp 13f
11:	movl %ecx, 8(%rsp)
	movq $0, (%r8)
	movq $0, 8(%r8)
	movq 16(%rsp), %rsi
	testq %rsi, %rsi
	jz 12f
	movq (%rsi), %rax
	movq %rax, (%r8)
	movl 8(%rsi), %eax
	movl %eax, 8(%r8)
12:	movq %r14, 16(%r8)
	movq %r13, %rax
	shlq $12, %rax
	addq %r14, %rax
	movq %rax, 24(%r8)
	movq $0, 32(%r8)
	movl %r13d, 40(%r8)
	movq $0, 48(%r8)
	movb $1, 44(%r8)
13:	popfq
	movzbl mod_keep(%rip), %ecx /* a module may run another: keep the caller's own flag */
	pushq %rcx
	movb $0, mod_keep(%rip)
	movl 8(%rbx), %eax
	addq %r14, %rax
	leaq kapi(%rip), %rdi
	movq %r15, %rsi
	movq %rsp, %r12             /* modules in C expect a 16-byte aligned stack */
	andq $-16, %rsp
	call *%rax
	movq %r12, %rsp
	movq %rax, %rbx
	movzbl mod_keep(%rip), %ecx
	popq %rdx
	movb %dl, mod_keep(%rip)
	movl (%rsp), %eax           /* its place: resident, or free again */
	cmpl $-1, %eax
	je 14f
	shlq $6, %rax
	leaq mods(%rip), %r8
	movb $0, 44(%r8,%rax)
	testl %ecx, %ecx
	jz 14f
	movb $2, 44(%r8,%rax)
14:	testl %ecx, %ecx            /* resident: its pages stay */
	jnz 9f
	movq %r14, %rdi
	movl %r13d, %esi
	call k_free
	testq %rbx, %rbx
	jz 9f
	leaq s_ret(%rip), %rdi
	call k_print
	movq %rbx, %rdi
	call k_print_dec
	movl $10, %edi
	call k_putc
	jmp 9f
7:	movq %r14, %rdi
	movl %r13d, %esi
	call k_free
8:	leaq s_badmod(%rip), %rdi
	call k_print
9:	addq $16, %rsp              /* its place and its name */
	popq %r15
	popq %r14
	popq %r13
	popq %r12
	popq %rbx
	ret

/* ------------------------------------------------------------------ data */
.balign 8
/* What the process manager reads (include/procesos.h). */
proc_info:
	.quad 1
	.quad idle_cycles
	.quad kernel_cycles
	.quad task_state
	.quad task_owner
	.quad pages_total
	.quad pages_free
	.quad MAX_MODS
	.quad mods
	.quad task_pages
	.quad cur_task
.balign 8
/* The link table: the only way in for modules. Its order never changes; new entries go at the end. */
kapi:
	.quad 1                     /* version */
	.quad (kapi_end - kapi) / 8 - 2 /* entries after these two words */
	.quad k_putc
	.quad k_print
	.quad k_getkey
	.quad k_alloc
	.quad k_free
	.quad k_ticks
	.quad k_boot_info
	.quad k_print_hex
	.quad k_print_dec
	.quad k_cls
	.quad k_publish
	.quad k_find
	.quad k_trykey
	.quad k_rtc
	.quad k_key_scan
	.quad k_map_uncached
	.quad k_timer_add
	.quad k_run
	.quad k_keep
	.quad k_tarea               /* 2026-11-21: multitasking */
	.quad k_ceder
	.quad k_dormir
	.quad k_tarea_actual
	.quad k_tarea_fin
	.quad k_procesos            /* 2026-11-28: process manager */
	.quad k_parar
	.quad k_reanudar
	.quad k_mapear              /* 2026-12-18: registers anywhere in the address space */
kapi_end:

commands:
	.quad c_help, cmd_help
	.quad c_ayuda, cmd_help
	.quad c_ver, cmd_ver
	.quad c_mem, cmd_mem
	.quad c_mods, cmd_mods
	.quad c_cls, cmd_cls
	.quad c_hora, cmd_hora
	.quad c_reiniciar, cmd_reiniciar
	.quad 0, 0

isr_table:
.irp n, 0,1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16,17,18,19,20,21,22,23,24,25,26,27,28,29,30,31
	.quad isr\n
.endr
.irp n, 32,33,34,35,36,37,38,39,40,41,42,43,44,45,46,47
	.quad isr\n
.endr

gdt:	.quad 0
	.quad 0x00AF9A000000FFFF
	.quad 0x00CF92000000FFFF
gdtr:	.word gdtr - gdt - 1
	.quad gdt
idtr:	.word 4095
	.quad idt
null_idtr: .word 0
	.quad 0
boot_info: .quad 0
rtc_regs: .byte 0x07, 0x08, 0x09, 0x04, 0x02, 0x00

/* Spanish layout, scan code set 1. 1 = dead acute accent. CP437: 0xA4 n tilde, 0x87 c cedilla. */
kb_norm:
	.byte 0, 27, '1','2','3','4','5','6','7','8','9','0', 0x27, 0xAD, 8, 9
	.byte 'q','w','e','r','t','y','u','i','o','p', '`', '+', 10, 0, 'a','s'
	.byte 'd','f','g','h','j','k','l', 0xA4, 1, 0xA7, 0, 0x87, 'z','x','c','v'
	.byte 'b','n','m', ',', '.', '-', 0, '*', 0, ' ', 0, 5,0,0,0,0
	.byte 0,0,0,0,0, 0, 0, '7','8','9','-','4','5','6','+','1'
	.byte '2','3','0','.', 0, 0, '<', 0, 0
kb_shift_map:
	.byte 0, 27, '!', '"', 0xFA, '$', '%', '&', '/', '(', ')', '=', '?', 0xA8, 8, 9
	.byte 'Q','W','E','R','T','Y','U','I','O','P', '^', '*', 10, 0, 'A','S'
	.byte 'D','F','G','H','J','K','L', 0xA5, 0, 0xA6, 0, 0x80, 'Z','X','C','V'
	.byte 'B','N','M', ';', ':', '_', 0, '*', 0, ' ', 0, 5,0,0,0,0
	.byte 0,0,0,0,0, 0, 0, '7','8','9','-','4','5','6','+','1'
	.byte '2','3','0','.', 0, 0, '>', 0, 0
kb_altgr_map:
	.byte 0, 0, '|', '@', '#', '~', 0, 0xAA, 0, 0, 0, 0, 0, 0, 0, 0
	.byte 0,0,0,0,0,0,0,0,0,0, '[', ']', 0, 0, 0, 0
	.byte 0,0,0,0,0,0,0,0, '{', '\\', 0, '}', 0,0,0,0
	.byte 0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0
	.byte 0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0
	.byte 0,0,0,0,0,0, '|', 0, 0
kb_vowels:
	.byte 'a', 0xA0, 'e', 0x82, 'i', 0xA1, 'o', 0xA2, 'u', 0xA3, 'E', 0x90, 0, 0

s_hexdigits: .ascii "0123456789ABCDEF"
s_arranque: .asciz "ARRANQUE"
c_help: .asciz "help"
c_ayuda: .asciz "ayuda"
c_ver: .asciz "ver"
c_mem: .asciz "mem"
c_mods: .asciz "mods"
c_cls: .asciz "cls"
c_hora: .asciz "hora"
c_reiniciar: .asciz "reiniciar"
s_banner: .asciz "Sistema IA \245 - n\243cleo escrito en ensamblador\n"
s_hint: .asciz "Escribe help para ver las \242rdenes. F1 vuelve a la pantalla de Sistema IA \245.\n\n"
s_prompt: .asciz "Sistema IA \245> "
s_help: .ascii "help / ayuda   Esta lista\n"
	.ascii "F1             Vuelve a la pantalla de Sistema IA \245 (la lista de arranque)\n"
	.ascii "ver            Versi\242n, pantalla y m\242dulos del paquete\n"
	.ascii "mem            Memoria total y libre\n"
	.ascii "mods           M\242dulos del paquete (nuevos y antiguos)\n"
	.ascii "hora           Fecha y hora del reloj del PC\n"
	.ascii "cls            Borra la pantalla\n"
	.ascii "reiniciar      Reinicia el PC\n"
	.asciz "NOMBRE [args]  Ejecuta el m\242dulo NOMBRE.MOD del paquete\n"
s_help_mods: .asciz "\nM\242dulos del paquete (escribe su nombre):\n"
s_ver: .asciz "Sistema IA \245 versi\242n 1.0 (n\243cleo 0.1)\n"
s_textmode: .asciz "Pantalla: modo texto 80x25 (sin VBE)\n"
s_screen: .asciz "Pantalla: "
s_pack: .asciz "Paquete: "
s_modules: .asciz " m\242dulos\n"
s_mem_total: .asciz "Memoria utilizable: "
s_mem_free: .asciz " MiB; libre: "
s_mib: .asciz " MiB\n"
s_mapped: .asciz "Direcciones mapeadas: "
s_gib: .asciz " GiB (toda la RAM, hasta 64 GiB)\n"
s_y20: .asciz "/20"
s_rtc: .asciz " (reloj del PC)\n"
s_reboot: .asciz "Reiniciando...\n"
s_nopack: .asciz "No hay paquete de m\242dulos.\n"
s_bytes: .asciz " bytes  "
s_new: .asciz "nucleo2\n"
s_bootlist: .asciz "lista de arranque\n"
s_old: .asciz "antiguo (no carga en este n\243cleo)\n"
s_unknown: .asciz "No existe esa orden ni ese m\242dulo. Escribe help.\n"
s_oldmod: .asciz "Ese m\242dulo es del n\243cleo antiguo: aqu\241 no carga.\n"
s_badmod: .asciz "M\242dulo da\244ado: cabecera fuera de sus l\241mites.\n"
s_nomem: .asciz "Sin memoria para el m\242dulo.\n"
s_ret: .asciz "El m\242dulo devolvi\242 "
s_exc: .asciz "\n*** EXCEPCION "
s_exc_err: .asciz "  error "
s_exc_rip: .asciz "  RIP "
s_exc_cr2: .asciz "  CR2 "
s_exc_rsp: .asciz "  RSP "
s_exc_end: .asciz "\nSistema detenido. Apaga o reinicia el PC.\n"
.balign 16
_image_end:

/* ------------------------------------------------------------------ zeroed at start */
.bss
.balign 4096
_bss_start:
idt: .skip 4096
pt_pml4: .skip 4096
pt_pdpt: .skip 4096
pt_pd: .skip MAX_GIB*4096
win_pdpt: .skip 4096
win_pd: .skip 4096
win_used: .skip 4
.balign 4096
page_map: .skip MAX_PAGES/8
kstack: .skip 65536
kstack_top:
line_buf: .skip 128
mod_name: .skip 16
rtc_vals: .skip 8
kb_ring: .skip 64
.balign 8
services: .skip 64*40
timers: .skip 8*24
mod_keep: .skip 8
ticks: .skip 8
pages_total: .skip 8
pages_free: .skip 8
page_limit: .skip 8
page_first: .skip 8
mapped_gib: .skip 8
con_fb: .skip 8
con_pitch: .skip 8
con_spitch: .skip 8
con_shadow: .skip 8
con_w: .skip 4
con_h: .skip 4
con_cols: .skip 4
con_rows: .skip 4
con_x: .skip 4
con_y: .skip 4
con_fg: .skip 4
con_bg: .skip 4
kb_head: .skip 4
kb_tail: .skip 4
kb_e0: .skip 1
kb_shift: .skip 1
kb_altgr: .skip 1
kb_caps: .skip 1
kb_dead: .skip 1
con_text: .skip 1
hex_started: .skip 1
have_avx: .skip 1
sched_on: .skip 1
.balign 8
task_state: .skip 16
task_keep: .skip 16
task_rsp: .skip 8*16
task_wake: .skip 8*16
task_xsave: .skip 8*16
task_stack: .skip 8*16
task_pages: .skip 8*16
cur_task: .skip 4
slice_left: .skip 4
.balign 8
mods: .skip 64*32
idle_cycles: .skip 8
kernel_cycles: .skip 8
last_tsc: .skip 8
run_name: .skip 8
task_owner: .skip 16
timers_paused: .skip 8*8
.balign 16
_bss_end:
