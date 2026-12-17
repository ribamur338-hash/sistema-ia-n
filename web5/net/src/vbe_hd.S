/* Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
 * Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
 * Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
 * Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE. */
.intel_syntax noprefix
.code16
.section .text
.global vbe_hd
vbe_hd:
 pushad
 push ds
 push es
 xor ax,ax
 mov ds,ax
 mov es,ax
 cld
 mov di,0x9000
 mov cx,0x380
 rep stosw
 mov dword ptr [0x9300],0x36454256
 mov dword ptr [0x9304],0x00424638
 mov dword ptr [0x9324],1
 mov dword ptr [0x9000],0x32454256
 mov di,0x9000
 call read_edid
 mov ax,0x4f00
 int 0x10
 cmp ax,0x004f
 jne fail
 cmp dword ptr [0x9000],0x41534556
 jne fail
 cmp word ptr [0x9004],0x0200
 jb fail
 movzx eax,word ptr [0x9012]
 shl eax,16
 mov dword ptr [0x9320],eax
 test eax,eax
 jz fail
 movzx esi,word ptr [0x900e]
 movzx eax,word ptr [0x9010]
 shl eax,4
 add esi,eax
 mov dword ptr [0x9310],esi
 mov dword ptr [0x9354],esi
 mov dword ptr [0x9350],0xffffffff
 mov dword ptr [0x9358],0
 mov dword ptr [0x9314],512
next_mode:
 mov esi,dword ptr [0x9310]
 cmp esi,0xffffe
 ja finish
 cmp esi,0x500
 jb finish
 mov cx,word ptr [esi]
 add dword ptr [0x9310],2
 cmp cx,0xffff
 je finish
 mov word ptr [0x930c],cx
 xor ax,ax
 mov es,ax
 mov di,0x9200
 push cx
 mov cx,128
 rep stosw
 pop cx
 mov di,0x9200
 mov ax,0x4f01
 int 0x10
 cmp ax,0x004f
 jne skip_mode
 inc dword ptr [0x9328]
 mov ax,word ptr [0x9200]
 and ax,0x91
 cmp ax,0x91
 jne skip_mode
 cmp byte ptr [0x9218],1
 jne skip_mode
 cmp byte ptr [0x921b],6
 jne skip_mode
 movzx ebx,byte ptr [0x9219]
 cmp bx,32
 je depth_ok
 cmp bx,24
 je depth_ok
 cmp bx,16
 jne skip_mode
depth_ok:
 movzx eax,word ptr [0x9212]
 cmp ax,640
 jb skip_mode
 cmp ax,3840
 ja skip_mode
 movzx edx,word ptr [0x9214]
 cmp dx,480
 jb skip_mode
 cmp dx,2160
 ja skip_mode
 cmp dword ptr [0x934c],1
 jne monitor_ok
 cmp eax,dword ptr [0x9344]
 ja skip_mode
 cmp edx,dword ptr [0x9348]
 ja skip_mode
monitor_ok:
 imul eax,edx
 shl eax,6
 add eax,ebx
 cmp ebx,24
 jb score_monitor
 or eax,0x40000000
score_monitor:
 cmp dword ptr [0x934c],1
 jne score_ready
 movzx edx,word ptr [0x9212]
 cmp edx,dword ptr [0x9344]
 jne score_ready
 movzx edx,word ptr [0x9214]
 cmp edx,dword ptr [0x9348]
 jne score_ready
 or eax,0x80000000
score_ready:
 mov dword ptr [0x932c],eax
 cmp eax,dword ptr [0x9350]
 jae skip_mode
 cmp eax,dword ptr [0x9318]
 jbe skip_mode
 mov si,0x921f
 movzx edi,word ptr [0x9210]
 cmp word ptr [0x9004],0x0300
 jb fields_ok
 mov si,0x9236
 movzx edi,word ptr [0x9232]
fields_ok:
 mov eax,ebx
 shr eax,3
 movzx edx,word ptr [0x9212]
 imul eax,edx
 cmp edi,eax
 jb skip_mode
 movzx eax,word ptr [0x9214]
 imul eax,edi
 cmp eax,0x2000000
 ja skip_mode
 cmp eax,dword ptr [0x9320]
 ja skip_mode
 mov edi,dword ptr [0x9228]
 cmp edi,0x1000000
 jb skip_mode
 mov dword ptr [0x9334],edi
 add eax,edi
 jc skip_mode
 mov dword ptr [0x9338],eax
 xor edi,edi
 mov bp,3
