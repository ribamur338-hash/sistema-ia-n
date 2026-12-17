# Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
# Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
# Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
# Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE.
"""New0.27 only; actual PIO writes/readback, rejection, timeout and recovery."""
import struct
from src.ata_write import W,SOURCE,LIMIT
T=0x66000
CASES=[]
def ata_write_tests(c):
 CASES.clear()
 def e(x,t='0.27 native test'):c.emit(x,t)
 def j(op,l):c.ref(op,l,4,op+' '+l,True)
 def a(op,addr,tail=b''):c.raw(bytes.fromhex(op)+struct.pack('<I',addr)+tail,'test evidence')
 def record(name,expected=0):
  i=len(CASES);CASES.append(name);dest=T+128+i*24
  a('48890425',dest)
  if expected is not None:e('48ba'+struct.pack('<Q',expected).hex())
  e('4839d00f94c10fb6c9');a('48891425',dest+8);a('890c25',dest+16)
 def value(addr,name,n):a('8b0425',addr);record(name,n)
 def write(lba,length=512):e('48bf'+struct.pack('<Q',lba&((1<<64)-1)).hex()+'be'+struct.pack('<I',length).hex());j('e8','aw_write_sector')
 c.label('aw_tests');e('53554154415541564157bf0040060031c0b940010000f348ab');e('bf00600600b900020000f348ab')
 e('48b841544157323754534889042500600600')
 j('e8','aw_init')
 # mode2 uses a deliberately wrong serial, with otherwise identical writable disk.
 c.ref('803d','aw_test_mode_before',4,'scenario',True);e('02');j('0f85','aw_tests_valid_identity')
 record('wrong_identity_rejected',0);write(1);record('wrong_identity_cannot_write',0);value(W+8,'wrong_identity_unready',0);j('e9','aw_tests_end')
 c.label('aw_tests_valid_identity');record('identify_test_disk',1);value(W+16,'identified_capacity',2048)
 # Fixed buffer with nontrivial512-byte pattern; no caller pointer accepted.
 e('bf'+struct.pack('<I',SOURCE).hex()+'b8a55ac33cb980000000f3ab')
 write(1)
 e('ba01000000');c.ref('803d','aw_test_mode_before',4,'injected error?',True);e('01');j('0f85','aw_tests_first_expected');e('31d2')
 c.label('aw_tests_first_expected');record('first_write_or_injected_error',None)
 c.ref('803d','aw_test_mode_before',4,'injected error branch',True);e('01');j('0f85','aw_tests_after_error')
 value(W+12,'device_ERR_reported',4);value(W+8,'device_error_revokes_ready',0)
 write(1);record('write_blocked_after_device_error',0)
 j('e8','aw_init');record('recover_identify_after_device_error',1)
 c.label('aw_tests_after_error')
 write(7);record('write_and_verify_sector7',1);write(2047);record('write_and_verify_last_sector',1)
 for lba in (0,2048,0x10000000,0xffffffffffffffff):
  write(lba);record('reject_LBA_'+str(lba),0);value(W+12,'LBA_error_'+str(lba),6)
 for length in (0,511,513):
  write(2,length);record('reject_length_'+str(length),0);value(W+12,'length_error_'+str(length),9)
 # Real idle device has no DRQ: force bounded polling without issuing a command.
 e('41b801000000');j('e8','aw_wait');record('real_no_DRQ_timeout',0)
 value(W+12,'timeout_error',3);value(W+28,'timeout_poll_bound',LIMIT);value(W+8,'timeout_revokes_ready',0)
 write(2);record('write_blocked_after_timeout',0);value(W+12,'not_ready_error',7)
 j('e8','aw_init');record('recover_identify_after_timeout',1);write(7);record('write_readback_after_recovery',1)
 c.label('aw_tests_end');e('b8'+struct.pack('<I',len(CASES)).hex());a('890425',T+8)
 a('c70425',T+24,struct.pack('<I',1));
 for ch in b'ATA WRITE27 DONE\n':e('b0%02xe6e9'%ch)
 e('415f415e415d415c5d5bc3')
 c.label('aw_test_mode_before');e('90');c.label('aw_test_mode');e('00','0 normal,1 actual host I/O error,2 wrong disk identity')
