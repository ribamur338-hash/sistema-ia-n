# Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
# Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
# Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
# Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE.
"""Los codigos QR de las ventanas de Claude y de Codex (pagos y claves) -> qr.h. QR version 3-L (29 modulos) o 4-L (33), modo byte, mascara 0..7 la mejor.
Uso: python hacer_qr.py"""
from pathlib import Path
EXP, LOG = [0] * 512, [0] * 256
x = 1
for i in range(255):
    EXP[i] = x; LOG[x] = i; x <<= 1
    if x & 256: x ^= 0x11d
for i in range(255, 512): EXP[i] = EXP[i - 255]
mul = lambda a, b: 0 if not a or not b else EXP[LOG[a] + LOG[b]]
def ecc(data, n):
    g = [1]
    for i in range(n):
        h = [0] * (len(g) + 1)
        for j, c in enumerate(g): h[j] ^= c; h[j + 1] ^= mul(c, EXP[i])
        g = h
    r = list(data) + [0] * n
    for i in range(len(data)):
        c = r[i]
        if c:
            for j in range(1, len(g)): r[i + j] ^= mul(g[j], c)
    return r[len(data):]
def qr(text):
    d = text.encode(); assert len(d) <= 78
    N, DAT, ECC = (29, 55, 15) if len(d) <= 53 else (33, 80, 20)
    bits = '0100' + f'{len(d):08b}' + ''.join(f'{b:08b}' for b in d) + '0000'
    bits = bits[:DAT * 8]; bits += '0' * (-len(bits) % 8)
    cw = [int(bits[i:i + 8], 2) for i in range(0, len(bits), 8)]
    k = 0
    while len(cw) < DAT: cw.append((0xec, 0x11)[k & 1]); k += 1
    cw += ecc(cw, ECC)
    stream = ''.join(f'{b:08b}' for b in cw) + '0' * 7
    M = [[None] * N for _ in range(N)]
    def finder(r, c):
        for i in range(-1, 8):
            for j in range(-1, 8):
                if 0 <= r + i < N and 0 <= c + j < N:
                    M[r + i][c + j] = int(0 <= i <= 6 and 0 <= j <= 6 and (i in (0, 6) or j in (0, 6) or (2 <= i <= 4 and 2 <= j <= 4)))
    finder(0, 0); finder(0, N - 7); finder(N - 7, 0)
    for i in range(-2, 3):
        for j in range(-2, 3): M[N - 7 + i][N - 7 + j] = int(max(abs(i), abs(j)) != 1)
    for i in range(8, N - 8): M[6][i] = M[i][6] = int(i % 2 == 0)
    M[N - 8][8] = 1
    fa = [(8, 0), (8, 1), (8, 2), (8, 3), (8, 4), (8, 5), (8, 7), (8, 8), (7, 8), (5, 8), (4, 8), (3, 8), (2, 8), (1, 8), (0, 8)]
    fb = [(N - 1 - i, 8) for i in range(7)] + [(8, N - 8 + i) for i in range(8)]
    for r, c in fa + fb: M[r][c] = 0
    free = [(r, c) for r in range(N) for c in range(N) if M[r][c] is None]; fs = set(free)
    order, up, c = [], True, N - 1
    while c > 0:
        if c == 6: c -= 1
        for r in (range(N - 1, -1, -1) if up else range(N)):
            for cc in (c, c - 1):
                if (r, cc) in fs: order.append((r, cc))
        up = not up; c -= 2
    assert len(order) == len(stream), (len(order), len(stream))
    F = [lambda r, c: (r + c) % 2, lambda r, c: r % 2, lambda r, c: c % 3, lambda r, c: (r + c) % 3, lambda r, c: (r // 2 + c // 3) % 2,
         lambda r, c: r * c % 2 + r * c % 3, lambda r, c: (r * c % 2 + r * c % 3) % 2, lambda r, c: ((r + c) % 2 + r * c % 3) % 2]
    best = None
    for m, f in enumerate(F):
        Q = [row[:] for row in M]
        for (r, c), b in zip(order, stream): Q[r][c] = int(b) ^ (f(r, c) == 0)
        v = (1 << 3) | m; rem = v << 10
        for i in range(14, 9, -1):
            if rem >> i & 1: rem ^= 0x537 << (i - 10)
        fmt = f'{(v << 10 | rem) ^ 0x5412:015b}'
        for pos in (fa, fb):
            for (r, c), b in zip(pos, fmt): Q[r][c] = int(b)
        p = 0
        for L in Q + [list(t) for t in zip(*Q)]:
            s = ''.join(map(str, L)); run = 1
            for i in range(1, N + 1):
                if i < N and s[i] == s[i - 1]: run += 1
                else: p += run - 2 if run >= 5 else 0; run = 1
            p += 40 * sum(s[i:i + 11] in ('10111010000', '00001011101') for i in range(N - 10))
        p += 3 * sum(Q[r][c] == Q[r][c + 1] == Q[r + 1][c] == Q[r + 1][c + 1] for r in range(N - 1) for c in range(N - 1))
        p += int(abs(sum(map(sum, Q)) * 100 / N / N - 50) // 5) * 10
        if best is None or p < best[0]: best = (p, Q)
    return best[1]
if __name__ == '__main__':
    out = '/* Hecho por hacer_qr.py: no editar. El primer numero, los modulos por lado; luego una fila por numero. */\n'
    for lado, par in (('#ifdef CODEX\n', (('QR_PAGOS', 'https://platform.openai.com/settings/organization/billing'), ('QR_CLAVES', 'https://platform.openai.com/api-keys'))),
                      ('#else\n', (('QR_PAGOS', 'https://platform.claude.com/spending/billing'), ('QR_CLAVES', 'https://platform.claude.com/settings/keys')))):
        out += lado
        for name, url in par:
            q = qr(url)
            out += f'/* {url} */\nstatic const u64 {name}[] = {{{len(q)}, ' + ', '.join(hex(int(''.join(map(str, r)), 2)) for r in q) + '};\n'
    (Path(__file__).parent / 'qr.h').write_text(out + '#endif\n', encoding='utf-8', newline='\n')
