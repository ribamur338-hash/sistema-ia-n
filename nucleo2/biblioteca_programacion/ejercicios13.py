# Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
# Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
# Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
# Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE.
# Nivel 13: QBASIC, escalones hacia los retos del nivel 12 (2026-12-21, usuario: «preparale una nueva tanda»).
# Coder resolvio 100 de 115 del nivel 12; le faltan los 15 retos (vuelta atras, numeros grandes, pilas, laberintos,
# listas y arboles con matrices, programacion dinamica). Aqui van pasos mas cortos hacia cada uno, con la solucion
# entera en los apuntes, y ejercicios contra sus fallos de siempre (subindices fuera de rango, AND que no corta).
# Comprueba cada solucion con modulos/qbasic/prueba/correr.exe y escribe salida/ejercicios13.txt y apuntes_ejercicios13.txt
import itertools, os, re, subprocess, tempfile
from functools import lru_cache
from pathlib import Path
R = Path(__file__).resolve().parent
CORRER = R.parent / 'modulos/qbasic/prueba/correr.exe'
E = []
def ej(t, task, want, sol, idea): E.append((t, task, want if isinstance(want, str) else '\n'.join(map(str, want)), sol.strip('\n'), idea))
def J(x, s=' '): return s.join(map(str, x))

# ---- 1. Vuelta atras (hacia ocho reinas, permutaciones y sudoku) ----
def reinas(n): return [p for p in itertools.permutations(range(1, n + 1)) if all(abs(p[i] - p[j]) != j - i for i in range(n) for j in range(i + 1, n))]
ej("Cuatro reinas", "cuente con una SUB recursiva las formas de poner 4 reinas en un tablero de 4x4 sin que se ataquen; escriba Soluciones: N y en la linea siguiente la primera encontrada como la columna de cada fila separadas por un espacio",
   [f"Soluciones: {len(reinas(4))}", J(reinas(4)[0])], r'''
DECLARE SUB Pon (f%)
DIM SHARED col%(1 TO 4), n%, total%, primera$
n% = 4
Pon 1
PRINT "Soluciones: " + LTRIM$(STR$(total%))
PRINT primera$
END

SUB Pon (f%)
    IF f% > n% THEN
        total% = total% + 1
        IF primera$ = "" THEN
            FOR i% = 1 TO n%
                IF i% > 1 THEN primera$ = primera$ + " "
                primera$ = primera$ + LTRIM$(STR$(col%(i%)))
            NEXT
        END IF
        EXIT SUB
    END IF
    FOR c% = 1 TO n%
        ok% = 1
        FOR g% = 1 TO f% - 1
            IF col%(g%) = c% OR ABS(col%(g%) - c%) = f% - g% THEN ok% = 0
        NEXT
        IF ok% = 1 THEN
            col%(f%) = c%
            Pon f% + 1
        END IF
    NEXT
END SUB
''', "Fila a fila: en cada fila se prueba cada columna que no choque con las reinas de las filas de arriba (misma columna o misma diagonal: diferencia de columnas = diferencia de filas) y se llama a la SUB para la fila siguiente. Al pasar de la ultima fila hay una solucion. Las variables de la SUB son locales: cada llamada tiene su c%.")
ej("Seis reinas", "escriba todas las formas de poner 6 reinas en un tablero de 6x6 sin que se ataquen, una por linea como la columna de cada fila separadas por un espacio, y al final Soluciones: N",
   [J(p) for p in reinas(6)] + [f"Soluciones: {len(reinas(6))}"], r'''
DECLARE SUB Pon (f%)
DIM SHARED col%(1 TO 6), n%, total%
n% = 6
Pon 1
PRINT "Soluciones: " + LTRIM$(STR$(total%))
END

SUB Pon (f%)
    IF f% > n% THEN
        total% = total% + 1
        l$ = ""
        FOR i% = 1 TO n%
            IF i% > 1 THEN l$ = l$ + " "
            l$ = l$ + LTRIM$(STR$(col%(i%)))
        NEXT
        PRINT l$
        EXIT SUB
    END IF
    FOR c% = 1 TO n%
        ok% = 1
        FOR g% = 1 TO f% - 1
            IF col%(g%) = c% OR ABS(col%(g%) - c%) = f% - g% THEN ok% = 0
        NEXT
        IF ok% = 1 THEN
            col%(f%) = c%
            Pon f% + 1
        END IF
    NEXT
END SUB
''', "La misma vuelta atras que con 4 reinas; al llegar al final se escribe la solucion en vez de guardar solo la primera. Probando las columnas de menor a mayor salen ya ordenadas.")
ej("Combinaciones de tres de cinco", "escriba con una SUB recursiva todas las formas de elegir 3 numeros distintos de 1 a 5 en orden creciente, una por linea con las cifras juntas (123, 124...)",
   [''.join(map(str, c)) for c in itertools.combinations(range(1, 6), 3)], r'''
DECLARE SUB Elige (desde%, k%, l$)
Elige 1, 3, ""
END

SUB Elige (desde%, k%, l$)
    IF k% = 0 THEN
        PRINT l$
    ELSE
        FOR i% = desde% TO 5
            Elige i% + 1, k% - 1, l$ + LTRIM$(STR$(i%))
        NEXT
    END IF
END SUB
''', "La SUB recibe desde donde puede elegir, cuantos faltan y lo elegido hasta ahora. Cada numero elegido obliga a que el siguiente sea mayor (desde% = i% + 1), asi no se repiten combinaciones.")
ej("Permutaciones de cuatro letras", "escriba con una SUB recursiva todas las ordenaciones de las letras ABCD en orden alfabetico, una por linea",
   [''.join(p) for p in itertools.permutations("ABCD")], r'''
DECLARE SUB Perm (l$, resto$)
Perm "", "ABCD"
END

SUB Perm (l$, resto$)
    IF resto$ = "" THEN
        PRINT l$
    ELSE
        FOR i% = 1 TO LEN(resto$)
            Perm l$ + MID$(resto$, i%, 1), LEFT$(resto$, i% - 1) + MID$(resto$, i% + 1)
        NEXT
    END IF
END SUB
''', "Se toma cada letra de las que quedan, se pone al final de lo hecho y se ordena el resto. Como las letras que quedan siguen en orden alfabetico, las permutaciones salen en orden.")
V5 = [3, 5, 7, 9, 11]
ej("Subconjuntos que suman veinte", "de los numeros 3, 5, 7, 9 y 11 escriba los grupos que suman 20, uno por linea con los numeros unidos por + (por ejemplo 9+11), recorriendo los grupos como mascaras de bits de 1 a 31 (el bit 0 es el 3, el bit 1 el 5...)",
   ['+'.join(str(V5[k]) for k in range(5) if m >> k & 1) for m in range(1, 32) if sum(V5[k] for k in range(5) if m >> k & 1) == 20], r'''
DIM v%(0 TO 4)
FOR i% = 0 TO 4
    READ v%(i%)
NEXT
DATA 3, 5, 7, 9, 11
FOR m% = 1 TO 31
    s% = 0: l$ = "": p% = 1
    FOR k% = 0 TO 4
        IF (m% AND p%) <> 0 THEN
            s% = s% + v%(k%)
            IF l$ <> "" THEN l$ = l$ + "+"
            l$ = l$ + LTRIM$(STR$(v%(k%)))
        END IF
        p% = p% * 2
    NEXT
    IF s% = 20 THEN PRINT l$
NEXT
''', "Cada numero de 1 a 31 es un grupo: si su bit k esta encendido (m% AND p% <> 0, con p% = 1, 2, 4, 8, 16) el numero k entra en el grupo.")
ej("Cadenas binarias sin dos unos seguidos", "escriba de menor a mayor todos los numeros de 5 cifras binarias (00000 a 11111) que no tienen dos unos seguidos, uno por linea con sus 5 cifras",
   [format(m, '05b') for m in range(32) if not m & (m >> 1)], r'''
FOR m% = 0 TO 31
    IF (m% AND (m% \ 2)) = 0 THEN
        l$ = "": p% = 16
        FOR k% = 1 TO 5
            IF (m% AND p%) <> 0 THEN l$ = l$ + "1" ELSE l$ = l$ + "0"
            p% = p% \ 2
        NEXT
        PRINT l$
    END IF
NEXT
''', "m% \\ 2 corre los bits un sitio; si m% AND (m% \\ 2) da 0, ningun uno tiene otro uno al lado. Las 5 cifras se sacan del bit 16 al bit 1.")
def sig(s):
    t = list(s); i = len(t) - 2
    while i >= 0 and t[i] >= t[i + 1]: i -= 1
    if i < 0: return "no hay"
    j = len(t) - 1
    while t[j] <= t[i]: j -= 1
    t[i], t[j] = t[j], t[i]; return ''.join(t[:i + 1] + t[i + 1:][::-1])
