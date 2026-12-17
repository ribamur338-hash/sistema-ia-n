# Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
# Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
# Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
# Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE.
"""A send to the HP against what it has (modulos/instalado.bin): only the modules named, plus JS.BIN whole
if asked. SALIR.MOD is never sent from here. Writes modulos/envioN_NOMBRE.espera and envioN_paquete.bin.
  parche_envio.py N NOMBRE MODULO... [--js]"""
import sys
from pathlib import Path
R = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(R / 'servicio'))
import parche
M = R / 'modulos'
num, name, rest = sys.argv[1], sys.argv[2], sys.argv[3:]
js = '--js' in rest
mods = [m.encode() for m in rest if m != '--js']
assert b'SALIR.MOD' not in mods
key = (R / 'servicio/clave.bin').read_bytes()
base = (M / 'instalado.bin').read_bytes()
full = dict(parche.parse((M / 'paquete.bin').read_bytes()))
pack = parche.merge(base, [(n, full[n]) for n in mods])
extra = [(b'JS.BIN', (R / 'js/JS.BIN').read_bytes())] if js else []
p = parche.make_patch(base, pack, key, extra=extra)
assert p and len(p) <= 0x3F0000 + 32
changed = sorted(n.decode() for n, _ in parche.diff(base, pack))
assert changed == sorted(m.decode() for m in mods), changed
(M / f'envio{num}_{name}.espera').write_bytes(p)
(M / f'envio{num}_paquete.bin').write_bytes(pack)
print(f'envio {num}:', len(p), 'bytes:', ', '.join(changed), '+ JS.BIN' if js else '')
