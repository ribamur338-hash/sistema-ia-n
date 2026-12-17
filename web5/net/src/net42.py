# Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
# Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
# Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
# Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE.
"""Small supervisor adapters for the independent freestanding network module."""
from pathlib import Path
import os,json,hashlib

def net42(c):
 def j(op,l):c.ref(op,l,4,op+' '+l,True)
 def entry(name,mode,output=False):
  c.label(name);c.emit('9cfa554889e54883e4f0','save flags/frame; align C ABI')
  if output:c.ref('488d3d','xecp_out',4,'console callback, optional caller dependency',True)
  else:c.emit('31ff','no presentation callback')
  c.emit('be'+int(mode).to_bytes(4,'little').hex(),'native mode')
  c.ref('ba','net42_refresh',4,'publish independent refresh API')
  c.ref('b9','net42_info',4,'publish independent query API')
  j('e8','net42_native');c.emit('4889ec5d9dc3','restore IF/frame and return pointer')
 entry('net42_refresh',0)
 c.label('net42_info');c.emit('b800f40800c3','return const network inventory, no rescan')
 entry('net42_show',1,True)
 if os.environ.get('NET42_TEST'):entry('net42_tests_entry',2)
 root=Path(__file__).resolve().parents[1];name='net42_test.bin' if os.environ.get('NET42_TEST') else 'net42_release.bin'
 hashes=json.loads((root/'native/net42-sha256.json').read_text());data=(root/'native'/name).read_bytes()
 if hashlib.sha256(data).hexdigest()!=hashes[name]:raise ValueError('NET42 binary hash mismatch')
 for source,digest in hashes['sources'].items():
  if hashlib.sha256((root/'src'/source).read_bytes()).hexdigest()!=digest:raise ValueError('Run compile_net42.py after C changes')
 c.label('net42_native');c.raw(data,'verified freestanding native PCI network observer')
