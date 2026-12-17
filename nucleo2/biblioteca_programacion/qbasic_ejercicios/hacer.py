# Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
# Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
# Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
# Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE.
# Ejercicios de QBASIC para coder (2026-12-13). Cada uno: titulo, enunciado, texto que debe salir, solucion de referencia.
# Se comprueban con prueba/correr.exe y se escribe salida/programas_qb.txt (titulo TAB enunciado TAB salida con \n).
import subprocess, sys, tempfile, os
from pathlib import Path
R = Path(__file__).resolve().parent
CORRER = R.parent.parent / 'modulos/qbasic/prueba/correr.exe'
E = []
def ej(t, task, want, sol): E.append((t, task, want, sol))

ej("Tabla del 7", "escriba la tabla de multiplicar del 7 del 1 al 10, una linea por cada una con el formato 7 x 3 = 21 (sin espacios al final de la linea)",
   "7 x 1 = 7\n7 x 2 = 14\n7 x 3 = 21\n7 x 4 = 28\n7 x 5 = 35\n7 x 6 = 42\n7 x 7 = 49\n7 x 8 = 56\n7 x 9 = 63\n7 x 10 = 70",
   'FOR i = 1 TO 10\nPRINT "7 x " + LTRIM$(STR$(i)) + " = " + LTRIM$(STR$(7 * i))\nNEXT')
ej("Suma del 1 al 100", "calcule la suma de los numeros del 1 al 100 con un bucle FOR y escriba Suma: 5050 (sin espacios de mas)",
   "Suma: 5050", 's& = 0\nFOR i = 1 TO 100: s& = s& + i: NEXT\nPRINT "Suma: " + LTRIM$(STR$(s&))')
ej("Factorial con FUNCTION", "defina una FUNCTION Fact# (n) recursiva y escriba los factoriales de 0 a 12 con el formato 12! = 479001600, uno por linea",
   "10! = 3628800\n11! = 39916800\n12! = 479001600",
   'DECLARE FUNCTION Fact# (n%)\nFOR i% = 0 TO 12\nPRINT LTRIM$(STR$(i%)) + "! = " + LTRIM$(STR$(Fact#(i%)))\nNEXT\nFUNCTION Fact# (n%)\nIF n% <= 1 THEN Fact# = 1 ELSE Fact# = n% * Fact#(n% - 1)\nEND FUNCTION')
ej("Numeros primos", "escriba en una sola linea, separados por un espacio, los numeros primos menores que 50",
   "2 3 5 7 11 13 17 19 23 29 31 37 41 43 47",
   'l$ = ""\nFOR n = 2 TO 49\np = 1\nFOR d = 2 TO SQR(n)\nIF n MOD d = 0 THEN p = 0\nNEXT\nIF p THEN l$ = l$ + LTRIM$(STR$(n)) + " "\nNEXT\nPRINT RTRIM$(l$)')
ej("Fibonacci", "escriba los 15 primeros numeros de Fibonacci (empezando por 1 1) en una linea separados por comas sin espacios",
   "1,1,2,3,5,8,13,21,34,55,89,144,233,377,610",
   'a& = 1: b& = 1: l$ = "1,1"\nFOR i = 3 TO 15\nc& = a& + b&: l$ = l$ + "," + LTRIM$(STR$(c&)): a& = b&: b& = c&\nNEXT\nPRINT l$')
ej("Invertir cadena", "defina una FUNCTION Reves$ (t$) que devuelva el texto al reves usando MID$ y escriba Reves$(\"QBASIC es facil\")",
   "licaf se CISABQ",
   'DECLARE FUNCTION Reves$ (t$)\nPRINT Reves$("QBASIC es facil")\nFUNCTION Reves$ (t$)\nr$ = ""\nFOR i = LEN(t$) TO 1 STEP -1: r$ = r$ + MID$(t$, i, 1): NEXT\nReves$ = r$\nEND FUNCTION')
ej("Contar vocales", "cuente las vocales (mayusculas o minusculas) del texto \"Murcielago Y ARBOL\" y escriba Vocales: 7",
   "Vocales: 7",
   't$ = "Murcielago Y ARBOL": c = 0\nFOR i = 1 TO LEN(t$)\nIF INSTR("AEIOU", UCASE$(MID$(t$, i, 1))) THEN c = c + 1\nNEXT\nPRINT "Vocales: " + LTRIM$(STR$(c))')
