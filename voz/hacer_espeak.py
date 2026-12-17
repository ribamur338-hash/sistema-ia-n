# Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
# Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
# Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
# Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE.
"""espeak-ng 1.52 for the Lenovo (Windows): the program, to compile its Spanish data (phonemes, intonations, es_dict)
and to check the phonemes; the same sources go into VOZ.MOD later. Without autotools: a config.h by hand.
  hacer_espeak.py   (out: voz/espeak/espeak-ng.exe and voz/espeak/espeak-ng-data/)"""
import os, shutil, subprocess, sys
from pathlib import Path
B = Path(r'C:\Users\User\herramientas_systemai\clang\llvm-mingw-20261006-ucrt-x86_64\bin')
E = Path(r'C:\Users\User\herramientas_systemai\voz\espeak-ng-1.52.0')
O = Path(__file__).resolve().parent / 'espeak'; O.mkdir(exist_ok=True)
(O / 'config.h').write_text('\n'.join([
    '#define PACKAGE "espeak-ng"', '#define PACKAGE_VERSION "1.52.0"', '#define VERSION "1.52.0"',
    '#define USE_ASYNC 0', '#define USE_MBROLA 0', '#define USE_LIBSONIC 0', '#define USE_LIBPCAUDIO 0',
    '#define USE_KLATT 1', '#define USE_SPEECHPLAYER 0', '#define HAVE_GETOPT_LONG 1', '#define HAVE_MKSTEMP 0',
    '#define PATH_ESPEAK_DATA "espeak-ng-data"', '']), newline='\n')
inc = E / 'src/include/espeak'
if not (inc / 'speak_lib.h').exists():
    inc.mkdir(parents=True, exist_ok=True); shutil.copy(E / 'src/include/espeak-ng/speak_lib.h', inc / 'speak_lib.h')
srcs = [p for p in sorted((E / 'src/libespeak-ng').glob('*.c')) if p.name not in ('mbrowrap.c', 'sPlayer.c', 'event.c', 'fifo.c', 'espeak_command.c')]
srcs += sorted((E / 'src/ucd-tools/src').glob('*.c')) + [E / 'src/espeak-ng.c']
CF = ['-O2', '-w', f'-I{O}', f'-I{E}/src/include', f'-I{E}/src/include/compat', f'-I{E}/src/ucd-tools/src/include', f'-I{E}/src/libespeak-ng', '-DHAVE_CONFIG_H', '-DLIBESPEAK_NG_EXPORT=']
r = subprocess.run([str(B / 'clang.exe'), *CF, '-o', str(O / 'espeak-ng.exe'), *map(str, srcs)], capture_output=True, text=True)
if r.returncode: sys.exit(r.stderr[-4000:])
print('espeak-ng.exe hecho')
# The data: phoneme tables, intonations and the Spanish dictionary, compiled by the program itself.
D = O / 'espeak-ng-data'
if D.exists(): shutil.rmtree(D)
D.mkdir()
shutil.copytree(E / 'espeak-ng-data/lang', D / 'lang') if (E / 'espeak-ng-data/lang').exists() else None
for sub in ('voices',):
    if (E / 'espeak-ng-data' / sub).exists(): shutil.copytree(E / 'espeak-ng-data' / sub, D / sub)
for sub in ('phsource', 'dictsource'):
    if (O / sub).exists(): shutil.rmtree(O / sub)
    shutil.copytree(E / sub, O / sub)
env = dict(os.environ, ESPEAK_DATA_PATH=str(O))
def ex(*a, cwd=None):
    r = subprocess.run([str(O / 'espeak-ng.exe'), *a], capture_output=True, text=True, env=env, cwd=cwd)
    print(' '.join(a), '->', r.returncode, (r.stdout + r.stderr)[-600:].strip())
ex('--compile-intonations', cwd=O / 'phsource')
ex('--compile-phonemes', cwd=O / 'phsource')
ex('--compile=es', cwd=O / 'dictsource')
ex('-q', '-v', 'es', '--ipa', 'Hola, soy la inteligencia artificial de System AI. Hoy es el 22 de noviembre.')
