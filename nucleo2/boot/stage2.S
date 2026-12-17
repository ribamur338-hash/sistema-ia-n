/* Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
 * Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
 * Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
 * Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE. */
/* Second stage of nucleo2, at 0x8000, real mode, boot drive in DL. In order:
 *  A20 on; firmware memory map (E820) at 0x5000; the BIOS 8x16 font at 0xB000; a VBE linear 32-bit mode;
 *  the kernel (LBA 2048, header "SAIKRN2") to 1 MiB and the module pack (LBA 0x9000, "SYSAIPK1") to 16 MiB,
 *  both through a bounce buffer in unreal mode; page tables identity-mapping 4 GiB; long mode; the kernel's
 *  entry with RDI = boot info (0x6000). Every failure prints a sentence and stops. */
.code16
.text
.global _start
.set BOOT,      0x6000          /* struct BootInfo, see kernel/boot.h */
.set VBEINFO,   0x6200
.set MODEINFO,  0x6400
.set EDID,      0x6600          /* 128 bytes */
.set E820,      0x5000
.set FONT,      0xB000
.set BOUNCE,    0x20000         /* 64 KiB, segment 0x2000 */
.set KERNEL_LBA, 2048
.set KERNEL_PA, 0x100000
.set PACK_LBA,  0x9000
.set PACK_PA,   0x1000000
.set PACK_MAX,  28671           /* sectors: up to the key's sector 65535 (2026-11-21: FFmpeg in VIDEO.MOD); 16..30 MiB in memory, inside the kernel's 32 */
.set PML4,      0x70000

_start:
	cli
	xorw %ax, %ax
	movw %ax, %ds
	movw %ax, %es
	movw %ax, %ss
	movw $0x7C00, %sp
	sti
	cld
	movb %dl, drive
	movw $m_hello, %si
	call print

	/* Boot info cleared. */
	movw $BOOT, %di
	movw $256, %cx
	xorw %ax, %ax
	rep stosw
	movl $0x32494153, BOOT      /* "SAI2" */
	movzbl drive, %eax
	movl %eax, BOOT+4

	/* A20 by port 0x92. */
	inb $0x92, %al
	orb $2, %al
	andb $0xFE, %al
	outb %al, $0x92

	/* E820: header "E820", count, version 1, 24-byte entries from 0x5010 (the format IA.MOD reads). */
	movl $0x30323845, E820
	movw $0, E820+4
	movw $1, E820+6
	xorl %ebx, %ebx
	movw $E820+16, %di
e820_next:
	movl $1, %es:20(%di)
	movl $0xE820, %eax
	movl $24, %ecx
	movl $0x534D4150, %edx
	int $0x15
	jc e820_done
	cmpl $0x534D4150, %eax
	jne e820_done
	incw E820+4
	addw $24, %di
	cmpw $128, E820+4
	jae e820_done
	testl %ebx, %ebx
	jnz e820_next
e820_done:
	cmpw $0, E820+4
	jne 1f
	movw $m_e820, %si
	jmp die
1:
	/* The 8x16 font: INT 10h AX=1130h BH=6 returns ES:BP. */
	pushw %ds
	movw $0x1130, %ax
	movb $6, %bh
	int $0x10
	pushw %es
	popw %ds
	movw %bp, %si
	xorw %ax, %ax
	movw %ax, %es
	movw $FONT, %di
	movw $4096, %cx
	rep movsb
	popw %ds
	xorw %ax, %ax
	movw %ax, %es

	call vbe_pick

	/* Kernel: first sector, check, then the rest. */
	call unreal
	movl $KERNEL_LBA, %eax
	movl $KERNEL_PA, %edi
	movw $1, %cx
	call read_to
	movl $KERNEL_PA, %esi
	movl (%esi), %eax
	cmpl $0x4B494153, %eax      /* "SAIK" */
	jne bad_kernel
	movl 4(%esi), %eax
	cmpl $0x00324E52, %eax      /* "RN2\0" */
	jne bad_kernel
	movl 8(%esi), %eax          /* bytes */
	cmpl $0x100000, %eax
	ja bad_kernel
	addl $511, %eax
	shrl $9, %eax
	movw %ax, %cx
	movl $KERNEL_LBA, %eax
	movl $KERNEL_PA, %edi
	call read_to
	movw $m_kernel, %si
	call print

	/* Pack: optional. */
	movl $PACK_LBA, %eax
	movl $PACK_PA, %edi
	movw $1, %cx
	call read_to
	movl $PACK_PA, %esi
	movl (%esi), %eax
	cmpl $0x41535953, %eax      /* "SYSA" */
	jne no_pack
	movl 4(%esi), %eax
	cmpl $0x314B5049, %eax      /* "IPK1" */
	jne no_pack
	movl 8(%esi), %eax
	addl $511, %eax
	shrl $9, %eax
	cmpl $PACK_MAX, %eax
	ja no_pack
	movw %ax, %cx
	movl $PACK_LBA, %eax
	movl $PACK_PA, %edi
	call read_to
	movl $PACK_PA, BOOT+56
	movl $PACK_PA, %esi
	movl 8(%esi), %eax
	movl %eax, BOOT+64
	jmp 1f
