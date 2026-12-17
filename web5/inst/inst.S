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
/* -DUPDATE builds the updater: same copy, but only over an existing SYSTEM AI disk and
 * without touching the data partition. Only a person at the keyboard can run it. */
/* -DPACKONLY (with -DUPDATE) rewrites only the module pack: recovery when a pack went wrong.
 * Kernel, key and data stay untouched. USB layout: this program, LBA 2048.. the pack. */
.equ PACK_LBA,0x9000
.equ PACK_SECTORS,1920
/* -DPARTS (with -DUPDATE) writes only the 16 KiB blocks of the system area that changed (user, 2026-11-19: "haz el
 * instalador por partes, para que se use cada vez que se haga una modificacion"). USB layout: this program;
 * LBA 2048 a header ("SAIPARTE", count); LBA 2049.. the table (block, sum before, sum after: 12 bytes each);
 * LBA 2112.. the new blocks in table order. First every block of the disk is checked to be the expected old one
 * (or already the new one): if the HP is not on the version these parts were made against, nothing is written.
 * Block 0 (the boot sector) comes last in the table. */
.equ PARTS_TABLE,0x4000
.equ PARTS_DATA,PAYLOAD_LBA+64
/* -DDATOS (with -DPARTS, 2026-12-15, WebKit by USB) also adds new files to the data partition, in DISCO.MOD's format.
 * USB: LBA 0x20000 a header ("SAIDATOS", count <= 256, sectors of data, a multiple of 32); LBA 0x20001.. the entries
 * (128 bytes, as the disk's, lba counted from the data); LBA 0x20041.. the data. Before anything is written: the disk
 * has the format, the directory has room, the space after the last file fits. A name already on the disk is left as
 * it is (its file is not replaced). The data go after the last file, read back and compared; the entries go last. */
.equ DATOS_USB,0x20000
.equ DATOS_BLOB,DATOS_USB+65
.equ DATOS_TBL,0x5000
.equ DATA_HP,65536
.equ DIR_HP,DATA_HP+8
.equ FILES_HP,DATA_HP+2048
.ifdef PACKONLY
.equ WORD_LEN,7
.else
.ifdef UPDATE
.equ WORD_LEN,10
.else
.equ WORD_LEN,6
.endif
.endif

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
.ifdef PACKONLY
 cmp dword ptr ds:[0],0x41535953
.else
.ifdef PARTS
 mov eax,ds:[8]
 cmp dword ptr ds:[4],0x45545241
 jne 4f
 cmp dword ptr ds:[0],0x50494153
4:
.else
 cmp word ptr ds:[0x1fe],0xaa55
.endif
.endif
 pop ds
.ifdef PARTS
 /* The header, and between 1 and 2048 blocks; ZF set means good. */
 jne 7f
 mov [nparts],ax
 test eax,eax
 jz 8f
 cmp eax,2048
 ja 8f
 cmp eax,eax
 jmp 7f
8:
 xor ax,ax
 inc ax
7:
.endif
 je payload_ok
 mov si,offset msg_payload
 call puts
 jmp halt
payload_ok:
.ifdef DATOS
 call datos_load
 jnc 1f
 mov si,offset msg_payload
 call puts
 jmp halt
1:
.endif
.ifdef UPDATE
 mov eax,0
 mov dl,[target]
 mov bx,BUF_A
 call read_chunk
 jc err_read
 push ds
 mov ax,BUF_A
 mov ds,ax
 cmp byte ptr ds:[0x1d2],0xdb
 jne 2f
 cmp dword ptr ds:[0x1d6],SYSTEM_SECTORS
2:
 pop ds
 je 3f
 mov si,offset msg_notsys
 call puts
 jmp halt
3:
.endif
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
 cmp cx,WORD_LEN+1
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
 cmp cx,WORD_LEN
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
.ifdef PARTS
.ifdef DATOS
 call datos_scan
 jc halt
