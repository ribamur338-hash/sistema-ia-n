# Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
# Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
# Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
# Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE.
"""Python 3.12 (Alpine v3.21, musl) for LINUX.MOD, packed in few files: the data disk of the HP admits 4096 files and
Alpine's package has 1332. The standard library goes compiled into lib/python312.zip, which Python looks in by itself.
  hacer_python.py   -> linux/python_disco/  (goes to python/ in the data disk)"""
import os, shutil, sys, zipfile
from pathlib import Path
HE = Path(r'C:\Users\User\herramientas_systemai')
R = HE / 'alpine_python/raiz/usr'; WK = HE / 'webkit/raiz/usr/lib'
O = Path(__file__).resolve().parent / 'python_disco'
LIB = R / 'lib/python3.12'
OUT = {'test', 'ensurepip', 'lib2to3', 'idlelib', 'tkinter', 'turtledemo', 'pydoc_data', 'lib-dynload', 'config-3.12-x86_64-linux-musl'}
# extension modules left out: no library for them here (readline, curses, gdbm) or only for Python's own tests
NO = ('_test', '_xxtest', 'xxlimited', '_ctypes_test', 'readline', '_curses', '_gdbm', '_dbm', '_tkinter', 'xxsubtype', '_xxsub')
if O.exists(): shutil.rmtree(O)
(O / 'bin').mkdir(parents=True); (O / 'lib/python3.12/lib-dynload').mkdir(parents=True)
shutil.copy(R / 'bin/python3.12', O / 'bin/python3')
shutil.copy(LIB / 'os.py', O / 'lib/python3.12/os.py')          # the landmark Python looks for
n = 0
with zipfile.ZipFile(O / 'lib/python312.zip', 'w', zipfile.ZIP_STORED) as z:
    for p in sorted(LIB.rglob('*.py')):
        rel = p.relative_to(LIB)
        if rel.parts[0] in OUT: continue
        c = p.parent / '__pycache__' / (p.stem + '.cpython-312.pyc')
        if c.exists(): z.write(c, rel.with_suffix('.pyc').as_posix())
        else: z.write(p, rel.as_posix())
        n += 1
for s in sorted((LIB / 'lib-dynload').glob('*.so')):
    if not s.name.startswith(NO): shutil.copy(s, O / 'lib/python3.12/lib-dynload' / s.name)
need = {'libpython3.12.so.1.0': R / 'lib/libpython3.12.so.1.0', 'libmpdec.so.4': R / 'lib/libmpdec.so.4.0.0'}
for l in ('libffi.so.8', 'libexpat.so.1', 'libbz2.so.1', 'liblzma.so.5', 'libz.so.1', 'libcrypto.so.3', 'libssl.so.3', 'libsqlite3.so.0'): need[l] = WK / l
for l, src in need.items(): shutil.copy(src, O / 'lib' / l)
fs = [p for p in O.rglob('*') if p.is_file()]
print(n, 'modulos en el ZIP;', len(fs), 'archivos,', sum(p.stat().st_size for p in fs), 'bytes')
