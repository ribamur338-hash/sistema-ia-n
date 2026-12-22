# Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
# Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
# Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
# Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE.
"""hp_solo.py MODULO.MOD...: SystemAI_NUCLEO2.img = what the HP has (out/instalado.img) with only these modules new, for a
part that carries nothing else (parte.py after it; build.py makes the whole image again)."""
import struct, sys
from pathlib import Path
R = Path(__file__).resolve().parent; sys.path.insert(0, str(R.parent / 'web5' / 'servicio')); import parche
N = R.parents[1] / 'SystemAI_NUCLEO2.img'; L = 0x9000 * 512
a, n = bytearray((R / 'out' / 'instalado.img').read_bytes()), N.read_bytes()
def rows(d):
    return {struct.unpack_from('<12sII', d, L + 64 + 20 * i)[0].rstrip(b'\0').decode(): (i,) + struct.unpack_from('<II', d, L + 76 + 20 * i) for i in range(struct.unpack_from('<I', d, L + 16)[0])}
ra, rn = rows(a), rows(n)
for m in sys.argv[1:]:
    i, off, old = ra[m]; _, o2, size = rn[m]
    nxt = min([o for _, o, _ in ra.values() if o > off])
    assert off + size <= nxt, f'{m}: no cabe en su hueco'
    a[L + off:L + nxt] = n[L + o2:L + o2 + size] + bytes(nxt - off - size); struct.pack_into('<I', a, L + 80 + 20 * i, size)
total = struct.unpack_from('<I', a, L + 8)[0]
old = (R / 'out' / 'instalado.img').read_bytes()[L:]
assert parche.fnv(old[64:struct.unpack_from('<I', old, 8)[0]]) == struct.unpack_from('<I', old, 12)[0], 'suma del paquete'
struct.pack_into('<I', a, L + 12, parche.fnv(bytes(a[L + 64:L + total]))); N.write_bytes(a); print('listo:', *sys.argv[1:])
