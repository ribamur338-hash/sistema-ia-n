# Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
# Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
# Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
# Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE.
"""Python exercises for coder, run on the HP with Python 3.12 for Linux (2026-12-19, user: "si" to the first 30). Each: title
("Programa Python: ..."), task (after "Escribe en Python "), idea, reference solution and the cases (call, value). The
cases are run with the very text IA.MOD puts behind the code (PY_RUN in modulos/ia/python.h). Only ASCII.
  programas_py.py        -> salida/programas_py.txt (title<TAB>task<TAB>cases) and salida/apuntes_python1.txt
  programas_py.py todo F -> also writes F, one program with every reference and its cases, to run it in QEMU"""
import re, subprocess, sys
from pathlib import Path
R = Path(__file__).resolve().parent; O = R / 'salida'
E = []
def ex(title, task, idea, sol, *cases): E.append(('Programa Python: ' + title, task, idea, sol.strip('\n') + '\n', list(cases)))

ex('Media', 'una funcion media(l) que devuelva la media de una lista de numeros, o 0 si esta vacia',
   'sum(l) / len(l) da la media, pero con la lista vacia dividiria entre cero: miralo antes.', '''
def media(l):
    if not l:
        return 0
    return sum(l) / len(l)
''', ('media([1, 2])', 1.5), ('media([])', 0), ('media([3, 3, 3])', 3.0))
ex('Contar vocales', 'una funcion contar_vocales(t) que cuente las vocales sin tilde de un texto, mayusculas y minusculas',
   'Pasa a minusculas y suma 1 por cada letra que este en "aeiou".', '''
def contar_vocales(t):
    return sum(1 for c in t.lower() if c in 'aeiou')
''', ('contar_vocales("Murcielago")', 5), ('contar_vocales("XYZ")', 0), ('contar_vocales("")', 0))
ex('Palindromo', 'una funcion es_palindromo(t) que diga si un texto se lee igual al reves sin contar espacios ni mayusculas',
   'Quita los espacios con replace, pasa a minusculas y comparalo con su reves, que es t[::-1].', '''
def es_palindromo(t):
    t = t.lower().replace(' ', '')
    return t == t[::-1]
''', ('es_palindromo("Anita lava la tina")', True), ('es_palindromo("hola")', False), ('es_palindromo("")', True))
ex('Invertir palabras', 'una funcion invertir_palabras(t) que devuelva las palabras de un texto en orden contrario, separadas por un espacio',
   'split() sin nada parte por cualquier numero de espacios. Da la vuelta a la lista con [::-1] y une con " ".join.', '''
def invertir_palabras(t):
    return ' '.join(t.split()[::-1])
''', ('invertir_palabras("el gato  come")', 'come gato el'), ('invertir_palabras("")', ''))
ex('Contar palabras', 'una funcion contar_palabras(t) que devuelva un diccionario con cuantas veces sale cada palabra, en minusculas',
   'Recorre t.lower().split() y suma en un diccionario con d[p] = d.get(p, 0) + 1.', '''
def contar_palabras(t):
    d = {}
    for p in t.lower().split():
        d[p] = d.get(p, 0) + 1
    return d
''', ('contar_palabras("Si no si")', {'si': 2, 'no': 1}), ('contar_palabras("")', {}))
ex('Sin repetidos', 'una funcion sin_repetidos(l) que quite los repetidos de una lista dejando el primero de cada uno y el mismo orden',
   'Un set no guarda el orden. Lleva una lista de salida y un set de vistos: anade solo lo que no este en vistos.', '''
def sin_repetidos(l):
    vistos = set()
    salida = []
    for x in l:
        if x not in vistos:
            vistos.add(x)
            salida.append(x)
    return salida
''', ('sin_repetidos([3, 1, 3, 2, 1])', [3, 1, 2]), ('sin_repetidos([])', []))
ex('Fizz Buzz', 'una funcion fizzbuzz(n) que devuelva la lista del 1 al n, pero "Fizz" en los multiplos de 3, "Buzz" en los de 5 y "FizzBuzz" en los de los dos',
   'Mira primero los multiplos de 15. El rango es range(1, n + 1), porque el final no entra.', '''
def fizzbuzz(n):
    salida = []
    for i in range(1, n + 1):
        if i % 15 == 0:
            salida.append('FizzBuzz')
        elif i % 3 == 0:
            salida.append('Fizz')
        elif i % 5 == 0:
            salida.append('Buzz')
        else:
            salida.append(i)
    return salida
''', ('fizzbuzz(5)', [1, 2, 'Fizz', 4, 'Buzz']), ('fizzbuzz(15)[-1]', 'FizzBuzz'), ('fizzbuzz(0)', []))
ex('Primos hasta n', 'una funcion primos(n) que devuelva la lista de primos hasta n incluido, con la criba',
   'Lista de True de largo n + 1. Para cada p que siga en True tacha p*p, p*p+p... Al final quedate con los indices en True desde 2.', '''
def primos(n):
    if n < 2:
        return []
    es = [True] * (n + 1)
    es[0] = es[1] = False
    p = 2
    while p * p <= n:
        if es[p]:
            for m in range(p * p, n + 1, p):
                es[m] = False
        p += 1
    return [i for i in range(n + 1) if es[i]]
''', ('primos(20)', [2, 3, 5, 7, 11, 13, 17, 19]), ('primos(1)', []), ('primos(2)', [2]), ('len(primos(10000))', 1229))
ex('Factorial grande', 'una funcion factorial(n) que calcule n! sin usar el modulo math',
   'Los enteros de Python no tienen limite: basta un bucle que multiplique del 2 al n. El de 0 es 1.', '''
def factorial(n):
    r = 1
    for i in range(2, n + 1):
        r *= i
    return r
''', ('factorial(0)', 1), ('factorial(5)', 120), ('factorial(25)', 15511210043330985984000000))
ex('Fibonacci', 'una funcion fibonacci(n) que devuelva una lista con los n primeros numeros de Fibonacci, empezando por 0 y 1',
   'Lleva dos variables y cambialas a la vez: a, b = b, a + b. Anade a en cada vuelta.', '''
def fibonacci(n):
    salida = []
    a, b = 0, 1
    for _ in range(n):
        salida.append(a)
        a, b = b, a + b
    return salida
''', ('fibonacci(7)', [0, 1, 1, 2, 3, 5, 8]), ('fibonacci(1)', [0]), ('fibonacci(0)', []))
ex('Maximo comun divisor', 'una funcion mcd(a, b) que calcule el maximo comun divisor sin usar el modulo math',
   'Mientras b no sea 0: a, b = b, a % b. El resultado es a.', '''
def mcd(a, b):
    while b:
        a, b = b, a % b
    return a
''', ('mcd(48, 18)', 6), ('mcd(7, 0)', 7), ('mcd(17, 5)', 1))
ex('A binario', 'una funcion a_binario(n) que pase un entero no negativo a texto binario sin usar bin ni format',
   'El 0 es "0". Si no, pon delante str(n % 2) y haz n //= 2 (division entera) hasta llegar a 0.', '''
def a_binario(n):
    if n == 0:
        return '0'
    t = ''
    while n > 0:
        t = str(n % 2) + t
        n //= 2
    return t
''', ('a_binario(10)', '1010'), ('a_binario(0)', '0'), ('a_binario(255)', '11111111'))
ex('Cifrado Cesar', 'una funcion cesar(t, k) que mueva k lugares las letras de la a a la z sin tilde, dando la vuelta al alfabeto y respetando las mayusculas; lo demas queda igual',
   'Para cada letra resta ord("a") o ord("A"), suma k, haz % 26 y vuelve con chr. En Python % siempre da positivo, asi que vale con k negativo.', '''
def cesar(t, k):
    salida = ''
    for c in t:
        if 'a' <= c <= 'z':
            salida += chr((ord(c) - ord('a') + k) % 26 + ord('a'))
        elif 'A' <= c <= 'Z':
            salida += chr((ord(c) - ord('A') + k) % 26 + ord('A'))
        else:
            salida += c
    return salida
''', ('cesar("Zorro, abc", 3)', 'Cruur, def'), ('cesar("Cruur", -3)', 'Zorro'), ('cesar("", 5)', ''))
ex('Numeros romanos', 'una funcion a_romano(n) que pase un entero de 1 a 3999 a numeros romanos',
   'Recorre pares (valor, letras) de mayor a menor, con 900, 400, 90, 40, 9 y 4 incluidos. Mientras n >= valor, anade las letras y resta.', '''
def a_romano(n):
    pares = [(1000, 'M'), (900, 'CM'), (500, 'D'), (400, 'CD'), (100, 'C'), (90, 'XC'),
             (50, 'L'), (40, 'XL'), (10, 'X'), (9, 'IX'), (5, 'V'), (4, 'IV'), (1, 'I')]
    t = ''
    for valor, letras in pares:
        while n >= valor:
            t += letras
            n -= valor
    return t
''', ('a_romano(1994)', 'MCMXCIV'), ('a_romano(4)', 'IV'), ('a_romano(2026)', 'MMXXVI'))
ex('Matriz traspuesta', 'una funcion traspuesta(m) que cambie filas por columnas en una lista de listas',
   'zip(*m) junta las columnas, pero da tuplas: pasa cada una a lista con list(f).', '''
def traspuesta(m):
    return [list(f) for f in zip(*m)]
''', ('traspuesta([[1, 2, 3], [4, 5, 6]])', [[1, 4], [2, 5], [3, 6]]), ('traspuesta([])', []))
ex('Aplanar lista', 'una funcion aplanar(l) que deje en una sola lista una lista con listas dentro de listas, a cualquier profundidad',
   'Recorre los elementos: si isinstance(x, list), anade con extend lo que de aplanar(x); si no, anade x con append.', '''
def aplanar(l):
    salida = []
    for x in l:
        if isinstance(x, list):
            salida.extend(aplanar(x))
        else:
            salida.append(x)
    return salida
''', ('aplanar([1, [2, [3, []]], 4])', [1, 2, 3, 4]), ('aplanar([])', []))
ex('Agrupar por inicial', 'una funcion por_inicial(palabras) que devuelva un diccionario de inicial en minuscula a la lista de palabras que empiezan por ella, en su orden',
   'd.setdefault(clave, []) da la lista de esa clave y la crea si no esta: anade ahi con append.', '''
def por_inicial(palabras):
    d = {}
    for p in palabras:
        d.setdefault(p[0].lower(), []).append(p)
    return d
''', ('por_inicial(["Ana", "bea", "alba"])', {'a': ['Ana', 'alba'], 'b': ['bea']}), ('por_inicial([])', {}))
ex('Ordenar por edad', 'una funcion por_edad(personas) que reciba una lista de tuplas (nombre, edad) y devuelva los nombres de mayor a menor edad y, a igual edad, por orden alfabetico',
   'sorted con key=lambda p: (-p[1], p[0]): el signo menos pone primero las edades mayores y el nombre desempata.', '''
def por_edad(personas):
    orden = sorted(personas, key=lambda p: (-p[1], p[0]))
    return [nombre for nombre, edad in orden]
''', ('por_edad([("Luis", 30), ("Ana", 30), ("Eva", 41)])', ['Eva', 'Ana', 'Luis']), ('por_edad([])', []))
ex('Busqueda binaria', 'una funcion buscar(l, x) que devuelva la posicion de x en una lista ordenada sin repetidos, o -1, por busqueda binaria',
   'Lleva izq y der. El medio es (izq + der) // 2, con division entera. Si l[m] < x busca a la derecha (izq = m + 1); si es mayor, der = m - 1.', '''
def buscar(l, x):
    izq, der = 0, len(l) - 1
    while izq <= der:
        m = (izq + der) // 2
        if l[m] == x:
            return m
        if l[m] < x:
            izq = m + 1
        else:
            der = m - 1
    return -1
''', ('buscar([1, 3, 5, 7], 7)', 3), ('buscar([1, 3, 5, 7], 4)', -1), ('buscar([], 1)', -1), ('buscar(list(range(100000)), 777)', 777))
ex('Parentesis equilibrados', 'una funcion equilibrado(t) que diga si los (), [] y {} de un texto abren y cierran bien',
   'Pila con los que abren. Al cerrar, la pila no puede estar vacia y lo que saques tiene que ser su pareja. Al final la pila ha de quedar vacia.', '''
def equilibrado(t):
    pareja = {')': '(', ']': '[', '}': '{'}
    pila = []
    for c in t:
        if c in '([{':
            pila.append(c)
        elif c in pareja:
            if not pila or pila.pop() != pareja[c]:
                return False
    return not pila
''', ('equilibrado("a(b[c]{d})")', True), ('equilibrado("(]")', False), ('equilibrado("((")', False), ('equilibrado(")")', False), ('equilibrado("")', True))
ex('Segundo mayor', 'una funcion segundo_mayor(l) que devuelva el segundo valor distinto mas grande, o None si no hay',
   'set(l) quita los repetidos. Ordenalo de mayor a menor y devuelve el de la posicion 1 si hay dos o mas.', '''
def segundo_mayor(l):
    orden = sorted(set(l), reverse=True)
    return orden[1] if len(orden) > 1 else None
''', ('segundo_mayor([5, 9, 9, 2])', 5), ('segundo_mayor([4, 4])', None), ('segundo_mayor([])', None))
ex('Sumar diccionarios', 'una funcion sumar(a, b) que junte dos diccionarios de numeros sumando los de la misma clave, sin cambiar a ni b',
   'Empieza con una copia: dict(a). Luego por cada clave y valor de b.items() suma con get(clave, 0).', '''
def sumar(a, b):
    r = dict(a)
    for clave, valor in b.items():
        r[clave] = r.get(clave, 0) + valor
    return r
''', ('sumar({"x": 1, "y": 2}, {"y": 3, "z": 4})', {'x': 1, 'y': 5, 'z': 4}), ('sumar({}, {})', {}),
   ('(lambda d: (sumar(d, {"k": 1}), d))({"k": 5})', ({'k': 6}, {'k': 5})))