ej("Siguiente permutacion", "defina una FUNCTION Siguiente$ (s$) que devuelva la siguiente ordenacion de las cifras en orden alfabetico (o no hay si es la ultima) y escriba 1243 -> ..., 4321 -> ... y 15432 -> ..., una por linea",
   [f"{s} -> {sig(s)}" for s in ("1243", "4321", "15432")], r'''
DECLARE FUNCTION Siguiente$ (s$)
PRINT "1243 -> " + Siguiente$("1243")
PRINT "4321 -> " + Siguiente$("4321")
PRINT "15432 -> " + Siguiente$("15432")
END

FUNCTION Siguiente$ (s$)
    t$ = s$: n% = LEN(t$)
    i% = n% - 1
    DO WHILE i% >= 1
        IF MID$(t$, i%, 1) < MID$(t$, i% + 1, 1) THEN EXIT DO
        i% = i% - 1
    LOOP
    IF i% < 1 THEN
        Siguiente$ = "no hay"
        EXIT FUNCTION
    END IF
    j% = n%
    DO WHILE MID$(t$, j%, 1) <= MID$(t$, i%, 1)
        j% = j% - 1
    LOOP
    c$ = MID$(t$, i%, 1)
    MID$(t$, i%, 1) = MID$(t$, j%, 1)
    MID$(t$, j%, 1) = c$
    r$ = ""
    FOR k% = n% TO i% + 1 STEP -1
        r$ = r$ + MID$(t$, k%, 1)
    NEXT
    Siguiente$ = LEFT$(t$, i%) + r$
END FUNCTION
''', "Desde la derecha se busca la primera cifra menor que la de su derecha (i). Se cambia por la cifra mas a la derecha que sea mayor que ella (j) y lo que queda a la derecha de i se pone al reves. Si ninguna cifra es menor que la siguiente, era la ultima.")

# ---- 2. Numeros grandes en cadenas (hacia suma de numeros grandes y factorial de 30) ----
SUMA = r'''
FUNCTION Suma$ (a$, b$)
    r$ = "": c% = 0
    i% = LEN(a$): j% = LEN(b$)
    DO WHILE i% > 0 OR j% > 0 OR c% > 0
        s% = c%
        IF i% > 0 THEN s% = s% + VAL(MID$(a$, i%, 1))
        IF j% > 0 THEN s% = s% + VAL(MID$(b$, j%, 1))
        r$ = CHR$(48 + s% MOD 10) + r$
        c% = s% \ 10
        i% = i% - 1: j% = j% - 1
    LOOP
    Suma$ = r$
END FUNCTION
'''
POR = r'''
FUNCTION Por$ (a$, m%)
    r$ = "": c& = 0
    FOR i% = LEN(a$) TO 1 STEP -1
        p& = VAL(MID$(a$, i%, 1)) * m% + c&
        r$ = CHR$(48 + p& MOD 10) + r$
        c& = p& \ 10
    NEXT
    DO WHILE c& > 0
        r$ = CHR$(48 + c& MOD 10) + r$
        c& = c& \ 10
    LOOP
    Por$ = r$
END FUNCTION
'''
ej("Sumar dos cadenas de cifras", "defina una FUNCTION Suma$ (a$, b$) que sume dos numeros enteros positivos escritos como cadenas de cifras, de cualquier longitud, y escriba 987654321987654321 + 123456789123456789 y 99999999999999999999 + 1, uno por linea",
   [987654321987654321 + 123456789123456789, 99999999999999999999 + 1], r'''
DECLARE FUNCTION Suma$ (a$, b$)
PRINT Suma$("987654321987654321", "123456789123456789")
PRINT Suma$("99999999999999999999", "1")
END
''' + SUMA, "Como en el colegio: de la ultima cifra a la primera, se suman las dos cifras y lo que se lleva; se escribe s% MOD 10 delante del resultado y se lleva s% \\ 10. El bucle sigue mientras quede alguna cifra o algo que llevar.")
ej("Multiplicar una cadena de cifras por un numero", "defina una FUNCTION Por$ (a$, m%) que multiplique un numero escrito como cadena de cifras por un entero de 1 a 1000 y escriba 98765432109876543210 por 9 y 123456789123456789 por 1000, uno por linea",
   [98765432109876543210 * 9, 123456789123456789 * 1000], r'''
DECLARE FUNCTION Por$ (a$, m%)
PRINT Por$("98765432109876543210", 9)
PRINT Por$("123456789123456789", 1000)
END
''' + POR, "Cada cifra, de derecha a izquierda, se multiplica por m% y se le suma lo que se lleva (en LONG: puede pasar de 32767). Al final lo que se lleva puede tener varias cifras: se escriben todas delante.")
ej("Dos elevado a setenta", "escriba 2 elevado a 70 con todas sus cifras (no cabe en LONG y DOUBLE no da todas las cifras): use una cadena de cifras que se multiplica por 2 setenta veces",
   str(2 ** 70), r'''
DECLARE FUNCTION Por$ (a$, m%)
r$ = "1"
FOR i% = 1 TO 70
    r$ = Por$(r$, 2)
NEXT
PRINT r$
END
''' + POR, "La potencia es multiplicar por 2 una y otra vez; con la FUNCTION Por$ de cadenas no hay limite de cifras.")
ej("Factorial de veinticinco exacto", "escriba 25! con todas sus cifras multiplicando una cadena de cifras por 2, 3, ... 25",
   str(__import__('math').factorial(25)), r'''
DECLARE FUNCTION Por$ (a$, m%)
r$ = "1"
FOR i% = 2 TO 25
    r$ = Por$(r$, i%)
NEXT
PRINT r$
END
''' + POR, "Igual que la potencia: el factorial es una cadena que se multiplica por cada numero. El mismo programa con 30 da 30!.")
def cmpg(a, b): return '>' if int(a) > int(b) else '<' if int(a) < int(b) else '='
P12 = [("123", "45"), ("99999", "100000"), ("31415", "31415"), ("27182", "27183")]
ej("Comparar cadenas de cifras", "defina una FUNCTION Compara$ (a$, b$) que devuelva >, < o = al comparar dos numeros positivos sin ceros delante escritos como cadenas, y escriba 123 ? 45, 99999 ? 100000, 31415 ? 31415 y 27182 ? 27183 con el signo en lugar de ?, uno por linea",
   [f"{a} {cmpg(a, b)} {b}" for a, b in P12], r'''
DECLARE FUNCTION Compara$ (a$, b$)
FOR k% = 1 TO 4
    READ a$, b$
    PRINT a$ + " " + Compara$(a$, b$) + " " + b$
NEXT
DATA "123", "45", "99999", "100000", "31415", "31415", "27182", "27183"
END

FUNCTION Compara$ (a$, b$)
    IF LEN(a$) > LEN(b$) THEN
        Compara$ = ">"
    ELSEIF LEN(a$) < LEN(b$) THEN
        Compara$ = "<"
    ELSEIF a$ > b$ THEN
        Compara$ = ">"
    ELSEIF a$ < b$ THEN
        Compara$ = "<"
    ELSE
        Compara$ = "="
    END IF
END FUNCTION
''', "Comparar las cadenas tal cual falla (\"123\" < \"45\" como texto). Primero manda la longitud: el que tiene mas cifras es mayor. Solo con la misma longitud vale comparar como texto.")
def fib(n):
    a, b = 0, 1
    for _ in range(n): a, b = b, a + b
    return a
ej("Fibonacci numero noventa", "escriba el termino 90 de Fibonacci (F(0) = 0, F(1) = 1) con todas sus cifras usando sumas de cadenas de cifras",
   str(fib(90)), r'''
DECLARE FUNCTION Suma$ (a$, b$)
a$ = "0": b$ = "1"
FOR i% = 2 TO 90
    c$ = Suma$(a$, b$)
    a$ = b$: b$ = c$
NEXT
PRINT b$
END
''' + SUMA, "Se guardan los dos ultimos terminos como cadenas y se suman con Suma$; tras el paso i, b$ es F(i).")

# ---- 3. Pilas y expresiones (hacia expresiones con parentesis e interprete de ordenes) ----
def prof(s):
    d = m = 0
    for c in s:
        if c == '(': d += 1; m = max(m, d)
        elif c == ')': d -= 1
    return m
P14 = ["(a(b)(c(d)))", "((()))()", "sin parentesis"]
ej("Profundidad de parentesis", "defina una FUNCTION Profundidad% (s$) que diga cuantos parentesis hay abiertos a la vez como mucho, y escriba para (a(b)(c(d))), ((()))() y sin parentesis una linea con el texto, -> y el numero",
   [f"{s} -> {prof(s)}" for s in P14], r'''
DECLARE FUNCTION Profundidad% (s$)
FOR k% = 1 TO 3
    READ s$
    PRINT s$ + " -> " + LTRIM$(STR$(Profundidad%(s$)))
NEXT
DATA "(a(b)(c(d)))", "((()))()", "sin parentesis"
END

FUNCTION Profundidad% (s$)
    d% = 0: m% = 0
    FOR i% = 1 TO LEN(s$)
        c$ = MID$(s$, i%, 1)
        IF c$ = "(" THEN
            d% = d% + 1
            IF d% > m% THEN m% = d%
        ELSEIF c$ = ")" THEN
            d% = d% - 1
        END IF
    NEXT
    Profundidad% = m%
END FUNCTION
''', "Un contador sube con ( y baja con ); el mayor valor que alcanza es la profundidad.")
def rpn(e):
    p = []
    for w in e.split():
        if w in '+-*': b = p.pop(); a = p.pop(); p.append(a + b if w == '+' else a - b if w == '-' else a * b)
        else: p.append(int(w))
    return p[-1]
