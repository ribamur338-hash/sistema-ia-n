# Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
# Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
# Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
# Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE.
from pathlib import Path
import json,hashlib

def storage65(c):
 c.raw(bytes((-(c.base+len(c.data))) & 4095),'separate executable inventory from TLS writable NX pages')
 c.label('storage65_command');c.ref('488d3d','xecp_out',4,'console output callback',True);c.ref('e8','storage65_native',4,'read-only storage inventory',True);c.emit('c3','return')
 r=Path(__file__).resolve().parents[1];m=json.loads((r/'native/storage65_release-sha256.json').read_text());data=(r/'native/storage65_release.bin').read_bytes();assert hashlib.sha256(data).hexdigest()==m['binary']
 for name,h in m['sources'].items():assert hashlib.sha256((r/'src'/name).read_bytes()).hexdigest()==h
 c.label('storage65_native');c.raw(data,'freestanding read-only ATA/PCI inventory')
