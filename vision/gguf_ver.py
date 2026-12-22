# Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
# Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
# Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
# Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE.
# Lists a GGUF file: its keys (short values) and its tensors (name, type, shape), to see what the engine must read.
# gguf_ver.py FILE [filter]
import struct, sys
TYPES = {0: 'F32', 1: 'F16', 2: 'Q4_0', 3: 'Q4_1', 6: 'Q5_0', 7: 'Q5_1', 8: 'Q8_0', 10: 'Q2_K', 11: 'Q3_K', 12: 'Q4_K', 13: 'Q5_K', 14: 'Q6_K', 15: 'Q8_K', 30: 'BF16'}
f = open(sys.argv[1], 'rb'); flt = sys.argv[2] if len(sys.argv) > 2 else ''
def u(n): return int.from_bytes(f.read(n), 'little')
def s(): return f.read(u(8)).decode('utf-8', 'replace')
SZ = {0: 1, 1: 1, 2: 2, 3: 2, 4: 4, 5: 4, 6: 4, 7: 1, 10: 8, 11: 8, 12: 8}
FMT = {0: '<B', 1: '<b', 2: '<H', 3: '<h', 4: '<I', 5: '<i', 6: '<f', 7: '<?', 10: '<Q', 11: '<q', 12: '<d'}
def val(t):
    if t == 8: return s()
    if t == 9:
        e = u(4); n = u(8)
        if e == 8: v = [s() for _ in range(n)]
        else: v = [struct.unpack(FMT[e], f.read(SZ[e]))[0] for _ in range(n)]
        return v if n <= 8 else f'[{n} x tipo {e}] {v[:4]}...'
    return struct.unpack(FMT[t], f.read(SZ[t]))[0]
assert f.read(4) == b'GGUF'; ver = u(4); nt = u(8); nk = u(8)
for _ in range(nk):
    k = s(); t = u(4); v = val(t)
    if not flt or flt in k: print(k, '=', str(v)[:120])
types = {}
for _ in range(nt):
    n = s(); nd = u(4); dims = [u(8) for _ in range(nd)]; t = u(4); u(8)
    types[TYPES.get(t, t)] = types.get(TYPES.get(t, t), 0) + 1
    if not flt or flt in n: print(n, TYPES.get(t, t), dims)
print('tipos:', types)
