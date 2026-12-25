# Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
# Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
# Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
# Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE.
# Nivel 14: QBASIC (2026-12-24, con el si del usuario): pasos cortos hacia los 14 que a coder no le salen (camino mas corto, sudoku,
# factorial, fichas con indice, relleno, serpiente, cambio, subsecuencia, lista y arbol con matrices, interprete) y contra los fallos de
# su registro: POS y TAB como variables, parentesis vacios al llamar a una SUB, archivo ya abierto, subindice 0. Comprobado como el 13.
import os, re, subprocess, tempfile
from math import factorial, comb
from collections import deque
from pathlib import Path
R = Path(__file__).resolve().parent
CORRER = R.parent / 'modulos/qbasic/prueba/correr.exe'
E = []
def ej(t, task, want, sol, idea): E.append((t, task, want if isinstance(want, str) else '\n'.join(map(str, want)), sol.strip('\n'), idea))
def J(x, s=' '): return s.join(map(str, x))

# ---- 1. SUB, FUNCTION y nombres ----
ej("Llamar a tres SUB sin parentesis", "haga tres SUB sin parametros (Saluda, Trabaja y Adios) que escriban Hola, Trabajo y Adios, y llamelas en ese orden", ["Hola", "Trabajo", "Adios"], r'''
DECLARE SUB Saluda ()
DECLARE SUB Trabaja ()
DECLARE SUB Adios ()
Saluda
Trabaja
Adios
END

SUB Saluda
    PRINT "Hola"
END SUB
SUB Trabaja
    PRINT "Trabajo"
END SUB
SUB Adios
    PRINT "Adios"
END SUB
''', "Una SUB se llama solo con su nombre: Saluda. Saluda() con parentesis vacios da error de sintaxis. Con parametros tampoco lleva parentesis: Suma 2, 3 (o CALL Suma(2, 3)).")
ej("Contador compartido por dos SUB", "use una variable compartida con DIM SHARED, sume 5 con la SUB Mete y reste 2 con la SUB Saca, llame Mete, Mete, Saca y escriba Quedan: 8", "Quedan: 8", r'''
DECLARE SUB Mete ()
DECLARE SUB Saca ()
DIM SHARED cuenta%
Mete
Mete
Saca
PRINT "Quedan: " + LTRIM$(STR$(cuenta%))
END

SUB Mete
    cuenta% = cuenta% + 5
END SUB
SUB Saca
    cuenta% = cuenta% - 2
END SUB
''', "Sin DIM SHARED cada SUB tendria su propia cuenta% a cero. Se escribe DIM SHARED nombre arriba, sin dar valor en la misma linea (DIM x = 5 no existe en QBasic).")
ej("Punto que se mueve con sitio", "guarde en la variable compartida sitio% (POS es palabra de QBasic y no vale) la posicion en el texto CASA y escriba cada letra en una linea con su posicion: 1 C, 2 A...", [f"{i+1} {c}" for i, c in enumerate("CASA")], r'''
texto$ = "CASA"
FOR sitio% = 1 TO LEN(texto$)
    PRINT LTRIM$(STR$(sitio%)) + " " + MID$(texto$, sitio%, 1)
NEXT sitio%
''', "POS, TAB, VAL, LEN, NAME, KEY, LINE, BASE, COLOR y DATA son palabras de QBasic: usarlas como variable da error de sintaxis. Mejor sitio%, tablero%, valor%.")
ej("Funcion que dice si cabe", "haga una FUNCTION Cabe% (f%, c%) que devuelva 1 si la casilla esta en un tablero de 5x5 (de 1 a 5) y 0 si no, y escriba en una linea separados por espacios los resultados de (1,1), (0,3), (5,5) y (6,2)", "1 0 1 0", r'''
DECLARE FUNCTION Cabe% (f%, c%)
PRINT LTRIM$(STR$(Cabe%(1, 1))) + " " + LTRIM$(STR$(Cabe%(0, 3))) + " " + LTRIM$(STR$(Cabe%(5, 5))) + " " + LTRIM$(STR$(Cabe%(6, 2)))
END

FUNCTION Cabe% (f%, c%)
    r% = 0
    IF f% >= 1 AND f% <= 5 AND c% >= 1 AND c% <= 5 THEN r% = 1
    Cabe% = r%
END FUNCTION
''', "Una FUNCTION devuelve su valor dandoselo a su propio nombre (Cabe% = r%), nunca con RETURN. Se usa antes de leer una matriz: primero IF Cabe%(f%, c%) = 1 THEN y dentro otro IF con la casilla, porque AND evalua siempre los dos lados.")

