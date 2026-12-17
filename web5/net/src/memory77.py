# Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
# Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
# Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
# Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE.
from pathlib import Path
import json,hashlib
def memory77(c):
 r=Path(__file__).resolve().parents[1];m=json.loads((r/'native/memory77-sha256.json').read_text())
 for n,h in m['sources'].items():assert hashlib.sha256((r/n).read_bytes()).hexdigest()==h
 data=(r/'native/memory77_release.bin').read_bytes();assert hashlib.sha256(data).hexdigest()==m['binary']
 c.label('memory77_native');c.emit('554889e54883e4f0','align native C call without changing caller stack');c.ref('e8','memory77_c',4,'private memory implementation',True);c.emit('4889ec5dc3','restore caller stack')
 c.label('memory77_c');c.raw(data,'bounded multipage private memory, native supervisor-only')