.endif
 call parts
 jc halt
.ifdef DATOS
 call datos_write
 jc halt
.endif
 jmp all_done
.endif
.ifndef UPDATE
 /* Old GPT backup: last 33 sectors of the disk. */
 mov eax,TARGET_SECTORS-33
 mov cx,33
 call zero_range
 jc err_write
.endif
.ifdef PACKONLY
 mov dword ptr [chunk],PACK_LBA/CHUNK
.else
 /* Copy every chunk except the first; the boot sector goes last. */
 mov dword ptr [chunk],1
.endif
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
.ifdef PACKONLY
 cmp dword ptr [chunk],(PACK_LBA+PACK_SECTORS)/CHUNK
.else
 cmp dword ptr [chunk],SYSTEM_SECTORS/CHUNK
.endif
 jb copy_loop
.ifndef UPDATE
 /* Clear the start of the data partition so no old signature survives. */
 mov eax,SYSTEM_SECTORS
 mov cx,2048
 call zero_range
 jc err_write
.endif
.ifndef PACKONLY
 xor eax,eax
 call copy_chunk
 jc err_write
.endif
all_done:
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

.ifdef PARTS
/* AX segment: a checksum of its 16 KiB (rotate left 5, add each dword), in EAX. parte.py computes the same. */
csum:
 push ds
 push si
 push cx
 push ebx
 mov ds,ax
 xor si,si
 xor ebx,ebx
 mov cx,CHUNK*128
1:
 lodsd
 rol ebx,5
 add ebx,eax
 loop 1b
 mov eax,ebx
 pop ebx
 pop cx
 pop si
 pop ds
 ret
/* Entry [part_i] of the table into p_idx, p_old, p_new. */
part_entry:
 push es
 push bx
 mov ax,PARTS_TABLE
 mov es,ax
 mov bx,[part_i]
 imul bx,bx,12
 mov eax,es:[bx]
 mov [p_idx],eax
 mov eax,es:[bx+4]
 mov [p_old],eax
 mov eax,es:[bx+8]
 mov [p_new],eax
 pop bx
 pop es
 ret
/* CF set on failure, with its message already shown. */
parts:
 /* The table: 64 sectors from LBA 2049, in two reads. */
 mov eax,PAYLOAD_LBA+1
 mov dl,[boot_drive]
 mov bx,PARTS_TABLE
 call read_chunk
 jc parts_usb
 mov eax,PAYLOAD_LBA+33
 mov dl,[boot_drive]
 mov bx,PARTS_TABLE+0x400
 call read_chunk
 jc parts_usb
 /* Pass 1: every block of the disk is the old one or already the new one. Nothing written yet. */
 mov word ptr [part_i],0
1:
 call part_entry
 cmp dword ptr [p_idx],SYSTEM_SECTORS/CHUNK
 jae parts_bad
 mov eax,[p_idx]
 shl eax,5
 mov dl,[target]
 mov bx,BUF_B
 call read_chunk
 jc parts_disk
 mov ax,BUF_B
 call csum
 cmp eax,[p_old]
 je 2f
 cmp eax,[p_new]
 jne parts_bad
2:
 inc word ptr [part_i]
 mov ax,[part_i]
 cmp ax,[nparts]
 jb 1b
 mov si,offset msg_checked
 call puts
 /* Pass 2: each new block from the USB, checked, written, read back and compared. */
 mov word ptr [part_i],0
3:
 call part_entry
 movzx eax,word ptr [part_i]
 shl eax,5
 add eax,PARTS_DATA
 mov dl,[boot_drive]
 mov bx,BUF_A
 call read_chunk
 jc parts_usb
 mov ax,BUF_A
 call csum
 cmp eax,[p_new]
 je 4f
 mov byte ptr [rd_err],0xEE
 jmp parts_usb