P15 = ["3 4 + 2 *", "5 1 2 + 4 * + 3 -", "10 2 8 * + 3 -"]
ej("Notacion polaca inversa", "defina una FUNCTION Polaca& (e$) que calcule una expresion en notacion polaca inversa (numeros y + - * separados por espacios) con una pila en una matriz, y escriba para 3 4 + 2 *, 5 1 2 + 4 * + 3 - y 10 2 8 * + 3 - la expresion, = y el resultado, una por linea",
   [f"{e} = {rpn(e)}" for e in P15], r'''
DECLARE FUNCTION Polaca& (e$)
DIM SHARED pila&(1 TO 50)
PRINT "3 4 + 2 * = " + LTRIM$(STR$(Polaca&("3 4 + 2 *")))
PRINT "5 1 2 + 4 * + 3 - = " + LTRIM$(STR$(Polaca&("5 1 2 + 4 * + 3 -")))
PRINT "10 2 8 * + 3 - = " + LTRIM$(STR$(Polaca&("10 2 8 * + 3 -")))
END

FUNCTION Polaca& (e$)
    t% = 0: e2$ = e$ + " ": w$ = ""
    FOR i% = 1 TO LEN(e2$)
        c$ = MID$(e2$, i%, 1)
        IF c$ <> " " THEN
            w$ = w$ + c$
        ELSEIF w$ <> "" THEN
            IF w$ = "+" OR w$ = "-" OR w$ = "*" THEN
                b& = pila&(t%): a& = pila&(t% - 1): t% = t% - 1
                IF w$ = "+" THEN pila&(t%) = a& + b&
                IF w$ = "-" THEN pila&(t%) = a& - b&
                IF w$ = "*" THEN pila&(t%) = a& * b&
            ELSE
                t% = t% + 1
                pila&(t%) = VAL(w$)
            END IF
            w$ = ""
        END IF
    NEXT
    Polaca& = pila&(t%)
END FUNCTION
''', "Se parte la expresion en palabras (un espacio al final ayuda a cerrar la ultima). Un numero se apila; un signo saca los dos de arriba (primero b, luego a), calcula a op b y apila el resultado. Al final queda uno: la respuesta.")
def post(e):
    pr = {'*': 2, '/': 2, '+': 1, '-': 1}; p = []; r = ''
    for c in e:
        if c == '(': p.append(c)
        elif c == ')':
            while p[-1] != '(': r += p.pop()
            p.pop()
        elif c in pr:
            while p and pr.get(p[-1], 0) >= pr[c]: r += p.pop()
            p.append(c)
        else: r += c
    return r + ''.join(reversed(p))
P16 = ["a+b*c", "(a+b)*c", "a*(b+c)-d/e"]
ej("De infija a postfija", "defina una FUNCTION Postfija$ (e$) que pase una expresion con letras sueltas, + - * / y parentesis a notacion postfija (abc*+), respetando que * y / van antes que + y -, y escriba para a+b*c, (a+b)*c y a*(b+c)-d/e la expresion, -> y el resultado, una por linea",
   [f"{e} -> {post(e)}" for e in P16], r'''
DECLARE FUNCTION Postfija$ (e$)
DECLARE FUNCTION Prio% (c$)
FOR k% = 1 TO 3
    READ e$
    PRINT e$ + " -> " + Postfija$(e$)
NEXT
DATA "a+b*c", "(a+b)*c", "a*(b+c)-d/e"
END

FUNCTION Prio% (c$)
    IF c$ = "*" OR c$ = "/" THEN
        Prio% = 2
    ELSEIF c$ = "+" OR c$ = "-" THEN
        Prio% = 1
    ELSE
        Prio% = 0
    END IF
END FUNCTION

FUNCTION Postfija$ (e$)
    p$ = "": r$ = ""
    FOR i% = 1 TO LEN(e$)
        c$ = MID$(e$, i%, 1)
        IF c$ = "(" THEN
            p$ = p$ + c$
        ELSEIF c$ = ")" THEN
            DO WHILE RIGHT$(p$, 1) <> "("
                r$ = r$ + RIGHT$(p$, 1)
                p$ = LEFT$(p$, LEN(p$) - 1)
            LOOP
            p$ = LEFT$(p$, LEN(p$) - 1)
        ELSEIF Prio%(c$) > 0 THEN
            DO WHILE p$ <> ""
                IF Prio%(RIGHT$(p$, 1)) < Prio%(c$) THEN EXIT DO
                r$ = r$ + RIGHT$(p$, 1)
                p$ = LEFT$(p$, LEN(p$) - 1)
            LOOP
            p$ = p$ + c$
        ELSE
            r$ = r$ + c$
        END IF
    NEXT
    DO WHILE p$ <> ""
        r$ = r$ + RIGHT$(p$, 1)
        p$ = LEFT$(p$, LEN(p$) - 1)
    LOOP
    Postfija$ = r$
END FUNCTION
''', "La pila de signos es una cadena (se apila con p$ + c$ y se mira con RIGHT$). Una letra va directa a la salida. Un signo saca antes los de la pila con prioridad igual o mayor. ) saca hasta el ( y lo tira. Al final se vacia la pila. ( tiene prioridad 0: nunca sale por un signo.")
P17 = ["10-(4-(3+1))", "(1+2)-(3-(4+5))", "100-(20+30)-(5-15)"]
ej("Sumas y restas con parentesis", "defina una FUNCTION Calcula& (e$) que calcule expresiones sin espacios con numeros enteros, + - y parentesis, y escriba para 10-(4-(3+1)), (1+2)-(3-(4+5)) y 100-(20+30)-(5-15) la expresion, = y el resultado, una por linea",
   [f"{e} = {eval(e)}" for e in P17], r'''
DECLARE FUNCTION Calcula& (e$)
DIM SHARED sg%(1 TO 20)
FOR k% = 1 TO 3
    READ e$
    PRINT e$ + " = " + LTRIM$(STR$(Calcula&(e$)))
NEXT
DATA "10-(4-(3+1))", "(1+2)-(3-(4+5))", "100-(20+30)-(5-15)"
END

FUNCTION Calcula& (e$)
    t% = 1: sg%(1) = 1: s% = 1: r& = 0: n& = 0
    FOR i% = 1 TO LEN(e$)
        c$ = MID$(e$, i%, 1)
        IF c$ >= "0" AND c$ <= "9" THEN
            n& = n& * 10 + VAL(c$)
        ELSE
            r& = r& + s% * n&
            n& = 0
            IF c$ = "+" THEN s% = sg%(t%)
            IF c$ = "-" THEN s% = -sg%(t%)
            IF c$ = "(" THEN
                t% = t% + 1
                sg%(t%) = s%
            END IF
            IF c$ = ")" THEN t% = t% - 1
        END IF
    NEXT
    Calcula& = r& + s% * n&
END FUNCTION
''', "Cada numero se suma con un signo (+1 o -1). Al abrir parentesis se apila el signo que tiene delante: todo lo de dentro va multiplicado por el. + toma el signo de arriba de la pila y - el contrario. Al cerrar, se desapila.")
def toks(e): return re.findall(r'\d+|.', e)
ej("Partir una expresion en piezas", "escriba las piezas de 12+(345*6)-7 una por linea: cada numero entero junto y cada signo o parentesis aparte",
   toks("12+(345*6)-7"), r'''
e$ = "12+(345*6)-7": n$ = ""
FOR i% = 1 TO LEN(e$)
    c$ = MID$(e$, i%, 1)
    IF c$ >= "0" AND c$ <= "9" THEN
        n$ = n$ + c$
    ELSE
        IF n$ <> "" THEN PRINT n$
        n$ = ""
        PRINT c$
    END IF
NEXT
IF n$ <> "" THEN PRINT n$
''', "Las cifras se van juntando en n$; al llegar a un signo se escribe el numero juntado (si lo hay) y despues el signo. Al acabar puede quedar un numero sin escribir.")
ORD = ["SUMA 3 4", "RESTA 10 7", "MULT 6 7", "DIVIDE 8 2", "SUMA 1000 2345"]
def orden(l):
    o, a, b = l.split(); a, b = int(a), int(b)
    return {'SUMA': f"{l} = {a + b}", 'RESTA': f"{l} = {a - b}", 'MULT': f"{l} = {a * b}"}.get(o, f"No conozco {o}")
ej("Interprete de tres ordenes", "lea con READ las lineas SUMA 3 4, RESTA 10 7, MULT 6 7, DIVIDE 8 2, SUMA 1000 2345 y FIN; para cada una escriba la linea, = y el resultado, o No conozco y la orden si no es SUMA, RESTA ni MULT; pare en FIN",
   [orden(l) for l in ORD], r'''
DO
    READ l$
    IF l$ = "FIN" THEN EXIT DO
    p1% = INSTR(l$, " ")
    p2% = INSTR(p1% + 1, l$, " ")
    o$ = LEFT$(l$, p1% - 1)
    a& = VAL(MID$(l$, p1% + 1, p2% - p1% - 1))
    b& = VAL(MID$(l$, p2% + 1))
    SELECT CASE o$
        CASE "SUMA"
            PRINT l$ + " = " + LTRIM$(STR$(a& + b&))
        CASE "RESTA"
            PRINT l$ + " = " + LTRIM$(STR$(a& - b&))
        CASE "MULT"
            PRINT l$ + " = " + LTRIM$(STR$(a& * b&))
        CASE ELSE
            PRINT "No conozco " + o$
    END SELECT
LOOP
DATA "SUMA 3 4", "RESTA 10 7", "MULT 6 7", "DIVIDE 8 2", "SUMA 1000 2345", "FIN"
''', "INSTR da la posicion del primer espacio y, empezando despues de el, la del segundo. Lo de antes del primero es la orden; VAL convierte los dos trozos de numero. SELECT CASE elige que hacer.")

