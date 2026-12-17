/* Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
 * Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
 * Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
 * Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE. */
.equ PACK_ORG,768
.equ PACK_PA,268435456
.equ PACK_RESERVE,0x8000000
.equ PACK_SECTORS,1920
.equ PACK_LBA,36864
.equ LOADER_DRIVE,34316
.equ GDTR,34310
.equ LAMAS_LOAD,2048
/* Stage2 extension: reads the module pack from the boot disk into high memory before the
 * lamas resources occupy the bounce buffer. A missing pack is not fatal: the browser reports it. */
.intel_syntax noprefix
.code16
.section .text
.global pack_start
pack_start:
.equ DEST,PACK_ORG+pack_dest-pack_start
.equ LEFT,PACK_ORG+pack_left-pack_start
.equ DAP,PACK_ORG+pack_dap-pack_start
.equ DAP_COUNT,DAP+2
.equ DAP_LBA,DAP+8
 pushad
 push ds
 push es
 mov eax,PACK_PA
 mov edx,PACK_PA+PACK_RESERVE
 .byte 0x9a
 .word 0x8f80,0
 jc pack_done
 in al,0x92
 or al,2
 and al,0xfe
 out 0x92,al
pack_read:
 mov ax,word ptr cs:[LEFT]
 test ax,ax
 jz pack_done
 cmp ax,32
 jbe pack_count
 mov ax,32
pack_count:
 mov word ptr cs:[DAP_COUNT],ax
 mov dl,byte ptr ds:[LOADER_DRIVE]
 push ds
 mov ax,0x1000
 mov ds,ax
 .byte 0xbe
 .word DAP
 mov ah,0x42
 stc
 int 0x13
 pop ds
 jc pack_done
 # Unreal mode for one copy: flat DS/ES limits, code stays in this real-mode segment.
 cli
 lgdt [GDTR]
 mov eax,cr0
 or al,1
 mov cr0,eax
 mov ax,0x10
 mov ds,ax
 mov es,ax
 mov eax,cr0
 and al,0xfe
 mov cr0,eax
 xor ax,ax
 mov ds,ax
 mov es,ax
 cld
 mov esi,0x20000
 mov edi,dword ptr cs:[DEST]
 movzx ecx,word ptr cs:[DAP_COUNT]
 movzx ebx,cx
 shl ecx,7
 .byte 0x67
 rep movsd
 sti
 shl ebx,9
 add dword ptr cs:[DEST],ebx
 shr ebx,9
 add dword ptr cs:[DAP_LBA],ebx
 sub word ptr cs:[LEFT],bx
 jmp pack_read
pack_done:
 pop es
 pop ds
 popad
 .byte 0xe9
 .word LAMAS_LOAD-(PACK_ORG+pack_tail-pack_start)
pack_tail:
.balign 4
pack_dest: .long PACK_PA
pack_left: .word PACK_SECTORS,0
.balign 16
pack_dap:
 .byte 16,0
 .word 0,0,0x2000
 .quad PACK_LBA