ej("Maximo y minimo con DATA", "lea con READ los 8 numeros de una linea DATA 23, -4, 17, 99, 0, 56, -12, 8 y escriba Maximo: 99 y en la linea siguiente Minimo: -12",
   "Maximo: 99\nMinimo: -12",
   'READ x: mx = x: mn = x\nFOR i = 2 TO 8: READ x\nIF x > mx THEN mx = x\nIF x < mn THEN mn = x\nNEXT\nPRINT "Maximo: " + LTRIM$(STR$(mx))\nPRINT "Minimo: " + LTRIM$(STR$(mn))\nDATA 23, -4, 17, 99, 0, 56, -12, 8')
ej("Ordenar por burbuja", "guarde en una matriz los numeros 5 3 9 1 7 2 8, ordenelos de menor a mayor con el metodo de la burbuja (SWAP) y escriba la lista en una linea separada por espacios",
   "1 2 3 5 7 8 9",
   'DIM a(1 TO 7)\nFOR i = 1 TO 7: READ a(i): NEXT\nFOR i = 1 TO 6: FOR j = 1 TO 7 - i\nIF a(j) > a(j + 1) THEN SWAP a(j), a(j + 1)\nNEXT: NEXT\nl$ = ""\nFOR i = 1 TO 7: l$ = l$ + LTRIM$(STR$(a(i))) + " ": NEXT\nPRINT RTRIM$(l$)\nDATA 5,3,9,1,7,2,8')
ej("Maximo comun divisor", "defina una FUNCTION Mcd (a, b) con el algoritmo de Euclides y escriba mcd(48,18) = 6 y en otra linea mcd(1071,462) = 21",
   "mcd(48,18) = 6\nmcd(1071,462) = 21",
   'DECLARE FUNCTION Mcd (a, b)\nPRINT "mcd(48,18) = " + LTRIM$(STR$(Mcd(48, 18)))\nPRINT "mcd(1071,462) = " + LTRIM$(STR$(Mcd(1071, 462)))\nFUNCTION Mcd (a, b)\nx = a: y = b\nDO WHILE y <> 0: r = x MOD y: x = y: y = r: LOOP\nMcd = x\nEND FUNCTION')
ej("Pasar a binario", "defina una FUNCTION Binario$ (n) que pase un entero positivo a binario con divisiones entre 2 y escriba los binarios de 5, 10 y 255 separados por un espacio",
   "101 1010 11111111",
   'DECLARE FUNCTION Binario$ (n)\nPRINT Binario$(5) + " " + Binario$(10) + " " + Binario$(255)\nFUNCTION Binario$ (n)\nx = n: r$ = ""\nDO: r$ = LTRIM$(STR$(x MOD 2)) + r$: x = x \\ 2: LOOP WHILE x > 0\nBinario$ = r$\nEND FUNCTION')
ej("Palindromo", "defina una FUNCTION EsPalindromo% (t$) que ignore los espacios y las mayusculas y escriba SI o NO para \"Anita lava la tina\" y para \"Hola mundo\", uno por linea",
   "SI\nNO",
   'DECLARE FUNCTION EsPalindromo% (t$)\nIF EsPalindromo%("Anita lava la tina") THEN PRINT "SI" ELSE PRINT "NO"\nIF EsPalindromo%("Hola mundo") THEN PRINT "SI" ELSE PRINT "NO"\nFUNCTION EsPalindromo% (t$)\nl$ = ""\nFOR i = 1 TO LEN(t$): c$ = UCASE$(MID$(t$, i, 1)): IF c$ <> " " THEN l$ = l$ + c$\nNEXT\nr% = -1\nFOR i = 1 TO LEN(l$) \\ 2: IF MID$(l$, i, 1) <> MID$(l$, LEN(l$) - i + 1, 1) THEN r% = 0\nNEXT\nEsPalindromo% = r%\nEND FUNCTION')
ej("Media con decimales", "calcule la media de 7, 8, 10 y 6 y escriba Media: 7.75 usando PRINT USING con el formato \"Media: ##.##\"",
   "Media:  7.75",
   'm = (7 + 8 + 10 + 6) / 4\nPRINT USING "Media: ##.##"; m')