# ---- 4. Cuadriculas (hacia camino mas corto, relleno de zonas y serpiente) ----
G20 = ["*....", "..*..", ".....", "*...*"]
def mina(g):
    F, C = len(g), len(g[0])
    return [''.join('*' if g[f][c] == '*' else str(sum(g[f + a][c + b] == '*' for a in (-1, 0, 1) for b in (-1, 0, 1) if 0 <= f + a < F and 0 <= c + b < C)) for c in range(C)) for f in range(F)]
ej("Buscaminas con numeros", "con el tablero de 4 filas *...., ..*.., ....., *...* (en DATA), escriba cada fila cambiando cada . por el numero de minas * que la rodean (en las 8 casillas vecinas) y dejando las *",
   mina(G20), r'''
DIM g$(1 TO 4)
FOR f% = 1 TO 4
    READ g$(f%)
NEXT
DATA "*....", "..*..", ".....", "*...*"
FOR f% = 1 TO 4
    l$ = ""
    FOR c% = 1 TO 5
        IF MID$(g$(f%), c%, 1) = "*" THEN
            l$ = l$ + "*"
        ELSE
            n% = 0
            FOR df% = -1 TO 1
                FOR dc% = -1 TO 1
                    ff% = f% + df%: cc% = c% + dc%
                    IF ff% >= 1 AND ff% <= 4 AND cc% >= 1 AND cc% <= 5 THEN
                        IF MID$(g$(ff%), cc%, 1) = "*" THEN n% = n% + 1
                    END IF
                NEXT
            NEXT
            l$ = l$ + LTRIM$(STR$(n%))
        END IF
    NEXT
    PRINT l$
NEXT
''', "Para cada casilla se miran las 9 de alrededor con dos bucles de -1 a 1. Primero se comprueba que la vecina esta dentro del tablero y SOLO DESPUES, en otro IF, se mira su contenido: AND no deja de evaluar, y g$(0) daria subindice fuera de rango.")
G21 = ["..#....", "..#.##.", "###.#..", "....#.#", ".##...#"]
def zona(g, f0, c0, ch):
    F, C = len(g), len(g[0]); v = {(f0, c0)}; p = [(f0, c0)]
    while p:
        f, c = p.pop()
        for a, b in ((-1, 0), (1, 0), (0, -1), (0, 1)):
            x, y = f + a, c + b
            if 0 <= x < F and 0 <= y < C and (x, y) not in v and g[x][y] == ch: v.add((x, y)); p.append((x, y))
    return v
ej("Tamano de una zona con pila", "con el plano de 5 filas ..#...., ..#.##., ###.#.., ....#.#, .##...# (en DATA), cuente las casillas . unidas a la de arriba a la izquierda moviendose arriba, abajo, izquierda o derecha sin pasar por #, usando una pila en matrices (sin recursividad), y escriba Casillas: N",
   f"Casillas: {len(zona(G21, 0, 0, '.'))}", r'''
DIM g$(1 TO 5), v%(1 TO 5, 1 TO 7), pf%(1 TO 40), pc%(1 TO 40), df%(1 TO 4), dc%(1 TO 4)
FOR f% = 1 TO 5
    READ g$(f%)
NEXT
FOR k% = 1 TO 4
    READ df%(k%), dc%(k%)
NEXT
DATA "..#....", "..#.##.", "###.#..", "....#.#", ".##...#"
DATA -1, 0, 1, 0, 0, -1, 0, 1
t% = 1: pf%(1) = 1: pc%(1) = 1: v%(1, 1) = 1: n% = 0
DO WHILE t% > 0
    f% = pf%(t%): c% = pc%(t%): t% = t% - 1
    n% = n% + 1
    FOR k% = 1 TO 4
        ff% = f% + df%(k%): cc% = c% + dc%(k%)
        IF ff% >= 1 AND ff% <= 5 AND cc% >= 1 AND cc% <= 7 THEN
            IF v%(ff%, cc%) = 0 AND MID$(g$(ff%), cc%, 1) = "." THEN
                v%(ff%, cc%) = 1
                t% = t% + 1: pf%(t%) = ff%: pc%(t%) = cc%
            END IF
        END IF
    NEXT
LOOP
PRINT "Casillas: " + LTRIM$(STR$(n%))
''', "La pila guarda fila y columna en dos matrices. Se saca una casilla, se cuenta y se apilan sus vecinas libres que no esten marcadas, marcandolas AL APILAR para no meter dos veces la misma. Las 4 direcciones van en DATA. La pila no puede tener mas casillas que el plano (35).")
G22 = ["##..#...", "#...#.##", "..#....#", ".###..#.", "......##"]
def islas(g):
    v = set(); n = 0
    for f in range(len(g)):
        for c in range(len(g[0])):
            if g[f][c] == '#' and (f, c) not in v: n += 1; v |= zona(g, f, c, '#')
    return n
ej("Contar islas", "con el plano de 5 filas ##..#..., #...#.##, ..#....#, .###..#., ......## (en DATA), cuente los grupos de # unidos arriba, abajo, izquierda o derecha y escriba Islas: N",
   f"Islas: {islas(G22)}", r'''
DIM g$(1 TO 5), v%(1 TO 5, 1 TO 8), pf%(1 TO 40), pc%(1 TO 40), df%(1 TO 4), dc%(1 TO 4)
FOR f% = 1 TO 5
    READ g$(f%)
NEXT
FOR k% = 1 TO 4
    READ df%(k%), dc%(k%)
NEXT
DATA "##..#...", "#...#.##", "..#....#", ".###..#.", "......##"
DATA -1, 0, 1, 0, 0, -1, 0, 1
islas% = 0
FOR f0% = 1 TO 5
    FOR c0% = 1 TO 8
        IF MID$(g$(f0%), c0%, 1) = "#" AND v%(f0%, c0%) = 0 THEN
            islas% = islas% + 1
            t% = 1: pf%(1) = f0%: pc%(1) = c0%: v%(f0%, c0%) = 1
            DO WHILE t% > 0
                f% = pf%(t%): c% = pc%(t%): t% = t% - 1
                FOR k% = 1 TO 4
                    ff% = f% + df%(k%): cc% = c% + dc%(k%)
                    IF ff% >= 1 AND ff% <= 5 AND cc% >= 1 AND cc% <= 8 THEN
                        IF v%(ff%, cc%) = 0 AND MID$(g$(ff%), cc%, 1) = "#" THEN
                            v%(ff%, cc%) = 1
                            t% = t% + 1: pf%(t%) = ff%: pc%(t%) = cc%
                        END IF
                    END IF
                NEXT
            LOOP
        END IF
    NEXT
NEXT
PRINT "Islas: " + LTRIM$(STR$(islas%))
''', "Se recorre todo el plano; cada # sin marcar empieza una isla nueva: se cuenta y se marca entera con la misma pila del relleno. Las # ya marcadas no vuelven a contar.")
G23 = ["S.#.....", ".##.###.", "....#...", ".##...#E"]
def lab(g):
    F, C = len(g), len(g[0]); s = next((f, c) for f in range(F) for c in range(C) if g[f][c] == 'S'); d = {s: 0}; q = [s]
    for f, c in q:
        for a, b in ((-1, 0), (1, 0), (0, -1), (0, 1)):
            x, y = f + a, c + b
            if 0 <= x < F and 0 <= y < C and (x, y) not in d and g[x][y] != '#': d[(x, y)] = d[(f, c)] + 1; q.append((x, y))
    return next(d[k] for k in d if g[k[0]][k[1]] == 'E')