4:
 mov eax,[p_idx]
 shl eax,5
 mov dl,[target]
 mov bx,BUF_A
 call write_chunk
 jc parts_write
 mov eax,[p_idx]
 shl eax,5
 mov dl,[target]
 mov bx,BUF_B
 call read_chunk
 jc parts_write
 call compare
 jc parts_write
 mov al,'.'
 call putc
 inc word ptr [part_i]
 mov ax,[part_i]
 cmp ax,[nparts]
 jb 3b
 clc
 ret
parts_bad:
 mov si,offset msg_version
 jmp 9f
parts_disk:
 mov si,offset msg_err_read
 jmp 9f
parts_usb:
 mov si,offset msg_usb_bad
 call puts
 call usb_detail
 stc
 ret
parts_write:
 mov si,offset msg_err_write
9:
 call puts
 stc
 ret
.endif

.ifdef DATOS
/* The header and the entries from the USB. CF set if they are not there. */
datos_load:
 mov eax,DATOS_USB
 mov dl,[boot_drive]
 mov bx,BUF_A
 call read_chunk
 jc 9f
 push ds
 mov ax,BUF_A
 mov ds,ax
 mov eax,ds:[0]
 mov ecx,ds:[4]
 mov edx,ds:[8]
 mov ebx,ds:[12]
 pop ds
 cmp eax,0x44494153
 jne 9f
 cmp ecx,0x534f5441
 jne 9f
 test edx,edx
 jz 9f
 cmp edx,256
 ja 9f
 test ebx,31
 jnz 9f
 mov [d_n],edx
 mov [d_total],ebx
 mov eax,DATOS_USB+1
 mov dl,[boot_drive]
 mov bx,DATOS_TBL
 call read_chunk
 jc 9f
 mov eax,DATOS_USB+33
 mov dl,[boot_drive]
 mov bx,DATOS_TBL+0x400
 call read_chunk
 jc 9f
 clc
 ret
9:
 stc
 ret
/* The data partition read, nothing written: format, free entries, where the data go, names already there. */
datos_scan:
 mov eax,DATA_HP
 mov dl,[target]
 mov bx,BUF_A
 call read_chunk
 jc datos_rd
 push ds
 mov ax,BUF_A
 mov ds,ax
 mov eax,ds:[0]
 mov ecx,ds:[4]
 mov edx,ds:[8]
 mov ebx,ds:[12]
 pop ds
 cmp eax,0x46494153
 jne datos_fmt
 cmp ecx,0x00313044
 jne datos_fmt
 test ebx,ebx
 jz 1f
 mov edx,0xffffffff
1:
 mov [d_disk],edx
 mov dword ptr [d_max],FILES_HP
 mov dword ptr [d_free],0
 mov dword ptr [d_skip],0
 mov word ptr [d_c],0
2:
 movzx eax,word ptr [d_c]
 shl eax,5
 add eax,DIR_HP
 mov dl,[target]
 mov bx,BUF_B
 call read_chunk
 jc datos_rd
 xor di,di
3:
 push es
 mov ax,BUF_B
 mov es,ax
 cmp dword ptr es:[di+112],0
 jne 4f
 inc dword ptr [d_free]
 jmp 5f
4:
 mov eax,es:[di+104]
 add eax,511
 shr eax,9
 add eax,es:[di+96]
 cmp eax,[d_max]
 jbe 6f
 mov [d_max],eax
6:
 call datos_same
5:
 pop es
 add di,128
 cmp di,16384
 jb 3b
 inc word ptr [d_c]
 cmp word ptr [d_c],32
 jb 2b
 mov eax,[d_n]
 sub eax,[d_skip]
 cmp eax,[d_free]
 ja datos_dir
 mov eax,[d_max]
 add eax,[d_total]
 jc datos_full
 add eax,32
 jc datos_full
 cmp eax,[d_disk]
 ja datos_full
 clc
 ret
