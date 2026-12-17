/* Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
 * Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
 * Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
 * Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE. */
/* Sector 0 of Sistema IA Ñ's new kernel (nucleo2). The BIOS loads it at 0x7C00 with the boot drive in DL.
 * It reads the second stage (LBA 1..STAGE2_SECTORS) to 0x8000 with the BIOS extended read and jumps there.
 * Taken from the old system's boot sector, which boots on the HP:
 *  - a far jump first, so CS is 0 whatever the BIOS used (0000:7C00 or 07C0:0000);
 *  - every INT 13h with CF set, interrupts on and DS/ES saved around it (some BIOS change them);
 *  - the extensions check also tests CX bit 0 (packet access);
 *  - one sector per call, as the old second stage does on USB.
 * Bytes 440..509 hold the disk signature and the partition table, written by build.py: the HP's BIOS
 * only runs a USB boot sector with an active partition. */
.code16
.text
.global _start
_start:
	cli
	ljmp $0, $1f
1:	xorw %ax, %ax
	movw %ax, %ds
	movw %ax, %es
	movw %ax, %ss
	movw $0x7C00, %sp
	sti
	cld
	movb %dl, drive
	movw $0x55AA, %bx
	movb $0x41, %ah
	stc
	sti
	pushw %ds
	pushw %es
	int $0x13
	popw %es
	popw %ds
	jc fail
	cmpw $0xAA55, %bx
	jne fail
	testw $1, %cx
	jz fail
	movw $STAGE2_SECTORS, %cx
2:	pushw %cx
	movw $dap, %si
	movb drive, %dl
	movb $0x42, %ah
	stc
	sti
	pushw %ds
	pushw %es
	int $0x13
	popw %es
	popw %ds
	popw %cx
	jc fail
	addw $512, dap+4
	incw dap+8
	decw %cx
	jnz 2b
	movb drive, %dl
	ljmp $0, $0x8000
fail:
	movw $msg, %si
3:	lodsb
	testb %al, %al
	jz 4f
	movb $0x0E, %ah
	movw $7, %bx
	int $0x10
	jmp 3b
4:	cli
	hlt
	jmp 4b
drive: .byte 0
.balign 4
dap:	.byte 0x10, 0
	.word 1
	.word 0x8000, 0
	.quad 1
msg:	.asciz "Sistema IA \245: no se puede leer el disco de arranque"
.org 440
	.fill 70, 1, 0
	.byte 0x55, 0xAA
