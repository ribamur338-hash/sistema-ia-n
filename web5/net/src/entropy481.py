# Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
# Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
# Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
# Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE.
"""Thin adapters for an independent entropy provider; no crypto in kernel."""
from pathlib import Path
import json,hashlib
def entropy481(c):
 for label,mode,output in [('entropy481_prepare',0,False),('entropy481_service',1,False),('entropy481_command',2,True)]:
  c.label(label);c.emit('9cfa554889e54883e4f0','preserve IF, align SysV')
  if output:c.ref('488d3d','xecp_out',4,'console output callback',True)
  else:c.emit('31ff','no output')
  c.emit('be'+mode.to_bytes(4,'little').hex(),'entropy mode');c.ref('e8','entropy481_native',4,'independent provider',True);c.emit('4889ec5d9dc3','restore')
 root=Path(__file__).resolve().parents[1];meta=json.loads((root/'native/entropy481-sha256.json').read_text());data=(root/'native/entropy481.bin').read_bytes()
 assert hashlib.sha256(data).hexdigest()==meta['binary']
 for name,digest in meta['sources'].items():assert hashlib.sha256((root/'src'/name).read_bytes()).hexdigest()==digest
 c.label('entropy481_native');c.raw(data,'verified native virtio entropy provider')