ej("Notas con SELECT CASE", "para las notas 3, 5, 7, 9 y 10 escriba una linea por nota con la nota y su calificacion usando SELECT CASE: 0-4 Suspenso, 5-6 Aprobado, 7-8 Notable, 9-10 Sobresaliente (formato 7 Notable)",
   "3 Suspenso\n5 Aprobado\n7 Notable\n9 Sobresaliente\n10 Sobresaliente",
   'FOR i = 1 TO 5: READ n\nSELECT CASE n\nCASE 0 TO 4: c$ = "Suspenso"\nCASE 5, 6: c$ = "Aprobado"\nCASE 7 TO 8: c$ = "Notable"\nCASE ELSE: c$ = "Sobresaliente"\nEND SELECT\nPRINT LTRIM$(STR$(n)) + " " + c$\nNEXT\nDATA 3,5,7,9,10')
ej("Triangulo de asteriscos", "dibuje con PRINT un triangulo de 5 filas alineado a la izquierda: la primera con un asterisco y cada fila con uno mas (usa STRING$)",
   "*\n**\n***\n****\n*****",
   'FOR i = 1 TO 5: PRINT STRING$(i, "*"): NEXT')
ej("Piramide centrada", "dibuje una piramide de 4 filas de asteriscos centrada: la fila i tiene 4-i espacios delante y 2*i-1 asteriscos",
   "   *\n  ***\n *****\n*******",
   'FOR i = 1 TO 4: PRINT SPACE$(4 - i) + STRING$(2 * i - 1, "*"): NEXT')
ej("Registro con TYPE", "defina un TYPE Persona con Nombre AS STRING * 10 y Edad AS INTEGER, guarde 3 personas (Ana 34, Luis 19, Eva 52) en una matriz y escriba el nombre de la mayor sin espacios de relleno: Mayor: Eva",
   "Mayor: Eva",
   'TYPE Persona\nNombre AS STRING * 10\nEdad AS INTEGER\nEND TYPE\nDIM p(1 TO 3) AS Persona\nFOR i = 1 TO 3: READ n$, e: p(i).Nombre = n$: p(i).Edad = e: NEXT\nm = 1\nFOR i = 2 TO 3: IF p(i).Edad > p(m).Edad THEN m = i\nNEXT\nPRINT "Mayor: " + RTRIM$(p(m).Nombre)\nDATA Ana,34,Luis,19,Eva,52')
ej("Escribir y leer archivo", "escriba en el archivo IA/Lab/prueba_qb.txt tres lineas (uno, dos, tres) con OPEN FOR OUTPUT y PRINT #1, cierrelo, abralo FOR INPUT, lea las lineas con LINE INPUT # hasta EOF y escriba cuantas hay: Lineas: 3",
   "Lineas: 3",
   'OPEN "IA/Lab/prueba_qb.txt" FOR OUTPUT AS #1\nPRINT #1, "uno": PRINT #1, "dos": PRINT #1, "tres"\nCLOSE #1\nOPEN "IA/Lab/prueba_qb.txt" FOR INPUT AS #1\nc = 0\nDO WHILE NOT EOF(1): LINE INPUT #1, l$: c = c + 1: LOOP\nCLOSE #1\nPRINT "Lineas: " + LTRIM$(STR$(c))')
ej("Contar palabras", "cuente las palabras del texto \"  el   perro  come  pan \" (separadas por uno o varios espacios) y escriba Palabras: 4",
   "Palabras: 4",
   't$ = "  el   perro  come  pan ": c = 0: d = 0\nFOR i = 1 TO LEN(t$)\nIF MID$(t$, i, 1) <> " " THEN\nIF d = 0 THEN c = c + 1\nd = 1\nELSE\nd = 0\nEND IF\nNEXT\nPRINT "Palabras: " + LTRIM$(STR$(c))')
ej("Cifrado Cesar", "defina una FUNCTION Cesar$ (t$, k) que desplace las letras mayusculas k posiciones (Z vuelve a A, lo demas igual) y escriba Cesar$(\"HOLA ZETA\", 3)",
   "KROD CHWD",
   'DECLARE FUNCTION Cesar$ (t$, k)\nPRINT Cesar$("HOLA ZETA", 3)\nFUNCTION Cesar$ (t$, k)\nr$ = ""\nFOR i = 1 TO LEN(t$): c = ASC(MID$(t$, i, 1))\nIF c >= 65 AND c <= 90 THEN c = 65 + (c - 65 + k) MOD 26\nr$ = r$ + CHR$(c): NEXT\nCesar$ = r$\nEND FUNCTION')
