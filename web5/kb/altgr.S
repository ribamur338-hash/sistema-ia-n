/* Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
 * Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
 * Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
 * Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE. */
/* AltGr for the Spanish layout: right Alt state lives in bit 3 of the console modifier byte. */
.intel_syntax noprefix
.text
.global altgr_extended,altgr_lookup
/* Reached from the extended-scancode dispatch when no navigation key matched. */
altgr_extended:
 cmp al,0x38
 jne 1f
 or byte ptr [MODS],8
 ret
1:
 cmp al,0xb8
 jne 2f
 and byte ptr [MODS],0xf7
2:
 ret
/* Replaces the key table lea: returns rsi so that [rsi+rax] is the character for scancode rax. */
altgr_lookup:
 mov esi,offset KEYMAP
 test byte ptr [MODS],8
 jz 4f
 push rdx
 lea rdx,[rip+pairs]
3:
 cmp byte ptr [rdx],0
 je 5f
 cmp al,[rdx]
 lea rdx,[rdx+2]
 jne 3b
 lea rsi,[rdx-1]
 sub rsi,rax
5:
 pop rdx
4:
 ret
pairs:
 .byte 2,'|',3,'@',4,'#',5,'~',26,'[',27,']',40,'{',43,'}',41,'\\',0
