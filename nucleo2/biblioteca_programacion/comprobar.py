# Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
# Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
# Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
# Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE.
"""Checks every level-2 exercise: reference solution + test must print OK in Node (setTimeout removed, as in the
AI's engine), and the test alone must fail. Code goes by standard input (Windows Defender deletes such .js files).
Run: python comprobar.py"""
import subprocess
from ejercicios2 import EXERCISES2

PRE = 'delete globalThis.setTimeout;delete globalThis.setInterval;'


def run(src):
    p = subprocess.run(['node', '-'], input=PRE + src, capture_output=True, text=True, encoding='utf-8', timeout=20)
    return (p.stdout + p.stderr).strip()


bad = 0
for t, s, test, sol in EXERCISES2:
    good = run(sol + '\n' + test)
    alone = run(test)
    if good != 'OK' or alone == 'OK':
        bad += 1
        print('MAL', t, '|', good[:200], '|', alone[:80])
print(len(EXERCISES2), 'ejercicios,', bad, 'mal')