# ---- 2. Una cifra en cada elemento (hacia el factorial) ----
CIF = r'''
DIM d%(1 TO %M%)
n% = 1
d%(1) = 1
FOR k% = 2 TO %K%
    lleva% = 0
    FOR i% = 1 TO n%
        v% = d%(i%) * %F% + lleva%
        d%(i%) = v% MOD 10
        lleva% = v% \ 10
    NEXT i%
    DO WHILE lleva% > 0
        n% = n% + 1
        d%(n%) = lleva% MOD 10
        lleva% = lleva% \ 10
    LOOP
NEXT k%
l$ = ""
FOR i% = n% TO 1 STEP -1
    l$ = l$ + LTRIM$(STR$(d%(i%)))
NEXT i%
PRINT l$
'''
def cif(m, k, f): return CIF.replace('%M%', str(m)).replace('%K%', str(k)).replace('%F%', f)
ej("Cifras de un numero en una matriz", "guarde las cifras de 90817 en una matriz con la de las unidades en el elemento 1 y escribalas en una linea de la 1 a la ultima separadas por espacios, y en otra Cifras: 5", ["7 1 8 0 9", "Cifras: 5"], r'''
DIM d%(1 TO 10)
x& = 90817
n% = 0
DO WHILE x& > 0
    n% = n% + 1
    d%(n%) = x& MOD 10
    x& = x& \ 10
LOOP
l$ = ""
FOR i% = 1 TO n%
    IF i% > 1 THEN l$ = l$ + " "
    l$ = l$ + LTRIM$(STR$(d%(i%)))
NEXT i%
PRINT l$
PRINT "Cifras: " + LTRIM$(STR$(n%))
''', "x& MOD 10 es la ultima cifra y x& \\ 10 quita esa cifra. 90817 no cabe en un entero de % (tope 32767): hace falta &.")
ej("Multiplicar cifras guardadas en una matriz", "guarde 987654 con una cifra en cada elemento de una matriz (unidades primero), multipliquelo por 7 llevando el acarreo y escriba el resultado", str(987654 * 7), r'''
DIM d%(1 TO 20)
a$ = "987654"
n% = LEN(a$)
FOR i% = 1 TO n%
    d%(i%) = VAL(MID$(a$, n% + 1 - i%, 1))
NEXT i%
lleva% = 0
FOR i% = 1 TO n%
    v% = d%(i%) * 7 + lleva%
    d%(i%) = v% MOD 10
    lleva% = v% \ 10
NEXT i%
DO WHILE lleva% > 0
    n% = n% + 1
    d%(n%) = lleva% MOD 10
    lleva% = lleva% \ 10
LOOP
l$ = ""
FOR i% = n% TO 1 STEP -1
    l$ = l$ + LTRIM$(STR$(d%(i%)))
NEXT i%
PRINT l$
''', "Primero se calcula v% = cifra * 7 + lleva% y SOLO despues se cambian la cifra (v% MOD 10) y el acarreo (v% \\ 10): si se cambia una antes, la otra sale mal.")
ej("Factorial de quince con cifras", "calcule el factorial de 15 con una cifra en cada elemento de una matriz y escribalo", str(factorial(15)), cif(40, 15, 'k%'), "Se empieza con el numero 1 (n% = 1 cifra) y se multiplica todo por 2, por 3... hasta 15. El acarreo puede tener varias cifras: se mete cifra a cifra en elementos nuevos con un DO WHILE.")
ej("Factorial de veinte con cifras", "calcule el factorial de 20 con una cifra en cada elemento de una matriz y escribalo", str(factorial(20)), cif(40, 20, 'k%'), "El mismo programa que con 15: solo cambia el tope del bucle. La matriz ha de tener sitio de sobra (40 cifras) y cada resultado se escribe de la ultima cifra a la primera.")
ej("Tres elevado a cuarenta con cifras", "calcule 3 elevado a 40 con una cifra en cada elemento de una matriz y escribalo", str(3 ** 40), cif(40, 41, '3'), "Es multiplicar 40 veces por 3 un numero guardado en cifras que empieza en 1. Aqui k% va de 2 a 41, que son 40 vueltas.")
ej("Sumar dos matrices de cifras", "sume 99999999999 y 1234567890123 guardando las cifras de cada uno en una matriz y escriba la suma", str(99999999999 + 1234567890123), r'''
DIM a%(1 TO 30), b%(1 TO 30)
x$ = "99999999999"
y$ = "1234567890123"
FOR i% = 1 TO LEN(x$)
    a%(i%) = VAL(MID$(x$, LEN(x$) + 1 - i%, 1))
NEXT i%
FOR i% = 1 TO LEN(y$)
    b%(i%) = VAL(MID$(y$, LEN(y$) + 1 - i%, 1))
NEXT i%
lleva% = 0
r$ = ""
FOR i% = 1 TO 14
    v% = a%(i%) + b%(i%) + lleva%
    r$ = LTRIM$(STR$(v% MOD 10)) + r$
    lleva% = v% \ 10
NEXT i%
DO WHILE LEN(r$) > 1 AND LEFT$(r$, 1) = "0"
    r$ = MID$(r$, 2)
LOOP
PRINT r$
''', "Con las unidades en el elemento 1 las cifras quedan alineadas solas y las que faltan valen 0. Al final se quitan los ceros de delante.")

# ---- 3. Colas y laberintos (hacia el camino mas corto) ----
def pasos(L):
    p = {c: (f, k) for f, l in enumerate(L) for k, c in enumerate(l) if c in 'SE'}; q = deque([p['S']]); D = {p['S']: 0}
    while q:
        f, c = q.popleft()
        for a, b in ((f-1, c), (f+1, c), (f, c-1), (f, c+1)):
            if 0 <= a < len(L) and 0 <= b < len(L[0]) and L[a][b] != '#' and (a, b) not in D: D[a, b] = D[f, c] + 1; q.append((a, b))
    return D.get(p['E']), len(D)
