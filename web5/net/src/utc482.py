# Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
# Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
# Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
# Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE.
"""Thin adapters for independent CMOS UTC service."""
from pathlib import Path
import json,hashlib,os
def utc482(c):
 entries=[('utc482_prepare',0,False),('utc482_command',1,True)]
 if os.environ.get('UTC482_TEST'):entries.append(('utc482_tests_command',2,True))
 for label,mode,output in entries:
  c.label(label);c.emit('9cfa554889e54883e4f0','preserve IF, align SysV')
  if output:c.ref('488d3d','xecp_out',4,'output callback',True)
  else:c.emit('31ff','no output')
  c.emit('be'+mode.to_bytes(4,'little').hex(),'UTC operation');c.ref('e8','utc482_native',4,'independent RTC service',True);c.emit('4889ec5d9dc3','restore IF')
 root=Path(__file__).resolve().parents[1];name='utc482_test' if os.environ.get('UTC482_TEST') else 'utc482_release';meta=json.loads((root/'native'/f'{name}-sha256.json').read_text());data=(root/'native'/f'{name}.bin').read_bytes()
 assert hashlib.sha256(data).hexdigest()==meta['binary']
 for name,digest in meta['sources'].items():assert hashlib.sha256((root/'src'/name).read_bytes()).hexdigest()==digest
 c.label('utc482_native');c.raw(data,'verified freestanding CMOS UTC provider')