/* es:di a used entry of the disk: ours with its name are marked (byte 124) and counted, not to be written. */
datos_same:
 push ds
 push si
 push cx
 push bx
 push di
 mov bx,[d_n]
 xor dx,dx
 mov ax,DATOS_TBL
 mov ds,ax
 xor si,si
1:
 push si
 push di
 mov cx,96
 repe cmpsb
 pop di
 pop si
 jne 2f
 cmp byte ptr ds:[si+124],1
 je 2f
 mov byte ptr ds:[si+124],1
 inc dx
2:
 add si,128
 dec bx
 jnz 1b
 pop di
 pop bx
 pop cx
 pop si
 pop ds
 movzx edx,dx
 add [d_skip],edx
 ret
/* [d_k] to the next entry to write; CF set when none is left. */
datos_next:
 push si
 push ax
 mov si,DATOS_TBL
 mov gs,si
1:
 mov ax,[d_k]
 cmp ax,[d_n]
 jae 8f
 mov si,ax
 shl si,7
 cmp byte ptr gs:[si+124],1
 jne 7f
 inc word ptr [d_k]
 jmp 1b
7:
 pop ax
 pop si
 clc
 ret
8:
 pop ax
 pop si
 stc
 ret
/* The data after the last file, checked; then the entries in free places of the directory. */
datos_write:
 mov si,offset msg_datos
 call puts
 mov dword ptr [d_i],0
1:
 mov eax,[d_i]
 cmp eax,[d_total]
 jae 3f
 add eax,DATOS_BLOB
 mov dl,[boot_drive]
 mov bx,BUF_A
 call read_chunk
 jc datos_usb
 mov eax,[d_i]
 add eax,[d_max]
 mov dl,[target]
 mov bx,BUF_A
 call write_chunk
 jc datos_wr
 mov eax,[d_i]
 add eax,[d_max]
 mov dl,[target]
 mov bx,BUF_B
 call read_chunk
 jc datos_wr
 call compare
 jc datos_wr
 add dword ptr [d_i],32
 test dword ptr [d_i],0x7ff
 jnz 1b
 mov al,'.'
 call putc
 jmp 1b
3:
 mov word ptr [d_k],0
 mov word ptr [d_c],0
4:
 call datos_next
 jc 9f
 cmp word ptr [d_c],32
 jae datos_wr
 movzx eax,word ptr [d_c]
 shl eax,5
 add eax,DIR_HP
 mov dl,[target]
 mov bx,BUF_B
 call read_chunk
 jc datos_wr
 mov byte ptr [d_mod],0
 xor di,di
5:
 call datos_next
 jc 7f
 push es
 mov ax,BUF_B
 mov es,ax
 cmp dword ptr es:[di+112],0
 jne 6f
 mov edx,[d_max]
 push ds
 push si
 push di
 mov si,[d_k]
 shl si,7
 mov ax,DATOS_TBL
 mov ds,ax
 mov cx,32
 rep movsd
 pop di
 pop si
 pop ds
 add es:[di+96],edx
 adc dword ptr es:[di+100],0
 mov dword ptr es:[di+112],1
 mov dword ptr es:[di+116],0
 mov dword ptr es:[di+120],0
 mov dword ptr es:[di+124],0
 mov byte ptr [d_mod],1
 inc word ptr [d_k]
6:
 pop es
 add di,128
 cmp di,16384
 jb 5b
7:
 cmp byte ptr [d_mod],0
 je 8f
 movzx eax,word ptr [d_c]
 shl eax,5
 add eax,DIR_HP
 mov dl,[target]
 mov bx,BUF_B
 call write_chunk
 jc datos_wr
 movzx eax,word ptr [d_c]
 shl eax,5
 add eax,DIR_HP
 mov dl,[target]
 mov bx,BUF_A
 call read_chunk
 jc datos_wr
 call compare
 jc datos_wr
8:
 inc word ptr [d_c]
 jmp 4b
