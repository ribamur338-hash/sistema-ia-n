# Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
# Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
# Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
# Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE.
"""Compila la prueba de carga dinamica (2026-12-04): pruebas/dinamico, libsaludo.so y libextra.so, con la libc.so de
musl (herramientas_systemai/musl/hacer_musl_so.py). En el disco de datos: dinamico, lib/ld-musl-x86_64.so.1 (= libc.so),
lib/libsaludo.so y lib/libextra.so."""
import subprocess, sys
from pathlib import Path
H = Path(__file__).resolve().parent
B = Path(r'C:\Users\User\herramientas_systemai\clang\llvm-mingw-20261006-ucrt-x86_64\bin')
SR = Path(r'C:\Users\User\herramientas_systemai\musl\sysroot'); L = SR / 'lib'
CF = ['--target=x86_64-linux-musl', '-nostdinc', '-isystem', str(SR / 'include'), '-fPIC', '-mno-red-zone', '-O2', '-fno-stack-protector']
def run(*a):
    r = subprocess.run([str(x) for x in a], capture_output=True, text=True)
    if r.returncode: sys.exit(r.stderr[:3000])
def cc(name): o = H / (name + '.o'); run(B / 'clang.exe', *CF, '-c', H / (name + '.c'), '-o', o); return o
ld = [B / 'ld.lld.exe', '-m', 'elf_x86_64', '--hash-style=both', '-z', 'now']
run(*ld, '-shared', '-soname', 'libsaludo.so', '-o', H / 'libsaludo.so', cc('saludo'), '-L', L, '-lc')
run(*ld, '-shared', '-soname', 'libextra.so', '-o', H / 'libextra.so', cc('extra'), '-L', H, '-lsaludo', '-L', L, '-lc')
run(*ld, '-pie', '--dynamic-linker', '/lib/ld-musl-x86_64.so.1', '-o', H / 'dinamico', L / 'Scrt1.o', L / 'crti.o', cc('dinamico'),
    '-L', H, '-lsaludo', '-L', L, '-lc', L / 'crtn.o')
for f in ('dinamico', 'libsaludo.so', 'libextra.so'): print(f, (H / f).stat().st_size, 'bytes')
