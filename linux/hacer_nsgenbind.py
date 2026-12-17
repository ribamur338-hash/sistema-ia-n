# Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
# Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
# Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
# Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE.
"""Builds nsgenbind (NetSurf's WebIDL binding generator) for Windows, to give NetSurf its JavaScript (Duktape).
2026-12-11, user: JavaScript in NetSurf. Bison and flex: win_flex_bison 2.5.25 (GitHub lexxmark/winflexbison,
zip SHA-256 8d324b62...c135) in C:\\Users\\User\\herramientas_systemai\\winflexbison.
Out: trabajo_fuentes/linux/ns_host/nsgenbind.exe"""
import subprocess, sys
from pathlib import Path
H = Path(__file__).resolve().parent
B = Path(r'C:\Users\User\herramientas_systemai\clang\llvm-mingw-20261006-ucrt-x86_64\bin')
WFB = Path(r'C:\Users\User\herramientas_systemai\winflexbison')
SRC = Path(r'C:\Users\User\herramientas_systemai\netsurf\netsurf-all-3.11\nsgenbind\src')
O = H / 'ns_host' / 'nsgenbind_gen'; O.mkdir(parents=True, exist_ok=True)
def run(*a, **k):
    r = subprocess.run([str(x) for x in a], capture_output=True, text=True, **k)
    if r.returncode: sys.exit(f'FALLO {a[0]}\n{r.stdout[-2000:]}{r.stderr[-3000:]}')
    return r.stdout
for n in ('nsgenbind', 'webidl'):
    run(WFB / 'win_bison.exe', '-d', '-t', f'--define=api.prefix={{{n}_}}', f'--output={O / (n + "-parser.c")}', f'--defines={O / (n + "-parser.h")}', SRC / f'{n}-parser.y')
    run(WFB / 'win_flex.exe', '--wincompat', f'--outfile={O / (n + "-lexer.c")}', f'--header-file={O / (n + "-lexer.h")}', SRC / f'{n}-lexer.l')
# utils.c leaves room for one digit of the pid in "NAME.c.PID": on Windows "NAME.c." is "NAME.c", so the temporary file
# was the target, compared equal to itself and was removed. The copy leaves room for the whole pid.
u = (SRC / 'utils.c').read_text()
assert u.count('strlen(fname) + 3;') == 1
(O / 'utils.c').write_text(u.replace('strlen(fname) + 3;', 'strlen(fname) + 16;'), newline='\n')
srcs = [O / 'utils.c'] + [SRC / f for f in 'nsgenbind.c output.c webidl-ast.c nsgenbind-ast.c ir.c duk-libdom.c duk-libdom-interface.c duk-libdom-dictionary.c duk-libdom-common.c duk-libdom-generated.c'.split()]
srcs += [O / f'{n}-{k}.c' for n in ('nsgenbind', 'webidl') for k in ('parser', 'lexer')]
run(B / 'clang.exe', '-O1', '-w', '-DYYENABLE_NLS=0', f'-I{O}', f'-I{SRC}', f'-I{WFB}', '-o', H / 'ns_host' / 'nsgenbind.exe', *srcs)
print('nsgenbind.exe hecho')
