# Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
# Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
# Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
# Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE.
from pathlib import Path
import json,hashlib
from src.scheduler import PUSH,POP

def frame68(c):
 for name,op in [('frame68_init',0),('frame68_putc',1),('frame68_clear',2),('frame68_status',3),('frame68_test',4),('cursor69_service',5),('cursor69_status',6),('cursor69_off',7),('cursor69_on',8),('window70_open',9),('window70_close',10),('window70_status',11),('client75_service',13),('client75_status',15),('client75_start',16),('client75_stop',17),('client75_test1',18),('client75_test2',19),('client75_test3',20),('client75_test4',21),('client75_test5',22),('client75_test6',23),('client75_test7',24)]:
  c.label(name);c.emit(PUSH,'preserve console register contract')
  if op==1:c.emit('0fb6f0','character from AL')
  elif op>=3 and op not in (5,13):c.ref('488d35','xecp_out',4,'framebuffer console callback',True)
  else:c.emit('31f6','no argument')
  c.emit('bf'+op.to_bytes(4,'little').hex(),'framebuffer operation');c.ref('e8','frame68_native',4,'native VBE framebuffer',True)
  if op==0:c.ref('b8','app76_prepare',4,'publish demand loader after video init');c.emit('48890425f0950000','trusted application loader')
  c.emit(POP+'c3','restore and return')
 c.label('text73_key');c.emit(PUSH,'preserve keyboard registers');c.emit('89c6bf0c000000','decoded text key');c.ref('e8','frame68_native',4,'text focus routing',True);c.emit('85c0'+POP+'c3','return consumption in flags')
 for name,op in (('app76_open',25),('app76_close',26)):
  c.label(name);c.emit(PUSH+'4889fe','preserve registers, argument to RSI');c.emit('bf'+op.to_bytes(4,'little').hex(),'application operation');c.ref('e8','frame68_native',4,'application runtime',True);c.emit(POP+'c3','return')
 r=Path(__file__).resolve().parents[1]
 m=json.loads((r/'native/frame68_release-sha256.json').read_text());data=(r/'native/frame68_release.bin').read_bytes()
 assert hashlib.sha256(data).hexdigest()==m['binary']
 for name,h in m['sources'].items():assert hashlib.sha256((r/'src'/name).read_bytes()).hexdigest()==h
 c.label('frame68_native');c.raw(data,'native pixel writer and framebuffer console')