ej("Matriz traspuesta", "guarde la matriz de 2 filas y 3 columnas 1 2 3 / 4 5 6 en DIM m(1 TO 2, 1 TO 3), calcule su traspuesta y escribala fila a fila con los numeros separados por un espacio",
   "1 4\n2 5\n3 6",
   'DIM m(1 TO 2, 1 TO 3), t(1 TO 3, 1 TO 2)\nFOR i = 1 TO 2: FOR j = 1 TO 3: READ m(i, j): t(j, i) = m(i, j): NEXT: NEXT\nFOR i = 1 TO 3: PRINT LTRIM$(STR$(t(i, 1))) + " " + LTRIM$(STR$(t(i, 2))): NEXT\nDATA 1,2,3,4,5,6')
ej("Busqueda binaria", "en la matriz ordenada 2 5 8 12 16 23 38 56 72 91 busque con busqueda binaria el 23 y el 40 y escriba 23 en la posicion 6 y 40 no esta, uno por linea",
   "23 en la posicion 6\n40 no esta",
   'DECLARE FUNCTION Busca (x)\nDIM SHARED a(1 TO 10)\nFOR i = 1 TO 10: READ a(i): NEXT\nFOR k = 1 TO 2: READ x: p = Busca(x)\nIF p THEN PRINT LTRIM$(STR$(x)) + " en la posicion " + LTRIM$(STR$(p)) ELSE PRINT LTRIM$(STR$(x)) + " no esta"\nNEXT\nDATA 2,5,8,12,16,23,38,56,72,91,23,40\nFUNCTION Busca (x)\nlo = 1: hi = 10: Busca = 0\nDO WHILE lo <= hi: m = (lo + hi) \\ 2\nIF a(m) = x THEN Busca = m: EXIT FUNCTION\nIF a(m) < x THEN lo = m + 1 ELSE hi = m - 1\nLOOP\nEND FUNCTION')
ej("Torres de Hanoi", "con una SUB recursiva Hanoi (n, de$, a$, por$) cuente los movimientos para 10 discos y escriba Movimientos: 1023",
   "Movimientos: 1023",
   'DECLARE SUB Hanoi (n, de$, a$, por$)\nDIM SHARED c&\nHanoi 10, "A", "C", "B"\nPRINT "Movimientos: " + LTRIM$(STR$(c&))\nSUB Hanoi (n, de$, a$, por$)\nIF n = 0 THEN EXIT SUB\nHanoi n - 1, de$, por$, a$\nc& = c& + 1\nHanoi n - 1, por$, a$, de$\nEND SUB')
ej("Numeros romanos", "defina una FUNCTION Romano$ (n) que pase un numero de 1 a 3999 a numeros romanos y escriba los de 4, 9, 14, 1994 y 2024 separados por un espacio",
   "IV IX XIV MCMXCIV MMXXIV",
   'DECLARE FUNCTION Romano$ (n)\nPRINT Romano$(4) + " " + Romano$(9) + " " + Romano$(14) + " " + Romano$(1994) + " " + Romano$(2024)\nFUNCTION Romano$ (n)\nDIM v(13), s$(13)\nRESTORE Tabla\nFOR i = 1 TO 13: READ v(i), s$(i): NEXT\nx = n: r$ = ""\nFOR i = 1 TO 13: DO WHILE x >= v(i): r$ = r$ + s$(i): x = x - v(i): LOOP: NEXT\nRomano$ = r$\nTabla:\nDATA 1000,M,900,CM,500,D,400,CD,100,C,90,XC,50,L,40,XL,10,X,9,IX,5,V,4,IV,1,I\nEND FUNCTION')
ej("Criba de Eratostenes", "con la criba de Eratostenes en una matriz de 1 a 1000 cuente los primos menores o iguales que 1000 y escriba Primos: 168",
   "Primos: 168",
   'DIM c(1 TO 1000) AS INTEGER\nn = 0\nFOR i = 2 TO 1000\nIF c(i) = 0 THEN n = n + 1: FOR j = i * i TO 1000 STEP i: c(j) = 1: NEXT\nNEXT\nPRINT "Primos: " + LTRIM$(STR$(n))')
ej("Mayusculas de cada palabra", "defina una FUNCTION Titulo$ (t$) que ponga en mayuscula la primera letra de cada palabra y el resto en minuscula, y escriba Titulo$(\"el GRAN libro de QBASIC\")",
   "El Gran Libro De Qbasic",
   'DECLARE FUNCTION Titulo$ (t$)\nPRINT Titulo$("el GRAN libro de QBASIC")\nFUNCTION Titulo$ (t$)\nr$ = "": p$ = " "\nFOR i = 1 TO LEN(t$): c$ = MID$(t$, i, 1)\nIF p$ = " " THEN r$ = r$ + UCASE$(c$) ELSE r$ = r$ + LCASE$(c$)\np$ = c$: NEXT\nTitulo$ = r$\nEND FUNCTION')
