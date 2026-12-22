# Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
# Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
# Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
# Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE.
"""Llamadas de Linux sin atender en LINUX.MOD y qué programas las usan (funciones de musl que importan)."""
import re, subprocess, sys
from pathlib import Path
L = Path(__file__).resolve().parent.parent; H = Path(r'C:\Users\User\herramientas_systemai')
nums = {}
for x in (H / 'musl/sysroot/include/bits/syscall.h').read_text().split('\n'):
    m = re.match(r'#define\s+(?:__NR|SYS)_(\w+)\s+(\d+)', x)
    if m: nums[int(m[2])] = m[1]
f = (L.parent / 'nucleo2/modulos/linux/linux.c').read_text('latin-1')
f = f[f.index('static i64 lx_sys2(i64 nr, i64 a1, i64 a2, i64 a3, i64 a4, i64 a5, i64 a6) {'):]; f = f[:f.index('sin hacer')]
hechas = {int(n) for n in re.findall(r'case (\d+):', f)} | {int(n) for n in re.findall(r'nr == (\d+)', f)}
falta = {n: s for n, s in nums.items() if n not in hechas}
nm = str(H / 'clang/llvm-mingw-20261006-ucrt-x86_64/bin/llvm-nm.exe'); usa = {}
fs = {x.split('=')[0] for x in (L / 'webkit/lista.txt').read_text().split('\n') if '.so' in x or x.endswith('=wk3') or 'Process' in x}
fs |= {str(p) for a in sys.argv[1:] for p in Path(a).rglob('*') if p.is_file() and ('.so' in p.name or p.name in ('java', 'py', 'netsurf'))}
for a in fs:
    for s in subprocess.run([nm, '-D', '-u', a], capture_output=True, text=True).stdout.split(): usa.setdefault(s.split('@')[0], set()).add(Path(a).name)
alias = {'pselect6': 'pselect', 'prlimit64': 'prlimit', 'rt_sigtimedwait': 'sigtimedwait', 'getcwd': 'getcwd', 'timer_settime': 'timer_create', 'semctl': 'semget', 'setitimer': 'setitimer'}
for n, s in sorted(falta.items()):
    q = usa.get(alias.get(s, s), set())
    if q: print(n, s, ' '.join(sorted(q))[:150])
print('sin atender y sin uso visible:', ' '.join(s for n, s in sorted(falta.items()) if not usa.get(alias.get(s, s))))
