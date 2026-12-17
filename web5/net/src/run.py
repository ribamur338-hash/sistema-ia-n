# Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
# Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
# Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
# Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE.
"""0.25 disk modules: validate, attach to existing services, bounded dispatch."""
import struct
R=0x66000  # protected diagnostic state, ATA test scratch; tests and console are mutually exclusive

def run(c):
 def e(x,t='disk user module'):c.emit(x,t)
 def j(op,l):c.ref(op,l,4,op+' '+l,True)
 def a(op,addr,tail=b''):c.raw(bytes.fromhex(op)+struct.pack('<I',addr)+tail,'protected run state')
 def put(addr,n):a('c70425',addr,struct.pack('<I',n))
 c.label('run_file');e('53554154415541564157fafc');put(R,0);put(R+4,0)
 # FAT validates name, size, complete chain and reads into supervisor buffer.
 j('e8','fat_load');e('85c0');j('0f84','run_fat_bad')
 a('813c25',0x68088,b'BIN\0');j('0f85','run_invalid')
 a('488b0425',0x68060);e('4883f820');j('0f82','run_invalid')
 e('48b9535953414941505048390c2500000700');j('0f85','run_invalid')
 a('813c25',0x70008,struct.pack('<I',0x00200001));j('0f85','run_invalid')
 a('8b0c25',0x7000c);e('85c9');j('0f84','run_invalid');e('81f9fe0f0000');j('0f87','run_invalid')
 e('8d51204839d0');j('0f85','run_invalid')
 # Fixed entry zero, flags/reserved zero; arbitrary native code stays unprivileged.
 for addr in (0x70010,0x70018,0x7001c):
  a('833c25',addr,b'\x00');j('0f85','run_invalid')
 e('be20000700b8c59d1c81')
 c.label('run_hash');e('0fb61631d069c09301000148ffc6ffc9');j('0f85','run_hash')
 a('3b0425',0x70014);j('0f85','run_invalid')
 # Slot3 only when empty. No catalog replacement and no inherited shared grants.
 for addr in (0xc1c8,0xc1d0,0xe518):
  a('48833c25',addr,b'\x00');j('0f85','run_busy')
 j('e8','pmm_alloc');e('4885c0');j('0f84','run_oom');e('483d00002000');j('0f83','run_high')
 e('4989c54889c731c0b900020000f348ab')
 a('4c892c25',0xc1d0);put(0xc1c0,1);a('48ff0425',0xc028);a('48ff0425',0xc060)
 e('bf030000004c89ee');j('e8','isolation_prepare');e('85c0');j('0f84','run_prepare_bad')
 # Reuse prepared RX page, NX context/stack and existing CR3. Reserve last2 bytes.
 a('488b3c25',0xe4e0);e('be20000700');a('8b0c25',0x7000c);e('f3a4')
 a('488b3c25',0xe4e0);e('66c787fe0f0000cd80')
 a('488b3c25',0xe4e8);e('b8fe0f0080488987f80f0000')
 # Drop all optional capabilities (STATS only), preserving existing syscall ABI.
 e('bf03000000be0200000031d2');j('e8','syscalls_set_policy');e('85c0');j('0f84','run_prepare_bad')
 e('bf03000000be2500000031d2');j('e8','services_submit');e('85c0');j('0f84','run_prepare_bad')
 a('488b0425',0xc068);a('48890425',R+8);put(R,1);e('bf80000000');j('e8','scheduler_run')
 a('48833c25',0xc1c8,b'\x00');j('0f85','run_timeout')
 a('488b0425',0xc068);a('483b0425',R+8);j('0f85','run_faulted')
 put(R+4,0);j('e9','run_done')
 c.label('run_timeout');e('bf03000000');j('e8','scheduler_cancel');put(R+4,6);j('e9','run_done')
 c.label('run_faulted');put(R+4,5);j('e9','run_done')
 c.label('run_high');e('4889c7');j('e8','pmm_free');j('e9','run_oom')
 c.label('run_prepare_bad');e('bf03000000');j('e8','services_release')
 c.label('run_oom');put(R+4,4);j('e9','run_done')
 c.label('run_busy');put(R+4,3);j('e9','run_done')
 c.label('run_invalid');put(R+4,2);j('e9','run_done')
 c.label('run_fat_bad');put(R+4,1)
 c.label('run_done');e('fafc');a('833c25',0x8f00c,b'\x01');j('0f85','run_done_legacy_pic');e('b0fce621');j('e9','run_done_pic_ready');c.label('run_done_legacy_pic');e('b0fde621');c.label('run_done_pic_ready');a('8b0425',R+4);e('415f415e415d415c5d5bc3')