ej("Distancia en un laberinto", "con el laberinto de 4 filas S.#....., .##.###., ....#..., .##...#E (en DATA), calcule con una cola (busqueda en anchura) el menor numero de pasos de S a E moviendose arriba, abajo, izquierda o derecha sin pasar por #, y escriba Pasos: N",
   f"Pasos: {lab(G23)}", r'''
DIM g$(1 TO 4), d%(1 TO 4, 1 TO 8), qf%(1 TO 40), qc%(1 TO 40), df%(1 TO 4), dc%(1 TO 4)
FOR f% = 1 TO 4
    READ g$(f%)
NEXT
FOR k% = 1 TO 4
    READ df%(k%), dc%(k%)
NEXT
DATA "S.#.....", ".##.###.", "....#...", ".##...#E"
DATA -1, 0, 1, 0, 0, -1, 0, 1
FOR f% = 1 TO 4
    FOR c% = 1 TO 8
        d%(f%, c%) = -1
        IF MID$(g$(f%), c%, 1) = "S" THEN qf%(1) = f%: qc%(1) = c%: d%(f%, c%) = 0
    NEXT
NEXT
cab% = 1: col% = 1: pasos% = -1
DO WHILE cab% <= col%
    f% = qf%(cab%): c% = qc%(cab%): cab% = cab% + 1
    IF MID$(g$(f%), c%, 1) = "E" THEN
        pasos% = d%(f%, c%)
        EXIT DO
    END IF
    FOR k% = 1 TO 4
        ff% = f% + df%(k%): cc% = c% + dc%(k%)
        IF ff% >= 1 AND ff% <= 4 AND cc% >= 1 AND cc% <= 8 THEN
            IF d%(ff%, cc%) = -1 AND MID$(g$(ff%), cc%, 1) <> "#" THEN
                d%(ff%, cc%) = d%(f%, c%) + 1
                col% = col% + 1: qf%(col%) = ff%: qc%(col%) = cc%
            END IF
        END IF
    NEXT
LOOP
IF pasos% >= 0 THEN PRINT "Pasos: " + LTRIM$(STR$(pasos%)) ELSE PRINT "Sin salida"
''', "Una cola (se saca por cab%, se mete por col%) recorre las casillas por orden de distancia. d% guarda la distancia de cada casilla (-1 = sin visitar); cada vecina libre recibe la de la actual + 1. La primera vez que se saca E, su distancia es la menor.")
def paseo(o):
    f = c = 1; ig = 0
    for x in o:
        a, b = {'N': (-1, 0), 'S': (1, 0), 'E': (0, 1), 'O': (0, -1)}[x]
        if 1 <= f + a <= 10 and 1 <= c + b <= 10: f += a; c += b
        else: ig += 1
    return [f"Fila {f}, columna {c}", f"Ignoradas: {ig}"]
O24 = "EEESSSOONNNNEEEEEEEEEESSSSSSSSSSSSO"
ej("Paseo por un tablero con ordenes", "en un tablero de 10x10 empiece en la fila 1, columna 1 y siga las ordenes " + O24 + " (N sube una fila, S baja, E va a la derecha, O a la izquierda); la orden que le sacaria del tablero no se hace. Escriba Fila F, columna C y en la linea siguiente Ignoradas: N",
   paseo(O24), r'''
o$ = "EEESSSOONNNNEEEEEEEEEESSSSSSSSSSSSO"
f% = 1: c% = 1: ig% = 0
FOR i% = 1 TO LEN(o$)
    nf% = f%: nc% = c%
    SELECT CASE MID$(o$, i%, 1)
        CASE "N"
            nf% = f% - 1
        CASE "S"
            nf% = f% + 1
        CASE "E"
            nc% = c% + 1
        CASE "O"
            nc% = c% - 1
    END SELECT
    IF nf% >= 1 AND nf% <= 10 AND nc% >= 1 AND nc% <= 10 THEN
        f% = nf%: c% = nc%
    ELSE
        ig% = ig% + 1
    END IF
NEXT
PRINT "Fila " + LTRIM$(STR$(f%)) + ", columna " + LTRIM$(STR$(c%))
PRINT "Ignoradas: " + LTRIM$(STR$(ig%))
''', "Se calcula la casilla nueva en nf% y nc% sin mover todavia; solo si esta dentro del tablero se mueve. Asi nunca se sale, que es lo que mata a una serpiente en una matriz.")

# ---- 5. Listas y arboles en matrices (hacia lista enlazada, arbol binario y base de datos con indice) ----
D26 = [42, 7, 19, 88, 3, 56]
ej("Lista enlazada ordenada con matrices", "meta los numeros 42, 7, 19, 88, 3 y 56 (en ese orden) en una lista enlazada ordenada hecha con dos matrices (valor y siguiente, 0 = final), sin mover nunca los numeros ya metidos; escriba la lista recorrida desde la cabeza separada por espacios y en la linea siguiente Cabeza: N (el numero de casilla donde quedo el primero)",
   [J(sorted(D26)), f"Cabeza: {D26.index(min(D26)) + 1}"], r'''
DIM v%(1 TO 10), sig%(1 TO 10)
cab% = 0
FOR n% = 1 TO 6
    READ v%(n%)
    IF cab% = 0 THEN
        sig%(n%) = 0: cab% = n%
    ELSEIF v%(n%) < v%(cab%) THEN
        sig%(n%) = cab%: cab% = n%
    ELSE
        p% = cab%
        DO WHILE sig%(p%) <> 0
            IF v%(sig%(p%)) > v%(n%) THEN EXIT DO
            p% = sig%(p%)
        LOOP
        sig%(n%) = sig%(p%): sig%(p%) = n%
    END IF
NEXT
DATA 42, 7, 19, 88, 3, 56
l$ = "": p% = cab%
DO WHILE p% <> 0
    IF l$ <> "" THEN l$ = l$ + " "
    l$ = l$ + LTRIM$(STR$(v%(p%)))
    p% = sig%(p%)
LOOP
PRINT l$
PRINT "Cabeza: " + LTRIM$(STR$(cab%))
''', "Cada numero queda en su casilla n%; lo que cambia son los enlaces. Si es menor que la cabeza, pasa a ser la cabeza. Si no, se avanza mientras el siguiente sea menor y se engancha detras. Ojo: el DO WHILE mira sig%(p%) <> 0 y el valor se mira DENTRO, porque v%(0) no existe.")
ej("Quitar un elemento de una lista enlazada", "haga una lista enlazada con matrices con 10, 20, 30, 40 y 50 (casilla i enlazada con la i + 1), quite el 30 y despues el 10 cambiando solo los enlaces, y escriba la lista recorrida desde la cabeza separada por espacios",
   "20 40 50", r'''
DIM v%(1 TO 5), sig%(1 TO 5)
FOR i% = 1 TO 5
    v%(i%) = i% * 10
    sig%(i%) = i% + 1
NEXT
sig%(5) = 0: cab% = 1
FOR k% = 1 TO 2
    READ x%
    IF v%(cab%) = x% THEN
        cab% = sig%(cab%)
    ELSE
        p% = cab%
        DO WHILE sig%(p%) <> 0
            IF v%(sig%(p%)) = x% THEN
                sig%(p%) = sig%(sig%(p%))
                EXIT DO
            END IF
            p% = sig%(p%)
        LOOP
    END IF
NEXT
DATA 30, 10
l$ = "": p% = cab%
DO WHILE p% <> 0
    IF l$ <> "" THEN l$ = l$ + " "
    l$ = l$ + LTRIM$(STR$(v%(p%)))
    p% = sig%(p%)
LOOP
PRINT l$
''', "Para quitar un elemento se busca el anterior y se le enlaza con el que va despues del quitado. Si es la cabeza, la cabeza pasa a ser el siguiente. Los datos no se mueven.")
D28 = [50, 30, 70, 20, 40, 60, 80, 35]
def arbol(d):
    t = {}
    def ins(n, x):
        if n is None: return [x, None, None]
        if x < n[0]: n[1] = ins(n[1], x)
        else: n[2] = ins(n[2], x)
        return n
    r = None
    for x in d: r = ins(r, x)
    return r