ej("Errores con ON ERROR", "intente dividir 10 entre 0 dentro de un programa con ON ERROR GOTO Fallo; en Fallo escriba Error numero 11 (con ERR) y siga con RESUME NEXT; al final escriba Fin",
   "Error numero 11\nFin",
   'ON ERROR GOTO Fallo\nx = 10 / 0\nPRINT "Fin"\nEND\nFallo:\nPRINT "Error numero" + STR$(ERR)\nRESUME NEXT')
ej("Cuadrado magico", "compruebe si la matriz 3x3 2 7 6 / 9 5 1 / 4 3 8 es un cuadrado magico (filas, columnas y diagonales suman lo mismo) y escriba Magico: 15",
   "Magico: 15",
   'DIM m(1 TO 3, 1 TO 3)\nFOR i = 1 TO 3: FOR j = 1 TO 3: READ m(i, j): NEXT: NEXT\ns = m(1, 1) + m(1, 2) + m(1, 3): ok = -1\nFOR i = 1 TO 3: f = 0: c = 0\nFOR j = 1 TO 3: f = f + m(i, j): c = c + m(j, i): NEXT\nIF f <> s OR c <> s THEN ok = 0\nNEXT\nIF m(1, 1) + m(2, 2) + m(3, 3) <> s OR m(1, 3) + m(2, 2) + m(3, 1) <> s THEN ok = 0\nIF ok THEN PRINT "Magico: " + LTRIM$(STR$(s)) ELSE PRINT "No es magico"\nDATA 2,7,6,9,5,1,4,3,8')
ej("Quicksort recursivo", "ordene con una SUB recursiva Quick (a(), lo, hi) la matriz 33 10 55 71 29 3 18 42 y escriba la lista ordenada separada por espacios",
   "3 10 18 29 33 42 55 71",
   'DECLARE SUB Quick (a(), lo, hi)\nDIM a(1 TO 8)\nFOR i = 1 TO 8: READ a(i): NEXT\nQuick a(), 1, 8\nl$ = "": FOR i = 1 TO 8: l$ = l$ + LTRIM$(STR$(a(i))) + " ": NEXT: PRINT RTRIM$(l$)\nDATA 33,10,55,71,29,3,18,42\nSUB Quick (a(), lo, hi)\nIF lo >= hi THEN EXIT SUB\np = a((lo + hi) \\ 2): i = lo: j = hi\nDO WHILE i <= j\nDO WHILE a(i) < p: i = i + 1: LOOP\nDO WHILE a(j) > p: j = j - 1: LOOP\nIF i <= j THEN SWAP a(i), a(j): i = i + 1: j = j - 1\nLOOP\nQuick a(), lo, j: Quick a(), i, hi\nEND SUB')
ej("Contar letras", "cuente cuantas veces sale cada letra en \"BANANA\" y escriba en una linea solo las letras que salen, en orden alfabetico y separadas por un espacio, con el formato A=3",
   "A=3 B=1 N=2",
   'DIM c(65 TO 90)\nt$ = "BANANA"\nFOR i = 1 TO LEN(t$): k = ASC(MID$(t$, i, 1)): c(k) = c(k) + 1: NEXT\nl$ = ""\nFOR k = 65 TO 90: IF c(k) THEN l$ = l$ + CHR$(k) + "=" + LTRIM$(STR$(c(k))) + " "\nNEXT\nPRINT RTRIM$(l$)')

def run(sol):
    d = tempfile.mkdtemp()
    f = Path(d) / 'p.bas'; f.write_text(sol.replace('\n', '\r\n'), encoding='latin-1')
    os.makedirs(Path(d) / 'IA/Lab', exist_ok=True)
    r = subprocess.run([str(CORRER), str(f)], capture_output=True, cwd=d, timeout=30)
    return r.stdout.decode('latin-1').replace('\r', '')
bad = 0
for t, task, want, sol in E:
    out = run(sol)
    if want not in out: bad += 1; print('MAL', t, repr(out[:200]))
print(len(E), 'ejercicios,', bad, 'mal')
if not bad:
    o = R.parent / 'salida/programas_qb.txt'
    o.write_bytes(''.join('Programa QBASIC: %s\t%s\t%s\n' % (t, task, w.replace('\n', '\\n')) for t, task, w, _ in E).encode('utf-8'))
    print(o, o.stat().st_size)