no_pack:
	movl $0, BOOT+64
1:
	call unreal
	/* Page tables: PML4 -> PDPT -> 4 PDs of 2 MiB pages, 0..4 GiB. */
	movl $PML4, %edi
	movl $0x6000/4, %ecx        /* 6 pages */
	xorl %eax, %eax
2:	movl %eax, (%edi)
	addl $4, %edi
	decl %ecx
	jnz 2b
	movl $PML4, %edi
	movl $PML4+0x1003, (%edi)
	movl $PML4+0x2003, 0x1000(%edi)
	movl $PML4+0x3003, 0x1008(%edi)
	movl $PML4+0x4003, 0x1010(%edi)
	movl $PML4+0x5003, 0x1018(%edi)
	movl $PML4+0x2000, %edi
	movl $0x83, %eax
	xorl %edx, %edx
	movl $2048, %ecx
3:	movl %eax, (%edi)
	movl %edx, 4(%edi)
	addl $0x200000, %eax
	adcl $0, %edx
	addl $8, %edi
	decl %ecx
	jnz 3b

	/* Long mode. */
	cli
	movb $0xFF, %al
	outb %al, $0x21
	outb %al, $0xA1
	lgdt gdt_desc
	movl $PML4, %eax
	movl %eax, %cr3
	movl %cr4, %eax
	orl $0x20, %eax
	movl %eax, %cr4
	movl $0xC0000080, %ecx
	rdmsr
	orl $0x100, %eax
	wrmsr
	movl %cr0, %eax
	orl $0x80000001, %eax
	movl %eax, %cr0
	ljmpl $0x08, $long_entry

bad_kernel:
	movw $m_badk, %si
	jmp die

/* VBE, as the old system chose it on the HP: the monitor's own resolution from its EDID first (a fixed mode
 * the monitor cannot show leaves the screen black), then 1280x800, 1280x1024, 1024x768, 800x600; only
 * direct-colour 32-bit linear modes. None leaves fb at 0 and the kernel uses VGA text. */
vbe_pick:
	movw $0, edid_w
	movw $0, edid_h
	movw $0x4F15, %ax           /* EDID block 0 */
	movw $1, %bx
	xorw %cx, %cx
	xorw %dx, %dx
	movw $EDID, %di
	int $0x10
	cmpw $0x004F, %ax
	jne 1f
	cmpl $0xFFFFFF00, EDID      /* EDID header 00 FF FF FF FF FF FF 00 */
	jne 1f
	movzbw EDID+56, %ax         /* preferred timing: horizontal and vertical active pixels */
	movb EDID+58, %dl
	shrb $4, %dl
	movb %dl, %ah
	movw %ax, edid_w
	movzbw EDID+59, %ax
	movb EDID+61, %dl
	shrb $4, %dl
	movb %dl, %ah
	movw %ax, edid_h
1:	movl $0x32454256, VBEINFO   /* "VBE2" */
	movw $0x4F00, %ax
	movw $VBEINFO, %di
	int $0x10
	cmpw $0x004F, %ax
	jne vbe_none
	movw VBEINFO+14, %si        /* mode list far pointer */
	movw VBEINFO+16, %ax
	movw %ax, %fs
	movw $0xFFFF, best_mode
	movw $0xFFFF, best_rank
vbe_loop:
	movw %fs:(%si), %cx
	cmpw $0xFFFF, %cx
	je vbe_set
	addw $2, %si
	pushw %si
	pushw %cx
	movw $0x4F01, %ax
	movw $MODEINFO, %di
	int $0x10
	popw %cx
	popw %si
	cmpw $0x004F, %ax
	jne vbe_loop
	movw MODEINFO, %ax
	andw $0x99, %ax             /* supported, colour, graphics, linear */
	cmpw $0x99, %ax
	jne vbe_loop
	cmpb $32, MODEINFO+25
	jne vbe_loop
	cmpb $6, MODEINFO+27
	jne vbe_loop
	movw MODEINFO+18, %ax
	movw MODEINFO+20, %dx
	cmpw $1920, %ax             /* the console's picture in RAM stays small */
	ja vbe_loop
	movw $0, %bx
	cmpw edid_w, %ax
	jne 1f
	cmpw edid_h, %dx
	je vbe_rank
1:	movw $1, %bx
	cmpw $1280, %ax
	jne 1f
	cmpw $800, %dx
	je vbe_rank
1:	movw $2, %bx
	cmpw $1280, %ax
	jne 1f
	cmpw $1024, %dx
	je vbe_rank
1:	movw $3, %bx
	cmpw $1024, %ax
	jne 1f
	cmpw $768, %dx
	je vbe_rank
1:	movw $4, %bx
	cmpw $800, %ax
	jne vbe_loop
	cmpw $600, %dx
	jne vbe_loop
