# Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
# Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
# Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
# Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE.
"""Reads an ONNX file without the onnx package (a minimal protobuf reader) and lists what VOZ.MOD's engine must do:
the operators with their counts and attributes, the inputs and outputs, and the weights.
  onnx_ver.py MODELO.onnx [--nodos]"""
import struct, sys
from collections import Counter
def varint(b, i):
    v = s = 0
    while True:
        c = b[i]; i += 1; v |= (c & 0x7f) << s; s += 7
        if c < 0x80: return v, i
def fields(b):
    i, n = 0, len(b)
    while i < n:
        k, i = varint(b, i); f, t = k >> 3, k & 7
        if t == 0: v, i = varint(b, i)
        elif t == 1: v = b[i:i + 8]; i += 8
        elif t == 2: l, i = varint(b, i); v = b[i:i + l]; i += l
        elif t == 5: v = b[i:i + 4]; i += 4
        else: raise ValueError(t)
        yield f, t, v
def attr(b):
    a = {'name': '', 'v': None}
    for f, t, v in fields(b):
        if f == 1: a['name'] = v.decode()
        elif f == 2: a['v'] = struct.unpack('<f', v)[0]
        elif f == 3: a['v'] = v if v < 1 << 63 else v - (1 << 64)
        elif f == 4: a['v'] = v.decode(errors='replace')
        elif f == 5: a['v'] = 'tensor'
        elif f == 6: a['v'] = 'graph'
        elif f == 7: a.setdefault('fl', []).append(struct.unpack('<f', v)[0]) if t == 5 else a.setdefault('fl', []).extend(struct.unpack(f'<{len(v)//4}f', v))
        elif f == 8:
            if t == 0: a.setdefault('ints', []).append(v if v < 1 << 63 else v - (1 << 64))
            else:
                j = 0; L = a.setdefault('ints', [])
                while j < len(v): x, j = varint(v, j); L.append(x if x < 1 << 63 else x - (1 << 64))
    if 'ints' in a: a['v'] = a['ints']
    if 'fl' in a: a['v'] = a['fl']
    return a
def graph(b, depth=0):
    nodes, inits, ins, outs = [], [], [], []
    for f, t, v in fields(b):
        if f == 1:
            nd = {'in': [], 'out': [], 'op': '', 'name': '', 'at': {}}
            for g, u, w in fields(v):
                if g == 1: nd['in'].append(w.decode())
                elif g == 2: nd['out'].append(w.decode())
                elif g == 3: nd['name'] = w.decode()
                elif g == 4: nd['op'] = w.decode()
                elif g == 5: a = attr(w); nd['at'][a['name']] = a['v']
            nodes.append(nd)
        elif f == 5:
            tn = {'dims': [], 'name': '', 'type': 0, 'bytes': 0}
            for g, u, w in fields(v):
                if g == 1:
                    if u == 0: tn['dims'].append(w)
                    else:
                        j = 0
                        while j < len(w): x, j = varint(w, j); tn['dims'].append(x)
                elif g == 2: tn['type'] = w
                elif g == 8: tn['name'] = w.decode()
                elif g == 9: tn['bytes'] = len(w)
            inits.append(tn)
        elif f == 11: ins.append(next((w.decode() for g, u, w in fields(v) if g == 1), '?'))
        elif f == 12: outs.append(next((w.decode() for g, u, w in fields(v) if g == 1), '?'))
    return nodes, inits, ins, outs
m = open(sys.argv[1], 'rb').read()
g = next(v for f, t, v in fields(m) if f == 7)
opset = [w for f, t, v in fields(m) if f == 8 for g2, u, w in fields(v) if g2 == 2]
nodes, inits, ins, outs = graph(g)
print('opset', opset, '| nodos', len(nodes), '| pesos', len(inits), sum(t['bytes'] for t in inits), 'bytes')
print('entradas', ins, '| salidas', outs)
c = Counter(n['op'] for n in nodes)
for op, k in sorted(c.items(), key=lambda x: -x[1]):
    ats = Counter(tuple(sorted(n['at'].keys())) for n in nodes if n['op'] == op)
    print(f'  {op:22s} {k:5d}  {dict(ats)}')
if '--nodos' in sys.argv:
    for n in nodes: print(n['op'], n['in'], '->', n['out'], {k: v for k, v in n['at'].items() if v not in ('tensor', 'graph')})
