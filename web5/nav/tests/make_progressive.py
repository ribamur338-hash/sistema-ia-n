# Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
# Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
# Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
# Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE.
"""Rewrites a baseline JPEG as a progressive one (lossless, same coefficients) to test the decoder.
Usage: make_progressive.py in.jpg out.jpg"""
import struct, sys
ZZ = [0,1,8,16,9,2,3,10,17,24,32,25,18,11,4,5,12,19,26,33,40,48,41,34,27,20,13,6,7,14,21,28,35,42,49,56,57,50,43,36,29,22,15,23,30,37,44,51,58,59,52,45,38,31,39,46,53,60,61,54,47,55,62,63]
d = open(sys.argv[1], 'rb').read()
p = 2; dqt = []; dht = {}; comps = []; w = h = 0; ri = 0
while True:
    assert d[p] == 0xFF; m = d[p + 1]; l = struct.unpack('>H', d[p + 2:p + 4])[0]; seg = d[p + 4:p + 2 + l]
    if m == 0xDB: dqt.append(d[p:p + 2 + l])
    elif m == 0xC0:
        h, w, n = struct.unpack('>HHB', seg[1:6])
        comps = [dict(id=seg[6 + i * 3], hs=seg[7 + i * 3] >> 4, vs=seg[7 + i * 3] & 15, tq=seg[8 + i * 3]) for i in range(n)]
    elif m == 0xC4:
        q = 0
        while q < len(seg):
            tc = seg[q]; counts = seg[q + 1:q + 17]; total = sum(counts); dht[tc] = (counts, seg[q + 17:q + 17 + total]); q += 17 + total
    elif m == 0xDD: ri = struct.unpack('>H', seg[:2])[0]
    elif m == 0xDA:
        for i in range(seg[0]):
            cid = seg[1 + i * 2]
            for c in comps:
                if c['id'] == cid: c['td'] = seg[2 + i * 2] >> 4; c['ta'] = seg[2 + i * 2] & 15
        p += 2 + l; break
    p += 2 + l
assert not ri
def table(counts, vals):
    t = {}; code = 0; k = 0
    for L in range(1, 17):
        for _ in range(counts[L - 1]): t[(L, code)] = vals[k]; code += 1; k += 1
        code <<= 1
    return t
tabs = {k: table(*v) for k, v in dht.items()}
bits = 0; nb = 0; pos = p
def getbit():
    global bits, nb, pos
    if not nb:
        b = d[pos]; pos += 1
        if b == 0xFF: assert d[pos] == 0; pos += 1
        bits = b; nb = 8
    nb -= 1
    return (bits >> nb) & 1
def recv(s):
    v = 0
    for _ in range(s): v = v * 2 + getbit()
    return v
def sym(t):
    c = 0
    for L in range(1, 17):
        c = c * 2 + getbit()
        if (L, c) in t: return t[(L, c)]
    raise SystemExit('huffman')
def ext(v, s): return v if not s or v >= 1 << (s - 1) else v - (1 << s) + 1
hm = max(c['hs'] for c in comps); vm = max(c['vs'] for c in comps)
mx = (w + hm * 8 - 1) // (hm * 8); my = (h + vm * 8 - 1) // (vm * 8)
for c in comps:
    c['bw'] = mx * c['hs']; c['bh'] = my * c['vs']; c['b'] = [[0] * 64 for _ in range(c['bw'] * c['bh'])]; c['pred'] = 0
for y in range(my):
    for x in range(mx):
        for c in comps:
            for v in range(c['vs']):
                for u in range(c['hs']):
                    b = c['b'][(y * c['vs'] + v) * c['bw'] + x * c['hs'] + u]
                    s = sym(tabs[c['td']]); c['pred'] += ext(recv(s), s); b[0] = c['pred']
                    k = 1
                    while k < 64:
                        rs = sym(tabs[0x10 + c['ta']]); r = rs >> 4; s = rs & 15
                        if not s:
                            if r < 15: break
                            k += 16; continue
                        k += r; b[k] = ext(recv(s), s); k += 1  # zigzag order
# Fixed Huffman table: every symbol with an 8-bit code, 255 symbols at most in the 8-bit level.
SYMS = list(range(255))
TABLE_COUNTS = bytes([0] * 7 + [255] + [0] * 8)
CODE = {s: i for i, s in enumerate(SYMS)}
out = bytearray(b'\xff\xd8')
for q in dqt: out += q
sof = bytes([8]) + struct.pack('>HHB', h, w, len(comps))
for c in comps: sof += bytes([c['id'], c['hs'] * 16 + c['vs'], c['tq']])
out += b'\xff\xc2' + struct.pack('>H', len(sof) + 2) + sof
for tc in (0x00, 0x10):
    syms = SYMS[:16] if tc == 0 else SYMS  # DC tables may only hold sizes up to 15
    seg = bytes([tc]) + bytes([0] * 7 + [len(syms)] + [0] * 8) + bytes(syms)
    out += b'\xff\xc4' + struct.pack('>H', len(seg) + 2) + seg