def eno(n): return [] if n is None else eno(n[1]) + [n[0]] + eno(n[2])
def pre(n): return [] if n is None else [n[0]] + pre(n[1]) + pre(n[2])
def alt(n): return 0 if n is None else 1 + max(alt(n[1]), alt(n[2]))
ARBOL = r'''
SUB Mete (x%)
    n% = n% + 1: v%(n%) = x%: iz%(n%) = 0: de%(n%) = 0
    IF n% = 1 THEN EXIT SUB
    p% = 1
    DO
        IF x% < v%(p%) THEN
            IF iz%(p%) = 0 THEN
                iz%(p%) = n%
                EXIT DO
            END IF
            p% = iz%(p%)
        ELSE
            IF de%(p%) = 0 THEN
                de%(p%) = n%
                EXIT DO
            END IF
            p% = de%(p%)
        END IF
    LOOP
END SUB
'''
ej("Arbol de busqueda recorrido en orden", "meta 50, 30, 70, 20, 40, 60, 80 y 35 en un arbol binario de busqueda hecho con matrices (valor, hijo izquierdo y derecho, 0 = no hay) y escriba En orden: con el recorrido en orden y Preorden: con el recorrido en preorden, separados por espacios",
   ["En orden: " + J(eno(arbol(D28))), "Preorden: " + J(pre(arbol(D28)))], r'''
DECLARE SUB Mete (x%)
DECLARE SUB EnOrden (i%)
DECLARE SUB PreOrden (i%)
DIM SHARED v%(1 TO 20), iz%(1 TO 20), de%(1 TO 20), n%, l$
FOR k% = 1 TO 8
    READ x%
    Mete x%
NEXT
DATA 50, 30, 70, 20, 40, 60, 80, 35
l$ = "": EnOrden 1
PRINT "En orden:" + l$
l$ = "": PreOrden 1
PRINT "Preorden:" + l$
END

SUB EnOrden (i%)
    IF i% = 0 THEN EXIT SUB
    EnOrden iz%(i%)
    l$ = l$ + " " + LTRIM$(STR$(v%(i%)))
    EnOrden de%(i%)
END SUB

SUB PreOrden (i%)
    IF i% = 0 THEN EXIT SUB
    l$ = l$ + " " + LTRIM$(STR$(v%(i%)))
    PreOrden iz%(i%)
    PreOrden de%(i%)
END SUB
''' + ARBOL, "La raiz es la casilla 1. Para meter se baja desde la raiz: a la izquierda si es menor, a la derecha si no, hasta un hueco (0) donde se engancha la casilla nueva. En orden = izquierda, nodo, derecha (sale ordenado); preorden = nodo, izquierda, derecha. La SUB recursiva para cuando recibe 0.")
D29 = [8, 4, 12, 2, 6, 10, 14, 1, 3, 15, 16]
ej("Altura de un arbol de busqueda", "defina una FUNCTION Altura% (i%) recursiva; meta 8, 4, 12, 2, 6, 10, 14, 1, 3, 15 y 16 en un arbol binario de busqueda con matrices y escriba Altura: N; despues haga otro arbol con 1, 2, 3, 4, 5 y 6 y escriba otra vez Altura: N",
   [f"Altura: {alt(arbol(D29))}", f"Altura: {alt(arbol(range(1, 7)))}"], r'''
DECLARE SUB Mete (x%)
DECLARE FUNCTION Altura% (i%)
DIM SHARED v%(1 TO 20), iz%(1 TO 20), de%(1 TO 20), n%
FOR k% = 1 TO 11
    READ x%
    Mete x%
NEXT
DATA 8, 4, 12, 2, 6, 10, 14, 1, 3, 15, 16
PRINT "Altura: " + LTRIM$(STR$(Altura%(1)))
n% = 0
FOR x% = 1 TO 6
    Mete x%
NEXT
PRINT "Altura: " + LTRIM$(STR$(Altura%(1)))
END

FUNCTION Altura% (i%)
    IF i% = 0 THEN
        Altura% = 0
    ELSE
        a% = Altura%(iz%(i%))
        b% = Altura%(de%(i%))
        IF a% > b% THEN Altura% = a% + 1 ELSE Altura% = b% + 1
    END IF
END FUNCTION
''' + ARBOL, "La altura de un arbol vacio es 0; la de un nodo, 1 mas la mayor de sus dos hijos. Para empezar otro arbol basta poner n% = 0: Mete limpia los hijos de cada casilla que reutiliza. Con los numeros ya ordenados el arbol es una linea.")
N30 = ["Marta", "Juan", "Ana", "Pedro", "Lucia"]
ej("Indice ordenado de nombres", "con los nombres Marta, Juan, Ana, Pedro y Lucia en una matriz, ordene solo una matriz de indices (sin mover los nombres) y escriba los nombres en orden alfabetico uno por linea; al final escriba Datos: y los nombres tal como estan en su matriz, separados por espacios",
   sorted(N30) + ["Datos: " + J(N30)], r'''
DIM nom$(1 TO 5), ind%(1 TO 5)
FOR i% = 1 TO 5
    READ nom$(i%)
    ind%(i%) = i%
NEXT
DATA "Marta", "Juan", "Ana", "Pedro", "Lucia"
FOR i% = 1 TO 4
    m% = i%
    FOR j% = i% + 1 TO 5
        IF nom$(ind%(j%)) < nom$(ind%(m%)) THEN m% = j%
    NEXT
    SWAP ind%(i%), ind%(m%)
NEXT
FOR i% = 1 TO 5
    PRINT nom$(ind%(i%))
NEXT
l$ = "Datos:"
FOR i% = 1 TO 5
    l$ = l$ + " " + nom$(i%)
NEXT
PRINT l$
''', "Se ordena por seleccion comparando nom$(ind%(j%)), pero lo que se intercambia es ind%. Asi el fichero de datos queda igual y el indice dice en que orden leerlo, como el indice de una base de datos.")
D31 = [3, 8, 15, 21, 34, 42, 57, 63, 78, 91]
ej("Busqueda binaria en una lista", "en la lista ordenada 3, 8, 15, 21, 34, 42, 57, 63, 78, 91 busque partiendo por la mitad 42, 3, 91 y 50, y escriba para cada uno N en la posicion P o N no esta, uno por linea",
   [f"{x} en la posicion {D31.index(x) + 1}" if x in D31 else f"{x} no esta" for x in (42, 3, 91, 50)], r'''
DIM a%(1 TO 10)
FOR i% = 1 TO 10
    READ a%(i%)
NEXT
DATA 3, 8, 15, 21, 34, 42, 57, 63, 78, 91
DATA 42, 3, 91, 50
FOR k% = 1 TO 4
    READ x%
    iz% = 1: de% = 10: p% = 0
    DO WHILE iz% <= de%
        m% = (iz% + de%) \ 2
        IF a%(m%) = x% THEN
            p% = m%
            EXIT DO
        ELSEIF a%(m%) < x% THEN
            iz% = m% + 1
        ELSE
            de% = m% - 1
        END IF
    LOOP
    IF p% > 0 THEN
        PRINT LTRIM$(STR$(x%)) + " en la posicion " + LTRIM$(STR$(p%))
    ELSE
        PRINT LTRIM$(STR$(x%)) + " no esta"
    END IF
NEXT
''', "Se mira el centro del tramo [iz%, de%]: si es mayor que lo buscado se sigue por la izquierda, si es menor por la derecha. Cuando iz% pasa a de%, no esta. Los DATA se leen en orden: primero la lista, luego lo que se busca.")

# ---- 6. Programacion dinamica (hacia cambio optimo y subsecuencia comun) ----
ej("Escalera de uno y dos peldanos", "subiendo de 1 en 1 o de 2 en 2 peldanos, escriba de cuantas formas se suben 20 peldanos y 30 peldanos con el formato 20 peldanos: N, uno por linea (guarde las formas de cada altura en una matriz LONG)",
   [f"20 peldanos: {fib(21)}", f"30 peldanos: {fib(31)}"], r'''
DIM w&(0 TO 30)
w&(0) = 1: w&(1) = 1
FOR i% = 2 TO 30
    w&(i%) = w&(i% - 1) + w&(i% - 2)
NEXT
PRINT "20 peldanos: " + LTRIM$(STR$(w&(20)))
PRINT "30 peldanos: " + LTRIM$(STR$(w&(30)))
''', "Al peldano i se llega desde el i - 1 o desde el i - 2: sus formas son la suma de las de esos dos. Se calcula de abajo arriba en una matriz, sin recursividad (la recursiva repetiria millones de cuentas).")
G33 = [".....", ".....", "..#..", ".....", "....."]
def cam(g):
    F, C = len(g), len(g[0]); w = [[0] * C for _ in range(F)]
    for f in range(F):
        for c in range(C):
            if g[f][c] == '#': continue
            w[f][c] = 1 if f == c == 0 else (w[f - 1][c] if f else 0) + (w[f][c - 1] if c else 0)
    return w[-1][-1]
ej("Caminos en una cuadricula", "en una cuadricula de 5x5 con la casilla central (fila 3, columna 3) cerrada, cuente los caminos desde la esquina de arriba a la izquierda hasta la de abajo a la derecha moviendose solo a la derecha o hacia abajo, y escriba Caminos: N",
   f"Caminos: {cam(G33)}", r'''
DIM w&(1 TO 5, 1 TO 5)
FOR f% = 1 TO 5
    FOR c% = 1 TO 5
        IF f% = 3 AND c% = 3 THEN
            w&(f%, c%) = 0
        ELSEIF f% = 1 AND c% = 1 THEN
            w&(f%, c%) = 1
        ELSE
            s& = 0
            IF f% > 1 THEN s& = s& + w&(f% - 1, c%)
            IF c% > 1 THEN s& = s& + w&(f%, c% - 1)
            w&(f%, c%) = s&
        END IF
    NEXT
NEXT
PRINT "Caminos: " + LTRIM$(STR$(w&(5, 5)))
''', "A cada casilla se llega desde la de arriba o la de la izquierda: sus caminos son la suma de los de esas dos (las que existan: f% > 1 y c% > 1 se miran en IF aparte). La casilla cerrada tiene 0.")
IT = [(2, 3), (3, 4), (4, 5), (5, 6), (9, 10)]
def mochila(it, cap):
    b = [0] * (cap + 1)
    for p, v in it:
        for c in range(cap, p - 1, -1): b[c] = max(b[c], b[c - p] + v)
    return b[cap]
ej("Mochila de capacidad diez", "con objetos de peso y valor (2, 3), (3, 4), (4, 5), (5, 6) y (9, 10), cada uno se puede llevar una vez como mucho; escriba Mejor valor: N para una mochila que aguanta peso 10",
   f"Mejor valor: {mochila(IT, 10)}", r'''
DIM b%(0 TO 10)
FOR k% = 1 TO 5
    READ p%, v%
    FOR c% = 10 TO p% STEP -1
        IF b%(c% - p%) + v% > b%(c%) THEN b%(c%) = b%(c% - p%) + v%
    NEXT
NEXT
DATA 2, 3, 3, 4, 4, 5, 5, 6, 9, 10
PRINT "Mejor valor: " + LTRIM$(STR$(b%(10)))
''', "b%(c) es el mejor valor con peso c usando los objetos vistos. Con cada objeto se recorre c de mayor a menor (asi no se usa dos veces el mismo) y se mira si meterlo mejora: b%(c - p) + v.")
def edi(a, b):
    d = [[0] * (len(b) + 1) for _ in range(len(a) + 1)]
    for i in range(len(a) + 1):
        for j in range(len(b) + 1):
            d[i][j] = i + j if not i or not j else min(d[i - 1][j] + 1, d[i][j - 1] + 1, d[i - 1][j - 1] + (a[i - 1] != b[j - 1]))
    return d[-1][-1]
