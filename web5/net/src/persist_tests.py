# Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
# Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
# Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
# Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE.
"""New0.28 only: create in process1, read unchanged media in process2."""
import struct
from src.persist import INPUT,P
from src.fat16 import FILE,F
T=0x66000
CASES=[]
def persist_tests(c):
 CASES.clear()
 def e(x,t='0.28 native persistence test'):c.emit(x,t)
 def j(op,l):c.ref(op,l,4,op+' '+l,True)
 def a(op,addr,tail=b''):c.raw(bytes.fromhex(op)+struct.pack('<I',addr)+tail,'persistent test evidence')
 def record(name,expected):
  i=len(CASES);CASES.append(name);at=T+128+i*24;a('48890425',at)
  e('48ba'+struct.pack('<Q',expected).hex()+'4839d00f94c10fb6c9');a('48891425',at+8);a('890c25',at+16)
 def name(label):c.ref('488d3d',label,4,'trusted test filename',True)
 def create(label,size):name(label);e('be'+struct.pack('<I',size).hex());j('e8','pfs_create')
 def load(label):name(label);j('e8','pfs_load')
 c.label('persist_tests');e('53554154415541564157bf0060060031c0b900020000f348ab')
 e('48b850455253323854534889042500600600')
 e('bf'+struct.pack('<I',INPUT).hex()+'b812345678b980000000f3ab')
 c.ref('0fb605','exception_test_mode',4,'read phase?',True);e('83f826');j('0f84','persist_phase2')
 create('persist_badname',1);record('create_invalid_name',0)
 create('persist_fullname',513);record('create_reject_513_bytes',0)
 create('persist_fullname',512);record('create_512_bytes',1)
 create('persist_fullname',512);record('create_reject_existing',0)
 a('8b0425',P+4);record('existing_error',3)
 create('persist_emptyname',0);record('create_empty',1)
 load('persist_fullname');record('read_immediately',1)
 j('e9','persist_compare')
 c.label('persist_phase2');load('persist_fullname');record('read_after_QEMU_restart',1)
 c.label('persist_compare');a('488b0425',F+96);record('read_exact_512_length',512)
 e('be'+struct.pack('<I',INPUT).hex()+'bf'+struct.pack('<I',FILE).hex()+'b980000000f3a70f94c00fb6c0');record('read_exact_512_bytes',1)
 load('persist_emptyname');record('read_empty',1);a('488b0425',F+96);record('empty_length_zero',0)
 a('8b0425',P);record('primary_backend_restored',0)
 a('c70425',T+24,struct.pack('<I',1))
 for ch in b'PERSIST28 DONE\n':e('b0%02xe6e9'%ch)
 e('415f415e415d415c5d5bc3')
 for label,data in [('persist_fullname',b'BLOCK.TXT'),('persist_emptyname',b'EMPTY.TXT'),('persist_badname',b'../BAD.TXT')]:c.label(label);c.raw(data+b'\0','test filename')
