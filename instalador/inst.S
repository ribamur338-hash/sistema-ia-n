/* Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
 * Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
 * Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
 * Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE. */
/* SYSTEM AI installer: real mode, BIOS INT 13h only. Boots from the USB, finds the
 * single fixed disk of exactly TARGET_SECTORS sectors, asks for the word BORRAR,
 * erases the old GPT backup and copies the system with read-back verification.
 * USB layout: LBA 0 this sector, LBA 1.. the rest of this program, LBA 2048.. system.
 * Target layout: system at LBA 0..65535, first data sectors cleared after it. */
.intel_syntax noprefix
.code16
.equ TARGET_SECTORS,488397168
.equ SYSTEM_SECTORS,65536
.equ PAYLOAD_LBA,2048
.equ CHUNK,32
.equ BUF_A,0x2000
.equ BUF_B,0x3000
.equ PROGRAM_SECTORS,16

.section .text
.global _start
_start:
 cli
 xor ax,ax
 mov ds,ax
 mov es,ax
 mov ss,ax
 mov sp,0x7c00
 sti
 cld
 mov [boot_drive],dl
 mov si,offset dap_load
 mov ah,0x42
 int 0x13
 jc fail_load
 jmp main
fail_load:
 mov si,offset msg_load
 call puts
halt:
 cli
 hlt
 jmp halt

putc:
 push ax
 push bx
 out 0xe9,al
 mov ah,0x0e
 mov bx,7
 int 0x10
 pop bx
 pop ax
 ret
puts:
 lodsb
 test al,al
 jz 1f
 call putc
 jmp puts
1: ret

.balign 4
dap_load:
 .byte 16,0
 .word PROGRAM_SECTORS
 .word 0x7e00,0
 .long 1,0
msg_load: .asciz "Error leyendo el instalador\r\n"
boot_drive: .byte 0

.org 0x1b8
 .long 0x53414931
 .word 0
 .byte 0x80,0x20,0x21,0x00,0xda,0x14,0x10,0x04
 .long 1
 .long 2047
.org 0x1fe
 .byte 0x55,0xaa

/* ---------- second sector onward ---------- */
main:
 mov ax,3
 int 0x10
 mov si,offset msg_title
 call puts
 mov byte ptr [target],0
 mov byte ptr [matches],0
 mov dl,0x80
scan:
 cmp dl,[boot_drive]
 je scan_next
 push dx
 mov ah,0x41
 mov bx,0x55aa
 int 0x13
 pop dx
 jc scan_next
 cmp bx,0xaa55
 jne scan_next
 push dx
 mov word ptr [params],26
 mov si,offset params
 mov ah,0x48
 int 0x13
 pop dx
 jc scan_next
 cmp dword ptr [params+16],TARGET_SECTORS
 jne scan_next
 cmp dword ptr [params+20],0
 jne scan_next
 cmp word ptr [params+24],512
 jne scan_next
 mov [target],dl
 inc byte ptr [matches]
scan_next:
 inc dl
 cmp dl,0x90
 jb scan
 cmp byte ptr [matches],1
 je found
 mov si,offset msg_nodisk
 call puts
 jmp halt
found:
 /* The payload must really be on this USB before anything is erased. */
 mov eax,PAYLOAD_LBA
 mov dl,[boot_drive]
 mov bx,BUF_A
 call read_chunk
 jc err_read
 push ds
 mov ax,BUF_A
 mov ds,ax
 cmp word ptr ds:[0x1fe],0xaa55
 pop ds
 je payload_ok
 mov si,offset msg_payload
 call puts
 jmp halt
payload_ok:
 mov si,offset msg_found
 call puts
 mov al,[target]
 call hex8
 mov si,offset msg_size
 call puts
 mov si,offset msg_warn
 call puts
 /* Read one line; only the exact word BORRAR continues. */
 mov di,offset line
 xor cx,cx
read_key:
 xor ah,ah
 int 0x16
 cmp al,13
 je got_line
 cmp al,8
 jne 1f
 jcxz read_key
 dec cx
 dec di
 mov al,8
 call putc
 mov al,' '
 call putc
 mov al,8
 call putc
 jmp read_key
1:
 cmp cx,7
 jae read_key
 stosb
 inc cx
 call putc
 jmp read_key
got_line:
 mov al,13
 call putc
 mov al,10
 call putc
 cmp cx,6
 jne cancel
 mov si,offset line
 mov di,offset word_ok
 push cx
 repe cmpsb
 pop cx
 je confirmed
cancel:
 mov si,offset msg_cancel
 call puts
 jmp halt
confirmed:
 mov si,offset msg_start
 call puts
 /* Old GPT backup: last 33 sectors of the disk. */
 mov eax,TARGET_SECTORS-33
 mov cx,33
 call zero_range
 jc err_write
 /* Copy every chunk except the first; the boot sector goes last. */
 mov dword ptr [chunk],1
copy_loop:
 mov eax,[chunk]
 call copy_chunk
 jc err_write
 mov eax,[chunk]
 test al,63
 jnz 1f
 mov al,'.'
 call putc