P35 = [("GATO", "PATOS"), ("CASA", "CALLE"), ("SABADO", "DOMINGO")]
ej("Distancia de edicion", "defina una FUNCTION Edicion% (a$, b$) que diga cuantos cambios de una letra (poner, quitar o cambiar) hacen falta para pasar de una palabra a otra, y escriba GATO PATOS N, CASA CALLE N y SABADO DOMINGO N, uno por linea",
   [f"{a} {b} {edi(a, b)}" for a, b in P35], r'''
DECLARE FUNCTION Edicion% (a$, b$)
DIM SHARED d%(0 TO 20, 0 TO 20)
FOR k% = 1 TO 3
    READ a$, b$
    PRINT a$ + " " + b$ + " " + LTRIM$(STR$(Edicion%(a$, b$)))
NEXT
DATA "GATO", "PATOS", "CASA", "CALLE", "SABADO", "DOMINGO"
END

FUNCTION Edicion% (a$, b$)
    FOR i% = 0 TO LEN(a$)
        d%(i%, 0) = i%
    NEXT
    FOR j% = 0 TO LEN(b$)
        d%(0, j%) = j%
    NEXT
    FOR i% = 1 TO LEN(a$)
        FOR j% = 1 TO LEN(b$)
            m% = d%(i% - 1, j%) + 1
            IF d%(i%, j% - 1) + 1 < m% THEN m% = d%(i%, j% - 1) + 1
            IF MID$(a$, i%, 1) = MID$(b$, j%, 1) THEN x% = 0 ELSE x% = 1
            IF d%(i% - 1, j% - 1) + x% < m% THEN m% = d%(i% - 1, j% - 1) + x%
            d%(i%, j%) = m%
        NEXT
    NEXT
    Edicion% = d%(LEN(a$), LEN(b$))
END FUNCTION
''', "d%(i, j) = cambios para pasar las i primeras letras de a$ a las j primeras de b$. La fila y columna 0 son poner o quitar todo. Cada casilla es la menor de: quitar (arriba + 1), poner (izquierda + 1) o cambiar (diagonal + 0 si las letras son iguales, + 1 si no).")
D36 = [-2, 1, -3, 4, -1, 2, 1, -5, 4]
def kad(a):
    best = (a[0], 0, 0)
    for i in range(len(a)):
        for j in range(i, len(a)):
            s = sum(a[i:j + 1])
            if s > best[0]: best = (s, i, j)
    return f"Suma {best[0]} de la posicion {best[1] + 1} a la {best[2] + 1}"
ej("Tramo de suma maxima", "en la lista -2, 1, -3, 4, -1, 2, 1, -5, 4 busque con un solo recorrido el tramo seguido de suma mayor y escriba Suma S de la posicion I a la F",
   kad(D36), r'''
DIM a%(1 TO 9)
FOR i% = 1 TO 9
    READ a%(i%)
NEXT
DATA -2, 1, -3, 4, -1, 2, 1, -5, 4
mejor% = a%(1): mi% = 1: mf% = 1
s% = 0: ini% = 1
FOR i% = 1 TO 9
    IF s% <= 0 THEN
        s% = a%(i%): ini% = i%
    ELSE
        s% = s% + a%(i%)
    END IF
    IF s% > mejor% THEN
        mejor% = s%: mi% = ini%: mf% = i%
    END IF
NEXT
PRINT "Suma " + LTRIM$(STR$(mejor%)) + " de la posicion " + LTRIM$(STR$(mi%)) + " a la " + LTRIM$(STR$(mf%))
''', "s% es la mejor suma de un tramo que acaba en i. Si lo que se lleva no es positivo, conviene empezar de nuevo en i. Cada vez que s% supera al mejor se apuntan el principio y el final.")
def formas(t, mon):
    w = [1] + [0] * t
    for m in mon:
        for c in range(m, t + 1): w[c] += w[c - m]
    return w[t]
ej("Formas de pagar cincuenta", "con monedas de 1, 2, 5, 10 y 20 (todas las que hagan falta de cada una), escriba de cuantas formas distintas se pagan 50 sin importar el orden de las monedas, con el formato Formas: N",
   f"Formas: {formas(50, (1, 2, 5, 10, 20))}", r'''
DIM w&(0 TO 50)
w&(0) = 1
FOR k% = 1 TO 5
    READ m%
    FOR c% = m% TO 50
        w&(c%) = w&(c%) + w&(c% - m%)
    NEXT
NEXT
DATA 1, 2, 5, 10, 20
PRINT "Formas: " + LTRIM$(STR$(w&(50)))
''', "w&(c) cuenta las formas de pagar c con las monedas vistas. Moneda a moneda, cada cantidad suma las formas de pagar c - m (y poner una moneda m mas). Ir moneda a moneda, por fuera, hace que 1+2 y 2+1 cuenten una sola vez.")

# ---- 7. Contra los fallos de siempre ----
ej("Matrices que empiezan en cero", "declare a(0 TO 4) y b(1 TO 5) con 10, 20, 30, 40 y 50 y escriba para cada una una linea como a: 0 a 4, suma 150 usando LBOUND y UBOUND para recorrerla",
   ["a: 0 a 4, suma 150", "b: 1 a 5, suma 150"], r'''
DIM a%(0 TO 4), b%(1 TO 5)
FOR i% = 0 TO 4
    a%(i%) = (i% + 1) * 10
    b%(i% + 1) = (i% + 1) * 10
NEXT
s% = 0
FOR i% = LBOUND(a%) TO UBOUND(a%)
    s% = s% + a%(i%)
NEXT
PRINT "a: " + LTRIM$(STR$(LBOUND(a%))) + " a " + LTRIM$(STR$(UBOUND(a%))) + ", suma " + LTRIM$(STR$(s%))
s% = 0
FOR i% = LBOUND(b%) TO UBOUND(b%)
    s% = s% + b%(i%)
NEXT
PRINT "b: " + LTRIM$(STR$(LBOUND(b%))) + " a " + LTRIM$(STR$(UBOUND(b%))) + ", suma " + LTRIM$(STR$(s%))
''', "DIM x(5) son 6 casillas, de 0 a 5; DIM x(1 TO 5) son 5. Recorrer de LBOUND a UBOUND nunca se sale, empiece donde empiece la matriz.")
ej("Buscar sin salirse de la matriz", "en la lista 12, 45, 7, 33, 61 y 28 busque el primer numero mayor que 50 y el primero mayor que 70 con un bucle que nunca lea fuera de la matriz, y escriba Mayor que 50: 61 en la posicion 5 o Mayor que 70: ninguno, uno por linea",
   ["Mayor que 50: 61 en la posicion 5", "Mayor que 70: ninguno"], r'''
DIM a%(1 TO 6)
FOR i% = 1 TO 6
    READ a%(i%)
NEXT
DATA 12, 45, 7, 33, 61, 28
DATA 50, 70
FOR k% = 1 TO 2
    READ lim%
    i% = 1: hallado% = 0
    DO WHILE i% <= 6 AND hallado% = 0
        IF a%(i%) > lim% THEN hallado% = i% ELSE i% = i% + 1
    LOOP
    IF hallado% > 0 THEN
        PRINT "Mayor que " + LTRIM$(STR$(lim%)) + ": " + LTRIM$(STR$(a%(hallado%))) + " en la posicion " + LTRIM$(STR$(hallado%))
    ELSE
        PRINT "Mayor que " + LTRIM$(STR$(lim%)) + ": ninguno"
    END IF
NEXT
''', "DO WHILE i% <= 6 AND a%(i%) <= lim% falla: QBasic calcula las dos partes aunque la primera sea falsa, y a%(7) esta fuera de rango. La condicion del bucle solo mira i% y una bandera; el valor se mira dentro, cuando i% ya es seguro.")
ej("Funcion que repite una cadena", "defina una FUNCTION Repite$ (t$, n%) que devuelva t$ escrita n% veces seguidas y escriba en una linea Repite$(\"ab\", 3), Repite$(\"-\", 10) y Repite$(\"x\", 0) separados por |",
   "ababab|----------|", r'''
DECLARE FUNCTION Repite$ (t$, n%)
PRINT Repite$("ab", 3) + "|" + Repite$("-", 10) + "|" + Repite$("x", 0)
END

FUNCTION Repite$ (t$, n%)
    r$ = ""
    FOR i% = 1 TO n%
        r$ = r$ + t$
    NEXT
    Repite$ = r$
END FUNCTION
''', "El resultado se junta en una variable local r$ y al final se da a la funcion: Repite$ = r$. Dentro de la funcion no se usa Repite$ como variable (seria llamarla otra vez). Con n% = 0 el FOR no da ninguna vuelta y devuelve \"\".")
D41 = [3, 1, 4, 1, 5, 9, 2, 6]
ej("SUB que da la vuelta a una matriz", "defina una SUB Vuelta (m%(), n%) que ponga al reves los n% primeros elementos de una matriz sin usar otra matriz; llamela con 3, 1, 4, 1, 5, 9, 2, 6 y escriba el resultado separado por espacios",
   J(D41[::-1]), r'''
DECLARE SUB Vuelta (m%(), n%)
DIM a%(1 TO 8)
FOR i% = 1 TO 8
    READ a%(i%)
NEXT
DATA 3, 1, 4, 1, 5, 9, 2, 6
Vuelta a%(), 8
l$ = ""
FOR i% = 1 TO 8
    IF l$ <> "" THEN l$ = l$ + " "
    l$ = l$ + LTRIM$(STR$(a%(i%)))
NEXT
PRINT l$
END

SUB Vuelta (m%(), n%)
    FOR i% = 1 TO n% \ 2
        SWAP m%(i%), m%(n% + 1 - i%)
    NEXT
END SUB
''', "La matriz se pasa con parentesis vacios (a%()) y la SUB la cambia de verdad. Se cambia el primero con el ultimo, el segundo con el penultimo... hasta la mitad; si se llega al final, se le daria la vuelta dos veces.")
def rom(s):
    v = {'I': 1, 'V': 5, 'X': 10, 'L': 50, 'C': 100, 'D': 500, 'M': 1000}; t = 0
    for i, c in enumerate(s): t += -v[c] if i + 1 < len(s) and v[c] < v[s[i + 1]] else v[c]
    return t
