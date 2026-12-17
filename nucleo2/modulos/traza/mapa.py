# Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
# Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
# Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
# Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE.
"""Makes mapa.h for TRAZA.MOD: the land of the world as bits, 720x360 (half a degree a cell), equirectangular,
row 0 = 90 N, column 0 = 180 W. Source: Natural Earth ne_110m_land.geojson (public domain), downloaded to the
Lenovo on 2026-11-28. Usage: python mapa.py ne_110m_land.geojson"""
import json, sys
from pathlib import Path

W, H = 720, 360
rings = []
for f in json.load(open(sys.argv[1], encoding='utf-8'))['features']:
    g = f['geometry']
    polys = g['coordinates'] if g['type'] == 'MultiPolygon' else [g['coordinates']]
    for poly in polys:
        rings += poly
bits = [[0] * W for _ in range(H)]
for y in range(H):
    lat = 90 - (y + 0.5) * 180 / H
    xs = []
    for r in rings:
        for (x0, y0), (x1, y1) in zip(r, r[1:] + r[:1]):
            if (y0 > lat) != (y1 > lat):
                xs.append(x0 + (lat - y0) * (x1 - x0) / (y1 - y0))
    xs.sort()
    for a, b in zip(xs[0::2], xs[1::2]):
        for x in range(W):
            lon = -180 + (x + 0.5) * 360 / W
            if a <= lon < b:
                bits[y][x] ^= 1
out = ['/* The land of the world, 720x360 bits (mapa.py, from Natural Earth ne_110m_land, public domain). */',
       'static const unsigned char MAPA[360][90] = {']
for row in bits:
    by = [sum(row[i * 8 + k] << (7 - k) for k in range(8)) for i in range(W // 8)]
    out.append('{' + ','.join(str(v) for v in by) + '},')
out.append('};')
Path(__file__).with_name('mapa.h').write_text('\n'.join(out) + '\n', encoding='ascii')
print('tierra:', sum(map(sum, bits)), 'de', W * H)
