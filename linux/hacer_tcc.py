# Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
# Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
# Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
# Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE.
"""TinyCC (tcc 0.9.28rc, mob 04a3576) for LINUX.MOD (2026-12-13, user: "hay que pensar en ponerle un laboratorio de c en
el hp" -> "empieza"). A C compiler on the HP for coder: `linux tcc/tcc -run prog.c` compiles in memory and runs, or
`linux tcc/tcc prog.c -o prog` makes a pie program that `linux prog` runs.
  - tcc itself: dynamic pie linked to musl's libc.so (herramientas_systemai/musl/hacer_musl_so.py), so -run can find
    libc's functions through dlsym (a static tcc has no working dlopen). Loader: /lib/ld-musl-x86_64.so.1 (on the HP).
  - libtcc1.a and runmain.o: built with clang, as lib/Makefile does with "usegcc=yes".
  - Disk layout (CONFIG_TCCDIR /tcc): tcc/tcc, tcc/libtcc1.a, tcc/runmain.o, tcc/include/* (tcc's own headers),
    tcc/musl/include/** (musl's), tcc/musl/lib/{crt1.o = Scrt1.o (pie), crti.o, crtn.o, libc.so}.
Out: linux/tcc_disco/ with the files under the names they get on the disk, and linux/tcc_disco.txt (the list)."""
import shutil, subprocess, sys
from pathlib import Path
H = Path(__file__).resolve().parent
B = Path(r'C:\Users\User\herramientas_systemai\clang\llvm-mingw-20261006-ucrt-x86_64\bin')
SR = Path(r'C:\Users\User\herramientas_systemai\musl\sysroot'); L = SR / 'lib'
T = Path(r'C:\Users\User\herramientas_systemai\tinycc\fuente\tinycc-mob-04a3576')
O = H / 'tcc_obj'; D = H / 'tcc_disco'
O.mkdir(exist_ok=True)
if D.exists(): shutil.rmtree(D)
CONFIG = '''#define TCC_VERSION "0.9.28rc"
#define TCC_TARGET_X86_64 1
#define CONFIG_TCC_MUSL 1
#define CONFIG_TCC_PREDEFS 0
#define CONFIG_TCC_BCHECK 0
#define CONFIG_TCC_BACKTRACE 0
#define CONFIG_TCC_PIE 1
#define CONFIG_TCCDIR "/tcc"
#define CONFIG_TCC_ELFINTERP "/lib/ld-musl-x86_64.so.1"
#define CONFIG_TCC_SYSINCLUDEPATHS "{B}/include:/tcc/musl/include"
#define CONFIG_TCC_LIBPATHS "{B}:/tcc/musl/lib"
#define CONFIG_TCC_CRTPREFIX "/tcc/musl/lib"
#define GCC_MAJOR 0
#define GCC_MINOR 0
'''
(O / 'config.h').write_text(CONFIG, newline='\n')
CF = ['--target=x86_64-linux-musl', '-nostdinc', '-isystem', str(SR / 'include'), '-mno-red-zone', '-O2', '-fno-stack-protector',
      '-fno-strict-aliasing', '-w', '-fno-asynchronous-unwind-tables', '-fno-unwind-tables']
def run(*a):
    r = subprocess.run([str(x) for x in a], capture_output=True, text=True)
    if r.returncode: sys.exit(' '.join(map(str, a))[:300] + '\n' + r.stderr[:3000])
# tcc: one source (tcc.c includes libtcc.c and the rest)
run(B / 'clang.exe', *CF, '-fPIE', f'-I{O}', f'-I{T}', '-DONE_SOURCE=1', '-c', T / 'tcc.c', '-o', O / 'tcc.o')
rt = O / 'rt.o'; run(B / 'clang.exe', *CF, '-fPIE', '-c', H / 'rt.c', '-o', rt)
D.mkdir(); (D / 'tcc').mkdir()
run(B / 'ld.lld.exe', '-m', 'elf_x86_64', '--hash-style=both', '-z', 'now', '-pie', '--dynamic-linker', '/lib/ld-musl-x86_64.so.1',
    '-o', D / 'tcc' / 'tcc', L / 'Scrt1.o', L / 'crti.o', O / 'tcc.o', rt, '-L', L, '-lc', L / 'crtn.o')
# libtcc1.a (x86_64: libtcc1 va_list stdatomic atomic builtin alloca alloca-bt dsohandle) and runmain.o, -fPIC
lib = []
for s in ('libtcc1.c', 'va_list.c', 'stdatomic.c', 'atomic.S', 'builtin.c', 'alloca.S', 'alloca-bt.S', 'dsohandle.c'):
    o = O / ('lib_' + Path(s).stem + '.o'); lib.append(o)
    run(B / 'clang.exe', *CF, '-fPIC', f'-I{O}', f'-I{T}', f'-I{T / "include"}', '-c', T / 'lib' / s, '-o', o)
run(B / 'llvm-ar.exe', 'rcs', D / 'tcc' / 'libtcc1.a', *lib)
run(B / 'clang.exe', *CF, '-fPIC', f'-I{O}', f'-I{T}', '-c', T / 'lib' / 'runmain.c', '-o', D / 'tcc' / 'runmain.o')
shutil.copytree(T / 'include', D / 'tcc' / 'include')
shutil.copytree(SR / 'include', D / 'tcc' / 'musl' / 'include')
ml = D / 'tcc' / 'musl' / 'lib'; ml.mkdir()
shutil.copy(L / 'Scrt1.o', ml / 'crt1.o')
for f in ('crti.o', 'crtn.o', 'libc.so'): shutil.copy(L / f, ml / f)
files = sorted(p.relative_to(D).as_posix() for p in D.rglob('*') if p.is_file())
# The service refuses empty files (9 of musl's bits/*.h): a comment, the same to the compiler (as sent 2026-12-13).
for f in files:
    if not (D / f).stat().st_size: (D / f).write_bytes(b'/* vacio */\n')
(H / 'tcc_disco.txt').write_text('\n'.join(files) + '\n', newline='\n')
print(len(files), 'archivos,', sum((D / f).stat().st_size for f in files), 'bytes; tcc', (D / 'tcc' / 'tcc').stat().st_size, 'bytes')