9:
 mov si,offset msg_datos_ok
 call puts
 cmp dword ptr [d_skip],0
 je 1f
 mov si,offset msg_datos_skip
 call puts
1:
 clc
 ret
datos_rd:
 mov si,offset msg_dat_rd
 jmp 9f
datos_fmt:
 mov si,offset msg_dat_fmt
 jmp 9f
datos_dir:
 mov si,offset msg_dat_dir
 jmp 9f
datos_full:
 mov si,offset msg_dat_full
 jmp 9f
datos_usb:
 mov si,offset msg_usb_bad
 call puts
 call usb_detail
 stc
 ret
datos_wr:
 mov si,offset msg_err_write
9:
 call puts
 stc
 ret
.endif

/* EAX chunk index: read from USB, write to target, read back and compare. */
copy_chunk:
 mov [chunk_lba],eax
 shl dword ptr [chunk_lba],5
 mov eax,[chunk_lba]
.ifdef PACKONLY
 add eax,PAYLOAD_LBA-PACK_LBA
.else
 add eax,PAYLOAD_LBA
.endif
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

/* Up to 4 tries, with a reset of the drive between them (USB on a real BIOS can fail once). CF set if all fail;
   rd_lba and rd_err keep the sector and the BIOS code for the message. */
read_chunk:
 mov [rd_lba],eax
 mov [rd_drv],dl
 mov [rd_buf],bx
 mov byte ptr [rd_try],4
1:
 mov word ptr [dap_io+2],CHUNK
 mov [dap_io+6],bx
 mov [dap_io+8],eax
 mov si,offset dap_io
 mov ah,0x42
 int 0x13
 jnc 2f
 mov [rd_err],ah
 dec byte ptr [rd_try]
 jz 3f
 xor ah,ah
 mov dl,[rd_drv]
 int 0x13
 mov eax,[rd_lba]
 mov dl,[rd_drv]
 mov bx,[rd_buf]
 jmp 1b
3:
 stc
2:
 ret
.ifdef PARTS
/* After msg_usb_bad: the sector and the code of the failed read (EE: read but its checksum is wrong). */
usb_detail:
 mov si,offset msg_usb_sec
 call puts
 mov al,[rd_lba+3]
 call hex8
 mov al,[rd_lba+2]
 call hex8
 mov al,[rd_lba+1]
 call hex8
 mov al,[rd_lba]
 call hex8
 mov si,offset msg_usb_cod
 call puts
 mov al,[rd_err]
 call hex8
 mov si,offset msg_crlf2
 jmp puts
