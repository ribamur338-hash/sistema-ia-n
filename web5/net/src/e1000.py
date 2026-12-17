# Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
# Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
# Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
# Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE.
from pathlib import Path
import json,hashlib

def e1000(c):
 def j(op,l):c.ref(op,l,4,l,True)
 def entry(name,mode,output=True):
  c.label(name);c.emit('9cfa554889e54883e4f0','save IF and align');
  if output:c.ref('488d3d','xecp_out',4,'output',True)
  else:c.emit('31ff','no output')
  c.emit('be'+mode.to_bytes(4,'little').hex(),'mode');j('e8','e1000_native');c.emit('4889ec5d9dc3','restore')
 entry('e1000_show',0)
 entry('e1000_prepare',0,False)
 c.label('e1000_command')
 # exact eight-character subcommands including terminating NUL
 for word,mode in [('init',1),('stop',2),('poll',3),('tx',4)]:
  data=(word+'\0').encode()
  for i,v in enumerate(data):
   c.emit('803c25'+(0x61084+i).to_bytes(4,'little').hex()+bytes([v]).hex(),'exact command byte');j('0f85','e1000_next_'+word)
  j('e9','e1000_cmd_'+word);c.label('e1000_next_'+word)
 j('e9','e1000_show')
 for word,mode in [('init',1),('stop',2),('poll',3),('tx',4)]:entry('e1000_cmd_'+word,mode)
 root=Path(__file__).resolve().parents[1];h=json.loads((root/'native/e1000-sha256.json').read_text());data=(root/'native/e1000_release.bin').read_bytes()
 assert hashlib.sha256(data).hexdigest()==h['e1000_release.bin']
 for n,d in h['sources'].items():assert hashlib.sha256((root/'src'/n).read_bytes()).hexdigest()==d
 c.label('e1000_native');c.raw(data,'independent e1000 driver')
