# Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
# Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
# Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
# Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE.
"""Compiles C for LINUX.MOD: a static-pie Linux x86-64 program with musl, no red zone.
  cc_linux.py SALIDA fuente.c [mas.c ...] [-Dx -Iy ...]"""
import subprocess, sys
from pathlib import Path
B = Path(r'C:\Users\User\herramientas_systemai\clang\llvm-mingw-20261006-ucrt-x86_64\bin')
SR = Path(r'C:\Users\User\herramientas_systemai\musl\sysroot')
out, rest = Path(sys.argv[1]), sys.argv[2:]
srcs = [a for a in rest if not a.startswith('-')]; flags = [a for a in rest if a.startswith('-')]
CF = ['--target=x86_64-linux-musl', '-nostdinc', '-isystem', str(SR / 'include'), '-fPIE', '-mno-red-zone', '-O2',
      '-fno-stack-protector', '-ffunction-sections', '-fdata-sections']
objs = []
for s in srcs:
    o = out.parent / (Path(s).stem + '.o'); objs.append(o)
    r = subprocess.run([str(B / 'clang.exe'), *CF, *flags, '-c', s, '-o', str(o)], capture_output=True, text=True)
    if r.returncode: sys.exit(r.stderr)
L = SR / 'lib'
r = subprocess.run([str(B / 'ld.lld.exe'), '-m', 'elf_x86_64', '-static', '-pie', '--no-dynamic-linker', '-z', 'text', '--gc-sections',
                    '-o', str(out), str(L / 'rcrt1.o'), str(L / 'crti.o'), *map(str, objs), str(L / 'libc.a'), str(L / 'crtn.o')],
                   capture_output=True, text=True)
if r.returncode: sys.exit(r.stderr)
print(out, out.stat().st_size, 'bytes')