vbe_rank:
	cmpw best_rank, %bx
	jae vbe_loop
	movw %bx, best_rank
	movw %cx, best_mode
	jmp vbe_loop
vbe_set:
	movw best_mode, %cx
	cmpw $0xFFFF, %cx
	je vbe_none
	movw $0x4F01, %ax
	movw $MODEINFO, %di
	int $0x10
	movw best_mode, %bx
	orw $0x4000, %bx
	movw $0x4F02, %ax
	int $0x10
	cmpw $0x004F, %ax
	jne vbe_none
	movl MODEINFO+40, %eax
	movl %eax, BOOT+8
	movzwl MODEINFO+16, %eax
	movl %eax, BOOT+16
	movzwl MODEINFO+18, %eax
	movl %eax, BOOT+20
	movzwl MODEINFO+20, %eax
	movl %eax, BOOT+24
	movl $32, BOOT+28
	ret
vbe_none:
	movw $m_novbe, %si
	call print
	ret

/* Unreal mode: DS and ES keep a 4 GiB limit back in real mode. */
unreal:
	cli
	pushw %ds
	pushw %es
	lgdt gdt_desc
	movl %cr0, %eax
	orb $1, %al
	movl %eax, %cr0
	jmp 1f
1:	movw $0x10, %bx
	movw %bx, %ds
	movw %bx, %es
	andb $0xFE, %al
	movl %eax, %cr0
	jmp 2f
2:	popw %es
	popw %ds
	sti
	ret

/* read_to: EAX = LBA, EDI = destination (32-bit), CX = sectors. One sector per BIOS call, with CF set,
 * interrupts on and DS/ES saved, as the old second stage reads the HP's USB. */
read_to:
	pushal
rt_loop:
	testw %cx, %cx
	jz rt_done
	/* 64 sectors (32 KiB) a call (2026-11-23: one a call made the HP's start slower each day as the pack grew,
	 * ~28000 BIOS calls); if the BIOS refuses that many, one at a time as before. */
	movw %cx, %bx
	cmpw $64, %bx
	jbe 1f
	movw $64, %bx
1:	movw %bx, dap+2
	movw $0, dap+4
	movw $BOUNCE>>4, dap+6
	movl %eax, dap+8
	movl $0, dap+12
	pushal
	movw $dap, %si
	movb $0x42, %ah
	movb drive, %dl
	stc
	sti
	pushw %ds
	pushw %es
	int $0x13
	popw %es
	popw %ds
	jnc 3f
	popal
	cmpw $1, %bx
	je rt_fail
	movw $1, %bx
	jmp 1b
3:	popal
	pushal
	call unreal
	popal
	pushal
	movl $BOUNCE, %esi
	movzwl %bx, %ecx
	shll $7, %ecx               /* dwords */
2:	movl (%esi), %edx
	movl %edx, (%edi)
	addl $4, %esi
	addl $4, %edi
	decl %ecx
	jnz 2b
	popal
	movzwl %bx, %edx
	addl %edx, %eax
	shll $9, %edx
	addl %edx, %edi
	subw %bx, %cx
	jmp rt_loop
rt_done:
	popal
	ret
rt_fail:
	movw $m_read, %si
	jmp die

print:
	pushaw
1:	lodsb
	testb %al, %al
	jz 2f
	movb $0x0E, %ah
	movw $7, %bx
	int $0x10
	jmp 1b
2:	popaw
	ret
die:
	call print
1:	hlt
	jmp 1b

.code64
long_entry:
	movw $0x10, %ax
	movw %ax, %ds
	movw %ax, %es
	movw %ax, %ss
	xorw %ax, %ax
	movw %ax, %fs
	movw %ax, %gs
	movq $0x90000, %rsp
	movq $BOOT, %rdi
	movl KERNEL_PA+12, %eax     /* entry offset */
	addq $KERNEL_PA, %rax
	call *%rax
1:	cli
	hlt
	jmp 1b

.balign 8
gdt:	.quad 0
	.quad 0x00AF9A000000FFFF    /* 0x08: 64-bit code */
	.quad 0x00CF92000000FFFF    /* 0x10: data, 4 GiB */
gdt_desc:
	.word gdt_desc - gdt - 1
	.long gdt
.balign 4
dap:	.byte 0x10, 0
	.word 0, 0, 0
	.quad 0
drive:	.byte 0
.balign 2
best_mode: .word 0
best_rank: .word 0
edid_w: .word 0
edid_h: .word 0
m_hello: .asciz "Sistema IA \245 nucleo2\r\n"
m_e820:  .asciz "Sin mapa de memoria (E820)\r\n"
m_novbe: .asciz "Sin modo grafico VBE: modo texto\r\n"
m_badk:  .asciz "Nucleo no valido en el disco\r\n"
m_kernel: .asciz "Nucleo cargado\r\n"
m_read:  .asciz "Error de lectura del disco\r\n"
