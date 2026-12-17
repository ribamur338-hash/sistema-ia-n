# Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
# Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
# Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
# Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE.
"""Independent TLS module at its fixed audited link address."""
from pathlib import Path
import json,hashlib
def tls49(c):
 r=Path(__file__).resolve().parents[1];m=json.loads((r/'native/tls/manifest.json').read_text())
 for name,mode,out in [('tls49_prepare',0,False),('tls49_command',1,True)]:
  c.label(name);c.emit('9cfa554889e54883e4f0','save IF/frame, align')
  if mode==0:
   c.ref('48b8','roots52_loadfile',8,'root import bridge')
   c.emit('48890425808c080048890425288f0800','publish supervisor FAT import and module callbacks')
   for pa in range(m['writable_start'],(m['end']+4095)&~4095,4096):
    c.emit('48b8'+(pa|0x8000000000000003).to_bytes(8,'little').hex()+'48890425'+(0xa000+((pa-0x200000)>>12)*8).to_bytes(4,'little').hex(),'TLS data RW/NX, text remains RX')
    c.emit('bf'+pa.to_bytes(4,'little').hex()+'0f013f','invalidate changed mapping')
  if out:c.ref('488d3d','xecp_out',4,'output callback',True)
  else:c.emit('31ff','no output')
  c.emit('be'+mode.to_bytes(4,'little').hex(),'TLS operation');c.ref('e8','tls49_native',4,'independent TLS client',True);c.emit('4889ec5d9dc3','restore')
 c.label('roots52_reserve');c.emit('534154','preserve registers');c.emit('48c70425f08c080000000000','clear root reservation marker');c.emit('41bc00001600','first root page')
 c.label('roots52_reserve_loop');c.emit('4c89e7','reserve root page');c.ref('e8','pmm_reserve',4,'reserve before other allocator clients',True);c.emit('85c0','check ownership');c.ref('0f84','roots52_reserve_rollback',4,'rollback on failure',True);c.emit('4c89e048c1e80cc6800000010008','pin root page state 8');c.emit('4981c4001000004981fc00b01600','next page');c.ref('0f82','roots52_reserve_loop',4,'reserve all eleven pages',True);c.emit('48b84d454d544f4f523248890425f08c0800','publish complete reservation');c.ref('e9','roots52_reserve_end',4,'finish reservation',True)
 c.label('roots52_reserve_rollback');c.emit('4981fc00001600','all previous pages released?');c.ref('0f84','roots52_reserve_end',4,'finish rollback',True);c.emit('4981ec001000004c89e048c1e80cc68000000100024c89e7','unpin current page');c.ref('e8','pmm_free',4,'release failed reservation',True);c.ref('e9','roots52_reserve_rollback',4,'rollback remaining pages',True)
 c.label('roots52_reserve_end');c.emit('415c5bc3','return')
 c.label('roots52_loadfile');c.emit('554889e54883e4f0','align import bridge');c.ref('e8','browser_file',4,'read-only embedded HTTP module or FAT import',True);c.emit('85c07408488b0425608006004889ec5dc3','return verified file length or zero')
 r=Path(__file__).resolve().parents[1];m=json.loads((r/'native/tls/manifest.json').read_text());data=(r/'native/tls/tls49.bin').read_bytes();assert hashlib.sha256(data).hexdigest()==m['sha256']
 for name,digest in m['sources'].items():assert hashlib.sha256((r/'src'/name).read_bytes()).hexdigest()==digest
 lock=json.loads((r/'third_party/wolfssl-5.9.4-lock.json').read_text());assert lock['commit']==m['wolfssl_commit']
 assert all(hashlib.sha256((r/'third_party/wolfssl-5.9.4'/name).read_bytes()).hexdigest()==digest for name,digest in lock['sha256'].items())
 c.label('resident_prefix_end')
 gap=m['base']-(c.base+len(c.data));assert gap>=0,('native prefix overlaps TLS module',gap)
 c.raw(bytes(gap),'fixed-address TLS alignment');c.label('tls49_native');c.raw(data,'wolfSSL native TLS module')
