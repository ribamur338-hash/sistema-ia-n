# Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
# Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
# Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
# Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE.
"""espeak-ng 1.52 (text to phonemes) as an archive for VOZ.MOD: musl x86-64, no red zone, PIE, the same config.h as
hacer_espeak.py. Out: C:\\Users\\User\\herramientas_systemai\\voz\\out\\libespeak.a"""
import os, subprocess, sys
from pathlib import Path
from concurrent.futures import ThreadPoolExecutor
B = Path(r'C:\Users\User\herramientas_systemai\clang\llvm-mingw-20261006-ucrt-x86_64\bin')
SR = Path(r'C:\Users\User\herramientas_systemai\musl\sysroot')
E = Path(r'C:\Users\User\herramientas_systemai\voz\espeak-ng-1.52.0')
H = Path(__file__).resolve().parent
O = Path(r'C:\Users\User\herramientas_systemai\voz\out'); (O / 'obj').mkdir(parents=True, exist_ok=True)
skip = ('mbrowrap.c', 'sPlayer.c', 'event.c', 'fifo.c', 'espeak_command.c')
srcs = [p for p in sorted((E / 'src/libespeak-ng').glob('*.c')) if p.name not in skip] + sorted((E / 'src/ucd-tools/src').glob('*.c'))
CF = ['--target=x86_64-linux-musl', '-nostdinc', '-isystem', str(SR / 'include'), '-fPIE', '-mno-red-zone', '-fno-stack-protector', '-O2', '-w',
      '-ffunction-sections', '-fdata-sections', f'-I{H / "espeak"}', f'-I{E}/src/include', f'-I{E}/src/include/compat', f'-I{E}/src/ucd-tools/src/include',
      f'-I{E}/src/libespeak-ng', '-DHAVE_CONFIG_H', '-DLIBESPEAK_NG_EXPORT=', '-D_GNU_SOURCE']
def cc(s):
    o = O / 'obj' / (s.parent.name + '_' + s.stem + '.o')
    if o.exists() and o.stat().st_mtime > s.stat().st_mtime: return o, None
    r = subprocess.run([str(B / 'clang.exe'), *CF, '-c', str(s), '-o', str(o)], capture_output=True, text=True)
    return o, None if r.returncode == 0 else f'{s}:\n{r.stderr[:1000]}'
with ThreadPoolExecutor(os.cpu_count() or 4) as ex: res = list(ex.map(cc, srcs))
errs = [e for _, e in res if e]
for e in errs[:4]: print(e)
if errs: sys.exit(f'{len(errs)} errores')
a = O / 'libespeak.a'
if a.exists(): a.unlink()
subprocess.run([str(B / 'llvm-ar.exe'), 'rcs', str(a), *[str(o) for o, _ in res]], check=True)
print('libespeak.a', a.stat().st_size, 'bytes,', len(res), 'archivos')