.endif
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
rd_lba: .long 0
rd_buf: .word 0
rd_drv: .byte 0
rd_try: .byte 0
rd_err: .byte 0
chunk_lba: .long 0
zero_lba: .long 0
zero_left: .word 0
target: .byte 0
matches: .byte 0
line: .space 12
.ifdef PACKONLY
word_ok: .ascii "MODULOS"
.else
.ifdef UPDATE
word_ok: .ascii "ACTUALIZAR"
.else
word_ok: .ascii "BORRAR"
.endif
.endif
.balign 4
params: .space 32
.ifdef UPDATE
msg_notsys: .asciz "Este disco no tiene SYSTEM AI instalado. No se ha escrito nada.\r\n"
msg_done: .asciz "\r\nActualizacion terminada y verificada.\r\nQuita el USB y pulsa una tecla para reiniciar.\r\n"
msg_start: .asciz "Actualizando, no apagues el equipo\r\n"
.ifdef PARTS
msg_title: .asciz "ACTUALIZACION POR PARTES DE SYSTEM AI\r\n\r\n"
msg_warn: .asciz "Se cambian solo las partes modificadas. Tus archivos NO se tocan.\r\nAntes se comprueba que este equipo tiene la version esperada.\r\n\r\nEscribe ACTUALIZAR en mayusculas y pulsa Enter.\r\nCualquier otra cosa cancela.\r\n> "
msg_checked: .asciz "Version comprobada. Escribiendo"
msg_version: .asciz "\r\nEste equipo no tiene la version esperada para estas partes.\r\nNo se ha escrito nada. Hace falta el actualizador completo.\r\n"
msg_usb_bad: .asciz "\r\nNo se puede leer el USB (4 intentos). Puedes volver a pasarlo: lo ya puesto no se repite.\r\n"
msg_usb_sec: .asciz "Sector "
msg_usb_cod: .asciz ", codigo "
msg_crlf2: .asciz "\r\n"
.balign 4
p_idx: .long 0
p_old: .long 0
p_new: .long 0
nparts: .word 0
part_i: .word 0
.ifdef DATOS
d_n: .long 0
d_total: .long 0
d_disk: .long 0
d_max: .long 0
d_free: .long 0
d_skip: .long 0
d_i: .long 0
d_c: .word 0
d_k: .word 0
d_mod: .byte 0
msg_datos: .asciz "\r\nCopiando los archivos nuevos al disco de datos"
msg_datos_ok: .asciz "\r\nArchivos nuevos puestos y verificados.\r\n"
msg_datos_skip: .asciz "Algunos ya estaban en el disco: esos no se han tocado.\r\n"
msg_dat_rd: .asciz "\r\nError leyendo el disco de datos. No se ha escrito nada.\r\n"
msg_dat_fmt: .asciz "\r\nEl disco de datos no tiene formato. No se ha escrito nada.\r\n"
msg_dat_dir: .asciz "\r\nNo quedan entradas libres en el disco de datos. No se ha escrito nada.\r\n"
msg_dat_full: .asciz "\r\nNo cabe en el disco de datos. No se ha escrito nada.\r\n"
.endif
.else
.ifdef PACKONLY
msg_title: .asciz "MODULOS DE SYSTEM AI\r\n\r\n"
msg_warn: .asciz "Se reemplazan solo los modulos. El nucleo y tus archivos NO se tocan.\r\n\r\nEscribe MODULOS en mayusculas y pulsa Enter.\r\nCualquier otra cosa cancela.\r\n> "
.else
msg_title: .asciz "ACTUALIZADOR DE SYSTEM AI\r\n\r\n"
msg_warn: .asciz "Se reemplaza el sistema. Tus archivos del disco de datos NO se tocan.\r\n\r\nEscribe ACTUALIZAR en mayusculas y pulsa Enter.\r\nCualquier otra cosa cancela.\r\n> "
.endif
.endif
.else
msg_title: .asciz "INSTALADOR DE SYSTEM AI\r\n\r\n"
msg_warn: .asciz "ATENCION: se BORRARA todo el disco, incluido Windows.\r\nNo se puede deshacer.\r\n\r\nEscribe BORRAR en mayusculas y pulsa Enter.\r\nCualquier otra cosa cancela.\r\n> "
msg_start: .asciz "Instalando, no apagues el equipo\r\n"
msg_done: .asciz "\r\nInstalacion terminada y verificada.\r\nQuita el USB y pulsa una tecla para reiniciar.\r\n"
.endif
msg_nodisk: .asciz "No hay exactamente un disco del tamano esperado.\r\nNo se ha escrito nada. Apaga el equipo.\r\n"
msg_payload: .asciz "El sistema no esta en este USB. No se ha escrito nada.\r\n"
msg_found: .asciz "Disco encontrado: unidad BIOS "
msg_size: .asciz "h, 488397168 sectores (250 GB)\r\n\r\n"
msg_cancel: .asciz "Cancelado. No se ha escrito nada. Apaga el equipo.\r\n"
msg_err_read: .asciz "Error leyendo el USB. No se ha escrito nada.\r\n"
msg_err_write: .asciz "\r\nERROR al escribir o verificar. El disco puede quedar sin arrancar.\r\nApaga y repite la instalacion.\r\n"