ex('Leer configuracion', 'una funcion leer_config(t) que lea lineas "clave = valor" y devuelva un diccionario de textos sin espacios a los lados, saltando las lineas vacias y las que empiezan por #',
   'Recorre t.splitlines() con strip(). Parte con split("=", 1): el 1 hace que solo corte en el primer igual.', '''
def leer_config(t):
    d = {}
    for linea in t.splitlines():
        linea = linea.strip()
        if not linea or linea.startswith('#'):
            continue
        clave, valor = linea.split('=', 1)
        d[clave.strip()] = valor.strip()
    return d
''', ('leer_config("# nota\\ncolor = rojo\\n\\nurl=a=b")', {'color': 'rojo', 'url': 'a=b'}), ('leer_config("")', {}))
ex('Suma de cifras', 'una funcion suma_cifras(n) que sume las cifras de un entero, aunque sea negativo',
   'Pasa abs(n) a texto con str y suma int(c) de cada caracter.', '''
def suma_cifras(n):
    return sum(int(c) for c in str(abs(n)))
''', ('suma_cifras(1234)', 10), ('suma_cifras(-56)', 11), ('suma_cifras(0)', 0))
ex('Agrupar anagramas', 'una funcion anagramas(palabras) que devuelva una lista de grupos de palabras con las mismas letras, en orden de aparicion',
   'La clave de cada palabra es "".join(sorted(p)), igual para todos sus anagramas. Agrupa en un diccionario y devuelve list(d.values()): guarda el orden.', '''
def anagramas(palabras):
    d = {}
    for p in palabras:
        d.setdefault(''.join(sorted(p)), []).append(p)
    return list(d.values())
''', ('anagramas(["roma", "sol", "amor", "los", "pan"])', [['roma', 'amor'], ['sol', 'los'], ['pan']]), ('anagramas([])', []))
ex('Clase Cuenta', 'una clase Cuenta(titular) con el atributo saldo, que empieza en 0, y los metodos ingresar(x) y sacar(x); sacar mas de lo que hay lanza ValueError y no cambia el saldo',
   'Pon saldo en __init__ con self. En sacar comprueba primero y usa raise ValueError("..."); solo despues resta.', '''
class Cuenta:
    def __init__(self, titular):
        self.titular = titular
        self.saldo = 0

    def ingresar(self, x):
        self.saldo += x

    def sacar(self, x):
        if x > self.saldo:
            raise ValueError('no hay saldo')
        self.saldo -= x
''', ('[(c.ingresar(50), c.sacar(20), c.saldo)[2] for c in [Cuenta("Ana")]]', [30]), ('Cuenta("Eva").titular', 'Eva'),
   ('__import__("unittest").TestCase().assertRaises(ValueError, Cuenta("x").sacar, 5)', None))
