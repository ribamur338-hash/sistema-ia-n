# Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
# Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
# Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
# Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE.
"""Solo lectura: cuenta que ejercicios ha resuelto coder en el HP (con 'lenovo.py escuchar' en marcha).
  sondea.py LISTA...    (listas de nucleo2/biblioteca_programacion/salida)"""
import subprocess, sys, tempfile, re
from pathlib import Path
R = Path(__file__).resolve().parent
B = R.parents[1] / 'nucleo2/biblioteca_programacion/salida'
OUT = Path(tempfile.mkdtemp())
def leer(name, out):
    out = OUT / out
    p = subprocess.run([sys.executable, str(R / 'lenovo.py'), 'leer', name, str(out)], capture_output=True, text=True, errors='replace')
    t = p.stdout + p.stderr
    return (True, out) if out.exists() else (False, t.strip()[-150:])
for lista in sys.argv[1:]:
    tit = [l.split('\t')[0] for l in (B / lista).read_text('utf-8').splitlines() if '\t' in l]
    mal, raro = [], []
    for t in tit:
        n = re.sub('[^a-z0-9]', '_', t.lower())
        ok, d = leer(f'IA/Programacion/Ejemplos/{n}.txt', n)
        if not ok:
            (mal if 'no existe' in d else raro).append(t if 'no existe' in d else f'{t}: {d}')
    print(f'{lista}: {len(tit)-len(mal)-len(raro)}/{len(tit)}; faltan: {mal}; sin respuesta: {raro}', flush=True)
ok, d = leer('IA/Registro/practica.txt', 'practica.txt')
print(Path(d).read_bytes()[-7000:].decode('utf-8', 'replace') if ok else d)
