# Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
# Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
# Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
# Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE.
"""Divide solamente PDE[0]; conserva identidad 2 MiB salvo tres guardas ausentes.
PT estatica 0x4000, dentro de la reserva inicial del primer MiB.
"""
import struct
PT=0x4000
GUARDS=(0x93000,0x98000,0x9d000)
def stack_guards(c):
    c.label('stack_guards_init')
    c.emit('bf00400000b803000000b900020000','PT=0x4000; PTE=PA|P|RW, supervisor')
    c.label('stack_guards_fill')
    c.emit('48ab480500100000ffc9','store PTE, next 4 KiB')
    c.ref('0f85','stack_guards_fill',4,'loop 512 PTEs',True)
    for address in GUARDS:
        c.raw(bytes.fromhex('48c70425')+struct.pack('<II',PT+(address>>12)*8,0),'guard PTE absent')
    c.emit('48c704250030000003400000','PD[0]=PT|3; huge page replaced')
    c.emit('0f20d80f22d8c3','reload CR3 to invalidate old huge translation; ret')