ex('Clase Vector con operadores', 'una clase Vector(x, y) que se pueda sumar con +, comparar con == y que al pasarla a texto con str de "(x, y)"',
   'Los operadores son metodos especiales: __add__ devuelve un Vector nuevo, __eq__ compara las dos partes y __str__ devuelve el texto.', '''
class Vector:
    def __init__(self, x, y):
        self.x = x
        self.y = y

    def __add__(self, otro):
        return Vector(self.x + otro.x, self.y + otro.y)

    def __eq__(self, otro):
        return self.x == otro.x and self.y == otro.y

    def __str__(self):
        return f'({self.x}, {self.y})'
''', ('str(Vector(1, 2) + Vector(3, 4))', '(4, 6)'), ('Vector(1, 2) == Vector(1, 2)', True), ('Vector(1, 2) == Vector(2, 1)', False))
ex('Generador de trozos', 'un generador trozos(l, n) que vaya dando con yield la lista l cortada en trozos de n elementos; el ultimo puede ser mas corto',
   'range(0, len(l), n) da donde empieza cada trozo. El trozo es l[i:i + n]: si se pasa del final, Python corta solo.', '''
def trozos(l, n):
    for i in range(0, len(l), n):
        yield l[i:i + n]
''', ('list(trozos([1, 2, 3, 4, 5], 2))', [[1, 2], [3, 4], [5]]), ('list(trozos([], 3))', []), ('next(trozos([7, 8, 9], 1))', [7]))
ex('Decorador que cuenta', 'un decorador contar(f) que devuelva una funcion que hace lo mismo que f y guarda en su atributo veces cuantas veces se la ha llamado',
   'Dentro define envoltura(*args, **kw), que suma 1 a envoltura.veces y devuelve f(*args, **kw). Pon envoltura.veces = 0 antes de devolverla.', '''
def contar(f):
    def envoltura(*args, **kw):
        envoltura.veces += 1
        return f(*args, **kw)
    envoltura.veces = 0
    return envoltura
''', ('[(g(1, 2), g(a=5, b=1), g.veces) for g in [contar(lambda a, b: a - b)]]', [(-1, 4, 2)]), ('contar(len).veces', 0))
ex('Entero o valor por defecto', 'una funcion a_entero(t, defecto) que devuelva el entero escrito en el texto t, o defecto si no es un entero o t es None',
   'Usa try con int(t). Un texto malo lanza ValueError y None lanza TypeError: recoge los dos con except (ValueError, TypeError).', '''
def a_entero(t, defecto):
    try:
        return int(t)
    except (ValueError, TypeError):
        return defecto
''', ('a_entero(" 42 ", 0)', 42), ('a_entero("4x", -1)', -1), ('a_entero(None, 7)', 7), ('a_entero("", 3)', 3))

