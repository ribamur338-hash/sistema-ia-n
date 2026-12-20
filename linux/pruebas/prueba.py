# Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
# Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
# Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
# Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE.
"""Python on SYSTEM AI: each piece by itself, so that one failure does not hide the rest."""
import sys, time
T0 = time.time(); mal = []
def prueba(nombre, f):
    t = time.time()
    try: r = f(); print('bien', nombre, r, round(time.time() - t, 2), 's', flush=True)
    except BaseException as e: mal.append(nombre); print('MAL', nombre, type(e).__name__, e, flush=True)
def cuentas():
    assert sum(range(101)) == 5050 and 2 ** 200 % 97 == pow(2, 200, 97); return 2 ** 70
def textos():
    import re, json
    assert re.sub('[aeiou]', '-', 'camion') == 'c-m--n' and json.loads('{"a":[1,2]}') == {'a': [1, 2]}
    return 'ñandú'.upper()
def clases():
    from dataclasses import dataclass
    @dataclass
    class P: x: int; y: int = 2
    return P(1)
def colecciones():
    import collections, itertools, functools
    assert functools.reduce(lambda a, b: a * b, range(1, 6)) == 120
    return collections.Counter('banana').most_common(1), len(list(itertools.permutations(range(5))))
def numeros():
    import math, decimal, fractions, random, statistics
    random.seed(1); return math.sqrt(2), decimal.Decimal(1) / 3, fractions.Fraction(6, 8), statistics.mean([1, 2, 6]), random.random()
def fechas():
    import datetime; return datetime.date(2026, 12, 19).weekday(), datetime.datetime.now().isoformat()
def archivos():
    with open('/py_prueba.txt', 'w') as f: f.write('hola\nmundo\n')
    with open('/py_prueba.txt') as f: r = f.read().split()
    assert r == ['hola', 'mundo']; return r
def hilos():
    import threading
    l, s = threading.Lock(), [0]
    def f():
        for _ in range(2000):
            with l: s[0] += 1
    h = [threading.Thread(target=f) for _ in range(4)]
    [x.start() for x in h]; [x.join() for x in h]; assert s[0] == 8000; return s[0]
def huellas():
    import hashlib, zlib, bz2, lzma
    d = b'abc' * 1000; assert zlib.decompress(zlib.compress(d)) == bz2.decompress(bz2.compress(d)) == lzma.decompress(lzma.compress(d)) == d
    return hashlib.sha256(b'abc').hexdigest()[:8]
def base_datos():
    import sqlite3
    c = sqlite3.connect(':memory:'); c.execute('create table t(a)'); c.executemany('insert into t values(?)', [(1,), (2,)])
    return c.execute('select sum(a) from t').fetchone()
def en_c():
    import ctypes; return ctypes.CDLL(None).abs(-5)
def asincrono():
    import asyncio
    async def f(): await asyncio.sleep(0.05); return 7
    return asyncio.run(f())
def proceso():
    import subprocess; return subprocess.run([sys.executable, '-c', 'print(6*7)'], capture_output=True, text=True, timeout=60).stdout.strip()
def errores():
    try: [][1]
    except IndexError as e: return str(e)
print('Python', sys.version.split()[0], sys.platform)
for f in (cuentas, textos, clases, colecciones, numeros, fechas, archivos, hilos, huellas, base_datos, en_c, asincrono, proceso, errores): prueba(f.__name__, f)
print('PYTHON BIEN' if not mal else 'PYTHON CON FALLOS: ' + ', '.join(mal), round(time.time() - T0, 1), 's')