mask_loop:
 mov cl,byte ptr [si]
 cmp cl,1
 jb skip_mode
 cmp cl,8
 ja skip_mode
 mov al,byte ptr [si+1]
 add al,cl
 cmp al,bl
 ja skip_mode
 mov eax,1
 shl eax,cl
 dec eax
 mov cl,byte ptr [si+1]
 shl eax,cl
 test eax,edi
 jnz skip_mode
 or edi,eax
 add si,2
 dec bp
 jnz mask_loop
 # Reject firmware framebuffer ranges overlapping usable E820 RAM.
 movzx ebp,word ptr [0x5004]
 mov esi,0x5010
ram_loop:
 test dword ptr [esi+20],1
 jz ram_next
 cmp dword ptr [esi+16],1
 jne ram_next
 cmp dword ptr [esi+4],0
 jne ram_next
 mov eax,dword ptr [esi]
 cmp eax,dword ptr [0x9338]
 jae ram_next
 cmp dword ptr [esi+12],0
 jne skip_mode
 add eax,dword ptr [esi+8]
 jc skip_mode
 cmp eax,dword ptr [0x9334]
 ja skip_mode
ram_next:
 add esi,24
 dec ebp
 jnz ram_loop
 mov eax,dword ptr [0x932c]
 mov dword ptr [0x9318],eax
 mov ax,word ptr [0x930c]
 mov word ptr [0x931c],ax
 xor ax,ax
 mov es,ax
 mov si,0x9200
 mov di,0x9600
 mov cx,128
 cld
 rep movsw
skip_mode:
 dec dword ptr [0x9314]
 jnz next_mode
finish:
 cmp dword ptr [0x9318],0
 je fail
 cmp dword ptr [0x9358],0
 jne set_selected
 mov dword ptr [0x9324],2
 mov ax,0x1130
 mov bh,6
 int 0x10
 cmp cx,16
 jne fail
 push ds
 mov ax,es
 mov ds,ax
 mov si,bp
 xor ax,ax
 mov es,ax
 mov di,0xb000
 mov cx,4096
 cld
 rep movsb
 pop ds
 set_selected:
 inc dword ptr [0x9358]
 mov dword ptr [0x9324],3
 mov bx,word ptr [0x931c]
 or bx,0x4000
 mov ax,0x4f02
 int 0x10
 cmp ax,0x004f
 jne retry_mode
 mov ax,0x4f03
 int 0x10
 cmp ax,0x004f
 jne retry_mode
 and bx,0x3fff
 cmp bx,word ptr [0x931c]
 jne retry_mode
 mov dword ptr [0x9308],1
 mov dword ptr [0x9324],0
 jmp done
retry_mode:
 cmp dword ptr [0x9358],4
 jae fail
 mov eax,dword ptr [0x9318]
 mov dword ptr [0x9350],eax
 mov dword ptr [0x9318],0
 mov esi,dword ptr [0x9354]
 mov dword ptr [0x9310],esi
 mov dword ptr [0x9314],512
 jmp next_mode
fail:
 mov ax,3
 int 0x10
done:
 pop es
 pop ds
 popad
 cld
 .byte 0xcb

read_edid:
 pushad
 push ds
 push es
 xor ax,ax
 mov es,ax
 mov di,0x9800
 mov cx,64
 rep stosw
 xor bx,bx
 xor cx,cx
 xor di,di
 mov ax,0x4f15
 int 0x10
 cmp ax,0x004f
 jne edid_done
 xor ax,ax
 mov ds,ax
 mov es,ax
 mov di,0x9800
 mov ax,0x4f15
 mov bx,1
 xor cx,cx
 xor dx,dx
 int 0x10
 cmp ax,0x004f
 jne edid_done
 xor ax,ax
 mov ds,ax
 cmp dword ptr [0x9800],0xffffff00
 jne edid_done
 cmp dword ptr [0x9804],0x00ffffff
 jne edid_done
 mov si,0x9800
 mov cx,128
 xor ax,ax
edid_sum:
 add al,byte ptr [si]
 inc si
 loop edid_sum
 test al,al
 jnz edid_done
 cmp byte ptr [0x9812],1
 jne edid_done
 cmp byte ptr [0x9813],3
 jb edid_done
 test byte ptr [0x9818],2
 jz edid_done
 cmp word ptr [0x9836],0
 je edid_done
 movzx eax,byte ptr [0x9838]
 movzx edx,byte ptr [0x983a]
 and edx,0xf0
 shl edx,4
 or eax,edx
 movzx ebx,byte ptr [0x983b]
 movzx edx,byte ptr [0x983d]
 and edx,0xf0
 shl edx,4
 or ebx,edx
 cmp eax,640
 jb edid_done
 cmp eax,3840
 ja edid_done
 cmp ebx,480
 jb edid_done
 cmp ebx,2160
 ja edid_done
 mov dword ptr [0x9344],eax
 mov dword ptr [0x9348],ebx
 mov dword ptr [0x934c],1
edid_done:
 pop es
 pop ds
 popad
 ret
