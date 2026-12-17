# Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
# Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
# Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
# Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE.
"""Shared-memory/event syscall continuations, placed after fixed TLS image."""
import struct

def events80(c):
    def e(x,t='shared/event syscall'):c.emit(x,t)
    def j(op,l):c.ref(op,l,4,op+' '+l,True)
    def a(op,addr,t='',tail=b''):c.raw(bytes.fromhex(op)+struct.pack('<I',addr)+tail,t)
    def put(addr,v):a('c70425',addr,'store',struct.pack('<I',v))
    def load(addr):a('488b0425',addr)
    for number in range(11,20):
        c.label('sys_shared79_'+str(number))
        e('488b5340488b4b484c8b4360bf'+struct.pack('<I',number-6).hex()+'4c89e6');j('e8','memory77_native');e('483d00f0ffff');j('0f84','sys_event80_block');e('4885c0');j('0f88','sys_reject');j('e9','sys_success')
    c.label('sys_event80_block')
    load(0xe378);e('4889c74889deb914000000f348a5')
    load(0xe378);e('4889c748c7477000000000')
    for offset,reg in ((160,3),(162,0),(164,4),(166,5)):
        e('8c'+('%02x'%(0x87+reg*8))+struct.pack('<I',offset).hex())
    e('480fae870002000048c787b000000001000000')
    put(0xe320,3);j('e9','isolation_resume')
