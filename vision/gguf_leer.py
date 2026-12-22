# Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
# Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
# Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
# Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE.
# Reads GGUF tensors into numpy (F32, F16, BF16, Q8_0, Q4_K, Q5_K, Q6_K), to check the engine against.
import struct, numpy as np
TYPES = {0: 'F32', 1: 'F16', 8: 'Q8_0', 12: 'Q4_K', 13: 'Q5_K', 14: 'Q6_K', 30: 'BF16'}
BLK = {8: (32, 34), 12: (256, 144), 13: (256, 176), 14: (256, 210)}
class Gguf:
    def __init__(self, path):
        self.f = open(path, 'rb'); f = self.f
        u = lambda n: int.from_bytes(f.read(n), 'little'); s = lambda: f.read(u(8)).decode('utf-8', 'replace')
        SZ = {0: 1, 1: 1, 2: 2, 3: 2, 4: 4, 5: 4, 6: 4, 7: 1, 10: 8, 11: 8, 12: 8}; FMT = {0: '<B', 1: '<b', 2: '<H', 3: '<h', 4: '<I', 5: '<i', 6: '<f', 7: '<?', 10: '<Q', 11: '<q', 12: '<d'}
        def val(t):
            if t == 8: return s()
            if t == 9:
                e = u(4); n = u(8)
                return [s() for _ in range(n)] if e == 8 else [struct.unpack(FMT[e], f.read(SZ[e]))[0] for _ in range(n)]
            return struct.unpack(FMT[t], f.read(SZ[t]))[0]
        assert f.read(4) == b'GGUF'; u(4); nt = u(8); nk = u(8); self.kv = {}
        for _ in range(nk): k = s(); self.kv[k] = val(u(4))
        self.t = {}
        for _ in range(nt):
            n = s(); nd = u(4); dims = [u(8) for _ in range(nd)]; ty = u(4); off = u(8); self.t[n] = (dims, ty, off)
        al = self.kv.get('general.alignment', 32); p = f.tell(); self.base = (p + al - 1) // al * al
    def get(self, name):
        dims, ty, off = self.t[name]; n = int(np.prod(dims)); self.f.seek(self.base + off)
        if ty == 0: a = np.frombuffer(self.f.read(n * 4), np.float32)
        elif ty == 1: a = np.frombuffer(self.f.read(n * 2), np.float16).astype(np.float32)
        elif ty == 30: a = (np.frombuffer(self.f.read(n * 2), np.uint16).astype(np.uint32) << 16).view(np.float32)
        else:
            q, b = BLK[ty]; raw = np.frombuffer(self.f.read(n // q * b), np.uint8).reshape(-1, b); a = DEQ[ty](raw).reshape(-1)
        return a.reshape(list(reversed(dims))).astype(np.float32)
def f16(x): return x.view(np.float16).astype(np.float32)
def q8_0(r): return f16(r[:, :2].copy()) * r[:, 2:].view(np.int8).astype(np.float32)
def scales(sc):  # 12 bytes -> 8 (scale, min) pairs of 6 bits
    d = np.zeros((sc.shape[0], 8), np.float32); m = np.zeros_like(d)
    for j in range(8):
        if j < 4: d[:, j] = sc[:, j] & 63; m[:, j] = sc[:, j + 4] & 63
        else: d[:, j] = (sc[:, j + 4] & 15) | ((sc[:, j - 4] >> 6) << 4); m[:, j] = (sc[:, j + 4] >> 4) | ((sc[:, j] >> 6) << 4)
    return d, m
def q4_k(r):
    d = f16(r[:, 0:2].copy()); mn = f16(r[:, 2:4].copy()); sc, m = scales(r[:, 4:16].astype(np.int32)); q = r[:, 16:144]; y = np.zeros((r.shape[0], 256), np.float32)
    for g in range(4):
        qs = q[:, g * 32:(g + 1) * 32]
        y[:, g * 64:g * 64 + 32] = d * sc[:, 2 * g:2 * g + 1] * (qs & 15) - mn * m[:, 2 * g:2 * g + 1]
        y[:, g * 64 + 32:g * 64 + 64] = d * sc[:, 2 * g + 1:2 * g + 2] * (qs >> 4) - mn * m[:, 2 * g + 1:2 * g + 2]
    return y
def q5_k(r):
    d = f16(r[:, 0:2].copy()); mn = f16(r[:, 2:4].copy()); sc, m = scales(r[:, 4:16].astype(np.int32)); qh = r[:, 16:48]; q = r[:, 48:176]; y = np.zeros((r.shape[0], 256), np.float32)
    for g in range(4):
        qs = q[:, g * 32:(g + 1) * 32]
        lo = (qs & 15) + (((qh >> (2 * g)) & 1) << 4); hi = (qs >> 4) + (((qh >> (2 * g + 1)) & 1) << 4)
        y[:, g * 64:g * 64 + 32] = d * sc[:, 2 * g:2 * g + 1] * lo - mn * m[:, 2 * g:2 * g + 1]
        y[:, g * 64 + 32:g * 64 + 64] = d * sc[:, 2 * g + 1:2 * g + 2] * hi - mn * m[:, 2 * g + 1:2 * g + 2]
    return y
def q6_k(r):
    ql = r[:, 0:128].astype(np.int32); qh = r[:, 128:192].astype(np.int32); sc = r[:, 192:208].view(np.int8).astype(np.float32); d = f16(r[:, 208:210].copy()); y = np.zeros((r.shape[0], 256), np.float32)
    for h in range(2):
        L = ql[:, h * 64:(h + 1) * 64]; H = qh[:, h * 32:(h + 1) * 32]; s = sc[:, h * 8:(h + 1) * 8]
        for l in range(32):
            i = l // 16
            q1 = ((L[:, l] & 15) | ((H[:, l] & 3) << 4)) - 32; q2 = ((L[:, l + 32] & 15) | (((H[:, l] >> 2) & 3) << 4)) - 32
            q3 = ((L[:, l] >> 4) | (((H[:, l] >> 4) & 3) << 4)) - 32; q4 = ((L[:, l + 32] >> 4) | (((H[:, l] >> 6) & 3) << 4)) - 32
            y[:, h * 128 + l] = d[:, 0] * s[:, i] * q1; y[:, h * 128 + l + 32] = d[:, 0] * s[:, i + 2] * q2
            y[:, h * 128 + l + 64] = d[:, 0] * s[:, i + 4] * q3; y[:, h * 128 + l + 96] = d[:, 0] * s[:, i + 6] * q4
    return y
DEQ = {8: q8_0, 12: q4_k, 13: q5_k, 14: q6_k}