1:
 inc dword ptr [chunk]
 cmp dword ptr [chunk],SYSTEM_SECTORS/CHUNK
 jb copy_loop
 /* Clear the start of the data partition so no old signature survives. */
 mov eax,SYSTEM_SECTORS
 mov cx,2048
 call zero_range
 jc err_write
 xor eax,eax
 call copy_chunk
 jc err_write
 mov si,offset msg_done
 call puts
 xor ah,ah
 int 0x16
 ljmp 0xffff,0
err_read:
 mov si,offset msg_err_read
 call puts
 jmp halt
err_write:
 mov si,offset msg_err_write
 call puts
 jmp halt

/* EAX chunk index: read from USB, write to target, read back and compare. */
copy_chunk:
 mov [chunk_lba],eax
 shl dword ptr [chunk_lba],5
 mov eax,[chunk_lba]
 add eax,PAYLOAD_LBA
 mov dl,[boot_drive]
 mov bx,BUF_A
 call read_chunk
 jc 1f
 mov eax,[chunk_lba]
 mov dl,[target]
 mov bx,BUF_A
 call write_chunk
 jc 1f
 mov eax,[chunk_lba]
 mov dl,[target]
 mov bx,BUF_B
 call read_chunk
 jc 1f
 call compare
1: ret

compare:
 push ds
 push es
 mov ax,BUF_A
 mov ds,ax
 mov ax,BUF_B
 mov es,ax
 xor si,si
 xor di,di
 mov cx,CHUNK*128
 repe cmpsd
 pop es
 pop ds
 clc
 je 1f
 stc
1: ret

/* EAX first LBA, CX sectors: writes zeros to the target in chunks. */
zero_range:
 mov [zero_lba],eax
 mov [zero_left],cx
 push es
 mov ax,BUF_A
 mov es,ax
 xor di,di
 xor eax,eax
 mov cx,CHUNK*128
 rep stosd
 pop es
1:
 cmp word ptr [zero_left],0
 je 3f
 mov cx,CHUNK
 cmp word ptr [zero_left],CHUNK
 jae 2f
 mov cx,[zero_left]
2:
 mov [dap_io+2],cx
 sub [zero_left],cx
 mov eax,[zero_lba]
 movzx ecx,cx
 add [zero_lba],ecx
 mov dl,[target]
 mov bx,BUF_A
 mov [dap_io+6],bx
 mov [dap_io+8],eax
 mov ax,0x4300
 mov si,offset dap_io
 int 0x13
 jc 4f
 jmp 1b
3:
 clc
4:
 ret

read_chunk:
 mov word ptr [dap_io+2],CHUNK
 mov [dap_io+6],bx
 mov [dap_io+8],eax
 mov si,offset dap_io
 mov ah,0x42
 int 0x13
 ret
write_chunk:
 mov word ptr [dap_io+2],CHUNK
 mov [dap_io+6],bx
 mov [dap_io+8],eax
 mov si,offset dap_io
 mov ax,0x4300
 int 0x13
 ret

hex8:
 push ax
 shr al,4
 call hex4
 pop ax
hex4:
 and al,15
 add al,'0'
 cmp al,'9'
 jbe 1f
 add al,7
1:
 jmp putc

.balign 4
dap_io:
 .byte 16,0
 .word CHUNK
 .word 0,0
 .long 0,0
.balign 4
chunk: .long 0
chunk_lba: .long 0
zero_lba: .long 0
zero_left: .word 0
target: .byte 0
matches: .byte 0
line: .space 8
word_ok: .ascii "BORRAR"
.balign 4
params: .space 32
msg_title: .asciz "INSTALADOR DE SYSTEM AI\r\n\r\n"
msg_nodisk: .asciz "No hay exactamente un disco del tamano esperado.\r\nNo se ha escrito nada. Apaga el equipo.\r\n"
msg_payload: .asciz "El sistema no esta en este USB. No se ha escrito nada.\r\n"
msg_found: .asciz "Disco encontrado: unidad BIOS "
msg_size: .asciz "h, 488397168 sectores (250 GB)\r\n\r\n"
msg_warn: .asciz "ATENCION: se BORRARA todo el disco, incluido Windows.\r\nNo se puede deshacer.\r\n\r\nEscribe BORRAR en mayusculas y pulsa Enter.\r\nCualquier otra cosa cancela.\r\n> "
msg_cancel: .asciz "Cancelado. No se ha escrito nada. Apaga el equipo.\r\n"
msg_start: .asciz "Instalando, no apagues el equipo\r\n"
msg_done: .asciz "\r\nInstalacion terminada y verificada.\r\nQuita el USB y pulsa una tecla para reiniciar.\r\n"
msg_err_read: .asciz "Error leyendo el USB. No se ha escrito nada.\r\n"
msg_err_write: .asciz "\r\nERROR al escribir o verificar. El disco puede quedar sin arrancar.\r\nApaga y repite la instalacion.\r\n"
