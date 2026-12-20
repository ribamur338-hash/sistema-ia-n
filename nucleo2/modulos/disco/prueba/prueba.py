# Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
# Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
# Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
# Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE.
"""Prueba de DISCO.MOD en el Lenovo, con un disco simulado en memoria: prueba.py  (compila disco.c con el acceso al
disco cambiado; operaciones al azar contra un modelo, cortes de luz al ampliar el indice, descargas a medias)."""
import re, subprocess, sys
from pathlib import Path
R = Path(__file__).resolve().parent; O = R.parents[2] / 'out'
s = (R.parent / 'disco.c').read_bytes().decode('latin-1').replace('\r\n', '\n')
s = s.replace('#include "../../', '#include "' + (R.parents[2]).as_posix() + '/')
def r(pat, rep):
    global s
    s, n = re.subn(pat, lambda m: rep, s, flags=re.S); assert n == 1, (pat, n)
r(r'static int xfer\(.*?\n', 'static int sim(void *d, u64 l, u32 c, u32 w);\nstatic int xfer(void *d, u64 l, u32 c, u32 w) { return sim(d, l, c, w); }\n')
r(r'static int flush\(void\).*?\n', 'static int flush(void) { return 1; }\n')
r(r'if \(\(\(u64\)data & .*?\n', 'if ((u64)data & 1) {\n')
r(r'static int disk_open\(void\) \{.*?\n\}\n', 'extern u64 NSEC; static int disk_open(void) { S.sectors = NSEC; return 1; }\n')
r(r'static void disk_close\(void\) \{.*?\n', 'static void disk_close(void) {}\n')
r(r' \|\| \(u64\)CMD >= .*?\) \{', ') {')
s = re.sub(r'void \*mem(set|cpy)\(.*?\n', '', s)
(O / 'disco_sim.c').write_text('#include <string.h>\n' + s + (R / 'sim.c').read_text(), encoding='latin-1')
cc = r'C:\Users\User\herramientas_systemai\clang\llvm-mingw-20261006-ucrt-x86_64\bin\clang.exe'
subprocess.run([cc, '-O2', '-w', '-o', O / 'disco_sim.exe', O / 'disco_sim.c'], check=True)
sys.exit(subprocess.run([O / 'disco_sim.exe']).returncode)