ej("Cola con dos matrices", "guarde en una cola hecha con dos matrices (fila y columna) las casillas (1,2), (3,4) y (5,6), saque la primera, meta la (7,8) y escriba las que quedan, una por linea, como 3,4", ["3,4", "5,6", "7,8"], r'''
DIM colaF%(1 TO 10), colaC%(1 TO 10)
prim% = 1
ult% = 0
FOR i% = 1 TO 3
    ult% = ult% + 1
    READ colaF%(ult%), colaC%(ult%)
NEXT i%
DATA 1, 2, 3, 4, 5, 6
prim% = prim% + 1
ult% = ult% + 1
colaF%(ult%) = 7
colaC%(ult%) = 8
FOR i% = prim% TO ult%
    PRINT LTRIM$(STR$(colaF%(i%))) + "," + LTRIM$(STR$(colaC%(i%)))
NEXT i%
''', "Meter es sumar 1 a ult% y guardar ahi; sacar es leer en prim% y sumarle 1. La cola esta vacia cuando prim% > ult%.")
ej("Vecinas de una casilla", "en un tablero de 3x3 escriba para las casillas (1,1), (2,2) y (3,2) cuantas vecinas tienen arriba, abajo, a la izquierda y a la derecha, en una linea separadas por espacios", "2 4 3", r'''
DIM df%(1 TO 4), dc%(1 TO 4)
FOR i% = 1 TO 4
    READ df%(i%), dc%(i%)
NEXT i%
DATA -1, 0, 1, 0, 0, -1, 0, 1
l$ = ""
FOR k% = 1 TO 3
    READ f%, c%
    n% = 0
    FOR i% = 1 TO 4
        nf% = f% + df%(i%)
        nc% = c% + dc%(i%)
        IF nf% >= 1 AND nf% <= 3 AND nc% >= 1 AND nc% <= 3 THEN n% = n% + 1
    NEXT i%
    IF k% > 1 THEN l$ = l$ + " "
    l$ = l$ + LTRIM$(STR$(n%))
NEXT k%
DATA 1, 1, 2, 2, 3, 2
PRINT l$
''', "Los cuatro movimientos van en dos matrices (fila y columna): -1,0 arriba; 1,0 abajo; 0,-1 izquierda; 0,1 derecha. Un solo bucle prueba los cuatro.")
ej("Leer un laberinto de DATA", 'lea con READ las 3 filas "S.#", ".#E", "..." en una matriz de cadenas y escriba donde estan S y E con el formato S en 1,1 y E en 2,3, en dos lineas', ["S en 1,1", "E en 2,3"], r'''
DIM lab$(1 TO 3)
FOR f% = 1 TO 3
    READ lab$(f%)
NEXT f%
DATA "S.#", ".#E", "..."
FOR f% = 1 TO 3
    FOR c% = 1 TO 3
        x$ = MID$(lab$(f%), c%, 1)
        IF x$ = "S" OR x$ = "E" THEN PRINT x$ + " en " + LTRIM$(STR$(f%)) + "," + LTRIM$(STR$(c%))
    NEXT c%
NEXT f%
''', "Una fila entera por cadena y entre comillas en DATA. La casilla (f%, c%) es MID$(lab$(f%), c%, 1).")
LAB = r'''
DIM lab$(1 TO %N%), dist%(1 TO %N%, 1 TO %N%), colaF%(1 TO 50), colaC%(1 TO 50), df%(1 TO 4), dc%(1 TO 4)
FOR i% = 1 TO 4
    READ df%(i%), dc%(i%)
NEXT i%
DATA -1, 0, 1, 0, 0, -1, 0, 1
FOR f% = 1 TO %N%
    READ lab$(f%)
    FOR c% = 1 TO %N%
        IF MID$(lab$(f%), c%, 1) = "S" THEN colaF%(1) = f%: colaC%(1) = c%
        IF MID$(lab$(f%), c%, 1) = "E" THEN ef% = f%: ec% = c%
    NEXT c%
NEXT f%
DATA %D%
dist%(colaF%(1), colaC%(1)) = 1
prim% = 1
ult% = 1
DO WHILE prim% <= ult%
    f% = colaF%(prim%)
    c% = colaC%(prim%)
    prim% = prim% + 1
    FOR i% = 1 TO 4
        nf% = f% + df%(i%)
        nc% = c% + dc%(i%)
        IF nf% >= 1 AND nf% <= %N% AND nc% >= 1 AND nc% <= %N% THEN
            IF MID$(lab$(nf%), nc%, 1) <> "#" AND dist%(nf%, nc%) = 0 THEN
                dist%(nf%, nc%) = dist%(f%, c%) + 1
                ult% = ult% + 1
                colaF%(ult%) = nf%
                colaC%(ult%) = nc%
            END IF
        END IF
    NEXT i%
LOOP
PRINT %P%
'''
def lab(L, p): return LAB.replace('%N%', str(len(L))).replace('%D%', ', '.join(f'"{l}"' for l in L)).replace('%P%', p)
L1 = ["S.#", ".#.", "..E"]; L2 = ["S...", "##.#", "E..#", ".#.."]
ej("Pasos en un laberinto de tres", f'en el laberinto de 3 filas {", ".join(chr(34)+l+chr(34) for l in L1)} (# es pared) busque con una cola los pasos minimos de S a E y escriba Pasos: N', f"Pasos: {pasos(L1)[0]}", lab(L1, '"Pasos: " + LTRIM$(STR$(dist%(ef%, ec%) - 1))'), "dist% guarda la distancia + 1, asi 0 significa sin visitar. Cada casilla sacada de la cola mete sus vecinas libres con un paso mas. Los limites van en un IF y la pared en otro IF dentro.")
ej("Pasos en un laberinto de cuatro", f'en el laberinto de 4 filas {", ".join(chr(34)+l+chr(34) for l in L2)} (# es pared) busque con una cola los pasos minimos de S a E y escriba Pasos: N', f"Pasos: {pasos(L2)[0]}", lab(L2, '"Pasos: " + LTRIM$(STR$(dist%(ef%, ec%) - 1))'), "Busqueda en anchura: la primera vez que se llega a una casilla es por el camino mas corto, por eso no se vuelve a meter una casilla con dist% distinto de 0.")
ej("Casillas alcanzables desde la salida", f'en el laberinto de 4 filas {", ".join(chr(34)+l+chr(34) for l in ["S.#.", ".##.", "..#E", "#.#."])} (# es pared) cuente con una cola a cuantas casillas se llega desde S contando la propia S y escriba Llega a: N', f"Llega a: {pasos(["S.#.", ".##.", "..#E", "#.#."])[1]}", lab(["S.#.", ".##.", "..#E", "#.#."], '"Llega a: " + LTRIM$(STR$(ult%))'), "Al acabar, ult% es cuantas casillas se han metido en la cola: cada una entra una sola vez porque se marca en dist% al meterla.")

# ---- 4. Vuelta atras (hacia el sudoku) ----
ej("Numero libre en una fila", "la fila de un sudoku de 4 es 1 0 3 0 (0 es vacio): escriba en una linea separados por espacios los numeros de 1 a 4 que faltan", "2 4", r'''
DIM fila%(1 TO 4)
FOR i% = 1 TO 4
    READ fila%(i%)
NEXT i%
DATA 1, 0, 3, 0
l$ = ""
FOR n% = 1 TO 4
    esta% = 0
    FOR i% = 1 TO 4
        IF fila%(i%) = n% THEN esta% = 1
    NEXT i%
    IF esta% = 0 THEN
        IF l$ <> "" THEN l$ = l$ + " "
        l$ = l$ + LTRIM$(STR$(n%))
    END IF
NEXT n%
PRINT l$
''', "Para cada numero una bandera a 0, se mira toda la fila y, si la bandera sigue a 0, falta.")
SUD = ["1000", "0030", "0400", "0002"]
def cab(f, c, n):
    g = [[int(x) for x in l] for l in SUD]
    return int(all(g[f][i] != n and g[i][c] != n for i in range(4)) and all(g[f//2*2+a][c//2*2+b] != n for a in (0, 1) for b in (0, 1)))
CABE = r'''
FUNCTION Cabe% (f%, c%, n%)
    r% = 1
    FOR i% = 0 TO 3
        IF g%(f%, i%) = n% THEN r% = 0
        IF g%(i%, c%) = n% THEN r% = 0
        IF g%((f% \ 2) * 2 + i% \ 2, (c% \ 2) * 2 + i% MOD 2) = n% THEN r% = 0
    NEXT i%
    Cabe% = r%
END FUNCTION
'''
LEE = r'''
FOR f% = 0 TO 3
    READ l$
    FOR c% = 0 TO 3
        g%(f%, c%) = VAL(MID$(l$, c% + 1, 1))
    NEXT c%
NEXT f%
'''
ej("Cabe un numero en el sudoku", "en el sudoku de 4x4 con bloques de 2x2 dado por filas 1000 / 0030 / 0400 / 0002 haga una FUNCTION que diga si un numero cabe (1) o no (0) en una casilla (fila y columna desde 0) mirando fila, columna y bloque; escriba en una linea separados por espacios el resultado de poner 3 en (0,1), 1 en (0,2), 2 en (1,0) y 4 en (3,0)", J([cab(0,1,3), cab(0,2,1), cab(1,0,2), cab(3,0,4)]), r'''
DECLARE FUNCTION Cabe% (f%, c%, n%)
DIM SHARED g%(0 TO 3, 0 TO 3)
''' + LEE.strip('\n') + r'''
DATA "1000", "0030", "0400", "0002"
PRINT LTRIM$(STR$(Cabe%(0, 1, 3))) + " " + LTRIM$(STR$(Cabe%(0, 2, 1))) + " " + LTRIM$(STR$(Cabe%(1, 0, 2))) + " " + LTRIM$(STR$(Cabe%(3, 0, 4)))
END
''' + CABE, "El bloque de la fila f% empieza en (f% \\ 2) * 2. Con i% de 0 a 3, i% \\ 2 e i% MOD 2 recorren sus cuatro casillas. La matriz se llama g%: TAB es palabra de QBasic.")
def sud(S):
    g = [[int(x) for x in l] for l in S]
    def ok(f, c, n): return all(g[f][i] != n and g[i][c] != n for i in range(4)) and all(g[f//2*2+a][c//2*2+b] != n for a in (0,1) for b in (0,1))
    def r(k):
        if k == 16: return True
        f, c = divmod(k, 4)
        if g[f][c]: return r(k+1)
        for n in range(1, 5):
            if ok(f, c, n):
                g[f][c] = n
                if r(k+1): return True
                g[f][c] = 0
        return False
    assert r(0); return [J(l, '') for l in g]
S2 = ["0204", "0000", "0000", "4010"]; S2 = ["1204", "0000", "0000", "4010"]
ej("Sudoku pequeno casi vacio", f"resuelva por prueba y vuelta atras (SUB recursiva, casillas de 0 a 15) el sudoku de 4x4 con bloques de 2x2 dado por filas {' / '.join(S2)} (0 es vacio) y escriba la primera solucion, 4 filas sin espacios", sud(S2), r'''
DECLARE FUNCTION Cabe% (f%, c%, n%)
DECLARE SUB Prueba (k%)
DIM SHARED g%(0 TO 3, 0 TO 3), hecho%
''' + LEE.strip('\n') + f'\nDATA {", ".join(chr(34)+l+chr(34) for l in S2)}' + r'''
Prueba 0
FOR f% = 0 TO 3
    l$ = ""
    FOR c% = 0 TO 3
        l$ = l$ + LTRIM$(STR$(g%(f%, c%)))
    NEXT c%
    PRINT l$
NEXT f%
END

SUB Prueba (k%)
    IF k% = 16 THEN
        hecho% = 1
        EXIT SUB
    END IF
    f% = k% \ 4
    c% = k% MOD 4
    IF g%(f%, c%) > 0 THEN
        Prueba k% + 1
        EXIT SUB
    END IF
    FOR n% = 1 TO 4
        IF Cabe%(f%, c%, n%) = 1 THEN
            g%(f%, c%) = n%
            Prueba k% + 1
            IF hecho% = 1 THEN EXIT SUB
            g%(f%, c%) = 0
        END IF
    NEXT n%
END SUB
''' + CABE, "La casilla k% es fila k% \\ 4 y columna k% MOD 4. Se pone un numero que cabe y se sigue; si al volver hecho% no es 1, se quita (0) y se prueba otro. Al llegar a 16 esta resuelto y nadie borra nada.")

# ---- 5. Archivos y fichas (hacia la base de datos con indice) ----
ej("Cerrar antes de volver a abrir", "escriba la linea UNO en IA/Lab/qb_abre.txt, cierrelo, abralo para leer, escriba lo leido en pantalla, cierrelo y borre el archivo", "UNO", r'''
OPEN "IA/Lab/qb_abre.txt" FOR OUTPUT AS #1
PRINT #1, "UNO"
CLOSE #1
OPEN "IA/Lab/qb_abre.txt" FOR INPUT AS #1
LINE INPUT #1, l$
CLOSE #1
PRINT l$
KILL "IA/Lab/qb_abre.txt"
''', "Error 55 (el archivo ya esta abierto): se ha hecho OPEN dos veces sin CLOSE en medio, o KILL con el abierto. Cada OPEN lleva su CLOSE antes del siguiente OPEN y antes de KILL.")
ej("Escribir y leer fichas sin cerrar", "guarde con RANDOM en IA/Lab/qb_notas.dat tres fichas (TYPE con Nombre AS STRING * 6 y Nota AS INTEGER): Ana 7, Luis 5, Eva 9; con el mismo archivo abierto lea con GET la 3 y la 1 y escriba Eva 9 y Ana 7 en dos lineas; cierrelo y borrelo", ["Eva 9", "Ana 7"], r'''
TYPE Ficha
    Nombre AS STRING * 6
    Nota AS INTEGER
END TYPE
DIM x AS Ficha
OPEN "IA/Lab/qb_notas.dat" FOR RANDOM AS #1 LEN = LEN(x)
FOR i% = 1 TO 3
    READ n$, v%
    x.Nombre = n$
    x.Nota = v%
    PUT #1, i%, x
NEXT i%
DATA "Ana", 7, "Luis", 5, "Eva", 9
GET #1, 3, x
PRINT RTRIM$(x.Nombre) + " " + LTRIM$(STR$(x.Nota))
GET #1, 1, x
PRINT RTRIM$(x.Nombre) + " " + LTRIM$(STR$(x.Nota))
CLOSE #1
KILL "IA/Lab/qb_notas.dat"
''', "Con RANDOM un solo OPEN sirve para PUT y para GET: no hay que volver a abrirlo. READ no lee directo a un campo de texto fijo con seguridad: se lee a n$ y se copia. RTRIM$ quita los espacios de relleno.")
ej("Orden de posiciones sin mover los datos", "con los nombres Pau, Ada, Leo y Bea en una matriz ordene otra matriz de posiciones (sin mover los nombres) y escriba en una linea las posiciones en orden alfabetico y en otra los nombres asi leidos, separados por espacios", ["2 4 3 1", "Ada Bea Leo Pau"], r'''
DIM n$(1 TO 4), p%(1 TO 4)
FOR i% = 1 TO 4
    READ n$(i%)
    p%(i%) = i%
NEXT i%
DATA "Pau", "Ada", "Leo", "Bea"
FOR i% = 1 TO 3
    FOR j% = i% + 1 TO 4
        IF n$(p%(j%)) < n$(p%(i%)) THEN SWAP p%(i%), p%(j%)
    NEXT j%
NEXT i%
a$ = ""
b$ = ""
FOR i% = 1 TO 4
    IF i% > 1 THEN a$ = a$ + " ": b$ = b$ + " "
    a$ = a$ + LTRIM$(STR$(p%(i%)))
    b$ = b$ + n$(p%(i%))
NEXT i%
PRINT a$
PRINT b$
''', "Un indice es una matriz de posiciones: se comparan los nombres n$(p%(i%)) pero se intercambian solo las posiciones p%. Con fichas en disco el indice vale igual: luego GET #1, p%(i%), x.")
ej("Fichas de disco por orden de precio", "guarde con RANDOM en IA/Lab/qb_precio.dat las fichas Pan 3, Vino 9, Sal 1 y Queso 6 (TYPE con Nombre AS STRING * 8 y Precio AS INTEGER), haga en memoria un indice de posiciones ordenado por precio y escriba las fichas en ese orden leyendolas con GET, formato Sal 1; borre el archivo", ["Sal 1", "Pan 3", "Queso 6", "Vino 9"], r'''
TYPE Ficha
    Nombre AS STRING * 8
    Precio AS INTEGER
END TYPE
DIM x AS Ficha, clave%(1 TO 4), p%(1 TO 4)
OPEN "IA/Lab/qb_precio.dat" FOR RANDOM AS #1 LEN = LEN(x)
FOR i% = 1 TO 4
    READ n$, v%
    x.Nombre = n$
    x.Precio = v%
    PUT #1, i%, x
    clave%(i%) = v%
    p%(i%) = i%
NEXT i%
DATA "Pan", 3, "Vino", 9, "Sal", 1, "Queso", 6
FOR i% = 1 TO 3
    FOR j% = i% + 1 TO 4
        IF clave%(p%(j%)) < clave%(p%(i%)) THEN SWAP p%(i%), p%(j%)
    NEXT j%
NEXT i%
FOR i% = 1 TO 4
    GET #1, p%(i%), x
    PRINT RTRIM$(x.Nombre) + " " + LTRIM$(STR$(x.Precio))
NEXT i%
CLOSE #1
KILL "IA/Lab/qb_precio.dat"
''', "Un solo OPEN para todo. Al guardar cada ficha se copia su clave a una matriz; el indice p% se ordena mirando clave%(p%(i%)). Al final GET con la posicion del indice, CLOSE y KILL.")

# ---- 6. Pilas y relleno ----
ej("Pila de puntos", "meta en una pila hecha con dos matrices los puntos (1,1), (2,5) y (3,9), saque dos y escribalos segun salen, uno por linea como 3,9, y despues Quedan: 1", ["3,9", "2,5", "Quedan: 1"], r'''
DIM px%(1 TO 10), py%(1 TO 10)
n% = 0
FOR i% = 1 TO 3
    n% = n% + 1
    READ px%(n%), py%(n%)
NEXT i%
DATA 1, 1, 2, 5, 3, 9
FOR i% = 1 TO 2
    PRINT LTRIM$(STR$(px%(n%))) + "," + LTRIM$(STR$(py%(n%)))
    n% = n% - 1
NEXT i%
PRINT "Quedan: " + LTRIM$(STR$(n%))
''', "Meter: n% = n% + 1 y guardar en n%. Sacar: leer en n% y n% = n% - 1. Vacia cuando n% = 0. Si se lee con n% = 0 da subindice fuera de rango.")
Z = ["#####", "#...#", "#.#.#", "#...#", "#####"]
ej("Rellenar una zona de una matriz", "con las filas " + ", ".join(f'"{l}"' for l in Z) + " en una matriz rellene con una pila la zona de puntos que contiene (2,2) cambiando cada punto por o; escriba las 5 filas", [l.replace('.', 'o') for l in Z], r'''
DIM z$(1 TO 5), px%(1 TO 60), py%(1 TO 60)
FOR f% = 1 TO 5
    READ z$(f%)
NEXT f%
DATA "#####", "#...#", "#.#.#", "#...#", "#####"
n% = 1
px%(1) = 2
py%(1) = 2
DO WHILE n% > 0
    f% = px%(n%)
    c% = py%(n%)
    n% = n% - 1
    IF MID$(z$(f%), c%, 1) = "." THEN
        MID$(z$(f%), c%, 1) = "o"
        px%(n% + 1) = f% - 1: py%(n% + 1) = c%
        px%(n% + 2) = f% + 1: py%(n% + 2) = c%
        px%(n% + 3) = f%: py%(n% + 3) = c% - 1
        px%(n% + 4) = f%: py%(n% + 4) = c% + 1
        n% = n% + 4
    END IF
LOOP
FOR f% = 1 TO 5
    PRINT z$(f%)
NEXT f%
''', "Se saca un punto; si aun no esta relleno, se rellena y se meten sus cuatro vecinos. Los que ya estan rellenos o son pared se tiran al sacarlos. El borde evita salirse.")
ej("Relleno en SCREEN 13 con pila", "sin PAINT: en SCREEN 13 dibuje con LINE el borde de un cuadro de (5,5) a (10,12) de color 2 y rellene su interior de color 3 desde (7,7) con una pila propia de puntos; cuente los puntos de color 3 y escriba en SCREEN 0 Dentro: N", f"Dentro: {4*6}", r'''
DIM px%(1 TO 400), py%(1 TO 400)
SCREEN 13
LINE (5, 5)-(10, 12), 2, B
n% = 1
px%(1) = 7
py%(1) = 7
cuenta% = 0
DO WHILE n% > 0
    x% = px%(n%)
    y% = py%(n%)
    n% = n% - 1
    IF POINT(x%, y%) = 0 THEN
        PSET (x%, y%), 3
        cuenta% = cuenta% + 1
        px%(n% + 1) = x% - 1: py%(n% + 1) = y%
        px%(n% + 2) = x% + 1: py%(n% + 2) = y%
        px%(n% + 3) = x%: py%(n% + 3) = y% - 1
        px%(n% + 4) = x%: py%(n% + 4) = y% + 1
        n% = n% + 4
    END IF
LOOP
SCREEN 0
PRINT "Dentro: " + LTRIM$(STR$(cuenta%))
''', "POINT(x%, y%) dice el color de un punto: 0 es fondo, asi que ni el borde ni lo ya relleno se tocan. La pila ha de ser grande: cada punto mete cuatro (400 para 24 puntos sobra).")

# ---- 7. Serpiente ----
ej("Correr los elementos de una matriz", "con la matriz 10 20 30 40 corra cada elemento un sitio a la derecha (el ultimo se pierde), ponga 5 en el primero y escribala en una linea separada por espacios", "5 10 20 30", r'''
DIM a%(1 TO 4)
FOR i% = 1 TO 4
    READ a%(i%)
NEXT i%
DATA 10, 20, 30, 40
FOR i% = 4 TO 2 STEP -1
    a%(i%) = a%(i% - 1)
NEXT i%
a%(1) = 5
l$ = ""
FOR i% = 1 TO 4
    IF i% > 1 THEN l$ = l$ + " "
    l$ = l$ + LTRIM$(STR$(a%(i%)))
NEXT i%
PRINT l$
''', "Se va del ultimo al segundo (STEP -1): si se fuera del primero al ultimo se copiaria el mismo valor en todos. Asi avanza el cuerpo de una serpiente.")
def serp(c, m):
    for x in m: f, k = c[0]; f += (x == 'B') - (x == 'A'); k += (x == 'D') - (x == 'I'); c = [(f, k)] + c[:-1]
    return J(f"{a},{b}" for a, b in c)
ej("Serpiente que da un paso", "una serpiente ocupa las casillas (fila,columna) (2,2) cabeza y (2,1); ejecute los movimientos DB (D derecha, B abajo) y escriba en una linea sus dos casillas de cabeza a cola como 3,3 2,3", serp([(2,2),(2,1)], 'DB'), r'''
DIM f%(1 TO 2), c%(1 TO 2)
f%(1) = 2: c%(1) = 2
f%(2) = 2: c%(2) = 1
m$ = "DB"
FOR k% = 1 TO LEN(m$)
    f%(2) = f%(1)
    c%(2) = c%(1)
    SELECT CASE MID$(m$, k%, 1)
        CASE "D": c%(1) = c%(1) + 1
        CASE "I": c%(1) = c%(1) - 1
        CASE "B": f%(1) = f%(1) + 1
        CASE "A": f%(1) = f%(1) - 1
    END SELECT
NEXT k%
PRINT LTRIM$(STR$(f%(1))) + "," + LTRIM$(STR$(c%(1))) + " " + LTRIM$(STR$(f%(2))) + "," + LTRIM$(STR$(c%(2)))
''', "Cada trozo toma el sitio del de delante y solo entonces se mueve la cabeza. Derecha e izquierda cambian la columna; abajo suma 1 a la fila y arriba resta 1.")
ej("Serpiente de cuatro casillas", "una serpiente ocupa las casillas (fila,columna) (4,4) cabeza, (4,3), (4,2) y (4,1); ejecute los movimientos AADDB (A arriba, D derecha, B abajo, I izquierda) y escriba en una linea sus casillas de cabeza a cola separadas por espacios como 3,3 2,3", serp([(4,4),(4,3),(4,2),(4,1)], 'AADDB'), r'''
DIM f%(1 TO 4), c%(1 TO 4)
FOR i% = 1 TO 4
    f%(i%) = 4
    c%(i%) = 5 - i%
NEXT i%
m$ = "AADDB"
FOR k% = 1 TO LEN(m$)
    FOR i% = 4 TO 2 STEP -1
        f%(i%) = f%(i% - 1)
        c%(i%) = c%(i% - 1)
    NEXT i%
    SELECT CASE MID$(m$, k%, 1)
        CASE "D": c%(1) = c%(1) + 1
        CASE "I": c%(1) = c%(1) - 1
        CASE "B": f%(1) = f%(1) + 1
        CASE "A": f%(1) = f%(1) - 1
    END SELECT
NEXT k%
l$ = ""
FOR i% = 1 TO 4
    IF i% > 1 THEN l$ = l$ + " "
    l$ = l$ + LTRIM$(STR$(f%(i%))) + "," + LTRIM$(STR$(c%(i%)))
NEXT i%
PRINT l$
''', "Lo mismo que con dos casillas, pero el cuerpo se corre con un bucle de la cola a la cabeza (STEP -1).")

# ---- 8. Programacion dinamica ----
def cam(M, T):
    m = [0] + [10**6] * T
    for v in range(1, T + 1): m[v] = 1 + min(m[v - x] for x in M if x <= v)
    return m
ej("Menos monedas para cada cantidad", "con monedas de 1, 3 y 4 calcule el menor numero de monedas para pagar cada cantidad de 1 a 8 y escribalos en una linea separados por espacios", J(cam([1,3,4], 8)[1:]), r'''
DIM m%(0 TO 8), moneda%(1 TO 3)
FOR i% = 1 TO 3
    READ moneda%(i%)
NEXT i%
DATA 1, 3, 4
m%(0) = 0
l$ = ""
FOR v% = 1 TO 8
    m%(v%) = 999
    FOR i% = 1 TO 3
        IF moneda%(i%) <= v% THEN
            IF m%(v% - moneda%(i%)) + 1 < m%(v%) THEN m%(v%) = m%(v% - moneda%(i%)) + 1
        END IF
    NEXT i%
    IF v% > 1 THEN l$ = l$ + " "
    l$ = l$ + LTRIM$(STR$(m%(v%)))
NEXT v%
PRINT l$
''', "Para pagar v% se prueba cada moneda como la ultima: 1 + lo que cuesta v% - moneda, que ya esta calculado. Primero un IF con moneda <= v% y dentro el otro: con AND se leeria m%(-1). Coger siempre la mayor no vale: 6 son 3+3, no 4+1+1.")
ej("Cambio con monedas de siete y diez", "con monedas de 1, 7 y 10 calcule por programacion dinamica el menor numero de monedas para pagar 14, 21 y 28 y escribalos en una linea separados por espacios", J(cam([1,7,10], 28)[x] for x in (14,21,28)), r'''
DIM m%(0 TO 28), moneda%(1 TO 3)
FOR i% = 1 TO 3
    READ moneda%(i%)
NEXT i%
DATA 1, 7, 10
FOR v% = 1 TO 28
    m%(v%) = 999
    FOR i% = 1 TO 3
        IF moneda%(i%) <= v% THEN
            IF m%(v% - moneda%(i%)) + 1 < m%(v%) THEN m%(v%) = m%(v% - moneda%(i%)) + 1
        END IF
    NEXT i%
NEXT v%
PRINT LTRIM$(STR$(m%(14))) + " " + LTRIM$(STR$(m%(21))) + " " + LTRIM$(STR$(m%(28)))
''', "La tabla se hace una vez hasta la cantidad mayor (28) y luego se leen de ella las tres respuestas.")
def lcs(a, b):
    M = [[0] * (len(b) + 1) for _ in range(len(a) + 1)]
    for i, x in enumerate(a, 1):
        for j, y in enumerate(b, 1): M[i][j] = M[i-1][j-1] + 1 if x == y else max(M[i-1][j], M[i][j-1])
    return M
ej("Tabla de letras comunes", 'haga la tabla de la subsecuencia comun de "SOL" (filas) y "SAL" (columnas) y escriba sus 3 filas de numeros (sin la fila ni la columna 0) sin espacios', [J(r[1:], '') for r in lcs("SOL", "SAL")[1:]], r'''
DIM m%(0 TO 3, 0 TO 3)
a$ = "SOL"
b$ = "SAL"
FOR i% = 1 TO 3
    l$ = ""
    FOR j% = 1 TO 3
        IF MID$(a$, i%, 1) = MID$(b$, j%, 1) THEN
            m%(i%, j%) = m%(i% - 1, j% - 1) + 1
        ELSEIF m%(i% - 1, j%) > m%(i%, j% - 1) THEN
            m%(i%, j%) = m%(i% - 1, j%)
        ELSE
            m%(i%, j%) = m%(i%, j% - 1)
        END IF
        l$ = l$ + LTRIM$(STR$(m%(i%, j%)))
    NEXT j%
    PRINT l$
NEXT i%
''', "Letras iguales: la de la diagonal mas 1. Distintas: la mayor de arriba y la izquierda. La matriz se declara 0 TO para que la fila y la columna 0 existan y valgan 0.")
ej("Letras comunes de dos ciudades", 'calcule con una matriz la longitud de la subsecuencia comun mas larga de "BARCELONA" y "PAMPLONA" y escriba Comun: N', f'Comun: {lcs("BARCELONA", "PAMPLONA")[-1][-1]}', r'''
a$ = "BARCELONA"
b$ = "PAMPLONA"
DIM m%(0 TO 20, 0 TO 20)
FOR i% = 1 TO LEN(a$)
    FOR j% = 1 TO LEN(b$)
        IF MID$(a$, i%, 1) = MID$(b$, j%, 1) THEN
            m%(i%, j%) = m%(i% - 1, j% - 1) + 1
        ELSEIF m%(i% - 1, j%) > m%(i%, j% - 1) THEN
            m%(i%, j%) = m%(i% - 1, j%)
        ELSE
            m%(i%, j%) = m%(i%, j% - 1)
        END IF
    NEXT j%
NEXT i%
PRINT "Comun: " + LTRIM$(STR$(m%(LEN(a$), LEN(b$))))
''', "La respuesta es la ultima casilla de la tabla, m%(LEN(a$), LEN(b$)).")
ej("Caminos en una cuadricula pequena", "cuente con una matriz los caminos de la esquina de arriba a la izquierda a la de abajo a la derecha de una cuadricula de 3 filas y 4 columnas de casillas moviendose solo a la derecha o abajo y escriba Caminos: N", f"Caminos: {comb(5, 2)}", r'''
DIM m%(1 TO 3, 1 TO 4)
FOR f% = 1 TO 3
    FOR c% = 1 TO 4
        IF f% = 1 OR c% = 1 THEN
            m%(f%, c%) = 1
        ELSE
            m%(f%, c%) = m%(f% - 1, c%) + m%(f%, c% - 1)
        END IF
    NEXT c%
NEXT f%
PRINT "Caminos: " + LTRIM$(STR$(m%(3, 4)))
''', "A la primera fila y a la primera columna se llega de una sola forma: 1. A las demas, por arriba mas por la izquierda. El IF con OR evita leer la fila 0.")

# ---- 9. Listas y arboles en matrices ----
ej("Recorrer una lista enlazada", "la lista enlazada tiene en los sitios 1 a 4 los valores 30 10 40 20 y los siguientes 3 4 0 1 (0 es el final) y empieza en el sitio 2; recorrala y escriba los valores en una linea separados por espacios", "10 20 30 40", r'''
DIM valor%(1 TO 4), sig%(1 TO 4)
FOR i% = 1 TO 4
    READ valor%(i%)
NEXT i%
FOR i% = 1 TO 4
    READ sig%(i%)
NEXT i%
DATA 30, 10, 40, 20
DATA 3, 4, 0, 1
p% = 2
l$ = ""
DO WHILE p% <> 0
    IF l$ <> "" THEN l$ = l$ + " "
    l$ = l$ + LTRIM$(STR$(valor%(p%)))
    p% = sig%(p%)
LOOP
PRINT l$
''', "p% es el sitio donde estamos: se escribe valor%(p%) y se pasa a sig%(p%) hasta que sea 0. La condicion va al principio del bucle (DO WHILE) para no leer nunca el sitio 0.")
ej("Insertar en una lista con TYPE", "con TYPE Nodo (Valor AS INTEGER, Sig AS INTEGER) en una matriz inserte en orden 7, 3 y 5 en una lista enlazada y escribala en una linea separada por espacios", "3 5 7", r'''
TYPE Nodo
    Valor AS INTEGER
    Sig AS INTEGER
END TYPE
DIM l(1 TO 10) AS Nodo
cabeza% = 0
FOR k% = 1 TO 3
    READ v%
    l(k%).Valor = v%
    ant% = 0
    p% = cabeza%
    DO WHILE p% <> 0
        IF l(p%).Valor >= v% THEN EXIT DO
        ant% = p%
        p% = l(p%).Sig
    LOOP
    l(k%).Sig = p%
    IF ant% = 0 THEN cabeza% = k% ELSE l(ant%).Sig = k%
NEXT k%
DATA 7, 3, 5
s$ = ""
p% = cabeza%
DO WHILE p% <> 0
    IF s$ <> "" THEN s$ = s$ + " "
    s$ = s$ + LTRIM$(STR$(l(p%).Valor))
    p% = l(p%).Sig
LOOP
PRINT s$
''', "ant% va un paso detras de p%. El nuevo apunta a p% y el anterior al nuevo; sin anterior (0), el nuevo es la cabeza. El valor se mira en un IF dentro del bucle: con AND en el DO WHILE se leeria l(0).")
ej("Borrar un nodo de una lista con TYPE", "con TYPE Nodo (Valor AS INTEGER, Sig AS INTEGER) en una matriz haga la lista enlazada 2 4 6 8, borre el 2 y el 6 y escribala en una linea separada por espacios", "4 8", r'''
DECLARE SUB Borra (v%)
TYPE Nodo
    Valor AS INTEGER
    Sig AS INTEGER
END TYPE
DIM SHARED l(1 TO 4) AS Nodo, cabeza%
FOR i% = 1 TO 4
    l(i%).Valor = i% * 2
    l(i%).Sig = i% + 1
NEXT i%
l(4).Sig = 0
cabeza% = 1
Borra 2
Borra 6
s$ = ""
p% = cabeza%
DO WHILE p% <> 0
    IF s$ <> "" THEN s$ = s$ + " "
    s$ = s$ + LTRIM$(STR$(l(p%).Valor))
    p% = l(p%).Sig
LOOP
PRINT s$
END

SUB Borra (v%)
    ant% = 0
    p% = cabeza%
    DO WHILE p% <> 0
        IF l(p%).Valor = v% THEN
            IF ant% = 0 THEN cabeza% = l(p%).Sig ELSE l(ant%).Sig = l(p%).Sig
            EXIT SUB
        END IF
        ant% = p%
        p% = l(p%).Sig
    LOOP
END SUB
''', "Borrar es saltarse el nodo: el anterior pasa a apuntar al siguiente. Si es el primero, cambia la cabeza.")
ARB = r'''
DIM SHARED valor%(1 TO 20), izq%(1 TO 20), der%(1 TO 20), s$
FOR k% = 1 TO %N%
    READ v%
    valor%(k%) = v%
    IF k% > 1 THEN
        p% = 1
        DO
            IF v% < valor%(p%) THEN
                IF izq%(p%) = 0 THEN izq%(p%) = k%: EXIT DO
                p% = izq%(p%)
            ELSE
                IF der%(p%) = 0 THEN der%(p%) = k%: EXIT DO
                p% = der%(p%)
            END IF
        LOOP
    END IF
NEXT k%
'''
ej("Hijos de un arbol de busqueda", "inserte 8, 3, 10, 1 y 6 en un arbol binario de busqueda hecho con matrices (valor, izquierdo y derecho; el nodo k es el k-esimo insertado) y escriba en una linea los izquierdos de los 5 nodos y en otra los derechos, separados por espacios (0 es ninguno)", ["2 4 0 0 0", "3 5 0 0 0"], ARB.replace('%N%', '5').strip('\n') + r'''
DATA 8, 3, 10, 1, 6
a$ = ""
b$ = ""
FOR k% = 1 TO 5
    IF k% > 1 THEN a$ = a$ + " ": b$ = b$ + " "
    a$ = a$ + LTRIM$(STR$(izq%(k%)))
    b$ = b$ + LTRIM$(STR$(der%(k%)))
NEXT k%
PRINT a$
PRINT b$
''', "El nodo 1 es la raiz. Para insertar se baja: menor a la izquierda, mayor a la derecha, hasta encontrar un hueco (0), y ahi se apunta el numero del nodo nuevo.")
ej("Arbol pequeno en orden", "inserte 5, 2, 8, 1 y 9 en un arbol binario de busqueda hecho con matrices y escriba su recorrido en orden (SUB recursiva) en una linea separado por espacios", "1 2 5 8 9", "DECLARE SUB Orden (p%)\n" + ARB.replace('%N%', '5').strip('\n') + r'''
DATA 5, 2, 8, 1, 9
Orden 1
PRINT s$
END

SUB Orden (p%)
    IF p% = 0 THEN EXIT SUB
    Orden izq%(p%)
    IF s$ <> "" THEN s$ = s$ + " "
    s$ = s$ + LTRIM$(STR$(valor%(p%)))
    Orden der%(p%)
END SUB
''', "En orden es: primero todo lo de la izquierda, luego el propio valor, luego lo de la derecha. Con p% = 0 no hay nada y se vuelve enseguida. s$ y las matrices son DIM SHARED: si s$ no lo es, el texto sale vacio.")
ej("Niveles de un arbol", "inserte 40, 20, 60, 10 y 5 en un arbol binario de busqueda hecho con matrices y escriba con una FUNCTION recursiva cuantos niveles tiene con el formato Niveles: 4", "Niveles: 4", "DECLARE FUNCTION Alto% (p%)\n" + ARB.replace('%N%', '5').strip('\n') + r'''
DATA 40, 20, 60, 10, 5
PRINT "Niveles: " + LTRIM$(STR$(Alto%(1)))
END

FUNCTION Alto% (p%)
    IF p% = 0 THEN
        Alto% = 0
    ELSE
        a% = Alto%(izq%(p%))
        b% = Alto%(der%(p%))
        IF a% > b% THEN Alto% = a% + 1 ELSE Alto% = b% + 1
    END IF
END FUNCTION
''', "La altura de un nodo es 1 mas la mayor de las de sus dos hijos; sin nodo (0) es 0. Se guardan las dos en a% y b% antes de comparar.")

# ---- 10. Interpretes ----
ej("Partir una orden en palabras", 'parta con INSTR la orden "PON A 5" en sus tres palabras y escribalas una por linea', ["PON", "A", "5"], r'''
o$ = "PON A 5"
DO
    e% = INSTR(o$, " ")
    IF e% = 0 THEN EXIT DO
    PRINT LEFT$(o$, e% - 1)
    o$ = MID$(o$, e% + 1)
LOOP
PRINT o$
''', "INSTR da el sitio del espacio, 0 si no hay. LEFT$ toma lo de delante y MID$ se queda con el resto. La ultima palabra no lleva espacio detras: se escribe al salir.")
ej("Variables de una letra", "guarde en una matriz de 26 las variables de la A a la Z, ponga C = 12 y H = 30 usando el numero de la letra (ASC) y escriba C + H", "42", r'''
DIM v%(1 TO 26)
v%(ASC("C") - 64) = 12
v%(ASC("H") - 64) = 30
PRINT LTRIM$(STR$(v%(ASC("C") - 64) + v%(ASC("H") - 64)))
''', 'ASC("A") es 65: con ASC(letra$) - 64 la A es 1 y la Z 26. Asi un interprete tiene sus variables en una matriz.')
ej("Numero o variable", "haga una FUNCTION Vale% (d$) que devuelva el numero si d$ empieza por cifra y, si es una letra, el valor de esa variable en una matriz compartida (B vale 9); escriba en una linea Vale% de 15 y de B separados por un espacio", "15 9", r'''
DECLARE FUNCTION Vale% (d$)
DIM SHARED v%(1 TO 26)
v%(2) = 9
PRINT LTRIM$(STR$(Vale%("15"))) + " " + LTRIM$(STR$(Vale%("B")))
END

FUNCTION Vale% (d$)
    IF d$ >= "A" AND d$ <= "Z" THEN
        Vale% = v%(ASC(d$) - 64)
    ELSE
        Vale% = VAL(d$)
    END IF
END FUNCTION
''', "Con esta funcion SUMA A 3 y RESTA B A se tratan igual: el segundo dato siempre es Vale%(d$).")
ej("Interprete que multiplica", "haga un interprete que lea de DATA las ordenes PON A 6, PON B 7, POR A B, VER A, MENOS A 2, VER A (segundo dato numero o variable de una letra; POR multiplica y MENOS resta) hasta FIN y escriba lo que piden los VER, uno por linea", ["42", "40"], r'''
DECLARE FUNCTION Vale% (d$)
DIM SHARED v%(1 TO 26)
DO
    READ o$
    IF o$ = "FIN" THEN EXIT DO
    e% = INSTR(o$, " ")
    orden$ = LEFT$(o$, e% - 1)
    r$ = MID$(o$, e% + 1)
    n% = ASC(r$) - 64
    d$ = MID$(r$, 3)
    SELECT CASE orden$
        CASE "PON": v%(n%) = Vale%(d$)
        CASE "POR": v%(n%) = v%(n%) * Vale%(d$)
        CASE "MENOS": v%(n%) = v%(n%) - Vale%(d$)
        CASE "VER": PRINT LTRIM$(STR$(v%(n%)))
    END SELECT
LOOP
DATA "PON A 6", "PON B 7", "POR A B", "VER A", "MENOS A 2", "VER A", "FIN"
END

FUNCTION Vale% (d$)
    IF d$ >= "A" AND d$ <= "Z" THEN
        Vale% = v%(ASC(d$) - 64)
    ELSE
        Vale% = VAL(d$)
    END IF
END FUNCTION
''', "Cada orden es una cadena entera entre comillas en DATA. Se separa el nombre de la orden, la letra de la variable y el dato. VER no tiene dato: d$ queda vacio y no se usa. FIN avisa de que no hay mas.")

# ---- comprobacion, igual que en el nivel 12 ----
def run(sol):
    with tempfile.TemporaryDirectory() as d:
        f = Path(d) / 'p.bas'; f.write_bytes(sol.replace('\n', '\r\n').encode('ascii')); os.makedirs(Path(d) / 'IA/Lab')
        r = subprocess.run([str(CORRER), str(f)], capture_output=True, cwd=d, timeout=30)
        resto = [x.name for x in (Path(d) / 'IA/Lab').iterdir()]
        return r.returncode, r.stdout.decode('latin-1').replace('\r', ''), resto
clave = lambda t: re.sub('[^a-z0-9]', '_', t.lower())
viejos = {clave(l.split('\t')[0]) for f in (R / 'salida').glob('*.txt') if f.name.startswith(('ejercicios', 'programas_')) and f.name != 'ejercicios14.txt'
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
    o = R / 'salida/ejercicios14.txt'
    o.write_bytes(''.join('Programa QBASIC: %s\t%s\t%s\n' % (t, k, w.replace('\n', '\\n')) for t, k, w, s, i in E).encode())
    a = R / 'salida/apuntes_ejercicios14.txt'
    a.write_bytes(''.join('\x01Apunte: Programa QBASIC: %s (en QBasic)\tprofesor\nIdea: %s\n```qbasic\n%s\n```\n' % (t, i, s) for t, k, w, s, i in E).encode())
    print(o.stat().st_size, a.stat().st_size)
