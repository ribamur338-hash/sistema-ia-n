# Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
# Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
# Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
# Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE.
"""The browser's layout on the Lenovo: fetches a page and its style sheets (curl), runs the same layout
engine as JS.BIN (js/host/mq_host.exe) and draws its boxes into a PNG, text as bars of its colour.
  maqueta_host.py URL SALIDA_DIR [ANCHO]"""
import sys, subprocess, zlib, struct, hashlib
from pathlib import Path
R = Path(__file__).resolve().parents[1]
EXE = R / 'js/host/mq_host.exe'
UA = 'Mozilla/5.0 (compatible; SYSTEMAI/0.6)'
url, out = sys.argv[1], Path(sys.argv[2]); W = int(sys.argv[3]) if len(sys.argv) > 3 else 1268
out.mkdir(parents=True, exist_ok=True)
def fetch(u, dest):
    r = subprocess.run(['curl', '-sL', '--compressed', '-A', UA, '-o', str(dest), '-w', '%{url_effective}', '--max-time', '30', u], capture_output=True, text=True)
    return r.stdout.strip()
final = fetch(url, out / 'page.html')
def run(css):
    r = subprocess.run([str(EXE), str(out / 'page.html'), css, final, str(W)], capture_output=True)
    return r.stdout.decode('latin-1').splitlines()
lines = run('-')
sheets = [l[2:] for l in lines if l.startswith('S ')]
css = b''
for i, s in enumerate(sheets):
    d = out / f'hoja{i}.css'; fetch(s, d)
    if d.exists(): css += d.read_bytes() + b'\n'
(out / 'estilos.css').write_bytes(css)
lines = run(str(out / 'estilos.css'))
(out / 'items.txt').write_text('\n'.join(lines), encoding='latin-1')
doc = [l for l in lines if l.startswith('D ')]
H = min(int(doc[0].split()[1]) + 20 if doc else 2000, int(sys.argv[4]) if len(sys.argv) > 4 else 1400)
img = bytearray(b'\xff' * (W * H * 3))
def rect(x, y, w, h, c):
    r, g, b = (c >> 16) & 255, (c >> 8) & 255, c & 255
    x0, y0, x1, y1 = max(0, x), max(0, y), min(W, x + w), min(H, y + h)
    for yy in range(y0, y1):
        o = (yy * W + x0) * 3
        img[o:o + (x1 - x0) * 3] = bytes((r, g, b)) * (x1 - x0)
F_RULE, F_IMAGE, F_MONO, F_INPUT, F_LINK = 16, 32, 64, 128, 4
for l in lines:
    if not l.startswith('I '): continue
    p = l.split(' ', 8); fl, x, y, w, h = map(int, p[1:6])
    if fl & (F_RULE | F_MONO) == (F_RULE | F_MONO):
        bg, bc, bw = int(p[6]), int(p[7]), int(p[8].split()[0])
        if bg >= 0: rect(x, y, w, h, bg)
        if bc >= 0 and bw:
            rect(x, y, w, bw, bc); rect(x, y + h - bw, w, bw, bc); rect(x, y, bw, h, bc); rect(x + w - bw, y, bw, h, bc)
    elif fl & F_IMAGE:
        rect(x, y, w, h, 0xC8D0D8); rect(x, y, w, 1, 0x8090A0); rect(x, y + h - 1, w, 1, 0x8090A0)
    elif fl & F_INPUT:
        rect(x, y, w, h, 0xFFFFFF); rect(x, y, w, 1, 0x808080); rect(x, y + h - 1, w, 1, 0x808080); rect(x, y, 1, h, 0x808080); rect(x + w - 1, y, 1, h, 0x808080)
    elif fl & F_RULE:
        rect(x, y, w, max(1, h), 0xB0B8C0)
    else:
        col = int(p[6]); t = p[8] if len(p) > 8 else ''
        if fl & F_LINK: col = 0x1A0DAB if col == 0x1A1A1A else col
        n = max(1, len(t)); cw = w / n
        for i, ch in enumerate(t):
            if ch != ' ': rect(int(x + i * cw), y + h // 5, max(1, int(cw) - 1), max(1, h * 3 // 5), col)
raw = b''.join(b'\0' + bytes(img[y * W * 3:(y + 1) * W * 3]) for y in range(H))
def chunk(t, d): return struct.pack('>I', len(d)) + t + d + struct.pack('>I', zlib.crc32(t + d) & 0xffffffff)
png = b'\x89PNG\r\n\x1a\n' + chunk(b'IHDR', struct.pack('>IIBBBBB', W, H, 8, 2, 0, 0, 0)) + chunk(b'IDAT', zlib.compress(raw, 6)) + chunk(b'IEND', b'')
(out / 'maqueta.png').write_bytes(png)
print('final', final, 'hojas', len(sheets), 'css', len(css), doc, 'png', out / 'maqueta.png', H)
