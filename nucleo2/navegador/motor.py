# Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
# Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
# Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
# Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE.
"""Builds the browser's engine for nucleo2 (modulos/nav/motor.dat, pack entry MOTOR) from the same sources as
web5/js/build_js.sh, with -DNUCLEO2_MOTOR: its region's address is only known at run time (web5/ext/n2base.h),
its connections are the "red" service's (js/red/red.c), and it is linked position independent with the same
offsets inside the region as before (code at 0x7600000, variables at 0x7400000).
motor.dat: 64-byte header ("JSN2MOT1", code bytes, data bytes, bss bytes, relocation count, FNV of code+data),
then the code, the starting variables and the relocations (u32 region offsets of 64-bit words that get the
region's address added). NAV.MOD loads it at every opening, as JSCARGA.BIN did."""
import re, struct, subprocess, sys
from pathlib import Path
N2 = Path(__file__).resolve().parent.parent
JS = N2.parent / 'web5' / 'js'
B = Path(r'C:\Users\User\herramientas_systemai\clang\llvm-mingw-20261006-ucrt-x86_64\bin')
O = N2 / 'out' / 'motor'
O.mkdir(parents=True, exist_ok=True)
Q = JS / 'descargas/quickjs/quickjs-2026-06-04'
V = (Q / 'VERSION').read_text().strip()


def run(*a, cwd=JS):
    r = subprocess.run([str(x) for x in a], capture_output=True, text=True, cwd=cwd)
    if r.returncode:
        sys.exit(f'FALLO: {" ".join(map(str, a))}\n{r.stdout}{r.stderr}')
    return r.stdout


F = ['--target=x86_64-none-elf', '-ffreestanding', '-nostdlibinc', '-isystem', 'libc/include', '-I', str(Q), '-DNDEBUG',
     '-DNUCLEO2_MOTOR', '-Os', '-fpie', '-msse4.1', '-mstackrealign', '-fno-stack-protector', '-ffunction-sections', '-fdata-sections',
     '-fno-asynchronous-unwind-tables', '-fno-unwind-tables']
cc = lambda *a: run(B / 'clang.exe', *F, *a)
cc('-w', '-D__EMSCRIPTEN__', f'-DCONFIG_VERSION="{V}"', '-c', Q / 'quickjs.c', '-o', O / 'quickjs.o')
for f in ('libregexp', 'libunicode', 'dtoa', 'cutils'):
    cc('-w', '-c', Q / f'{f}.c', '-o', O / f'{f}.o')
cc('-w', '-c', 'libc/libc.c', '-o', O / 'libc.o')
cc('-w', '-c', 'pagina.c', '-o', O / 'pagina.o')
cc('-w', '-c', 'maqueta.c', '-o', O / 'maqueta.o')
cc('-w', '-O2', '-c', 'imagen.c', '-o', O / 'imagen.o')
cc('-w', '-O2', '-c', 'fuente.c', '-o', O / 'fuente.o')
run(B / 'clang.exe', '--target=x86_64-none-elf', '-c', 'fuentes/fuentes.S', '-o', O / 'fuentes.o')
for f in ('red', 'url', 'cookies'):
    cc('-w', '-c', f'red/{f}.c', '-o', O / f'red_{f}.o')
assert (JS / 'red/tls_wolf.a').exists(), 'falta red/tls_wolf.a (web5/js/red/build_tls.sh)'
cc('-w', '-I', 'red/tls_port', '-I', 'red/wolfssl', '-DWOLFSSL_USER_SETTINGS', '-c', 'red/tls.c', '-o', O / 'red_tls.o')
cc('-w', '-c', 'sistema/entrada.c', '-o', O / 'entrada.o')
ld = O / 'motor.ld'
ld.write_text('''ENTRY(js_entries)
SECTIONS {
 . = 0x7600000;
 .text : { KEEP(*(.text.entry)) *(.text*) }
 .rodata : ALIGN(64) { *(.rodata*) }
 _code_end = .;
 . = 0x7400000;
 .data : ALIGN(64) { *(.data*) *(.got*) }
 _data_end = .;
 .bss : ALIGN(64) { *(.bss*) *(COMMON) }
 _bss_end = .;
 . = 0x7800000;
 .dynamic : { *(.dynamic) }
 .rela.dyn : { *(.rela.dyn) }
 /DISCARD/ : { *(.comment*) *(.eh_frame*) *(.note*) *(.dynsym) *(.dynstr) *(.hash) *(.gnu.hash) *(.interp) }
}
''')
objs = sorted(O.glob('*.o'))
elf = O / 'motor.elf'
run(B / 'ld.lld.exe', '-pie', '--no-dynamic-linker', '--apply-dynamic-relocs', '-z', 'norelro', '--hash-style=sysv',
    '--gc-sections', '-T', ld, *objs, JS / 'red/tls_wolf.a', '-o', elf)
syms = {p[2]: int(p[0], 16) for p in (l.split() for l in run(B / 'llvm-nm.exe', elf).splitlines()) if len(p) == 3}
run(B / 'llvm-objcopy.exe', '-O', 'binary', '--only-section=.text', '--only-section=.rodata', elf, O / 'code.bin')
run(B / 'llvm-objcopy.exe', '-O', 'binary', '--only-section=.data', elf, O / 'data.bin')
code, data = (O / 'code.bin').read_bytes(), (O / 'data.bin').read_bytes()
code_bytes, data_bytes = syms['_code_end'] - 0x7600000, syms['_data_end'] - 0x7400000
bss_bytes = syms['_bss_end'] - syms['_data_end']
assert len(code) == code_bytes and len(data) <= data_bytes, (len(code), code_bytes, len(data), data_bytes)
data = data.ljust(data_bytes, b'\0')
assert syms['js_entries'] == 0x7600000
assert code_bytes <= 0x200000, 'el codigo no cabe en su pagina de 2 MiB'
assert data_bytes + bss_bytes <= 0x100000, 'variables demasiado grandes'
relocs = []
for line in run(B / 'llvm-readelf.exe', '-r', '--wide', elf).splitlines():
    f = line.split()
    if len(f) >= 3 and re.fullmatch(r'[0-9a-f]{16}', f[0]):
        assert f[2] == 'R_X86_64_RELATIVE', f'reubicacion no admitida {f[2]}'
        off = int(f[0], 16)
        assert 0x7400000 <= off < 0x7400000 + data_bytes - 7 or 0x7600000 <= off < 0x7600000 + code_bytes - 7, hex(off)
        relocs.append(off)
image = code + data
h = 2166136261
for b in image:
    h = ((h ^ b) * 16777619) & 0xffffffff
head = struct.pack('<QIIIII', 0x31544f4d324e534a, code_bytes, data_bytes, bss_bytes, len(relocs), h).ljust(64, b'\0')
out = N2 / 'modulos' / 'nav' / 'motor.dat'
out.parent.mkdir(exist_ok=True)
out.write_bytes(head + image + b''.join(struct.pack('<I', r) for r in relocs))
print(f'motor.dat {out.stat().st_size} bytes: codigo {code_bytes}, variables {data_bytes}+{bss_bytes}, reubicaciones {len(relocs)}')
