# Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
# Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
# Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
# Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE.
"""hp_montar.py SALIDA.img modulo...: a copy of what the HP has (out/instalado.img) with only these modules, compiled from the tree. Each stays
in its place; one that no longer fits there goes to a free hole or to the end of the pack. Nothing else of the image changes (2026-12-23)."""
import struct, sys, tempfile
from pathlib import Path
from concurrent.futures import ThreadPoolExecutor
N = Path(__file__).resolve().parent; P = 0x9000 * 512; TOPE = 28640 * 512; SEC = 512
src = (N / 'build.py').read_text(encoding='utf-8'); ns = {'__file__': str(N / 'build.py')}
exec(src[:src.index('\nmbr = flat')], ns); ns['OUT'] = Path(tempfile.mkdtemp())
exec(src[src.index('def module(folder)'):src.index('\nmods = []')], ns); parche = ns['parche']
L = sys.argv[2:]
with ThreadPoolExecutor(4) as ex: new = dict(zip([f.upper() + '.MOD' for f in L], ex.map(lambda f: ns['module']((N / 'guardado_hp_ojo' if f == 'ia' else N / 'modulos') / f), L)))
a = bytearray((N / 'out/instalado.img').read_bytes()); total = struct.unpack_from('<I', a, P + 8)[0]; cnt = struct.unpack_from('<I', a, P + 16)[0]
assert parche.fnv(bytes(a[P + 64:P + total])) == struct.unpack_from('<I', a, P + 12)[0], 'suma del paquete'
before = dict(parche.parse(bytes(a[P:P + total])))
row = {}
for i in range(cnt):
    nm, off, ln = struct.unpack_from('<12sII', a, P + 64 + 20 * i); row[nm.rstrip(b'\0').decode()] = [i, off, ln]
def after(off): return min([(o, k) for k, (_, o, _) in row.items() if o > off], default=(total, None))
def put(m, off, d, end):
    a[P + off:P + end] = d.ljust(end - off, b'\0'); row[m][1:] = [off, len(d)]; struct.pack_into('<II', a, P + 64 + 20 * row[m][0] + 12, off, len(d))
def to_end(m, d):
    global total
    # first a hole between two others
    r = sorted((o, n) for k, (_, o, n) in row.items() if k != m)
    holes = [(b - x, x, b) for (o, n), (b, _) in zip(r, r[1:]) for x in [(o + n + 4095) // 4096 * 4096] if b - x >= len(d)]
    if holes: _, x, b = min(holes); put(m, x, d, b); print(m, 'en otro hueco'); return
    off = (total + 4095) // 4096 * 4096; total = off + (len(d) + SEC - 1) // SEC * SEC; assert total <= TOPE, f'el paquete no cabe ({m}, {total} de {TOPE})'
    put(m, off, d, total); print(m, 'al final')
print('paquete', total, 'de', TOPE)
for m in [m for m in new if m not in row]:   # a module the HP does not have yet: one more line of the table (2026-12-24)
    first = min(o for _, o, _ in row.values()); at = 64 + 20 * cnt; assert at + 20 <= first and not any(a[P + at:P + at + 20]), 'sin sitio en la tabla'
    struct.pack_into('<12sII', a, P + at, m.encode(), 0, 0); row[m] = [cnt, 1 << 40, 0]; cnt += 1; struct.pack_into('<I', a, P + 16, cnt)
    d = new[m]; off = (total + 4095) // 4096 * 4096; total = off + (len(d) + SEC - 1) // SEC * SEC; assert total <= TOPE, f'el paquete no cabe ({m}, {total} de {TOPE})'
    put(m, off, d, total); print(m, 'nuevo, al final')
for m, d in new.items():
    if m.encode() not in before: continue
    off = row[m][1]; end, k = after(off)
    while off + len(d) > end and k and len(d) > 200000:   # a big one: the small ones behind it make room
        o, n = row[k][1:]; assert n < 200000, (m, k); b = new.get(k, before[k.encode()]); to_end(k, b); end, k = after(off)
    if off + len(d) > end: a[P + off:P + end] = bytes(end - off); to_end(m, d)
    else: put(m, off, d, end)
struct.pack_into('<I', a, P + 8, total); struct.pack_into('<I', a, P + 12, parche.fnv(bytes(a[P + 64:P + total])))
now = dict(parche.parse(bytes(a[P:P + total])))
assert set(now) == set(before) | {m.encode() for m in new} and all(now[k] == new.get(k.decode(), v) for k, v in before.items()) and all(now[m.encode()] == d for m, d in new.items())
Path(sys.argv[1]).write_bytes(a); print('hecha', sys.argv[1], 'paquete', total, 'de', TOPE)
