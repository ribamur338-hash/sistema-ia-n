# Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
# Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
# Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
# Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE.
"""Thin console/service adapters; all protocols stay in independent native units."""
from pathlib import Path
import json,hashlib

def net44(c):
 def entry(label,mode,output=False):
  c.label(label);c.emit('9cfa554889e54883e4f0','preserve IF and align SysV stack')
  if output:c.ref('488d3d','xecp_out',4,'console callback',True)
  else:c.emit('31ff','no output')
  c.emit('be'+mode.to_bytes(4,'little').hex(),'protocol operation')
  c.ref('e8','net44_native',4,'independent protocol service',True);c.emit('4889ec5d9dc3','restore flags/frame')
 entry('net44_prepare',0);entry('net44_service',1);entry('net44_command',2,True);entry('net44_show',3,True);entry('dns45_command',4,True);entry('tcp46_command',5,True);entry('http47_command',6,True);entry('download63_boot',7,True)
 root=Path(__file__).resolve().parents[1];h=json.loads((root/'native/net44-sha256.json').read_text());data=(root/'native/net44_release.bin').read_bytes()
 assert hashlib.sha256(data).hexdigest()==h['net44_release.bin']
 for n,d in h['sources'].items():assert hashlib.sha256((root/'src'/n).read_bytes()).hexdigest()==d
 c.label('net44_native');c.raw(data,'verified ARP/IPv4/ICMP freestanding modules')
