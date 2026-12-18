# Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
# Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
# Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
# Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE.
"""Worked solutions with explanations for level 9 (2026-12-18, user: "preparale una tanda grande de ejercicios con sus explicaciones"). For each
exercise of ejercicios9.py, its idea in one or two sentences and its reference solution laid out one statement a line (readable, not the compressed
reference: coder copies what it is given, see the 2-dic note), run again with Node.js against the exercise's own test
before it is written. Usage: python apuntes_ejercicios9.py -> salida/apuntes_ejercicios9.txt"""
import subprocess, sys
from pathlib import Path
sys.path.insert(0, str(Path(__file__).parent))
import ejercicios9 as E9
O = Path(__file__).resolve().parent / 'salida'
WHY = ('Ejemplo resuelto, comprobado con su prueba. Usa el nombre exacto que pide el enunciado, no uses '
       'module.exports, export, require ni import, y mira los casos de la prueba antes de escribir.')

def layout(src):
    out, ind, stack, i, n = [], 0, [], 0, len(src)
    line = ''
    def nl():
        nonlocal line
        if line.strip(): out.append('  ' * ind + line.strip())
        line = ''
    while i < n:
        c = src[i]
        if c in '"\'':
            j = i + 1
            while src[j] != c: j += 2 if src[j] == '\\' else 1
            line += src[i:j + 1]; i = j + 1; continue
        if c == '{':
            if src[i + 1] == '}': line += '{}'; i += 2; continue
            stack.append('{'); line += ' {' if line and line[-1] not in ' (' else '{'; nl(); ind += 1; i += 1; continue
        if c == '}':
            stack.pop(); nl(); ind -= 1; line = '}'; i += 1
            rest = src[i:]
            if rest[:4] == 'else' or rest[:5] == 'while': line += ' '
            elif rest[:1] in (')', ';', ',', '.', '') or rest[:1] == ']': pass
            else: nl()
            continue
        if c in '([': stack.append(c)
        if c in ')]': stack.pop()
        line += c; i += 1
        if c == ';' and (not stack or stack[-1] == '{'): nl()
    nl()
    return '\n'.join(out) + '\n'

out, bad = '', 0
for title, task, test, sol in E9.E:
    code = layout(sol)
    r = subprocess.run(['node', '-e', code + '\n;' + test], capture_output=True, text=True)
    if (r.stdout + r.stderr).strip() != 'OK':
        bad += 1; print('MAL:', title, (r.stdout + r.stderr)[:200]); continue
    e = f'\x01Apunte: {title} (en JavaScript)\tprofesor\n{WHY}\nIdea: {E9.IDEA[title]}\n```javascript\n{code}```\n'
    if len(e.encode()) >= 2200: bad += 1; print('LARGO:', title, len(e.encode())); continue
    out += e
if bad: sys.exit(f'{bad} mal')
(O / 'apuntes_ejercicios9.txt').write_text(out, encoding='utf-8', newline='\n')
print(len(E9.E), 'apuntes comprobados ->', len(out.encode()), 'bytes')
