# Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
# Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
# Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
# Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE.
"""Authenticated, copy-only graphical IPC for the CPL3 demo service3."""
import struct
from src.scheduler import POP

def gfx75(c):
 def e(s,t='graphical IPC'):c.emit(s,t)
 def j(op,l):c.ref(op,l,4,l,True)
 def a(op,addr,tail=b''):c.raw(bytes.fromhex(op)+struct.pack('<I',addr)+tail,'IPC trusted state')
 def auth():
  e('4983fc02');j('0f82','sys_err_perm');e('4983fc05');j('0f87','sys_err_perm')
  a('4c8b3c25',0x95e0);e('4d85ff');j('0f84','sys_err_perm');e('4c89e04883e80248c1e00a4901c7')
  e('41837f0801');j('0f85','sys_err_perm');e('41837f1c02');j('0f84','sys_err_perm')
  e('4c89e048c1e006488b8010c1000049394728');j('0f85','sys_err_perm')
  e('4c89e048c1e006488b8038c1000049394720');j('0f85','sys_err_perm')
 c.label('gfx75_receive');auth()
 e('48837b4828');j('0f85','sys_err_arg');e('488b7b40be28000000ba01000000');j('e8','sys_user_range');e('4885c0');j('0f84','sys_err_mem')
 e('41837f6400');j('0f85','sys_err_again');e('41837f1800');j('0f84','sys_err_again')
 e('418b47146bc028498db407b0000000488b7b40b928000000f3a4')
 e('418b47146bc028418b8407b00000004189476841c7476401000000418b4714ffc083e0074189471441ff4f1849ff4750b828000000');j('e9','sys_success')
 c.label('gfx75_publish');auth();e('48837b4840');j('0f85','sys_err_arg')
 e('488b7b40be4000000031d2');j('e8','sys_user_range');e('4885c0');j('0f84','sys_err_mem')
 e('488b7340498dbf00020000b940000000f3a44c89ffff1425e8950000');e('85c0');j('0f84','sys_err_arg');e('31c0');j('e9','sys_success')
 c.label('gfx75_yield');auth()
 # Saved INT81 frame has the same 15 GPR + IRET layout as timer preemption.
 a('488b0425',0xe378);e('4889c74889deb914000000f348a5')
 a('488b0425',0xe378);e('4889c748c7477000000000')
 for offset,reg in ((160,3),(162,0),(164,4),(166,5)):e('8c'+('%02x'%(0x87+reg*8))+struct.pack('<I',offset).hex())
 e('480fae870002000048ff87a800000048c787b000000001000000')
 a('c70425',0xe320,struct.pack('<I',2));j('e9','isolation_resume')
