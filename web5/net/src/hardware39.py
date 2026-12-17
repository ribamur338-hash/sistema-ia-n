# Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
# Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
# Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
# Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE.
"""Native x86-64 hardware inventory. Python emits code only at build time.
No calls to the kernel: provider contracts are read-only, fixed BIOS ABIs.
"""
import struct
INFO=0x6600
SIZE=512

def hardware39(c):
 def e(x,t='hardware39 native'):c.emit(x,t)
 def j(op,l):c.ref(op,l,4,op+' '+l,True)
 def a(op,addr,tail=b''):c.raw(bytes.fromhex(op)+struct.pack('<I',addr)+tail,'hardware ABI')
 def put(off,n):a('c70425',INFO+off,struct.pack('<I',n))
 def store(off):a('48890425',INFO+off)
 def load(addr):a('488b0425',addr)
 c.label('hw39_init');e('9cfa535556574154415541564157','save flags, CLI, callee saved')
 e('fc');e('bf0066000031c0b980000000f3ab','clear 512 bytes')
 e('48b85359534149483339');store(0);put(8,0x02000001)
 for off,label in ((240,'hw39_query'),(248,'hw39_init')):
  c.ref('b8',label,4,'native entry address');store(off)
 e('31c031c90fa2');a('890425',INFO+16)
 for op,off in (('891c25',32),('891425',36),('890c25',40)):a(op,INFO+off)
 e('85c0');j('0f84','hw39_extended')
 e('b80100000031c90fa2')
 for op,off in (('890425',20),('891c25',24),('890c25',48),('891425',52)):a(op,INFO+off)
 a('813c25',INFO+16,struct.pack('<I',7));j('0f82','hw39_extended')
 e('b80700000031c90fa2');a('891c25',INFO+56);a('890c25',INFO+60);a('891425',INFO+64)
 c.label('hw39_extended');e('b80000008031c90fa2');a('890425',INFO+28)
 e('3d01000080');j('0f82','hw39_init_done')
 e('b80100008031c90fa2');a('890c25',INFO+68);a('891425',INFO+72)
 a('813c25',INFO+28,struct.pack('<I',0x80000004));j('0f82','hw39_address_bits')
 e('bf0067000041bc0200008041bd03000000','brand buffer, leaf, count')
 c.label('hw39_brand');e('4489e031c90fa2ab89d8ab89c8ab89d0ab41ffc441ffcd');j('0f85','hw39_brand')
 put(76,1)
 c.label('hw39_address_bits');a('813c25',INFO+28,struct.pack('<I',0x80000008));j('0f82','hw39_init_done')
 e('b80800008031c90fa2');a('890425',INFO+224)
 c.label('hw39_init_done');put(12,1)
 e('415f415e415d415c5f5e5d5b9d','restore registers and flags');j('e9','hw39_query')
 c.label('hw39_query');e('9cfa','atomic UP snapshot, retain caller IF')
 # Clear snapshot validity and values so unavailable sources cannot leave stale data.
 put(232,0)
 for off in range(136,224,8):put(off,0);put(off+4,0)
 a('48ff0425',INFO+128)
 load(0x6000);e('48ba53595341494857004839d0');j('0f85','hw39_pmm')
 a('813c25',0x6008,struct.pack('<I',0x00800001));j('0f85','hw39_pmm')
 a('f70425',0x600c,struct.pack('<I',16));j('0f84','hw39_pmm')
 load(0x6070);store(136);load(0x6078);store(144);put(232,1)
 c.label('hw39_pmm');load(0x6100);e('48ba5359534149504d4d4839d0');j('0f85','hw39_scheduler')
 a('813c25',0x6108,struct.pack('<I',0x00800001));j('0f85','hw39_scheduler')
 a('f70425',0x610c,struct.pack('<I',1));j('0f84','hw39_scheduler')
 load(0x6118);store(152);load(0x6120);store(160);load(0x6128);store(168)
 for source,target in ((152,200),(160,208),(168,216)):
  load(INFO+source);e('48c1e00c','pages to bytes');store(target)
 a('830c25',INFO+232,b'\x02')
 c.label('hw39_scheduler');load(0xc580);e('48ba53595341495343484839d0');j('0f85','hw39_tsc')
 load(0xc508);store(176);load(0xc518);store(184)
 a('830c25',INFO+232,b'\x04')
 c.label('hw39_tsc');a('f70425',INFO+52,struct.pack('<I',16));j('0f84','hw39_query_end')
 e('0f3148c1e2204809d0','RDTSC observation, no frequency assumption');store(192)
 a('830c25',INFO+232,b'\x08')
 c.label('hw39_query_end');e('bf38670000','destination: hardware extension at +312');j('e8','cpu40_read');e('85c0');j('0f84','hw40_cpu_unavailable');a('830c25',INFO+232,b'\x10');c.label('hw40_cpu_unavailable');j('e8','ram41_update');e('b8006600009dc3','return const header, restore IF')
