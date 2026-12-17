# Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
# Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
# Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
# Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE.
"""Prueba los ejemplos de una guía de QBASIC: cada bloque tras «Ejemplo:» (sangrado 4) se ejecuta con correr.exe.
Uso: probar_guia.py GUIA CARPETA_TEMPORAL"""
import sys, subprocess, pathlib
guia, tmp = pathlib.Path(sys.argv[1]), pathlib.Path(sys.argv[2])
corr = pathlib.Path(__file__).resolve().parent.parent / 'modulos/qbasic/prueba/correr.exe'
lines = guia.read_text(encoding='utf-8').split('\n')
blocks, i = [], 0
while i < len(lines):
    if lines[i].strip() == 'Ejemplo:':
        b, i = [], i + 1
        while i < len(lines) and (lines[i].startswith('    ') or lines[i] == ''):
            if lines[i] == '' and (i + 1 >= len(lines) or not lines[i + 1].startswith('    ')): break
            b.append(lines[i][4:]); i += 1
        blocks.append(b)
    else: i += 1
(tmp / 'in.txt').write_bytes(b'5\r\n0\r\n5\r\n5\r\n5\r\n5\r\n5\r\n5\r\n5\r\n')
mal = 0
for n, b in enumerate(blocks, 1):
    p = tmp / f'e{n}.bas'
    p.write_bytes('\r\n'.join(b).encode('cp437', 'replace') + b'\r\n')
    try: r = subprocess.run([str(corr), p.name, 'in.txt'], cwd=tmp, capture_output=True, timeout=10)
    except subprocess.TimeoutExpired: print(f'{n}: SE PASA DE TIEMPO'); mal += 1; continue
    out = r.stdout.decode('cp437', 'replace')
    bad = r.returncode != 0 or 'Error' in out or 'error' in out.lower() and 'error número' not in out.lower()
    if bad: mal += 1
    print(f'{n}: {"MAL" if bad else "bien"} {out.strip()[:150]!r}')
print(len(blocks), 'ejemplos,', mal, 'mal')
