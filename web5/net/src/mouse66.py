# Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
# Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
# Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
# Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE.
from pathlib import Path
import json,hashlib

def mouse66(c):
 for name,op in [('mouse66_init',0),('mouse66_command',1),('mouse66_byte',2)]:
  c.label(name)
  if op==1:c.ref('488d35','xecp_out',4,'mouse output callback',True)
  c.emit('bf'+op.to_bytes(4,'little').hex(),'mouse operation');c.ref('e9','mouse66_native',4,'native PS/2 mouse',True)
 r=Path(__file__).resolve().parents[1];m=json.loads((r/'native/mouse66_release-sha256.json').read_text());data=(r/'native/mouse66_release.bin').read_bytes()
 assert hashlib.sha256(data).hexdigest()==m['binary']
 for name,h in m['sources'].items():assert hashlib.sha256((r/'src'/name).read_bytes()).hexdigest()==h
 c.label('mouse66_native');c.raw(data,'native PS/2 driver')
 assert c.base+len(c.data)<=0x300000,'mouse code exceeds kernel window'
