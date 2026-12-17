# Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
# Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
# Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
# Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE.
"""TSS64 y GDT propia; todas las estructuras bajo el primer MiB reservado por PMM."""
import struct
GDT=0x91000
GDTR=0x91080
TSS=0x92000
IST_BOTTOM=0x99000
IST_TOP=0x9c000
SELECTOR=0x20

def tss(c):
    c.label('tss_init')
    c.emit('bf0010090031c0b910000000f348ab','clear GDT and GDTR storage')
    c.emit('bf00200900b90d000000f348ab','clear 104-byte TSS64')
    data=bytes(8)+bytes.fromhex('ffff0000009acf00ffff00000092cf00ffff0000009aaf00')
    descriptor=struct.pack('<HHBBBBII',103,TSS&65535,(TSS>>16)&255,0x89,0,(TSS>>24)&255,TSS>>32,0)
    c.ref('488d35','tss_gdt_template',4,'GDT template',True)
    c.emit('bf00100900b960000000f3a4','copy 96-byte GDT with TSS descriptor')
    for addr,value in ((TSS+4,0x98000),(TSS+36,IST_TOP),(TSS+44,0x9f000)):
        c.raw(bytes.fromhex('48c70425')+struct.pack('<II',addr,value),'TSS RSP0 / IST1 qword')
    c.raw(bytes.fromhex('66c70425')+struct.pack('<IH',TSS+102,104),'IO bitmap absent: offset exceeds TSS limit')
    c.raw(bytes.fromhex('66c70425')+struct.pack('<IH',GDTR,95),'GDT limit')
    c.raw(bytes.fromhex('48c70425')+struct.pack('<II',GDTR+2,GDT),'GDT base')
    c.raw(bytes.fromhex('0f011425')+struct.pack('<I',GDTR),'LGDT own GDT; selectors unchanged')
    c.emit('66b820000f00d8c3','LTR AX=0x20; ret')
    c.label('tss_gdt_template');c.raw(data+descriptor+bytes.fromhex('ffff000000faaf00ffff000000f2cf00ffff0000009aaf00ffff00000092cf00ffff000000f2cf00ffff000000faaf00'),'GDT: null/code32/data/code64/TSS64')
