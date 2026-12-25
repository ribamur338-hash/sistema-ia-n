# Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
# Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
# Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
# Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE.
"""enviar_nuevos.py LISTA_ANTES LISTA_NUEVA: con la escucha ya abierta, pone los archivos que la lista nueva añade y los compara leyéndolos."""
import subprocess, sys, time, hashlib, os, tempfile
from pathlib import Path
W = Path(__file__).resolve().parents[2] / 'web5'; C = [sys.executable, '-B', 'servicio/lenovo.py']; V = Path(tempfile.gettempdir()) / f'vuelta_{os.getpid()}.bin'
r = lambda *a: subprocess.run([*C, *a], cwd=W, capture_output=True, text=True, encoding='utf-8', errors='replace', timeout=500)
sha = lambda p: hashlib.sha256(Path(p).read_bytes()).digest()
rd = lambda f: [l.split('=', 1) for l in Path(f).read_text(encoding='utf-8').splitlines() if '=' in l]
old = {b for _, b in rd(sys.argv[1])}; todo = [x for x in rd(sys.argv[2]) if x[1] not in old]; ok = 0; t = time.time()
def igual(a, b):
    V.unlink(missing_ok=True); r('leer', b, str(V)); return V.exists() and sha(V) == sha(a)
for a, b in todo:
    x = ''
    for _ in range(3):
        if igual(a, b): ok += 1; break
        x = r('poner', a, b); x = (x.stdout + x.stderr).strip()[-120:]
        if igual(a, b): ok += 1; break
    else: print('MAL', b, x, flush=True)
V.unlink(missing_ok=True); print('iguales', ok, 'de', len(todo), 'en', round(time.time() - t), 's')
