# Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
# Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
# Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
# Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE.
"""Only0.19 diagnostics: new DE/NP and contained user PF output."""
import struct

def exceptions19_tests(c):
 def e(x,t='exception0.19 fixture'):c.emit(x,t)
 def j(op,l):c.ref(op,l,4,op+' '+l,True)
 def a(op,addr):c.raw(bytes.fromhex(op)+struct.pack('<I',addr),'focused evidence')
 def load(addr):a('488b0425',addr)
 c.label('exceptions19_dispatch')
 c.ref('0fb605','exception_test_mode',4,'new diagnostic case',True)
 e('83f81d');j('0f84','exceptions19_de_setup')
 e('83f81e');j('0f84','exceptions19_np_setup')
 e('53554154415541564157bf00d0050031c0b900020000f348ab')
 e('48b845584331395453544889042500d00500')
 load(0x6120);a('48890425',0x5d020)
 for token in (0x1901,0x1902):
  e('31ffbe'+struct.pack('<I',token).hex()+'ba01000000');j('e8','services_submit');e('4885c0');j('0f84','exceptions19_abort')
 j('e8','services_run_one');a('48890425',0x5d008)
 e('4885c0');j('0f84','exceptions19_abort')
 load(0xe420);e('4885c0');j('0f84','exceptions19_abort')
 e('4889c748b8b800200080488b0048890748b80f0b90909090909048894708','kernel installs trusted CPL3 guard-read fixture in owned code frame')
 j('e8','services_run_one');a('48890425',0x5d010)
 load(0x6120);a('48890425',0x5d028)
 load(0xc020);a('48890425',0x5d030)
 load(0xc060);a('48890425',0x5d038)
 e('b801000000');a('48890425',0x5d018)
 e('415f415e415d415c5d5bc3')
 c.label('exceptions19_de_setup');e('31d2b80100000031c9')
 c.label('exceptions19_de_trigger');e('f7f1','real DIV with zero divisor');j('e9','exceptions19_abort')
 c.label('exceptions19_np_setup')
 e('8024253d1009007f66b83800','test-only clear Present on unused user data descriptor; kernel selectors intact')
 c.label('exceptions19_np_trigger');e('8ed8','real load of nonpresent DS causes NP(selector38)');j('e9','exceptions19_abort')
 c.label('exceptions19_abort')
 for b in b'EXC19 ABORT\n':e('b0%02xe6e9'%b)
 c.label('exceptions19_abort_halt');e('faf4');j('e9','exceptions19_abort_halt')