ej("De romano a decimal", "defina una FUNCTION Romano% (r$) que pase un numero romano a decimal y escriba MCMXCIV = N, XLII = N y MMXXVI = N, uno por linea",
   [f"{r} = {rom(r)}" for r in ("MCMXCIV", "XLII", "MMXXVI")], r'''
DECLARE FUNCTION Romano% (r$)
DECLARE FUNCTION Valor% (c$)
FOR k% = 1 TO 3
    READ r$
    PRINT r$ + " = " + LTRIM$(STR$(Romano%(r$)))
NEXT
DATA "MCMXCIV", "XLII", "MMXXVI"
END

FUNCTION Valor% (c$)
    Valor% = 0
    SELECT CASE c$
        CASE "I"
            Valor% = 1
        CASE "V"
            Valor% = 5
        CASE "X"
            Valor% = 10
        CASE "L"
            Valor% = 50
        CASE "C"
            Valor% = 100
        CASE "D"
            Valor% = 500
        CASE "M"
            Valor% = 1000
    END SELECT
END FUNCTION

FUNCTION Romano% (r$)
    t% = 0
    FOR i% = 1 TO LEN(r$)
        v% = Valor%(MID$(r$, i%, 1))
        IF i% < LEN(r$) THEN
            IF v% < Valor%(MID$(r$, i% + 1, 1)) THEN v% = -v%
        END IF
        t% = t% + v%
    NEXT
    Romano% = t%
END FUNCTION
''', "Cada letra suma su valor, salvo si la siguiente vale mas: entonces resta (CM = 900). La siguiente solo se mira si existe (i% < LEN), en un IF aparte.")
D43 = [38, 27, 43, 3, 9, 82, 10]
ej("Ordenar por mezcla", "ordene 38, 27, 43, 3, 9, 82 y 10 con una SUB recursiva que parta la lista en dos mitades, ordene cada una y las mezcle, y escriba el resultado separado por espacios",
   J(sorted(D43)), r'''
DECLARE SUB Ordena (iz%, de%)
DIM SHARED a%(1 TO 7), t%(1 TO 7)
FOR i% = 1 TO 7
    READ a%(i%)
NEXT
DATA 38, 27, 43, 3, 9, 82, 10
Ordena 1, 7
l$ = ""
FOR i% = 1 TO 7
    IF l$ <> "" THEN l$ = l$ + " "
    l$ = l$ + LTRIM$(STR$(a%(i%)))
NEXT
PRINT l$
END

SUB Ordena (iz%, de%)
    IF iz% >= de% THEN EXIT SUB
    m% = (iz% + de%) \ 2
    Ordena iz%, m%
    Ordena m% + 1, de%
    i% = iz%: j% = m% + 1: k% = iz%
    DO WHILE i% <= m% OR j% <= de%
        usa% = 0
        IF j% > de% THEN
            usa% = 1
        ELSEIF i% <= m% THEN
            IF a%(i%) <= a%(j%) THEN usa% = 1
        END IF
        IF usa% = 1 THEN
            t%(k%) = a%(i%): i% = i% + 1
        ELSE
            t%(k%) = a%(j%): j% = j% + 1
        END IF
        k% = k% + 1
    LOOP
    FOR k% = iz% TO de%
        a%(k%) = t%(k%)
    NEXT
END SUB
''', "Un tramo de uno ya esta ordenado. Si no, se ordena cada mitad y se mezclan: se toma el menor de los dos primeros que quedan. Para no leer fuera de una mitad acabada, primero se mira si j% ya paso de de% y, solo si i% sigue dentro, se comparan a%(i%) y a%(j%).")
D44 = [1, 2, 3, 5, 4, 6, 7]
def burb(a):
    a = a[:]; p = 0
    while True:
        p += 1; c = False
        for i in range(len(a) - p):
            if a[i] > a[i + 1]: a[i], a[i + 1] = a[i + 1], a[i]; c = True
        if not c: return [J(a), f"Pasadas: {p}"]
ej("Burbuja que para antes", "ordene 1, 2, 3, 5, 4, 6 y 7 con el metodo de la burbuja parando en cuanto una pasada no cambie nada; escriba la lista ordenada separada por espacios y en la linea siguiente Pasadas: N contando tambien la ultima, la que no cambia nada",
   burb(D44), r'''
DIM a%(1 TO 7)
FOR i% = 1 TO 7
    READ a%(i%)
NEXT
DATA 1, 2, 3, 5, 4, 6, 7
p% = 0
DO
    p% = p% + 1
    cambio% = 0
    FOR i% = 1 TO 7 - p%
        IF a%(i%) > a%(i% + 1) THEN
            SWAP a%(i%), a%(i% + 1)
            cambio% = 1
        END IF
    NEXT
LOOP WHILE cambio% = 1
l$ = ""
FOR i% = 1 TO 7
    IF l$ <> "" THEN l$ = l$ + " "
    l$ = l$ + LTRIM$(STR$(a%(i%)))
NEXT
PRINT l$
PRINT "Pasadas: " + LTRIM$(STR$(p%))
''', "Tras cada pasada el mayor que queda ya esta al final, asi que la pasada p% llega hasta 7 - p%: i% + 1 nunca pasa de 7. Una bandera dice si hubo cambio; si no, ya esta ordenada.")

# ---- comprobacion, igual que en el nivel 12 ----
def run(sol):
    with tempfile.TemporaryDirectory() as d:
        f = Path(d) / 'p.bas'; f.write_bytes(sol.replace('\n', '\r\n').encode('ascii')); os.makedirs(Path(d) / 'IA/Lab')
        r = subprocess.run([str(CORRER), str(f)], capture_output=True, cwd=d, timeout=30)
        resto = [x.name for x in (Path(d) / 'IA/Lab').iterdir()]
        return r.returncode, r.stdout.decode('latin-1').replace('\r', ''), resto
clave = lambda t: re.sub('[^a-z0-9]', '_', t.lower())
viejos = {clave(l.split('\t')[0]) for f in (R / 'salida').glob('*.txt') if f.name.startswith(('ejercicios', 'programas_')) and f.name != 'ejercicios13.txt'
          for l in f.read_text('utf-8').split('\n') if '\t' in l}
mal = 0; vistos = set()
for t, k, w, s, i in E:
    T = clave('Programa QBASIC: ' + t); c, out, resto = run(s)
    e = [x for x, v in (('titulo repetido', T in viejos or T in vistos), ('titulo largo', len(T) > 63), ('codigo %d' % c, c), ('salida', w not in out),
         ('sobra', out.strip() != w.strip()), ('texto largo', len(w) > 290 or len(out) > 1000), ('deja archivos', resto), ('no ascii', not (t + k + w + i).isascii()), ('tab', '\t' in k + w)) if v]
    vistos.add(T)
    if e: mal += 1; print('MAL', t, e, repr(out[:300]), 'se esperaba', repr(w[:300]))
print(len(E), 'ejercicios,', mal, 'mal')
if not mal:
    o = R / 'salida/ejercicios13.txt'
    o.write_bytes(''.join('Programa QBASIC: %s\t%s\t%s\n' % (t, k, w.replace('\n', '\\n')) for t, k, w, s, i in E).encode())
    a = R / 'salida/apuntes_ejercicios13.txt'
    a.write_bytes(''.join('\x01Apunte: Programa QBASIC: %s (en QBasic)\tprofesor\nIdea: %s\n```qbasic\n%s\n```\n' % (t, i, s) for t, k, w, s, i in E).encode())
    print(o.stat().st_size, a.stat().st_size)
