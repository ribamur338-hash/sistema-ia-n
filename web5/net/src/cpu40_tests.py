# Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
# Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
# Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
# Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE.
"""Only linked with CPU40_TEST=1. Real IRQ0 + real user scheduler fixtures."""
import struct
M=0x8f000
T=0x8d000

def cpu40_tests(c):
 def e(x,t='CPU activity fixture'):c.emit(x,t)
 def j(op,l):c.ref(op,l,4,op+' '+l,True)
 def a(op,addr,tail=b''):c.raw(bytes.fromhex(op)+struct.pack('<I',addr)+tail,'test evidence')
 def load(addr):a('488b0425',addr)
 def save(addr):a('48890425',addr)
 def snap(addr):
  j('e8','hw39_query');e('4889c6bf'+struct.pack('<I',addr).hex()+'b940000000f348a5','copy actual hardware API snapshot')
 def stage(n):a('c70425',T+8,struct.pack('<I',n))
 def spin_window(label):
  load(M+56);e('4989c4fb','remember completed interval; STI')
  c.label(label);e('f390');load(M+56);e('4c39e0');j('0f84',label);e('fa')
 c.label('cpu40_test_dispatch');e('9cfa53554154415541564157fc','preserve caller state')
 e('bf00d0080031c0b900020000f348ab','clear own fixture page')
 e('48b85359435434305453');save(T)
 e('4889e0');save(T+80);j('e8','cpu40_timer_start');e('b0fee621','only IRQ0 during controlled workloads')
 stage(1);snap(T+0x100);j('e8','hw39_show')
 c.label('cpu40_test_idle');j('e8','cpu40_idle');e('fbf4fa');a('48833c25',M+56,b'\x01');j('0f82','cpu40_test_idle')
 stage(2);snap(T+0x300)
 spin_window('cpu40_test_kernel_busy');stage(3);snap(T+0x500)
 c.label('cpu40_test_mixed_idle');j('e8','cpu40_idle');e('fbf4fa');a('48833c25',M+96,b'\x32');j('0f82','cpu40_test_mixed_idle')
 spin_window('cpu40_test_mixed_busy');stage(4);snap(T+0x700)
 # Use an ordinary service slot with an endless CPL3 image. No privileged busy simulation.
 load(0x6120);save(T+16)
 e('31ffbe0140000031d2');j('e8','services_submit');save(T+64)
 e('31ffbe0240000031d2');j('e8','services_submit')
 j('e8','services_run_one')
 load(0xe420);e('4889c6','owned user code physical page, never kernel text')
 e('48b8ebfe90909090909048890648894608','install endless EBFE in owned user page')
 load(0xc508);save(T+32)
 e('bfdc000000');j('e8','scheduler_run');save(T+48)
 e('31ff');j('e8','scheduler_cancel');save(T+56)
 load(0x6120);save(T+24);load(0xc508);save(T+40)
 stage(5);snap(T+0x900);j('e8','hw39_show')
 j('e8','cpu40_stop');stage(6);snap(T+0xb00);j('e8','hw39_show')
 j('e8','cpu40_timer_start');stage(7);snap(T+0xd00)
 e('4889e0');save(T+72);e('415f415e415d415c5d5b9dc3','restore original IF and callee-saved state')