class W:
    def __init__(s): s.a = 0; s.n = 0; s.o = bytearray()
    def put(s, v, k):
        for i in range(k - 1, -1, -1):
            s.a = s.a * 2 + ((v >> i) & 1); s.n += 1
            if s.n == 8:
                s.o.append(s.a)
                if s.a == 0xFF: s.o.append(0)
                s.a = 0; s.n = 0
    def sym(s, v): s.put(CODE[v], 8)
    def end(s):
        while s.n: s.put(1, 1)
        return bytes(s.o)
def size(v):
    v = abs(v); k = 0
    while v: k += 1; v >>= 1
    return k
def magn(v, s): return v if v >= 0 else v + (1 << s) - 1
def sh(v, al): return v >> al if v >= 0 else -((-v) >> al)
def scan(cs, ss, se, ah, al, body):
    global out
    hdr = bytes([len(cs)])
    for c in cs: hdr += bytes([c['id'], 0])
    hdr += bytes([ss, se, ah * 16 + al])
    out += b'\xff\xda' + struct.pack('>H', len(hdr) + 2) + hdr + body
def dc_first(al):
    w_ = W()
    for c in comps: c['pred'] = 0
    for y in range(my):
        for x in range(mx):
            for c in comps:
                for v in range(c['vs']):
                    for u in range(c['hs']):
                        b = c['b'][(y * c['vs'] + v) * c['bw'] + x * c['hs'] + u]; val = b[0] >> al; dv = val - c['pred']; c['pred'] = val
                        s = size(dv); w_.sym(s); w_.put(magn(dv, s), s)
    scan(comps, 0, 0, 0, al, w_.end())
def dc_refine(al):
    w_ = W()
    for y in range(my):
        for x in range(mx):
            for c in comps:
                for v in range(c['vs']):
                    for u in range(c['hs']): w_.put((c['b'][(y * c['vs'] + v) * c['bw'] + x * c['hs'] + u][0] >> al) & 1, 1)
    scan(comps, 0, 0, 1 if al == 0 else al + 1, al, w_.end())
def blocks(c):
    cw = ((w * c['hs'] + hm - 1) // hm + 7) // 8; ch = ((h * c['vs'] + vm - 1) // vm + 7) // 8
    for y in range(ch):
        for x in range(cw): yield c['b'][y * c['bw'] + x]
def ac_first(c, ss, se, al):
    w_ = W()
    for b in blocks(c):
        r = 0; k = ss
        while k <= se:
            v = sh(b[k], al)
            if not v: r += 1; k += 1; continue
            while r > 15: w_.sym(0xF0); r -= 16
            s = size(v); w_.sym(r * 16 + s); w_.put(magn(v, s), s); r = 0; k += 1
        if r: w_.sym(0)
    scan([c], ss, se, 0, al, w_.end())
def ac_refine(c, ss, se, ah, al):
    w_ = W()
    for b in blocks(c):
        last = 0
        for k in range(ss, se + 1):
            if abs(b[k]) >> al == 1: last = k
        r = 0; pend = []
        for k in range(ss, se + 1):
            t = abs(b[k]) >> al
            if not t: r += 1; continue
            while r > 15 and k <= last:
                w_.sym(0xF0)
                for x in pend: w_.put(x, 1)
                pend = []; r -= 16
            if t > 1: pend.append(t & 1); continue
            w_.sym(r * 16 + 1); w_.put(1 if b[k] >= 0 else 0, 1)
            for x in pend: w_.put(x, 1)
            pend = []; r = 0
        if r or pend:
            w_.sym(0)
            for x in pend: w_.put(x, 1)
    scan([c], ss, se, ah, al, w_.end())
dc_first(1)
for c in comps:
    ac_first(c, 1, 5, 2); ac_first(c, 6, 63, 2)
for c in comps: ac_refine(c, 1, 63, 2, 1)
dc_refine(0)
for c in comps: ac_refine(c, 1, 63, 1, 0)
out += b'\xff\xd9'
open(sys.argv[2], 'wb').write(out)
print('progresivo', len(out), 'bytes', w, 'x', h)
