# Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
# Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
# Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
# Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE.
"""Compila pruebas/senales (2026-12-12, senales) con la libc.so de musl, como hacer_dinamico.py.
En el disco de datos: senales y lib/ld-musl-x86_64.so.1 (= libc.so)."""
import subprocess, sys
from pathlib import Path
H = Path(__file__).resolve().parent
B = Path(r'C:\Users\User\herramientas_systemai\clang\llvm-mingw-20261006-ucrt-x86_64\bin')
SR = Path(r'C:\Users\User\herramientas_systemai\musl\sysroot'); L = SR / 'lib'
CF = ['--target=x86_64-linux-musl', '-nostdinc', '-isystem', str(SR / 'include'), '-fPIC', '-mno-red-zone', '-O2', '-fno-stack-protector']
def run(*a):
    r = subprocess.run([str(x) for x in a], capture_output=True, text=True)
    if r.returncode: sys.exit(r.stderr[:3000])
run(B / 'clang.exe', *CF, '-c', H / 'senales.c', '-o', H / 'senales.o')
run(B / 'ld.lld.exe', '-m', 'elf_x86_64', '--hash-style=both', '-z', 'now', '-pie', '--dynamic-linker', '/lib/ld-musl-x86_64.so.1',
    '-o', H / 'senales', L / 'Scrt1.o', L / 'crti.o', H / 'senales.o', '-L', L, '-lc', L / 'crtn.o')
print('senales', (H / 'senales').stat().st_size, 'bytes')
