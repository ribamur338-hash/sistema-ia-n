# Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
# Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
# Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
# Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE.
"""CPU activity sampler: IRQ callbacks + trusted snapshot, no kernel calls/ports.
UP caller contract: callbacks run with IF=0. One sample represents one PIT period.
"""
import struct
M=0x8f000
DIVISOR=11932
PIT_HZ=1193182
WINDOW=100

def cpu40(c):
 def e(x,t='CPU activity native'):c.emit(x,t)
 def j(op,l):c.ref(op,l,4,op+' '+l,True)
 def a(op,addr,tail=b''):c.raw(bytes.fromhex(op)+struct.pack('<I',addr)+tail,'CPU sampler state')
 def put(off,n):a('c70425',M+off,struct.pack('<I',n))
 def load(off):a('488b0425',M+off)
 def store(off):a('48890425',M+off)
 c.label('cpu40_start');e('9cfa505157fc','preserve caller; reset a new measurement epoch')
 e('bf00f0080031c0b920000000f348ab','clear 256 bytes')
 e('48b85359534149435055');store(0);put(8,1);put(12,1);put(24,0xffffffff);put(28,WINDOW);put(88,DIVISOR);put(92,PIT_HZ)
 e('5f59589dc3')
 c.label('cpu40_stop');e('9cfa');put(12,0);put(16,0);put(20,2);put(24,0xffffffff);e('9dc3','invalidate the prior interval')
 c.label('cpu40_idle');put(16,1);e('c3','caller CLI; immediately STI/HLT afterwards')
 c.label('cpu40_busy');put(16,0);e('c3')
 c.label('cpu40_tick')
 a('833c25',M+12,b'\x01');j('0f85','cpu40_tick_return')
 a('48ff0425',M+32);a('48ff0425',M+96)
 a('833c25',M+16,b'\x01');j('0f85','cpu40_tick_busy')
 a('48ff0425',M+48);j('e9','cpu40_tick_classified')
 c.label('cpu40_tick_busy');a('48ff0425',M+40)
 c.label('cpu40_tick_classified');put(16,0)
 a('48833c25',M+96,b'\x64');j('0f82','cpu40_tick_return')
 load(40);store(64);e('486bc06431d2b96400000048f7f1','floor(busy*100 / WINDOW)');a('890425',M+24)
 load(48);store(72);load(32);store(80);a('48ff0425',M+56)
 for off in (40,48,96):put(off,0);put(off+4,0)
 put(20,1)
 c.label('cpu40_tick_return');e('c3')
 # ABI: const snapshot copied to a trusted 160-byte destination RDI. Return valid bool.
 # It does not know the hardware API address or call any kernel routine.
 c.label('cpu40_read');e('9cfa5356574889fb31c0b914000000fcf348ab','save flags; zero caller extension; RBX=destination')
 e('48b85359534149433430488903','extension magic SYSAIC40')
 e('c743080100a000c7430c02000000c74310ffffffffc7431464000000','version1/size160, unavailable, sentinel, window')
 e('c74350de341200c743549c2e0000c7436001000000','PIT_HZ=1193182, divisor=11932, logical CPUs=1')
 load(0);e('48ba53595341494350554839d0');j('0f85','cpu40_read_invalid')
 a('833c25',M+8,b'\x01');j('0f85','cpu40_read_invalid')
 a('833c25',M+12,b'\x01');j('0f85','cpu40_read_invalid')
 for source,target in ((56,24),(80,32),(64,40),(72,48)):
  load(source);e('488943'+format(target,'02x'))
 for source,target in ((64,56),(72,64)):
  load(source);e('4869c09c2e0000488943'+format(target,'02x'),'sample time in PIT input clocks')
 e('48c74348f0341200','interval clocks=100*11932=1193200')
 load(32);a('482b0425',M+80);e('48894358','age in samples since completed interval')
 a('833c25',M+20,b'\x01');j('0f85','cpu40_read_warming')
 a('833c25',M+24,b'\x64');j('0f87','cpu40_read_invalid')
 a('8b0425',M+24);e('894310c7430c01000000b801000000');j('e9','cpu40_read_return')
 c.label('cpu40_read_warming');e('c7430c00000000')
 c.label('cpu40_read_invalid');e('31c0')
 c.label('cpu40_read_return');e('5f5e5b9dc3')