def runner():
    """PY_RUN as IA.MOD has it."""
    s = (R.parent / 'modulos/ia/python.h').read_text(encoding='utf-8')
    body = s[s.index('PY_RUN[]=') + 9:]; body = body[:body.index(';\n/*')]
    return ''.join(m.encode().decode('unicode_escape') for m in re.findall(r'"((?:[^"\\]|\\.)*)"', body))
def main():
    run = runner(); assert 'CASOS BIEN' in run
    ts = [e[0] for e in E]; assert len(set(ts)) == len(ts)
    bad, lst, notes, every = 0, [], '', ''
    for t, task, idea, sol, cases in E:
        c = '[' + ', '.join(f'({q(a)}, {b!r})' for a, b in cases) + ']'
        assert all(ord(x) < 128 for x in t + task + idea + sol + c) and not any(x in t + task + c for x in '\t\n'), t
        def go(code): r = subprocess.run([sys.executable, '-I', '-c', code + '\n\n_casos=' + c + run], capture_output=True, text=True); return r.stdout + r.stderr
        o = go(sol)
        if o.strip() != 'CASOS BIEN': bad += 1; print('MAL:', t, o[-400:])
        if 'CASOS BIEN' in go('x = 1'): bad += 1; print('PASA SIN SOLUCION:', t)
        if len(c) > 900: bad += 1; print('CASOS LARGOS:', t, len(c))
        lst.append(f'{t}\t{task}\t{c}')
        n = (f'\x01Apunte: {t} (en Python)\tprofesor\nEjemplo resuelto, comprobado con sus casos. Usa el nombre exacto que pide el enunciado y '
             f'cuida el sangrado.\nIdea: {idea}\n```python\n{sol}```\n')
        if len(n) >= 1580: bad += 1; print('APUNTE LARGO:', t, len(n))
        notes += n
        every += f'print({t!r})\nexec(compile({sol + chr(10) + "_casos=" + c + run!r}, "x", "exec"), {{}})\n'
    if bad: sys.exit(f'{bad} mal')
    (O / 'programas_py.txt').write_text('\n'.join(lst) + '\n', encoding='utf-8', newline='\n')
    (O / 'apuntes_python1.txt').write_text(notes, encoding='utf-8', newline='\n')
    if 'todo' in sys.argv: Path(sys.argv[sys.argv.index('todo') + 1]).write_text(every, encoding='utf-8', newline='\n')
    print(len(E), 'ejercicios de Python comprobados')
def q(a): return '"' + a.replace('\\', '\\\\').replace('"', '\\"') + '"'
if __name__ == '__main__': main()
