# Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
# Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
# Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
# Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE.
# Nivel 12: QBASIC, la especialidad de coder (2026-12-20, usuario: «preparale a coder muchos ejercicios de qbasic»).
# Cada ejercicio: titulo, enunciado, lo que debe salir (calculado aqui en Python, aparte de la solucion), solucion en
# QBASIC e idea. Los del final son retos: en los apuntes va la idea, no la solucion.
# Comprueba cada solucion con modulos/qbasic/prueba/correr.exe y escribe salida/ejercicios12.txt y apuntes_ejercicios12.txt
import math, os, re, subprocess, tempfile
from pathlib import Path
R = Path(__file__).resolve().parent
CORRER = R.parent / 'modulos/qbasic/prueba/correr.exe'
E = []; RETO = False
def ej(t, task, want, sol, idea): E.append((t, task, want if isinstance(want, str) else '\n'.join(map(str, want)), sol.strip('\n'), idea, RETO))
def J(x, s=' '): return s.join(map(str, x))

# ---- 1. Numeros y bucles ----
ej("Tabla de cuadrados y cubos", "escriba para n de 1 a 6 una linea con n, su cuadrado y su cubo separados por un espacio, sin espacios de mas",
   [f"{n} {n**2} {n**3}" for n in range(1, 7)], '''
FOR n% = 1 TO 6
    PRINT LTRIM$(STR$(n%)) + " " + LTRIM$(STR$(n% * n%)) + " " + LTRIM$(STR$(n% * n% * n%))
NEXT
''', "STR$ deja un espacio delante de los positivos: LTRIM$ lo quita y + une los trozos.")
ej("Cuenta atras de tres en tres", "escriba en una linea los numeros de 30 a 0 bajando de 3 en 3, separados por comas sin espacios",
   J(range(30, -1, -3), ','), '''
l$ = ""
FOR i% = 30 TO 0 STEP -3
    IF l$ <> "" THEN l$ = l$ + ","
    l$ = l$ + LTRIM$(STR$(i%))
NEXT
PRINT l$
''', "STEP -3 baja; la coma se pone antes de cada numero menos el primero.")
ej("Suma de las cifras", "defina una FUNCTION SumaCifras% (n&) que sume las cifras de un entero y escriba las de 12345, 999999 y 70 en una linea separadas por un espacio",
   J(sum(map(int, str(n))) for n in (12345, 999999, 70)), '''
DECLARE FUNCTION SumaCifras% (n&)
PRINT LTRIM$(STR$(SumaCifras%(12345))) + " " + LTRIM$(STR$(SumaCifras%(999999))) + " " + LTRIM$(STR$(SumaCifras%(70)))
END

FUNCTION SumaCifras% (n&)
    m& = n&
    s% = 0
    DO WHILE m& > 0
        s% = s% + m& MOD 10
        m& = m& \\ 10
    LOOP
    SumaCifras% = s%
END FUNCTION
''', "MOD 10 da la ultima cifra y \\ 10 la quita. Con & caben numeros mayores que 32767.")
ej("Invertir las cifras", "escriba el numero 9876543 con las cifras al reves usando solo cuentas (MOD y \\), sin cadenas intermedias",
   "3456789", '''
n& = 9876543
r& = 0
DO WHILE n& > 0
    r& = r& * 10 + n& MOD 10
    n& = n& \\ 10
LOOP
PRINT LTRIM$(STR$(r&))
''', "El resultado se multiplica por 10 y se le suma la cifra que sale.")
ej("Divisores de un numero", "escriba en una linea los divisores de 360 de menor a mayor separados por espacios y en la siguiente cuantos son con el formato Total: 24",
   [J(d for d in range(1, 361) if 360 % d == 0), f"Total: {sum(360 % d == 0 for d in range(1, 361))}"], '''
l$ = "": c% = 0
FOR d% = 1 TO 360
    IF 360 MOD d% = 0 THEN
        l$ = l$ + LTRIM$(STR$(d%)) + " "
        c% = c% + 1
    END IF
NEXT
PRINT RTRIM$(l$)
PRINT "Total: " + LTRIM$(STR$(c%))
''', "Un divisor deja resto 0: n MOD d = 0.")
ej("Numeros perfectos", "escriba los numeros perfectos (iguales a la suma de sus divisores menores que ellos) menores que 1000, uno por linea",
   [n for n in range(2, 1000) if sum(d for d in range(1, n) if n % d == 0) == n], '''
FOR n% = 2 TO 999
    s% = 1
    FOR d% = 2 TO n% \\ 2
        IF n% MOD d% = 0 THEN s% = s% + d%
    NEXT
    IF s% = n% THEN PRINT LTRIM$(STR$(n%))
NEXT
''', "Ningun divisor propio pasa de la mitad del numero, asi se ahorra medio bucle.")
ej("Factores primos", "defina una FUNCTION Factores$ (n&) que devuelva los factores primos unidos con x y escriba los de 360, 97 y 1001, uno por linea, con el formato 360 = 2x2x2x3x3x5",
   ["360 = 2x2x2x3x3x5", "97 = 97", "1001 = 7x11x13"], '''
DECLARE FUNCTION Factores$ (n&)
PRINT "360 = " + Factores$(360)
PRINT "97 = " + Factores$(97)
PRINT "1001 = " + Factores$(1001)
END

FUNCTION Factores$ (n&)
    m& = n&: d& = 2: r$ = ""
    DO WHILE m& > 1
        IF m& MOD d& = 0 THEN
            IF r$ <> "" THEN r$ = r$ + "x"
            r$ = r$ + LTRIM$(STR$(d&))
            m& = m& \\ d&
        ELSE
            d& = d& + 1
        END IF
    LOOP
    Factores$ = r$
END FUNCTION
''', "Mientras d divida se repite el mismo d; si no, se pasa al siguiente.")
ej("Minimo comun multiplo de una lista", "calcule el minimo comun multiplo de los numeros del 1 al 20 y escriba MCM: seguido del numero",
   f"MCM: {math.lcm(*range(1, 21))}", '''
DECLARE FUNCTION Mcd& (a&, b&)
m& = 1
FOR i& = 2 TO 20
    m& = (m& \\ Mcd&(m&, i&)) * i&
NEXT
PRINT "MCM: " + LTRIM$(STR$(m&))
END

FUNCTION Mcd& (a&, b&)
    x& = a&: y& = b&
    DO WHILE y& <> 0
        r& = x& MOD y&
        x& = y&
        y& = r&
    LOOP
    Mcd& = x&
END FUNCTION
''', "mcm = (a \\ mcd) * b; dividir primero evita desbordar. El parentesis hace falta: en QBasic * se calcula antes que \\.")
ej("Serie de Collatz", "para el numero 27 cuente los pasos de Collatz hasta llegar a 1 (par: mitad; impar: 3n+1) y el valor mas alto; escriba Pasos: 111 y en otra linea Maximo: 9232",
   "Pasos: 111\nMaximo: 9232", '''
n& = 27: p% = 0: m& = n&
DO WHILE n& <> 1
    IF n& MOD 2 = 0 THEN n& = n& \\ 2 ELSE n& = 3 * n& + 1
    p% = p% + 1
    IF n& > m& THEN m& = n&
LOOP
PRINT "Pasos: " + LTRIM$(STR$(p%))
PRINT "Maximo: " + LTRIM$(STR$(m&))
''', "Con n% se desbordaria en otros numeros: se usa entero largo (&).")
ej("Numeros de Armstrong", "escriba en una linea separados por espacios los numeros de tres cifras iguales a la suma de los cubos de sus cifras",
   J(n for n in range(100, 1000) if sum(int(c)**3 for c in str(n)) == n), '''
l$ = ""
FOR a% = 1 TO 9: FOR b% = 0 TO 9: FOR c% = 0 TO 9
    n% = a% * 100 + b% * 10 + c%
    IF a% * a% * a% + b% * b% * b% + c% * c% * c% = n% THEN l$ = l$ + LTRIM$(STR$(n%)) + " "
NEXT: NEXT: NEXT
PRINT RTRIM$(l$)
''', "Tres bucles, uno por cifra, evitan tener que separar el numero.")
ej("Raiz cuadrada de Newton", "calcule la raiz de 2 con el metodo de Newton (x = (x + 2/x) / 2) empezando en 1 y 6 vueltas en doble precision, y escribala con PRINT USING y 6 decimales",
   f"{2**.5:.6f}", '''
x# = 1
FOR i% = 1 TO 6
    x# = (x# + 2 / x#) / 2
NEXT
PRINT USING "#.######"; x#
''', "Cada vuelta dobla las cifras correctas; # es doble precision.")
ej("Pi con la serie de Leibniz", "sume 10000 terminos de la serie 4 - 4/3 + 4/5 - 4/7 ... en doble precision y escriba el resultado con PRINT USING y 4 decimales",
   f"{sum((-1)**k * 4 / (2*k+1) for k in range(10000)):.4f}", '''
s# = 0: g% = 1
FOR k& = 0 TO 9999
    s# = s# + g% * 4 / (2 * k& + 1)
    g% = -g%
NEXT
PRINT USING "#.####"; s#
''', "El signo cambia con g% = -g%, mas rapido que (-1) ^ k.")
ej("Potencia sin el operador", "defina una FUNCTION Potencia# (b#, n%) con multiplicaciones (sin ^) y escriba 2 elevado a 20 y 3 elevado a 12 en una linea separados por un espacio",
   f"{2**20} {3**12}", '''
DECLARE FUNCTION Potencia# (b#, n%)
PRINT LTRIM$(STR$(Potencia#(2, 20))) + " " + LTRIM$(STR$(Potencia#(3, 12)))
END

FUNCTION Potencia# (b#, n%)
    r# = 1
    FOR i% = 1 TO n%
        r# = r# * b#
    NEXT
    Potencia# = r#
END FUNCTION
''', "Una variable propia acumula el producto; el nombre de la FUNCTION se asigna al final.")
ej("Anos bisiestos", "defina una FUNCTION Bisiesto% (a%) y escriba en una linea separados por espacios los anos bisiestos entre 1896 y 1912",
   J(a for a in range(1896, 1913) if a % 4 == 0 and (a % 100 or a % 400 == 0)), '''
DECLARE FUNCTION Bisiesto% (a%)
l$ = ""
FOR a% = 1896 TO 1912
    IF Bisiesto%(a%) THEN l$ = l$ + LTRIM$(STR$(a%)) + " "
NEXT
PRINT RTRIM$(l$)
END

FUNCTION Bisiesto% (a%)
    Bisiesto% = (a% MOD 4 = 0 AND a% MOD 100 <> 0) OR a% MOD 400 = 0
END FUNCTION
''', "Una comparacion vale -1 (cierto) o 0 (falso), asi que se puede devolver tal cual. 1900 no es bisiesto.")
ej("Cambio de monedas", "reparta 388 centimos en el menor numero de monedas de 200, 100, 50, 20, 10, 5, 2 y 1 y escriba una linea por cada moneda usada con el formato 1 x 200",
   "1 x 200\n1 x 100\n1 x 50\n1 x 20\n1 x 10\n1 x 5\n1 x 2\n1 x 1", '''
r% = 388
FOR i% = 1 TO 8
    READ m%
    c% = r% \\ m%
    IF c% > 0 THEN PRINT LTRIM$(STR$(c%)) + " x " + LTRIM$(STR$(m%))
    r% = r% MOD m%
NEXT
DATA 200, 100, 50, 20, 10, 5, 2, 1
''', "\\ da cuantas monedas caben y MOD lo que queda por repartir.")
ej("Segundos a horas", "defina una FUNCTION Hora$ (s&) que pase segundos a HH:MM:SS con ceros delante y escriba Hora$(3661) y Hora$(86399), una por linea",
   "01:01:01\n23:59:59", '''
DECLARE FUNCTION Hora$ (s&)
DECLARE FUNCTION Dos$ (n&)
PRINT Hora$(3661)
PRINT Hora$(86399)
END

FUNCTION Hora$ (s&)
    Hora$ = Dos$(s& \\ 3600) + ":" + Dos$((s& \\ 60) MOD 60) + ":" + Dos$(s& MOD 60)
END FUNCTION

FUNCTION Dos$ (n&)
    Dos$ = RIGHT$("0" + LTRIM$(STR$(n&)), 2)
END FUNCTION
''', "RIGHT$(\"0\" + numero, 2) pone el cero delante solo cuando hace falta. 86399 pide entero largo.")
ej("Ecuacion de segundo grado", "defina una SUB Resolver (a, b, c) que escriba las dos soluciones de mayor a menor separadas por un espacio, la doble una vez o Sin solucion real, y llamela con 1,-5,6 ; 1,-4,4 y 1,0,1",
   "3 2\n2\nSin solucion real", '''
DECLARE SUB Resolver (a, b, c)
Resolver 1, -5, 6
Resolver 1, -4, 4
Resolver 1, 0, 1
END

SUB Resolver (a, b, c)
    d = b * b - 4 * a * c
    IF d < 0 THEN
        PRINT "Sin solucion real"
    ELSEIF d = 0 THEN
        PRINT LTRIM$(STR$(-b / (2 * a)))
    ELSE
        PRINT LTRIM$(STR$((-b + SQR(d)) / (2 * a))) + " " + LTRIM$(STR$((-b - SQR(d)) / (2 * a)))
    END IF
END SUB
''', "El discriminante se mira antes de SQR: con un negativo daria Error 5.")
ej("Redondear y truncar", "escriba en cada linea INT, FIX y CINT separados por un espacio, sin espacios de mas, de los numeros 2.7, -2.7 y 3.2",
   "2 2 3\n-3 -2 -3\n3 3 3", '''
FOR i% = 1 TO 3
    READ x
    PRINT LTRIM$(STR$(INT(x))) + " " + LTRIM$(STR$(FIX(x))) + " " + LTRIM$(STR$(CINT(x)))
NEXT
DATA 2.7, -2.7, 3.2
''', "INT baja siempre, FIX corta los decimales y CINT redondea al entero mas cercano.")
ej("Interes compuesto", "calcule cuanto hay tras cada uno de 5 anos con 1000 de capital al 5 por ciento anual y escriba cada linea con el formato Ano 1: 1050.00 usando PRINT USING",
   [f"Ano {n}: {1000 * 1.05**n:.2f}" for n in range(1, 6)], '''
c# = 1000
FOR n% = 1 TO 5
    c# = c# * 1.05#
    PRINT "Ano " + LTRIM$(STR$(n%)) + ": ";
    PRINT USING "####.##"; c#
NEXT
''', "El punto y coma final deja el cursor en la linea para que siga PRINT USING. 1.05# es doble.")
ej("Parejas de primos gemelos", "escriba las parejas de primos gemelos (separados por 2) menores que 100, una por linea, con el formato 3-5",
   [f"{a}-{a+2}" for a in range(3, 98) if all(a % d for d in range(2, a)) and all((a+2) % d for d in range(2, a+2))], '''
DECLARE FUNCTION Primo% (n%)
FOR n% = 3 TO 97 STEP 2
    IF Primo%(n%) THEN
        IF Primo%(n% + 2) THEN PRINT LTRIM$(STR$(n%)) + "-" + LTRIM$(STR$(n% + 2))
    END IF
NEXT
END

FUNCTION Primo% (n%)
    p% = n% > 1
    d% = 2
    DO WHILE d% * d% <= n% AND p%
        IF n% MOD d% = 0 THEN p% = 0
        d% = d% + 1
    LOOP
    Primo% = p%
END FUNCTION
''', "Basta probar divisores hasta la raiz: d * d <= n.")

# ---- 2. Cadenas ----
ej("Contar una palabra en un texto", "cuente con INSTR cuantas veces sale \"la\" en \"la casa de la playa es la mejor\" (tambien dentro de otras palabras) y escriba Veces: 4",
   f"Veces: {'la casa de la playa es la mejor'.count('la')}", '''
t$ = "la casa de la playa es la mejor"
c% = 0
p% = INSTR(t$, "la")
DO WHILE p% > 0
    c% = c% + 1
    p% = INSTR(p% + 2, t$, "la")
LOOP
PRINT "Veces: " + LTRIM$(STR$(c%))
''', "INSTR admite desde donde buscar: la siguiente busqueda empieza detras de lo encontrado.")
ej("Reemplazar texto", "defina una FUNCTION Cambia$ (t$, a$, b$) que cambie todas las apariciones de a$ por b$ y escriba Cambia$(\"uno y dos y tres\", \" y \", \", \")",
   "uno, dos, tres", '''
DECLARE FUNCTION Cambia$ (t$, a$, b$)
PRINT Cambia$("uno y dos y tres", " y ", ", ")
END

FUNCTION Cambia$ (t$, a$, b$)
    r$ = "": i% = 1
    DO
        p% = INSTR(i%, t$, a$)
        IF p% = 0 THEN EXIT DO
        r$ = r$ + MID$(t$, i%, p% - i%) + b$
        i% = p% + LEN(a$)
    LOOP
    Cambia$ = r$ + MID$(t$, i%)
END FUNCTION
''', "Se copia lo de antes de cada aparicion, luego b$, y al final el resto. Asi no se queda en un bucle si b$ contiene a$.")
ej("Separar por comas", "separe el texto \"rojo,verde,azul,negro\" por las comas en una matriz y escriba cada color en una linea con su numero, formato 1:rojo",
   "1:rojo\n2:verde\n3:azul\n4:negro", '''
DIM c$(1 TO 10)
t$ = "rojo,verde,azul,negro" + ","
n% = 0: i% = 1
DO
    p% = INSTR(i%, t$, ",")
    IF p% = 0 THEN EXIT DO
    n% = n% + 1
    c$(n%) = MID$(t$, i%, p% - i%)
    i% = p% + 1
LOOP
FOR k% = 1 TO n%
    PRINT LTRIM$(STR$(k%)) + ":" + c$(k%)
NEXT
''', "Anadir una coma al final evita tratar aparte el ultimo trozo.")
ej("Rellenar por la izquierda", "defina una FUNCTION Izq$ (t$, n%, c$) que rellene por la izquierda con c$ hasta n% letras y escriba Izq$(\"42\", 6, \"0\") y Izq$(\"hola\", 7, \"*\"), una por linea",
   "000042\n***hola", '''
DECLARE FUNCTION Izq$ (t$, n%, c$)
PRINT Izq$("42", 6, "0")
PRINT Izq$("hola", 7, "*")
END

FUNCTION Izq$ (t$, n%, c$)
    IF LEN(t$) >= n% THEN Izq$ = t$ ELSE Izq$ = STRING$(n% - LEN(t$), c$) + t$
END FUNCTION
''', "STRING$(cuantos, letra) hace el relleno; si el texto ya es largo se deja como esta.")
ej("Centrar un titulo", "escriba \"MENU\" centrado en 20 columnas rellenando con guiones a los dos lados",
   "MENU".center(20, '-'), '''
t$ = "MENU"
i% = (20 - LEN(t$)) \\ 2
PRINT STRING$(i%, "-") + t$ + STRING$(20 - LEN(t$) - i%, "-")
''', "La mitad de lo que sobra a la izquierda y el resto a la derecha.")
ej("Cambiar letras con MID instruccion", "con la instruccion MID$ (a la izquierda del =) cambie en \"gato negro\" la letra 1 por p y la palabra negro por verde y escriba el resultado",
   "pato verde", '''
t$ = "gato negro"
MID$(t$, 1, 1) = "p"
MID$(t$, 6, 5) = "verde"
PRINT t$
''', "MID$ a la izquierda del = cambia letras en su sitio; el texto no cambia de longitud.")
ej("Comprimir repeticiones", "comprima \"AAABBCCCCD\" escribiendo cada letra seguida de cuantas veces se repite seguida",
   "A3B2C4D1", '''
t$ = "AAABBCCCCD": r$ = "": i% = 1
DO WHILE i% <= LEN(t$)
    c$ = MID$(t$, i%, 1): n% = 0
    DO WHILE MID$(t$, i%, 1) = c$
        n% = n% + 1: i% = i% + 1
    LOOP
    r$ = r$ + c$ + LTRIM$(STR$(n%))
LOOP
PRINT r$
''', "MID$ mas alla del final da \"\", distinto de c$, y el bucle interior se para solo.")
ej("Descomprimir repeticiones", "descomprima \"A3B2C4D1\" (letra y una cifra) y escriba el texto completo",
   "AAABBCCCCD", '''
t$ = "A3B2C4D1": r$ = ""
FOR i% = 1 TO LEN(t$) STEP 2
    r$ = r$ + STRING$(VAL(MID$(t$, i% + 1, 1)), MID$(t$, i%, 1))
NEXT
PRINT r$
''', "STEP 2 recorre las parejas; VAL pasa la cifra a numero.")
ej("Quitar letras repetidas", "escriba \"programacion\" quitando las letras que ya hayan salido antes",
   ''.join(dict.fromkeys("programacion")), '''
t$ = "programacion": r$ = ""
FOR i% = 1 TO LEN(t$)
    c$ = MID$(t$, i%, 1)
    IF INSTR(r$, c$) = 0 THEN r$ = r$ + c$
NEXT
PRINT r$
''', "INSTR = 0 quiere decir que la letra aun no esta en el resultado.")
ej("Letra del DNI", "calcule la letra del DNI (la posicion numero MOD 23 en TRWAGMYFPDXBNJZSQVHLCKE) de 12345678 y 11111111 y escribalas pegadas al numero, una por linea",
   [f"{n}{'TRWAGMYFPDXBNJZSQVHLCKE'[n % 23]}" for n in (12345678, 11111111)], '''
DECLARE FUNCTION Letra$ (n&)
PRINT "12345678" + Letra$(12345678)
PRINT "11111111" + Letra$(11111111)
END

FUNCTION Letra$ (n&)
    Letra$ = MID$("TRWAGMYFPDXBNJZSQVHLCKE", n& MOD 23 + 1, 1)
END FUNCTION
''', "MID$ cuenta desde 1, por eso se suma 1 al resto.")
ej("Iniciales de un nombre", "saque las iniciales en mayusculas seguidas de un punto de \"juan carlos garcia lopez\"",
   "J.C.G.L.", '''
t$ = " juan carlos garcia lopez": r$ = ""
FOR i% = 1 TO LEN(t$) - 1
    IF MID$(t$, i%, 1) = " " THEN r$ = r$ + UCASE$(MID$(t$, i% + 1, 1)) + "."
NEXT
PRINT r$
''', "Con un espacio delante del texto, toda inicial es la letra que sigue a un espacio.")
ej("Palabra mas larga", "busque la palabra mas larga de \"el veloz murcielago comia cardillo\" y escriba la palabra, un espacio y su longitud",
   "murcielago 10", '''
t$ = "el veloz murcielago comia cardillo" + " "
m$ = "": p$ = ""
FOR i% = 1 TO LEN(t$)
    c$ = MID$(t$, i%, 1)
    IF c$ = " " THEN
        IF LEN(p$) > LEN(m$) THEN m$ = p$
        p$ = ""
    ELSE
        p$ = p$ + c$
    END IF
NEXT
PRINT m$ + " " + LTRIM$(STR$(LEN(m$)))
''', "El espacio final hace que la ultima palabra tambien se compare.")
ej("Invertir el orden de las palabras", "escriba \"uno dos tres cuatro\" con las palabras en orden contrario",
   "cuatro tres dos uno", '''
t$ = "uno dos tres cuatro": r$ = ""
DO
    p% = INSTR(t$, " ")
    IF p% = 0 THEN EXIT DO
    r$ = " " + LEFT$(t$, p% - 1) + r$
    t$ = MID$(t$, p% + 1)
LOOP
PRINT t$ + r$
''', "Cada palabra nueva se pone delante de lo que ya hay.")
ej("Comprobar anagramas", "defina una FUNCTION Ordena$ (t$) que ordene las letras de un texto y diga SI o NO si son anagramas \"roma\" y \"amor\", y \"casa\" y \"cosa\", una respuesta por linea",
   "SI\nNO", '''
DECLARE FUNCTION Ordena$ (t$)
IF Ordena$("roma") = Ordena$("amor") THEN PRINT "SI" ELSE PRINT "NO"
IF Ordena$("casa") = Ordena$("cosa") THEN PRINT "SI" ELSE PRINT "NO"
END

FUNCTION Ordena$ (t$)
    r$ = ""
    FOR k% = 0 TO 255
        FOR i% = 1 TO LEN(t$)
            IF ASC(MID$(t$, i%, 1)) = k% THEN r$ = r$ + CHR$(k%)
        NEXT
    NEXT
    Ordena$ = r$
END FUNCTION
''', "Dos palabras son anagramas si sus letras ordenadas dan el mismo texto.")
ej("Codificar en Morse", "codifique SOS QB en Morse con SELECT CASE (S ... O --- Q --.- B -...), las letras separadas por un espacio y las palabras por una barra entre espacios",
   "... --- ... / --.- -...", '''
t$ = "SOS QB": r$ = ""
FOR i% = 1 TO LEN(t$)
    SELECT CASE MID$(t$, i%, 1)
        CASE "S": m$ = "..."
        CASE "O": m$ = "---"
        CASE "Q": m$ = "--.-"
        CASE "B": m$ = "-..."
        CASE " ": m$ = "/"
    END SELECT
    r$ = r$ + m$ + " "
NEXT
PRINT RTRIM$(r$)
''', "El espacio se trata como una letra mas cuyo codigo es la barra.")
ej("Validar parentesis", "defina una FUNCTION Bien% (t$) que diga si los parentesis estan bien cerrados y escriba BIEN o MAL para \"(a+b)*(c)\", \"(a+(b)\" y \")a(\", uno por linea",
   "BIEN\nMAL\nMAL", '''
DECLARE FUNCTION Bien% (t$)
FOR k% = 1 TO 3
    READ t$
    IF Bien%(t$) THEN PRINT "BIEN" ELSE PRINT "MAL"
NEXT
DATA "(a+b)*(c)", "(a+(b)", ")a("
END

FUNCTION Bien% (t$)
    n% = 0: ok% = -1
    FOR i% = 1 TO LEN(t$)
        IF MID$(t$, i%, 1) = "(" THEN n% = n% + 1
        IF MID$(t$, i%, 1) = ")" THEN n% = n% - 1
        IF n% < 0 THEN ok% = 0
    NEXT
    Bien% = ok% AND n% = 0
END FUNCTION
''', "El contador no puede bajar de 0 en ningun momento y debe acabar en 0.")
ej("Hexadecimal a decimal", "defina una FUNCTION DeHex& (h$) sin usar VAL(\"&H\") y escriba los valores de FF, 1A3 y FFFF en una linea separados por un espacio",
   J([0xff, 0x1a3, 0xffff]), '''
DECLARE FUNCTION DeHex& (h$)
PRINT LTRIM$(STR$(DeHex&("FF"))) + " " + LTRIM$(STR$(DeHex&("1A3"))) + " " + LTRIM$(STR$(DeHex&("FFFF")))
END

FUNCTION DeHex& (h$)
    v& = 0
    FOR i% = 1 TO LEN(h$)
        v& = v& * 16 + INSTR("0123456789ABCDEF", UCASE$(MID$(h$, i%, 1))) - 1
    NEXT
    DeHex& = v&
END FUNCTION
''', "La posicion en la lista de cifras, menos 1, es el valor. FFFF no cabe en un entero %, si en uno largo.")
ej("Cambio de base", "defina una FUNCTION EnBase$ (n&, b%) que pase un numero a base b (2 a 16) y escriba 255 en bases 2, 8, 12 y 16, una por linea",
   "11111111\n377\n193\nFF", '''
DECLARE FUNCTION EnBase$ (n&, b%)
PRINT EnBase$(255, 2)
PRINT EnBase$(255, 8)
PRINT EnBase$(255, 12)
PRINT EnBase$(255, 16)
END

FUNCTION EnBase$ (n&, b%)
    m& = n&: r$ = ""
    DO
        r$ = MID$("0123456789ABCDEF", m& MOD b% + 1, 1) + r$
        m& = m& \\ b%
    LOOP WHILE m& > 0
    EnBase$ = r$
END FUNCTION
''', "LOOP WHILE al final hace al menos una vuelta: asi el 0 tambien sale como 0. BASE es palabra reservada (OPTION BASE) y no vale como nombre.")
ej("Cifrado Vigenere", "cifre \"ATACAR\" con la clave \"SOL\" con el cifrado de Vigenere (solo mayusculas, A=0) y escriba el resultado",
   ''.join(chr((ord(a) - 65 + ord("SOL"[i % 3]) - 65) % 26 + 65) for i, a in enumerate("ATACAR")), '''
t$ = "ATACAR": k$ = "SOL": r$ = ""
FOR i% = 1 TO LEN(t$)
    d% = ASC(MID$(k$, (i% - 1) MOD LEN(k$) + 1, 1)) - 65
    r$ = r$ + CHR$((ASC(MID$(t$, i%, 1)) - 65 + d%) MOD 26 + 65)
NEXT
PRINT r$
''', "(i - 1) MOD LEN(clave) + 1 va dando vueltas a la clave.")

# ---- 3. Matrices ----
ej("Media y mayores que la media", "lea con READ 10 notas (7, 4, 9, 6, 5, 8, 3, 10, 6, 2), calcule la media y escriba Media: 6 y en otra linea Por encima: 4",
   "Media: 6\nPor encima: 4", '''
DIM n%(1 TO 10)
s% = 0
FOR i% = 1 TO 10
    READ n%(i%)
    s% = s% + n%(i%)
NEXT
m = s% / 10
c% = 0
FOR i% = 1 TO 10
    IF n%(i%) > m THEN c% = c% + 1
NEXT
PRINT "Media: " + LTRIM$(STR$(m))
PRINT "Por encima: " + LTRIM$(STR$(c%))
DATA 7, 4, 9, 6, 5, 8, 3, 10, 6, 2
''', "Hacen falta dos vueltas, la media no se sabe hasta el final de la primera. Por eso se guardan en una matriz.")
ej("Girar una matriz a la derecha", "gire dos posiciones a la derecha la lista 1 2 3 4 5 6 7 y escribala en una linea separada por espacios",
   "6 7 1 2 3 4 5", '''
DIM a%(0 TO 6), b%(0 TO 6)
FOR i% = 0 TO 6: a%(i%) = i% + 1: NEXT
FOR i% = 0 TO 6: b%((i% + 2) MOD 7) = a%(i%): NEXT
l$ = ""
FOR i% = 0 TO 6: l$ = l$ + LTRIM$(STR$(b%(i%))) + " ": NEXT
PRINT RTRIM$(l$)
''', "Con indices desde 0, el sitio nuevo es (i + 2) MOD 7.")
ej("Ordenar por insercion", "ordene por insercion de mayor a menor 12 45 7 33 21 98 3 y escriba la lista en una linea separada por espacios",
   J(sorted([12, 45, 7, 33, 21, 98, 3], reverse=True)), '''
DIM a%(0 TO 7)
FOR i% = 1 TO 7
    READ v%
    j% = i% - 1
    DO WHILE j% > 0
        IF a%(j%) >= v% THEN EXIT DO
        a%(j% + 1) = a%(j%)
        j% = j% - 1
    LOOP
    a%(j% + 1) = v%
NEXT
l$ = ""
FOR i% = 1 TO 7: l$ = l$ + LTRIM$(STR$(a%(i%))) + " ": NEXT
PRINT RTRIM$(l$)
DATA 12, 45, 7, 33, 21, 98, 3
''', "QBasic evalua los dos lados de un AND: mirar a(j) con j = 0 se hace en un IF aparte dentro del bucle.")
ej("Ordenar nombres por seleccion", "ordene alfabeticamente por seleccion los nombres Pedro, Ana, Luis, Eva y Carlos y escriba uno por linea",
   sorted("Pedro Ana Luis Eva Carlos".split()), '''
DIM n$(1 TO 5)
FOR i% = 1 TO 5: READ n$(i%): NEXT
FOR i% = 1 TO 4
    m% = i%
    FOR j% = i% + 1 TO 5
        IF n$(j%) < n$(m%) THEN m% = j%
    NEXT
    IF m% <> i% THEN SWAP n$(i%), n$(m%)
NEXT
FOR i% = 1 TO 5: PRINT n$(i%): NEXT
DATA Pedro, Ana, Luis, Eva, Carlos
''', "Las cadenas se comparan con < y SWAP las cambia igual que los numeros.")
ej("Mezclar dos listas ordenadas", "mezcle en una sola lista ordenada las listas 1 4 9 15 y 2 3 10 12 20 sin volver a ordenar, y escribala en una linea separada por espacios",
   J(sorted([1, 4, 9, 15, 2, 3, 10, 12, 20])), '''
DIM a%(1 TO 5), b%(1 TO 6)
FOR i% = 1 TO 4: READ a%(i%): NEXT
FOR i% = 1 TO 5: READ b%(i%): NEXT
a%(5) = 32767: b%(6) = 32767
i% = 1: j% = 1: l$ = ""
FOR k% = 1 TO 9
    IF a%(i%) <= b%(j%) THEN
        v% = a%(i%): i% = i% + 1
    ELSE
        v% = b%(j%): j% = j% + 1
    END IF
    l$ = l$ + LTRIM$(STR$(v%)) + " "
NEXT
PRINT RTRIM$(l$)
DATA 1, 4, 9, 15
DATA 2, 3, 10, 12, 20
''', "Un valor enorme al final de cada lista evita mirar si alguna ya se acabo.")
ej("Multiplicar matrices", "multiplique las matrices 2x2 1 2 / 3 4 y 5 6 / 7 8 y escriba el resultado, una fila por linea con un espacio entre numeros",
   "19 22\n43 50", '''
DIM a%(1 TO 2, 1 TO 2), b%(1 TO 2, 1 TO 2)
FOR i% = 1 TO 2: FOR j% = 1 TO 2: READ a%(i%, j%): NEXT: NEXT
FOR i% = 1 TO 2: FOR j% = 1 TO 2: READ b%(i%, j%): NEXT: NEXT
FOR i% = 1 TO 2
    l$ = ""
    FOR j% = 1 TO 2
        s% = 0
        FOR k% = 1 TO 2: s% = s% + a%(i%, k%) * b%(k%, j%): NEXT
        l$ = l$ + LTRIM$(STR$(s%)) + " "
    NEXT
    PRINT RTRIM$(l$)
NEXT
DATA 1, 2, 3, 4, 5, 6, 7, 8
''', "Cada numero es fila de la primera por columna de la segunda: tres bucles.")
def tri(n):
    r = []; f = [1]
    for _ in range(n): r.append(J(f)); f = [1] + [a + b for a, b in zip(f, f[1:])] + [1]
    return r
ej("Triangulo de Pascal", "escriba las 7 primeras filas del triangulo de Pascal usando una sola matriz, los numeros de cada fila separados por un espacio",
   tri(7), '''
DIM p%(0 TO 8)
p%(1) = 1
FOR f% = 1 TO 7
    l$ = ""
    FOR i% = 1 TO f%: l$ = l$ + LTRIM$(STR$(p%(i%))) + " ": NEXT
    PRINT RTRIM$(l$)
    FOR i% = f% + 1 TO 1 STEP -1: p%(i%) = p%(i%) + p%(i% - 1): NEXT
NEXT
''', "La fila se actualiza de derecha a izquierda para no usar valores ya cambiados.")
ej("Histograma de asteriscos", "para los valores 3, 7, 2 y 5 escriba una linea por cada uno con el valor, dos puntos, un espacio y tantos asteriscos como el valor",
   [f"{v}: {'*' * v}" for v in (3, 7, 2, 5)], '''
FOR i% = 1 TO 4
    READ v%
    PRINT LTRIM$(STR$(v%)) + ": " + STRING$(v%, "*")
NEXT
DATA 3, 7, 2, 5
''', "STRING$(n, \"*\") ahorra el bucle de los asteriscos.")
ej("Moda de una lista", "encuentre el numero que mas se repite en 4 1 2 4 3 4 2 1 4 2 (valores de 1 a 9) y escriba Moda: 4 (4 veces)",
   "Moda: 4 (4 veces)", '''
DIM c%(1 TO 9)
FOR i% = 1 TO 10
    READ v%
    c%(v%) = c%(v%) + 1
NEXT
m% = 1
FOR i% = 2 TO 9
    IF c%(i%) > c%(m%) THEN m% = i%
NEXT
PRINT "Moda: " + LTRIM$(STR$(m%)) + " (" + LTRIM$(STR$(c%(m%))) + " veces)"
DATA 4, 1, 2, 4, 3, 4, 2, 1, 4, 2
''', "Una matriz de contadores con el propio valor como indice.")
ej("Espiral de numeros", "rellene una matriz de 4x4 en espiral hacia dentro con los numeros del 1 al 16 (empezando arriba a la izquierda hacia la derecha) y escriba cada fila en una linea separada por espacios",
   "1 2 3 4\n12 13 14 5\n11 16 15 6\n10 9 8 7", '''
DIM m%(0 TO 5, 0 TO 5)
FOR i% = 0 TO 5: m%(0, i%) = -1: m%(5, i%) = -1: m%(i%, 0) = -1: m%(i%, 5) = -1: NEXT
f% = 1: c% = 1: df% = 0: dc% = 1
FOR n% = 1 TO 16
    m%(f%, c%) = n%
    IF m%(f% + df%, c% + dc%) <> 0 THEN
        t% = df%: df% = dc%: dc% = -t%
    END IF
    f% = f% + df%: c% = c% + dc%
NEXT
FOR f% = 1 TO 4
    l$ = ""
    FOR c% = 1 TO 4: l$ = l$ + LTRIM$(STR$(m%(f%, c%))) + " ": NEXT
    PRINT RTRIM$(l$)
NEXT
''', "Con un borde de -1 se gira siempre que la casilla siguiente no este a 0. Girar a la derecha: (df, dc) pasa a (dc, -df).")
ej("Matriz que crece con REDIM", "pida con REDIM una matriz dinamica del tamano de una variable (n% = 5), llenela con los cuadrados, escriba LBOUND y UBOUND separados por un espacio y en otra linea la suma",
   f"1 5\n{sum(i*i for i in range(1, 6))}", '''
n% = 5
REDIM a%(1 TO n%)
s% = 0
FOR i% = LBOUND(a%) TO UBOUND(a%)
    a%(i%) = i% * i%
    s% = s% + a%(i%)
NEXT
PRINT LTRIM$(STR$(LBOUND(a%))) + " " + LTRIM$(STR$(UBOUND(a%)))
PRINT LTRIM$(STR$(s%))
''', "REDIM admite un tamano en una variable; LBOUND y UBOUND dicen los limites.")
ej("Pasar una matriz a una SUB", "defina una SUB Doblar (a%()) que multiplique por 2 todos los elementos usando LBOUND y UBOUND, y pruebela con 5 10 15; escriba la lista en una linea separada por espacios",
   "10 20 30", '''
DECLARE SUB Doblar (a%())
DIM v%(1 TO 3)
v%(1) = 5: v%(2) = 10: v%(3) = 15
Doblar v%()
PRINT LTRIM$(STR$(v%(1))) + " " + LTRIM$(STR$(v%(2))) + " " + LTRIM$(STR$(v%(3)))
END

SUB Doblar (a%())
    FOR i% = LBOUND(a%) TO UBOUND(a%)
        a%(i%) = a%(i%) * 2
    NEXT
END SUB
''', "Las matrices se pasan con parentesis vacios y por referencia: la SUB cambia la original.")
ej("Pila con una matriz", "haga una pila con las SUB Meter y la FUNCTION Sacar% usando DIM SHARED, meta 1, 2 y 3, saque dos, meta 9 y saque lo que queda; escriba lo sacado en una linea separado por espacios",
   "3 2 9 1", '''
DECLARE SUB Meter (v%)
DECLARE FUNCTION Sacar% ()
DIM SHARED pila%(1 TO 10), cima%
Meter 1: Meter 2: Meter 3
l$ = LTRIM$(STR$(Sacar%)) + " " + LTRIM$(STR$(Sacar%))
Meter 9
DO WHILE cima% > 0
    l$ = l$ + " " + LTRIM$(STR$(Sacar%))
LOOP
PRINT l$
END

SUB Meter (v%)
    cima% = cima% + 1
    pila%(cima%) = v%
END SUB

FUNCTION Sacar%
    Sacar% = pila%(cima%)
    cima% = cima% - 1
END FUNCTION
''', "DIM SHARED hace visibles la pila y la cima dentro de las SUB. Lo ultimo que entra es lo primero que sale.")
ej("Cola circular", "haga una cola circular de 4 sitios; meta A, B, C, saque dos, meta D, E, F y saque todo; escriba todo lo sacado seguido en una linea",
   "ABCDEF", '''
DECLARE SUB Entra (c$)
DECLARE FUNCTION Sale$ ()
DIM SHARED q$(0 TO 3), ini%, cuantos%
Entra "A": Entra "B": Entra "C"
r$ = Sale$: r$ = r$ + Sale$
Entra "D": Entra "E": Entra "F"
DO WHILE cuantos% > 0: r$ = r$ + Sale$: LOOP
PRINT r$
END

SUB Entra (c$)
    IF cuantos% = 4 THEN EXIT SUB
    q$((ini% + cuantos%) MOD 4) = c$
    cuantos% = cuantos% + 1
END SUB

FUNCTION Sale$
    Sale$ = q$(ini%)
    ini% = (ini% + 1) MOD 4
    cuantos% = cuantos% - 1
END FUNCTION
''', "El sitio para entrar es (inicio + cuantos) MOD tamano, y se mira antes si esta llena.")

# ---- 4. El lenguaje: GOSUB, DEF FN, STATIC, SHARED, errores ----
ej("Subrutina con GOSUB", "con una subrutina GOSUB Linea que escriba 10 guiones, escriba una linea de guiones, HOLA y otra linea de guiones",
   "----------\nHOLA\n----------", '''
GOSUB Linea
PRINT "HOLA"
GOSUB Linea
END

Linea:
PRINT STRING$(10, "-")
RETURN
''', "Sin END antes de la etiqueta el programa entraria en la subrutina y RETURN daria error.")
ej("Funciones con DEF FN", "defina con DEF FN una funcion FNc que pase de Celsius a Fahrenheit (c * 9 / 5 + 32) y escriba los valores de 0, 37 y 100 en una linea separados por un espacio",
   "32 98.6 212", '''
DEF FNc (c) = c * 9 / 5 + 32
PRINT LTRIM$(STR$(FNc(0))) + " " + LTRIM$(STR$(FNc(37))) + " " + LTRIM$(STR$(FNc(100)))
''', "DEF FN sirve para formulas de una linea; el nombre siempre empieza por FN.")
ej("Contador con STATIC", "defina una FUNCTION Turno% que use una variable STATIC para devolver 1, 2, 3... en cada llamada y escriba el resultado de 4 llamadas en una linea separado por espacios",
   "1 2 3 4", '''
DECLARE FUNCTION Turno% ()
l$ = ""
FOR i% = 1 TO 4
    l$ = l$ + LTRIM$(STR$(Turno%)) + " "
NEXT
PRINT RTRIM$(l$)
END

FUNCTION Turno%
    STATIC n%
    n% = n% + 1
    Turno% = n%
END FUNCTION
''', "Las variables normales de una FUNCTION empiezan en 0 cada vez; las STATIC conservan su valor.")
ej("Elegir con ON GOSUB", "lea de DATA las opciones 2, 1, 3, 2 y con ON n GOSUB salte a las subrutinas Alta, Baja y Salir, que escriben su nombre cada una en una linea",
   "Baja\nAlta\nSalir\nBaja", '''
FOR i% = 1 TO 4
    READ n%
    ON n% GOSUB Alta, Baja, Salir
NEXT
END
DATA 2, 1, 3, 2

Alta: PRINT "Alta": RETURN
Baja: PRINT "Baja": RETURN
Salir: PRINT "Salir": RETURN
''', "ON n GOSUB elige la etiqueta numero n y vuelve a la linea siguiente.")
ej("Rangos en SELECT CASE", "con SELECT CASE clasifique las edades 5, 15, 40 y 70 en nino (0 TO 12), joven (13 TO 17), adulto (18 TO 64) y mayor (IS >= 65), una por linea",
   "nino\njoven\nadulto\nmayor", '''
FOR i% = 1 TO 4
    READ e%
    SELECT CASE e%
        CASE 0 TO 12: PRINT "nino"
        CASE 13 TO 17: PRINT "joven"
        CASE 18 TO 64: PRINT "adulto"
        CASE IS >= 65: PRINT "mayor"
    END SELECT
NEXT
DATA 5, 15, 40, 70
''', "CASE admite rangos con TO y comparaciones con IS.")
ej("Parametros por referencia", "defina una SUB Cambia (a%, b%) que intercambie sus parametros; con x% = 1 e y% = 2 escriba x y tras Cambia x%, y% y en otra linea tras Cambia (x%), (y%), separados por un espacio",
   "2 1\n2 1", '''
DECLARE SUB Cambia (a%, b%)
x% = 1: y% = 2
Cambia x%, y%
PRINT LTRIM$(STR$(x%)) + " " + LTRIM$(STR$(y%))
Cambia (x%), (y%)
PRINT LTRIM$(STR$(x%)) + " " + LTRIM$(STR$(y%))
END

SUB Cambia (a%, b%)
    t% = a%: a% = b%: b% = t%
END SUB
''', "Los parametros van por referencia; entre parentesis se pasa una copia y la variable no cambia.")
ej("Recuperarse de un archivo que falta", "intente abrir para leer IA/Lab/no_existe_qb.txt con ON ERROR GOTO; si falla con el error 53 escriba No existe y siga con RESUME Sigue, donde escribe Terminado",
   "No existe\nTerminado", '''
ON ERROR GOTO Fallo
OPEN "IA/Lab/no_existe_qb.txt" FOR INPUT AS #1
PRINT "Abierto"
CLOSE #1
Sigue:
PRINT "Terminado"
END

Fallo:
IF ERR = 53 THEN PRINT "No existe"
RESUME Sigue
''', "Error 53 es archivo no encontrado. RESUME etiqueta sale del tratamiento del error y continua alli.")
ej("Provocar un error propio", "con ERROR 200 provoque un error propio, en la rutina de ON ERROR escriba Error propio 200 (con ERR) y siga con RESUME NEXT para escribir Sigo",
   "Error propio 200\nSigo", '''
ON ERROR GOTO Fallo
ERROR 200
PRINT "Sigo"
END

Fallo:
PRINT "Error propio " + LTRIM$(STR$(ERR))
RESUME NEXT
''', "ERROR n provoca el error n; los numeros altos quedan libres para los propios.")
ej("Constantes y tipos", "defina con CONST el IVA 21 y calcule el precio final de 10, 49.99 y 200 escribiendo cada uno con PRINT USING \"###.##\" precedido de Total:",
   [f"Total:{x * 1.21:6.2f}" for x in (10, 49.99, 200)], '''
CONST IVA = 21
FOR i% = 1 TO 3
    READ p#
    PRINT "Total:";
    PRINT USING "###.##"; p# * (100 + IVA) / 100
NEXT
DATA 10, 49.99, 200
''', "PRINT USING rellena con espacios por la izquierda hasta el ancho de la mascara.")
ej("Leer DATA otra vez con RESTORE", "con dos bloques DATA con etiquetas Frutas (pera, uva) y Colores (rojo, gris), lea con RESTORE primero los colores y luego las frutas y escriba los cuatro en una linea separados por espacios",
   "rojo gris pera uva", '''
RESTORE Colores
READ a$, b$
RESTORE Frutas
READ c$, d$
PRINT a$ + " " + b$ + " " + c$ + " " + d$
END

Frutas:
DATA pera, uva
Colores:
DATA rojo, gris
''', "RESTORE etiqueta coloca la lectura en el primer DATA que haya detras de ella.")
ej("Numeros con mascara", "escriba con PRINT USING el numero 1234567.891 con separador de miles y dos decimales (#########,.##) y en otra linea el 5 con tres cifras y ceros delante hecho con RIGHT$",
   ["1,234,567.89", "005"], '''
PRINT USING "#########,.##"; 1234567.891#
PRINT RIGHT$("000" + LTRIM$(STR$(5)), 3)
''', "La coma antes del punto pone los separadores de miles; el numero necesita doble precision (#).")
ej("Operaciones de bits", "con x% = 172 escriba en una linea separados por espacios: los 4 bits bajos (AND 15), poner el bit 0 (OR 1), cambiar todos los bits de un byte (XOR 255) y si el bit 7 esta encendido (1 o 0)",
   J([172 & 15, 172 | 1, 172 ^ 255, 1]), '''
x% = 172
b% = 0
IF x% AND 128 THEN b% = 1
PRINT LTRIM$(STR$(x% AND 15)) + " " + LTRIM$(STR$(x% OR 1)) + " " + LTRIM$(STR$(x% XOR 255)) + " " + LTRIM$(STR$(b%))
''', "AND, OR y XOR trabajan bit a bit; para mirar un bit se hace AND con su valor.")
ej("Contar bits encendidos", "defina una FUNCTION Bits% (n%) que cuente los bits a 1 con AND y potencias de 2 y escriba los de 0, 255 y 1000 en una linea separados por un espacio",
   J(bin(n).count('1') for n in (0, 255, 1000)), '''
DECLARE FUNCTION Bits% (n%)
PRINT LTRIM$(STR$(Bits%(0))) + " " + LTRIM$(STR$(Bits%(255))) + " " + LTRIM$(STR$(Bits%(1000)))
END

FUNCTION Bits% (n%)
    c% = 0: p& = 1
    DO WHILE p& <= 16384
        IF n% AND p& THEN c% = c% + 1
        p& = p& * 2
    LOOP
    Bits% = c%
END FUNCTION
''', "p recorre 1, 2, 4... hasta 16384; con p& largo el ultimo producto no desborda.")
ej("Recursividad con Ackermann", "defina una FUNCTION Ack& (m&, n&) recursiva (si m=0, n+1; si n=0, Ack(m-1,1); si no, Ack(m-1, Ack(m,n-1))) y escriba Ack(2, 3)",
   "9", '''
DECLARE FUNCTION Ack& (m&, n&)
PRINT LTRIM$(STR$(Ack&(2, 3)))
END

FUNCTION Ack& (m&, n&)
    IF m& = 0 THEN
        Ack& = n& + 1
    ELSEIF n& = 0 THEN
        Ack& = Ack&(m& - 1, 1)
    ELSE
        Ack& = Ack&(m& - 1, Ack&(m&, n& - 1))
    END IF
END FUNCTION
''', "Cada llamada tiene sus variables; los casos simples van primero para que termine.")
ej("Salir de bucles anidados", "busque con dos FOR la primera pareja a, b (a de 1 a 20, b de a a 20) cuyo producto sea 91 y escriba 7 x 13, saliendo de los dos bucles con una bandera y EXIT FOR",
   "7 x 13", '''
hay% = 0
FOR a% = 1 TO 20
    FOR b% = a% TO 20
        IF a% * b% = 91 THEN hay% = -1: EXIT FOR
    NEXT
    IF hay% THEN EXIT FOR
NEXT
PRINT LTRIM$(STR$(a%)) + " x " + LTRIM$(STR$(b%))
''', "EXIT FOR solo sale del bucle de dentro: la bandera avisa al de fuera. Tras EXIT FOR las variables conservan su valor.")

# ---- 5. Registros y archivos ----
ej("Inventario con TYPE", "defina un TYPE Articulo (Nombre AS STRING * 10, Precio AS SINGLE, Cantidad AS INTEGER), guarde en una matriz tornillo 0.5 100, tuerca 0.25 200 y llave 12 3, y escriba el valor total con el formato Total: 136",
   "Total: 136", '''
TYPE Articulo
    Nombre AS STRING * 10
    Precio AS SINGLE
    Cantidad AS INTEGER
END TYPE
DIM a(1 TO 3) AS Articulo
t = 0
FOR i% = 1 TO 3
    READ n$, p, c%
    a(i%).Nombre = n$: a(i%).Precio = p: a(i%).Cantidad = c%
    t = t + a(i%).Precio * a(i%).Cantidad
NEXT
PRINT "Total: " + LTRIM$(STR$(t))
DATA tornillo, 0.5, 100, tuerca, 0.25, 200, llave, 12, 3
''', "READ no lee campos de un registro en todos los QBasic: se lee en variables y se copia.")
ej("Ordenar registros", "con un TYPE Alumno (Nombre AS STRING * 8, Nota AS INTEGER) ordene de mayor a menor nota a Ana 7, Luis 9, Eva 5 y Juan 8 (SWAP de registros enteros) y escriba cada linea con nombre (sin espacios finales), un espacio y nota",
   "Luis 9\nJuan 8\nAna 7\nEva 5", '''
TYPE Alumno
    Nombre AS STRING * 8
    Nota AS INTEGER
END TYPE
DIM a(1 TO 4) AS Alumno
FOR i% = 1 TO 4
    READ n$, v%
    a(i%).Nombre = n$: a(i%).Nota = v%
NEXT
FOR i% = 1 TO 3
    FOR j% = 1 TO 4 - i%
        IF a(j%).Nota < a(j% + 1).Nota THEN SWAP a(j%), a(j% + 1)
    NEXT
NEXT
FOR i% = 1 TO 4
    PRINT RTRIM$(a(i%).Nombre) + " " + LTRIM$(STR$(a(i%).Nota))
NEXT
DATA Ana, 7, Luis, 9, Eva, 5, Juan, 8
''', "SWAP cambia registros completos. Las cadenas fijas se rellenan con espacios: RTRIM$ los quita.")
ej("Contar lineas de un archivo", "escriba en IA/Lab/qb_lineas.txt cinco lineas (linea 1 a linea 5), cierrelo, vuelva a abrirlo y cuente las lineas con EOF y LINE INPUT; escriba Lineas: 5 y borre el archivo con KILL",
   "Lineas: 5", '''
f$ = "IA/Lab/qb_lineas.txt"
OPEN f$ FOR OUTPUT AS #1
FOR i% = 1 TO 5: PRINT #1, "linea" + STR$(i%): NEXT
CLOSE #1
OPEN f$ FOR INPUT AS #1
n% = 0
DO WHILE NOT EOF(1)
    LINE INPUT #1, l$
    n% = n% + 1
LOOP
CLOSE #1
KILL f$
PRINT "Lineas: " + LTRIM$(STR$(n%))
''', "EOF se mira antes de leer. LINE INPUT # lee la linea entera aunque tenga comas.")
ej("Anadir a un archivo con APPEND", "cree IA/Lab/qb_diario.txt con la linea uno, anada con APPEND las lineas dos y tres, lealo y escriba su contenido en una linea separado por espacios; borrelo al final",
   "uno dos tres", '''
f$ = "IA/Lab/qb_diario.txt"
OPEN f$ FOR OUTPUT AS #1: PRINT #1, "uno": CLOSE #1
OPEN f$ FOR APPEND AS #1: PRINT #1, "dos": PRINT #1, "tres": CLOSE #1
r$ = ""
OPEN f$ FOR INPUT AS #1
DO WHILE NOT EOF(1)
    LINE INPUT #1, l$
    r$ = r$ + l$ + " "
LOOP
CLOSE #1
KILL f$
PRINT RTRIM$(r$)
''', "OUTPUT empieza el archivo de cero; APPEND escribe detras de lo que hay.")
ej("Fichero de acceso directo", "con un TYPE Ficha (Codigo AS INTEGER, Nombre AS STRING * 10) y OPEN FOR RANDOM guarde las fichas 1 Ana, 2 Luis y 3 Eva en IA/Lab/qb_fichas.dat, lea solo la 2 con GET y escriba 2 Luis y en otra linea cuantas fichas hay (LOF \\ LEN); borre el archivo",
   "2 Luis\n3", '''
TYPE Ficha
    Codigo AS INTEGER
    Nombre AS STRING * 10
END TYPE
DIM f AS Ficha
a$ = "IA/Lab/qb_fichas.dat"
OPEN a$ FOR RANDOM AS #1 LEN = LEN(f)
FOR i% = 1 TO 3
    READ n$
    f.Codigo = i%: f.Nombre = n$
    PUT #1, i%, f
NEXT
GET #1, 2, f
PRINT LTRIM$(STR$(f.Codigo)) + " " + RTRIM$(f.Nombre)
PRINT LTRIM$(STR$(LOF(1) \\ LEN(f)))
CLOSE #1
KILL a$
DATA Ana, Luis, Eva
''', "LEN = LEN(registro) fija el tamano; GET y PUT van directos a la ficha que se pida.")
ej("Modificar una ficha en disco", "guarde con RANDOM los saldos 100, 200 y 300 (un TYPE con un campo LONG) en IA/Lab/qb_saldos.dat, sume 55 al segundo leyendolo y volviendolo a escribir, y escriba los tres saldos en una linea separados por espacios; borre el archivo",
   "100 255 300", '''
TYPE Cuenta
    Saldo AS LONG
END TYPE
DIM c AS Cuenta
a$ = "IA/Lab/qb_saldos.dat"
OPEN a$ FOR RANDOM AS #1 LEN = LEN(c)
FOR i% = 1 TO 3: c.Saldo = i% * 100: PUT #1, i%, c: NEXT
GET #1, 2, c
c.Saldo = c.Saldo + 55
PUT #1, 2, c
l$ = ""
FOR i% = 1 TO 3
    GET #1, i%, c
    l$ = l$ + LTRIM$(STR$(c.Saldo)) + " "
NEXT
CLOSE #1
KILL a$
PRINT RTRIM$(l$)
''', "Leer, cambiar y escribir en la misma posicion; las otras fichas no se tocan.")
ej("Archivo binario byte a byte", "escriba con OPEN FOR BINARY los bytes 72, 111, 108 y 97 en IA/Lab/qb_bytes.bin con PUT y una cadena de un caracter, vuelva al principio con SEEK, lealos y escriba el texto y en otra linea la longitud con LOF; borre el archivo",
   "Hola\n4", '''
a$ = "IA/Lab/qb_bytes.bin"
OPEN a$ FOR BINARY AS #1
FOR i% = 1 TO 4
    READ v%
    c$ = CHR$(v%)
    PUT #1, , c$
NEXT
SEEK #1, 1
r$ = "": c$ = " "
FOR i% = 1 TO 4
    GET #1, , c$
    r$ = r$ + c$
NEXT
PRINT r$
PRINT LTRIM$(STR$(LOF(1)))
CLOSE #1
KILL a$
DATA 72, 111, 108, 97
''', "GET lee tantos bytes como mida la cadena: con c$ = \" \" se lee uno. Las posiciones empiezan en 1.")
ej("Datos con comas usando WRITE", "guarde con WRITE # en IA/Lab/qb_csv.txt los pares \"Perez, Ana\" 30 y \"Gil, Leo\" 25, lealos con INPUT # y escriba cada uno con el formato Perez, Ana: 30; borre el archivo",
   "Perez, Ana: 30\nGil, Leo: 25", '''
a$ = "IA/Lab/qb_csv.txt"
OPEN a$ FOR OUTPUT AS #1
WRITE #1, "Perez, Ana", 30
WRITE #1, "Gil, Leo", 25
CLOSE #1
OPEN a$ FOR INPUT AS #1
DO WHILE NOT EOF(1)
    INPUT #1, n$, e%
    PRINT n$ + ": " + LTRIM$(STR$(e%))
LOOP
CLOSE #1
KILL a$
''', "WRITE # pone comillas a los textos, asi la coma de dentro no los parte al leer con INPUT #.")
ej("Copiar un archivo de texto", "cree IA/Lab/qb_a.txt con las lineas sol, mar y rio, copielo en mayusculas a IA/Lab/qb_b.txt con dos archivos abiertos a la vez (FREEFILE), escriba el contenido de la copia una linea por cada una y borre los dos",
   "SOL\nMAR\nRIO", '''
a$ = "IA/Lab/qb_a.txt": b$ = "IA/Lab/qb_b.txt"
OPEN a$ FOR OUTPUT AS #1
PRINT #1, "sol": PRINT #1, "mar": PRINT #1, "rio"
CLOSE #1
e% = FREEFILE: OPEN a$ FOR INPUT AS #e%
s% = FREEFILE: OPEN b$ FOR OUTPUT AS #s%
DO WHILE NOT EOF(e%)
    LINE INPUT #e%, l$
    PRINT #s%, UCASE$(l$)
LOOP
CLOSE
OPEN b$ FOR INPUT AS #1
DO WHILE NOT EOF(1): LINE INPUT #1, l$: PRINT l$: LOOP
CLOSE
KILL a$: KILL b$
''', "FREEFILE se pide despues de abrir el anterior; si se piden los dos antes dan el mismo numero.")
ej("Numeros dentro de cadenas", "guarde el entero 513 en una cadena con MKI$, escriba los codigos de sus dos bytes separados por un espacio y en otra linea el numero recuperado con CVI",
   "1 2\n513", '''
c$ = MKI$(513)
PRINT LTRIM$(STR$(ASC(LEFT$(c$, 1)))) + " " + LTRIM$(STR$(ASC(MID$(c$, 2, 1))))
PRINT LTRIM$(STR$(CVI(c$)))
''', "513 = 2 * 256 + 1 y se guarda con el byte bajo primero.")

# ---- 6. Graficos (sin ver la pantalla: se comprueban con POINT) ----
ej("Rectangulo relleno en SCREEN 13", "en SCREEN 13 dibuje un rectangulo relleno de color 4 de (10,10) a (29,19), cuente con POINT los puntos de color 4 de toda la pantalla (320x200) y, de vuelta en SCREEN 0, escriba Puntos: 200",
   "Puntos: 200", '''
SCREEN 13
LINE (10, 10)-(29, 19), 4, BF
n& = 0
FOR y% = 0 TO 199
    FOR x% = 0 TO 319
        IF POINT(x%, y%) = 4 THEN n& = n& + 1
    NEXT
NEXT
SCREEN 0
PRINT "Puntos: " + LTRIM$(STR$(n&))
''', "BF rellena e incluye los dos extremos: 20 x 10 puntos. POINT se lee antes de cambiar de SCREEN.")
ej("Borde de un cuadro", "en SCREEN 13 dibuje solo el borde (LINE con B) de un cuadro de (50,50) a (59,59) de color 2 y cuente sus puntos con POINT; en SCREEN 0 escriba Borde: 36",
   "Borde: 36", '''
SCREEN 13
LINE (50, 50)-(59, 59), 2, B
n% = 0
FOR y% = 45 TO 65
    FOR x% = 45 TO 65
        IF POINT(x%, y%) = 2 THEN n% = n% + 1
    NEXT
NEXT
SCREEN 0
PRINT "Borde: " + LTRIM$(STR$(n%))
''', "Un cuadro de 10 x 10 tiene 4 x 10 - 4 puntos de borde: las esquinas se cuentan una vez.")
ej("Circulo relleno con PAINT", "en SCREEN 13 dibuje un circulo de centro (100,100), radio 20 y color 2, rellenelo con PAINT del color 5 hasta el borde 2 y escriba en SCREEN 0 los colores del centro y de la esquina (0,0) separados por un espacio",
   "5 0", '''
SCREEN 13
CIRCLE (100, 100), 20, 2
PAINT (100, 100), 5, 2
a% = POINT(100, 100): b% = POINT(0, 0)
SCREEN 0
PRINT LTRIM$(STR$(a%)) + " " + LTRIM$(STR$(b%))
''', "PAINT (x, y), relleno, borde: si el borde no coincide con el del circulo se pinta toda la pantalla.")
ej("Mover una figura con GET y PUT", "en SCREEN 13 dibuje un cuadro relleno de 8x8 de color 14 en (0,0), guardelo con GET, borrelo con PUT y XOR, pongalo en (100,50) con PUT y PSET y escriba en SCREEN 0 los colores de (3,3) y (103,53) separados por un espacio",
   "0 14", '''
DIM f%(0 TO 40)
SCREEN 13
LINE (0, 0)-(7, 7), 14, BF
GET (0, 0)-(7, 7), f%
PUT (0, 0), f%, XOR
PUT (100, 50), f%, PSET
a% = POINT(3, 3): b% = POINT(103, 53)
SCREEN 0
PRINT LTRIM$(STR$(a%)) + " " + LTRIM$(STR$(b%))
''', "PUT con XOR sobre la misma figura la borra. La matriz necesita 4 bytes mas los puntos: en SCREEN 13, (4 + 64) / 2 = 34 enteros.")
ej("Dibujar con DRAW", "en SCREEN 13 con DRAW vaya a (50,50) sin pintar, ponga color 3 y trace un cuadrado de lado 10 (derecha, abajo, izquierda, arriba); escriba en SCREEN 0 los colores de (60,55), (55,60) y (55,55) separados por un espacio",
   "3 3 0", '''
SCREEN 13
DRAW "BM50,50 C3 R10 D10 L10 U10"
a% = POINT(60, 55): b% = POINT(55, 60): c% = POINT(55, 55)
SCREEN 0
PRINT LTRIM$(STR$(a%)) + " " + LTRIM$(STR$(b%)) + " " + LTRIM$(STR$(c%))
''', "B antes de un movimiento no pinta; C cambia el color; R, D, L y U son los lados.")
ej("Tablero de ajedrez", "en SCREEN 13 dibuje un tablero de 8x8 casillas de 10 puntos desde (0,0), con color 15 las casillas en que fila + columna es par, cuente los puntos de color 15 y escriba en SCREEN 0 Blancos: 3200",
   "Blancos: 3200", '''
SCREEN 13
FOR f% = 0 TO 7
    FOR c% = 0 TO 7
        IF (f% + c%) MOD 2 = 0 THEN LINE (c% * 10, f% * 10)-(c% * 10 + 9, f% * 10 + 9), 15, BF
    NEXT
NEXT
n% = 0
FOR y% = 0 TO 79: FOR x% = 0 TO 79
    IF POINT(x%, y%) = 15 THEN n% = n% + 1
NEXT: NEXT
SCREEN 0
PRINT "Blancos: " + LTRIM$(STR$(n%))
''', "Cada casilla llega hasta +9, no +10, para no pisar la siguiente: 32 casillas de 100 puntos.")
ej("Diagonal con PSET", "en SCREEN 13 dibuje con PSET la diagonal de (0,0) a (99,99) de color 7, borre con PRESET los puntos de coordenadas multiplos de 10 y escriba en SCREEN 0 cuantos puntos de color 7 quedan con el formato Quedan: 90",
   "Quedan: 90", '''
SCREEN 13
FOR i% = 0 TO 99: PSET (i%, i%), 7: NEXT
FOR i% = 0 TO 99 STEP 10: PRESET (i%, i%): NEXT
n% = 0
FOR i% = 0 TO 99
    IF POINT(i%, i%) = 7 THEN n% = n% + 1
NEXT
SCREEN 0
PRINT "Quedan: " + LTRIM$(STR$(n%))
''', "PRESET sin color pinta con el color del fondo.")
ej("Grafica de barras", "en SCREEN 13 dibuje barras de 20 puntos de ancho separadas 10, con la base en y = 150, para los valores 30, 80 y 50 (colores 1, 2 y 3) y, midiendo con POINT la altura de cada una en su centro, escriba en SCREEN 0 las tres alturas separadas por un espacio",
   "30 80 50", '''
SCREEN 13
FOR i% = 0 TO 2
    READ v%
    LINE (i% * 30, 151 - v%)-(i% * 30 + 19, 150), i% + 1, BF
NEXT
l$ = ""
FOR i% = 0 TO 2
    h% = 0
    DO WHILE POINT(i% * 30 + 10, 150 - h%) = i% + 1
        h% = h% + 1
    LOOP
    l$ = l$ + LTRIM$(STR$(h%)) + " "
NEXT
SCREEN 0
PRINT RTRIM$(l$)
DATA 30, 80, 50
''', "La y crece hacia abajo: la barra empieza en base - alto + 1.")
ej("Texto en una posicion", "borre la pantalla con CLS, escriba X en la fila 5 y columna 10 con LOCATE, lea con SCREEN(5, 10) el codigo de la letra y escribalo en la fila 8 con el formato Codigo: 88",
   "Codigo: 88", '''
CLS
LOCATE 5, 10: PRINT "X";
c% = SCREEN(5, 10)
LOCATE 8, 1
PRINT "Codigo: " + LTRIM$(STR$(c%))
''', "LOCATE fila, columna (al reves que en los graficos). SCREEN(f, c) como funcion da el codigo de la letra.")
ej("Simetria de un dibujo", "en SCREEN 13 pinte de color 9 los puntos (10,5), (12,7) y (15,9) y sus simetricos respecto a la columna 160 (x pasa a 320 - x), cuente cuantos puntos de color 9 hay con x mayor que 160 y escriba en SCREEN 0 Derecha: 3",
   "Derecha: 3", '''
SCREEN 13
FOR i% = 1 TO 3
    READ x%, y%
    PSET (x%, y%), 9
    PSET (320 - x%, y%), 9
NEXT
n% = 0
FOR y% = 0 TO 20: FOR x% = 161 TO 319
    IF POINT(x%, y%) = 9 THEN n% = n% + 1
NEXT: NEXT
SCREEN 0
PRINT "Derecha: " + LTRIM$(STR$(n%))
DATA 10, 5, 12, 7, 15, 9
''', "La columna simetrica es 2 * eje - x.")
def mandel():
    n = 0
    for j in range(20):
        for i in range(30):
            c = complex(-2 + i * 0.125, -1.25 + j * 0.125); z = 0; k = 0
            while k < 30 and abs(z) ** 2 <= 4: z = z * z + c; k += 1
            n += k == 30
    return n
ej("Conjunto de Mandelbrot", "en SCREEN 13 pinte de color 1 los puntos (i,j), i de 0 a 29 y j de 0 a 19, que sigan con x*x+y*y <= 4 tras 30 vueltas de z = z*z + c, con c = (-2 + i*0.125, -1.25 + j*0.125) en doble precision; cuentelos con POINT y escriba en SCREEN 0 Dentro: seguido del numero",
   f"Dentro: {mandel()}", '''
SCREEN 13
FOR j% = 0 TO 19
    FOR i% = 0 TO 29
        a# = -2 + i% * .125: b# = -1.25 + j% * .125
        x# = 0: y# = 0: k% = 0
        DO WHILE k% < 30 AND x# * x# + y# * y# <= 4
            t# = x# * x# - y# * y# + a#
            y# = 2 * x# * y# + b#
            x# = t#
            k% = k% + 1
        LOOP
        IF k% = 30 THEN PSET (i%, j%), 1
    NEXT
NEXT
n% = 0
FOR j% = 0 TO 19: FOR i% = 0 TO 29
    IF POINT(i%, j%) = 1 THEN n% = n% + 1
NEXT: NEXT
SCREEN 0
PRINT "Dentro: " + LTRIM$(STR$(n%))
''', "x nueva se guarda en t hasta calcular y, que necesita la x antigua.")

# ---- 7. Fechas, juegos y simulaciones ----
ej("Dia de la semana", "defina una FUNCTION Dia$ (d%, m%, a%) con la formula de Zeller que devuelva el dia de la semana en minusculas y sin tildes y escriba los del 12/10/1492 (calendario gregoriano), 20/7/1969 y 1/1/2000, uno por linea",
   [["lunes", "martes", "miercoles", "jueves", "viernes", "sabado", "domingo"][__import__('datetime').date(a, m, d).weekday()] for d, m, a in ((12, 10, 1492), (20, 7, 1969), (1, 1, 2000))], '''
DECLARE FUNCTION Dia$ (d%, m%, a%)
PRINT Dia$(12, 10, 1492)
PRINT Dia$(20, 7, 1969)
PRINT Dia$(1, 1, 2000)
END

FUNCTION Dia$ (d%, m%, a%)
    mm% = m%: aa% = a%
    IF mm% < 3 THEN mm% = mm% + 12: aa% = aa% - 1
    k% = aa% MOD 100: s% = aa% \\ 100
    h% = (d% + 13 * (mm% + 1) \\ 5 + k% + k% \\ 4 + s% \\ 4 + 5 * s%) MOD 7
    SELECT CASE h%
        CASE 0: Dia$ = "sabado"
        CASE 1: Dia$ = "domingo"
        CASE 2: Dia$ = "lunes"
        CASE 3: Dia$ = "martes"
        CASE 4: Dia$ = "miercoles"
        CASE 5: Dia$ = "jueves"
        CASE 6: Dia$ = "viernes"
    END SELECT
END FUNCTION
''', "Enero y febrero cuentan como meses 13 y 14 del ano anterior; 0 es sabado.")
ej("Dias entre dos fechas", "defina una FUNCTION Dias& (d%, m%, a%) que numere los dias (con anos bisiestos) y escriba cuantos hay entre el 1/1/2000 y el 20/12/2026",
   (__import__('datetime').date(2026, 12, 20) - __import__('datetime').date(2000, 1, 1)).days.__str__(), '''
DECLARE FUNCTION Dias& (d%, m%, a%)
PRINT LTRIM$(STR$(Dias&(20, 12, 2026) - Dias&(1, 1, 2000)))
END

FUNCTION Dias& (d%, m%, a%)
    mm& = m%: aa& = a%
    IF mm& < 3 THEN mm& = mm& + 12: aa& = aa& - 1
    Dias& = 365 * aa& + aa& \\ 4 - aa& \\ 100 + aa& \\ 400 + (153 * (mm& - 3) + 2) \\ 5 + d%
END FUNCTION
''', "Contando el ano desde marzo, el dia extra de febrero queda al final. Todo en enteros largos.")
ej("Tres en raya", "defina una FUNCTION Gana$ (t$) que reciba un tablero de 9 letras por filas y devuelva X, O o un guion si nadie gana, y escriba el resultado de \"XXXOO----\", \"XOXXOO-O-\" y \"XOXOXOOXO\", uno por linea",
   "X\nO\n-", '''
DECLARE FUNCTION Gana$ (t$)
PRINT Gana$("XXXOO----")
PRINT Gana$("XOXXOO-O-")
PRINT Gana$("XOXOXOOXO")
END

FUNCTION Gana$ (t$)
    l$ = "123456789147258369159357": r$ = "-"
    FOR i% = 1 TO 24 STEP 3
        a$ = MID$(t$, VAL(MID$(l$, i%, 1)), 1)
        b$ = MID$(t$, VAL(MID$(l$, i% + 1, 1)), 1)
        c$ = MID$(t$, VAL(MID$(l$, i% + 2, 1)), 1)
        IF a$ <> "-" AND a$ = b$ AND b$ = c$ THEN r$ = a$
    NEXT
    Gana$ = r$
END FUNCTION
''', "Las 8 lineas posibles van escritas en una cadena, de tres en tres.")
def vida(g, n):
    g = set(g)
    for _ in range(n):
        c = {}
        for x, y in g:
            for a in (-1, 0, 1):
                for b in (-1, 0, 1):
                    if a or b: c[x+a, y+b] = c.get((x+a, y+b), 0) + 1
        g = {p for p, k in c.items() if k == 3 or k == 2 and p in g}
    return g
g1 = vida({(2, 1), (3, 2), (1, 3), (2, 3), (3, 3)}, 4)
ej("Juego de la vida", "en un tablero de 6x6 ponga un planeador en (fila,columna) (1,2) (2,3) (3,1) (3,2) (3,3), avance 4 generaciones del juego de la vida y escriba las 6 filas con # para las vivas y punto para las muertas",
   [''.join('#' if (x, y) in g1 else '.' for x in range(1, 7)) for y in range(1, 7)], '''
DIM a%(0 TO 7, 0 TO 7), b%(0 TO 7, 0 TO 7)
a%(1, 2) = 1: a%(2, 3) = 1: a%(3, 1) = 1: a%(3, 2) = 1: a%(3, 3) = 1
FOR g% = 1 TO 4
    FOR f% = 1 TO 6: FOR c% = 1 TO 6
        v% = -a%(f%, c%)
        FOR i% = -1 TO 1: FOR j% = -1 TO 1: v% = v% + a%(f% + i%, c% + j%): NEXT: NEXT
        b%(f%, c%) = 0
        IF v% = 3 OR (v% = 2 AND a%(f%, c%) = 1) THEN b%(f%, c%) = 1
    NEXT: NEXT
    FOR f% = 1 TO 6: FOR c% = 1 TO 6: a%(f%, c%) = b%(f%, c%): NEXT: NEXT
NEXT
FOR f% = 1 TO 6
    l$ = ""
    FOR c% = 1 TO 6
        IF a%(f%, c%) THEN l$ = l$ + "#" ELSE l$ = l$ + "."
    NEXT
    PRINT l$
NEXT
''', "Se calcula en otra matriz para no mezclar generaciones; un borde de ceros evita mirar los limites.")
def lcg(n):
    s = 7; r = []
    for _ in range(n): s = (s * 137 + 59) % 1000; r.append(s % 6 + 1)
    return r
ej("Dado con generador propio", "haga un generador s = (s * 137 + 59) MOD 1000 empezando en s& = 7 y escriba en una linea separadas por espacios 10 tiradas de dado (s MOD 6 + 1)",
   J(lcg(10)), '''
s& = 7: l$ = ""
FOR i% = 1 TO 10
    s& = (s& * 137 + 59) MOD 1000
    l$ = l$ + LTRIM$(STR$(s& MOD 6 + 1)) + " "
NEXT
PRINT RTRIM$(l$)
''', "Con & porque 999 * 137 no cabe en un entero corto. Asi el azar se repite igual y se puede comprobar.")
ej("Azar dentro de un rango", "con RND saque 500 numeros enteros entre 5 y 10, compruebe que ninguno se sale y que salen los seis valores y escriba Rango correcto",
   "Rango correcto", '''
DIM c%(0 TO 20)
RANDOMIZE 1
FOR i% = 1 TO 500
    n% = INT(RND * 6) + 5
    c%(n%) = c%(n%) + 1
NEXT
s% = 0: ok% = -1
FOR n% = 5 TO 10
    s% = s% + c%(n%)
    IF c%(n%) = 0 THEN ok% = 0
NEXT
IF ok% AND s% = 500 THEN PRINT "Rango correcto" ELSE PRINT "Fallo"
''', "INT(RND * (max - min + 1)) + min; RND nunca llega a 1.")
ej("Adivinar un numero", "simule que el ordenador adivina el 73 entre 1 y 100 probando siempre la mitad del intervalo (division entera) y escriba en una linea sus intentos separados por espacios",
   "50 75 62 68 71 73", '''
lo% = 1: hi% = 100: l$ = ""
DO
    m% = (lo% + hi%) \\ 2
    l$ = l$ + LTRIM$(STR$(m%)) + " "
    IF m% < 73 THEN lo% = m% + 1
    IF m% > 73 THEN hi% = m% - 1
LOOP UNTIL m% = 73
PRINT RTRIM$(l$)
''', "Es la busqueda binaria: cada intento quita la mitad de los que quedan.")
ej("El ahorcado", "con la palabra QBASIC y las letras probadas A, E, S, B escriba la palabra con guiones bajos en las letras no acertadas y en otra linea Fallos: 1",
   "_BAS__\nFallos: 1", '''
p$ = "QBASIC": l$ = "AESB": r$ = "": f% = 0
FOR i% = 1 TO LEN(p$)
    c$ = MID$(p$, i%, 1)
    IF INSTR(l$, c$) THEN r$ = r$ + c$ ELSE r$ = r$ + "_"
NEXT
FOR i% = 1 TO LEN(l$)
    IF INSTR(p$, MID$(l$, i%, 1)) = 0 THEN f% = f% + 1
NEXT
PRINT r$
PRINT "Fallos: " + LTRIM$(STR$(f%))
''', "Se usa INSTR en los dos sentidos: letras de la palabra en las probadas y al reves.")
ej("Rebote de una pelota", "una pelota va por las columnas 1 a 10 empezando en la 8 y avanzando 1 hacia la derecha; al llegar a 10 o a 1 cambia de sentido; escriba en una linea las 14 primeras posiciones (incluida la 8) separadas por espacios",
   "8 9 10 9 8 7 6 5 4 3 2 1 2 3", '''
x% = 8: d% = 1: l$ = ""
FOR i% = 1 TO 14
    l$ = l$ + LTRIM$(STR$(x%)) + " "
    IF x% = 10 THEN d% = -1
    IF x% = 1 THEN d% = 1
    x% = x% + d%
NEXT
PRINT RTRIM$(l$)
''', "El sentido se decide antes de mover, asi nunca se sale del borde.")
ej("Calculadora de expresiones sencillas", "lea de DATA las expresiones \"12 + 30\", \"7 * 8\", \"9 - 14\" y \"20 / 8\" (numero espacio signo espacio numero), calculelas con VAL y SELECT CASE y escriba un resultado por linea sin espacios de mas",
   "42\n56\n-5\n2.5", '''
FOR i% = 1 TO 4
    READ t$
    p% = INSTR(t$, " ")
    a = VAL(LEFT$(t$, p% - 1))
    s$ = MID$(t$, p% + 1, 1)
    b = VAL(MID$(t$, p% + 3))
    SELECT CASE s$
        CASE "+": r = a + b
        CASE "-": r = a - b
        CASE "*": r = a * b
        CASE "/": r = a / b
    END SELECT
    PRINT LTRIM$(STR$(r))
NEXT
DATA "12 + 30", "7 * 8", "9 - 14", "20 / 8"
''', "El signo se busca detras del primer espacio, asi un numero negativo no confunde.")
ej("Factura con columnas", "escriba una factura de las lineas pan 2 1.20, leche 3 0.95 y queso 1 7.50 (articulo, unidades, precio) con PRINT USING \"\\      \\ ## ###.##\" para nombre, unidades e importe, y la ultima linea TOTAL seguida del total con mascara ####.##",
   [f"{n:<8} {u:2d} {u*p:6.2f}" for n, u, p in (("pan", 2, 1.2), ("leche", 3, .95), ("queso", 1, 7.5))] + ["TOTAL" + f"{2.4 + 2.85 + 7.5:7.2f}"], '''
t# = 0
FOR i% = 1 TO 3
    READ n$, u%, p#
    PRINT USING "\\      \\ ## ###.##"; n$; u%; u% * p#
    t# = t# + u% * p#
NEXT
PRINT "TOTAL";
PRINT USING "####.##"; t#
DATA pan, 2, 1.20, leche, 3, 0.95, queso, 1, 7.50
''', "Entre barras invertidas, el ancho del texto es el numero de espacios mas 2.")

# ---- 8. Retos: en los apuntes va solo la idea ----
RETO = True
ej("Reto ocho reinas", "cuente con una SUB recursiva cuantas formas hay de poner 6 reinas en un tablero de 6x6 sin que se ataquen y escriba Soluciones: 4",
   "Soluciones: 4", '''
DECLARE SUB Pon (f%)
DIM SHARED col%(1 TO 6), total%
Pon 1
PRINT "Soluciones: " + LTRIM$(STR$(total%))
END
SUB Pon (f%)
    IF f% > 6 THEN total% = total% + 1: EXIT SUB
    FOR c% = 1 TO 6
        ok% = -1
        FOR k% = 1 TO f% - 1
            IF col%(k%) = c% OR ABS(col%(k%) - c%) = f% - k% THEN ok% = 0
        NEXT
        IF ok% THEN col%(f%) = c%: Pon f% + 1
    NEXT
END SUB
''', "Una reina por fila: guarda la columna de cada fila, comprueba columna y diagonales (ABS) con las anteriores y llama a la fila siguiente.")
ej("Reto permutaciones", "escriba en orden alfabetico las 6 permutaciones de las letras ABC, una por linea, con una SUB recursiva Permuta (hecho$, quedan$)",
   [''.join(p) for p in __import__('itertools').permutations("ABC")], '''
DECLARE SUB Permuta (h$, q$)
Permuta "", "ABC"
END
SUB Permuta (h$, q$)
    IF q$ = "" THEN PRINT h$: EXIT SUB
    FOR i% = 1 TO LEN(q$)
        Permuta h$ + MID$(q$, i%, 1), LEFT$(q$, i% - 1) + MID$(q$, i% + 1)
    NEXT
END SUB
''', "Cada letra que queda pasa al final de lo hecho y se llama otra vez sin ella; cuando no queda ninguna se escribe.")
ej("Reto expresiones con parentesis", "defina funciones recursivas Expr, Term y Fact que calculen expresiones con + - * / y parentesis de numeros enteros sin espacios y escriba el valor de \"2+3*4\", \"(2+3)*4\" y \"100/(2+3)-7\", uno por linea",
   "14\n20\n13", '''
DECLARE FUNCTION Expr# ()
DECLARE FUNCTION Term# ()
DECLARE FUNCTION Fact# ()
DIM SHARED t$, p%
FOR i% = 1 TO 3
    READ t$: p% = 1
    PRINT LTRIM$(STR$(Expr#))
NEXT
DATA "2+3*4", "(2+3)*4", "100/(2+3)-7"
END
FUNCTION Expr#
    v# = Term#
    DO
        c$ = MID$(t$, p%, 1)
        IF c$ = "+" THEN
            p% = p% + 1: v# = v# + Term#
        ELSEIF c$ = "-" THEN
            p% = p% + 1: v# = v# - Term#
        ELSE
            EXIT DO
        END IF
    LOOP
    Expr# = v#
END FUNCTION
FUNCTION Term#
    v# = Fact#
    DO
        c$ = MID$(t$, p%, 1)
        IF c$ = "*" THEN
            p% = p% + 1: v# = v# * Fact#
        ELSEIF c$ = "/" THEN
            p% = p% + 1: v# = v# / Fact#
        ELSE
            EXIT DO
        END IF
    LOOP
    Term# = v#
END FUNCTION
FUNCTION Fact#
    IF MID$(t$, p%, 1) = "(" THEN
        p% = p% + 1: v# = Expr#: p% = p% + 1
    ELSE
        v# = 0
        DO WHILE MID$(t$, p%, 1) >= "0" AND MID$(t$, p%, 1) <= "9"
            v# = v# * 10 + VAL(MID$(t$, p%, 1)): p% = p% + 1
        LOOP
    END IF
    Fact# = v#
END FUNCTION
''', "El texto y la posicion van en DIM SHARED. Expr suma y resta Term, Term multiplica y divide Fact, y Fact es un numero o una Expr entre parentesis.")
ej("Reto camino mas corto", "en el laberinto de 5 filas \"S.#..\", \".#...\", \"...#.\", \"##.#.\", \"....E\" (# es pared) busque con una cola (anchura) los pasos minimos de S a E moviendose en 4 direcciones y escriba Pasos: 8",
   "Pasos: 8", '''
DIM m$(1 TO 5), d%(0 TO 6, 0 TO 6), qf%(1 TO 60), qc%(1 TO 60)
FOR i% = 1 TO 5: READ m$(i%): NEXT
a% = 1: b% = 1: qf%(1) = 1: qc%(1) = 1: d%(1, 1) = 1
DO WHILE a% <= b%
    f% = qf%(a%): c% = qc%(a%): a% = a% + 1
    IF MID$(m$(f%), c%, 1) = "E" THEN PRINT "Pasos: " + LTRIM$(STR$(d%(f%, c%) - 1)): END
    RESTORE Dirs
    FOR k% = 1 TO 4
        READ x%, y%
        nf% = f% + x%: nc% = c% + y%
        IF nf% >= 1 AND nf% <= 5 AND nc% >= 1 AND nc% <= 5 THEN
            IF MID$(m$(nf%), nc%, 1) <> "#" AND d%(nf%, nc%) = 0 THEN
                d%(nf%, nc%) = d%(f%, c%) + 1
                b% = b% + 1: qf%(b%) = nf%: qc%(b%) = nc%
            END IF
        END IF
    NEXT
LOOP
END
DATA "S.#..", ".#...", "...#.", "##.#.", "....E"
Dirs:
DATA 0, 1, 1, 0, 0, -1, -1, 0
''', "Guarda en una cola las casillas por visitar y en una matriz la distancia + 1 (0 es sin visitar). Los limites se miran en un IF aparte, antes de leer la casilla. Las lineas con # en DATA van entre comillas.")
ej("Reto sudoku de cuatro", "resuelva por prueba y vuelta atras (recursivo) el sudoku de 4x4 con bloques de 2x2 dado por filas 1000 / 0030 / 0400 / 0002 (0 es vacio) y escriba las 4 filas sin espacios",
   "", '''
DECLARE SUB Resuelve (n%)
DECLARE FUNCTION Cabe% (n%, v%)
DIM SHARED s%(0 TO 15), hecho%
t$ = "1000003004000002"
FOR i% = 0 TO 15: s%(i%) = VAL(MID$(t$, i% + 1, 1)): NEXT
Resuelve 0
END
SUB Resuelve (n%)
    IF hecho% THEN EXIT SUB
    IF n% = 16 THEN
        FOR f% = 0 TO 3
            l$ = ""
            FOR c% = 0 TO 3: l$ = l$ + LTRIM$(STR$(s%(f% * 4 + c%))): NEXT
            PRINT l$
        NEXT
        hecho% = -1: EXIT SUB
    END IF
    IF s%(n%) THEN Resuelve n% + 1: EXIT SUB
    FOR v% = 1 TO 4
        IF Cabe%(n%, v%) THEN s%(n%) = v%: Resuelve n% + 1: s%(n%) = 0
    NEXT
END SUB
FUNCTION Cabe% (n%, v%)
    r% = -1
    FOR k% = 0 TO 15
        IF s%(k%) = v% THEN
            IF k% \\ 4 = n% \\ 4 OR k% MOD 4 = n% MOD 4 THEN r% = 0
            IF k% \\ 8 = n% \\ 8 AND (k% MOD 4) \\ 2 = (n% MOD 4) \\ 2 THEN r% = 0
        END IF
    NEXT
    Cabe% = r%
END FUNCTION
''', "Numera las casillas de 0 a 15; en cada vacia prueba 1 a 4 si cabe en su fila, columna y bloque, llama a la siguiente y, al volver, la deja a 0. Una bandera compartida para al encontrar la solucion.")
ej("Reto suma de numeros grandes", "sume con cadenas, cifra a cifra, 99999999999999999999 y 123456789012345678901 y escriba el resultado exacto",
   str(99999999999999999999 + 123456789012345678901), '''
DECLARE FUNCTION Suma$ (a$, b$)
PRINT Suma$("99999999999999999999", "123456789012345678901")
END
FUNCTION Suma$ (a$, b$)
    x$ = a$: y$ = b$
    DO WHILE LEN(x$) < LEN(y$): x$ = "0" + x$: LOOP
    DO WHILE LEN(y$) < LEN(x$): y$ = "0" + y$: LOOP
    l% = 0: r$ = ""
    FOR i% = LEN(x$) TO 1 STEP -1
        v% = VAL(MID$(x$, i%, 1)) + VAL(MID$(y$, i%, 1)) + l%
        r$ = CHR$(48 + v% MOD 10) + r$: l% = v% \\ 10
    NEXT
    IF l% THEN r$ = "1" + r$
    Suma$ = r$
END FUNCTION
''', "Iguala las longitudes con ceros delante, suma de derecha a izquierda con llevada y anade la ultima llevada.")
ej("Reto factorial de 30", "calcule el factorial exacto de 30 guardando una cifra en cada elemento de una matriz y escribalo",
   str(math.factorial(30)), '''
DIM c%(1 TO 50)
c%(1) = 1: n% = 1
FOR k% = 2 TO 30
    l% = 0
    FOR i% = 1 TO n%
        v% = c%(i%) * k% + l%
        c%(i%) = v% MOD 10: l% = v% \\ 10
    NEXT
    DO WHILE l% > 0
        n% = n% + 1: c%(n%) = l% MOD 10: l% = l% \\ 10
    LOOP
NEXT
r$ = ""
FOR i% = n% TO 1 STEP -1: r$ = r$ + CHR$(48 + c%(i%)): NEXT
PRINT r$
''', "La cifra 1 es la de las unidades; multiplica todas por k llevando lo que pasa de 9 y alarga el numero mientras quede llevada.")
ej("Reto base de datos con indice", "guarde con RANDOM en IA/Lab/qb_indice.dat las fichas Zoe 31, Ana 25, Luis 40 y Eva 19 (TYPE con Nombre AS STRING * 8 y Edad AS INTEGER), haga en memoria un indice de posiciones ordenado por nombre y escriba las fichas en ese orden leyendolas con GET, formato Ana 25; borre el archivo",
   "Ana 25\nEva 19\nLuis 40\nZoe 31", '''
TYPE Ficha
    Nombre AS STRING * 8
    Edad AS INTEGER
END TYPE
DIM f AS Ficha, n$(1 TO 4), p%(1 TO 4)
a$ = "IA/Lab/qb_indice.dat"
OPEN a$ FOR RANDOM AS #1 LEN = LEN(f)
FOR i% = 1 TO 4
    READ x$, e%
    f.Nombre = x$: f.Edad = e%: PUT #1, i%, f
    n$(i%) = x$: p%(i%) = i%
NEXT
FOR i% = 1 TO 3: FOR j% = i% + 1 TO 4
    IF n$(p%(j%)) < n$(p%(i%)) THEN SWAP p%(i%), p%(j%)
NEXT: NEXT
FOR i% = 1 TO 4
    GET #1, p%(i%), f
    PRINT RTRIM$(f.Nombre) + " " + LTRIM$(STR$(f.Edad))
NEXT
CLOSE #1
KILL a$
DATA Zoe, 31, Ana, 25, Luis, 40, Eva, 19
''', "Ordena solo una matriz con los numeros de ficha (SWAP de posiciones), comparando los nombres a los que apuntan; el archivo no se mueve.")
ej("Reto relleno de zonas", "sin PAINT: en SCREEN 13 dibuje el borde de un cuadro de (10,10) a (20,20) de color 4 y rellene su interior de color 6 desde (15,15) con una pila propia de puntos; cuente los de color 6 y escriba en SCREEN 0 Interior: 81",
   "Interior: 81", '''
DIM px%(1 TO 2000), py%(1 TO 2000)
SCREEN 13
LINE (10, 10)-(20, 20), 4, B
n% = 1: px%(1) = 15: py%(1) = 15
DO WHILE n% > 0
    x% = px%(n%): y% = py%(n%): n% = n% - 1
    IF POINT(x%, y%) = 0 THEN
        PSET (x%, y%), 6
        n% = n% + 1: px%(n%) = x% + 1: py%(n%) = y%
        n% = n% + 1: px%(n%) = x% - 1: py%(n%) = y%
        n% = n% + 1: px%(n%) = x%: py%(n%) = y% + 1
        n% = n% + 1: px%(n%) = x%: py%(n%) = y% - 1
    END IF
LOOP
c% = 0
FOR y% = 0 TO 40: FOR x% = 0 TO 40
    IF POINT(x%, y%) = 6 THEN c% = c% + 1
NEXT: NEXT
SCREEN 0
PRINT "Interior: " + LTRIM$(STR$(c%))
''', "Saca un punto de la pila; si esta a 0 pintalo y mete sus cuatro vecinos. El borde de otro color lo detiene.")
ej("Reto serpiente", "simule una serpiente de longitud 3 en las casillas (fila,columna) (3,3) cabeza, (3,2), (3,1); ejecute los movimientos DDBBI (D derecha, B abajo, I izquierda) y escriba en una linea las tres casillas finales de cabeza a cola con el formato 5,4 5,5 4,5",
   "5,4 5,5 4,5", '''
DIM f%(1 TO 3), c%(1 TO 3)
FOR i% = 1 TO 3: f%(i%) = 3: c%(i%) = 4 - i%: NEXT
m$ = "DDBBI"
FOR k% = 1 TO LEN(m$)
    FOR i% = 3 TO 2 STEP -1: f%(i%) = f%(i% - 1): c%(i%) = c%(i% - 1): NEXT
    SELECT CASE MID$(m$, k%, 1)
        CASE "D": c%(1) = c%(1) + 1
        CASE "I": c%(1) = c%(1) - 1
        CASE "B": f%(1) = f%(1) + 1
        CASE "A": f%(1) = f%(1) - 1
    END SELECT
NEXT
l$ = ""
FOR i% = 1 TO 3: l$ = l$ + LTRIM$(STR$(f%(i%))) + "," + LTRIM$(STR$(c%(i%))) + " ": NEXT
PRINT RTRIM$(l$)
''', "En cada paso cada trozo ocupa el sitio del anterior, empezando por la cola, y despues se mueve la cabeza.")
ej("Reto cambio optimo", "con monedas de 1, 5, 12 y 25 calcule por programacion dinamica el menor numero de monedas para pagar 16, 30 y 63 y escribalos en una linea separados por un espacio",
   "", '''
DIM m%(0 TO 63), v%(1 TO 4)
FOR i% = 1 TO 4: READ v%(i%): NEXT
FOR n% = 1 TO 63
    m%(n%) = 999
    FOR i% = 1 TO 4
        IF v%(i%) <= n% THEN
            IF m%(n% - v%(i%)) + 1 < m%(n%) THEN m%(n%) = m%(n% - v%(i%)) + 1
        END IF
    NEXT
NEXT
PRINT LTRIM$(STR$(m%(16))) + " " + LTRIM$(STR$(m%(30))) + " " + LTRIM$(STR$(m%(63)))
DATA 1, 5, 12, 25
''', "Coger siempre la moneda mayor falla (16 = 5+5+5+1, no 12+1+1+1+1). Para cada cantidad de 1 a 63 guarda el minimo: 1 + el de la cantidad menos cada moneda.")
ej("Reto subsecuencia comun", "calcule con una matriz la longitud de la subsecuencia comun mas larga de \"PROGRAMA\" y \"PANORAMA\" y escriba Longitud: seguido del numero",
   "", '''
a$ = "PROGRAMA": b$ = "PANORAMA"
DIM t%(0 TO 8, 0 TO 8)
FOR i% = 1 TO 8: FOR j% = 1 TO 8
    IF MID$(a$, i%, 1) = MID$(b$, j%, 1) THEN
        t%(i%, j%) = t%(i% - 1, j% - 1) + 1
    ELSEIF t%(i% - 1, j%) > t%(i%, j% - 1) THEN
        t%(i%, j%) = t%(i% - 1, j%)
    ELSE
        t%(i%, j%) = t%(i%, j% - 1)
    END IF
NEXT: NEXT
PRINT "Longitud: " + LTRIM$(STR$(t%(8, 8)))
''', "t(i, j) es la solucion para las i primeras letras de una y las j de otra: si coinciden, diagonal + 1; si no, el mayor de arriba e izquierda.")
ej("Reto lista enlazada", "haga una lista enlazada con un TYPE Nodo (Valor AS INTEGER, Sig AS INTEGER) en una matriz, inserte en orden 30, 10, 20, 40 y 15, borre el 20 y escriba la lista en una linea separada por espacios",
   "10 15 30 40", '''
TYPE Nodo
    Valor AS INTEGER
    Sig AS INTEGER
END TYPE
DIM n(0 TO 10) AS Nodo
FOR i% = 1 TO 5
    READ v%
    n(i%).Valor = v%
    p% = 0
    DO WHILE n(p%).Sig <> 0
        IF n(n(p%).Sig).Valor > v% THEN EXIT DO
        p% = n(p%).Sig
    LOOP
    n(i%).Sig = n(p%).Sig: n(p%).Sig = i%
NEXT
p% = 0
DO WHILE n(p%).Sig <> 0
    IF n(n(p%).Sig).Valor = 20 THEN n(p%).Sig = n(n(p%).Sig).Sig: EXIT DO
    p% = n(p%).Sig
LOOP
l$ = "": p% = n(0).Sig
DO WHILE p% <> 0: l$ = l$ + LTRIM$(STR$(n(p%).Valor)) + " ": p% = n(p%).Sig: LOOP
PRINT RTRIM$(l$)
DATA 30, 10, 20, 40, 15
''', "El nodo 0 es la cabecera (no guarda valor) y Sig = 0 es el final; asi insertar o borrar el primero es igual que los demas.")
ej("Reto arbol binario", "inserte en un arbol binario de busqueda hecho con matrices los numeros 50 30 70 20 40 60 80 y escriba en una linea separados por espacios el recorrido en orden y en otra su altura con el formato Altura: 3",
   "20 30 40 50 60 70 80\nAltura: 3", '''
DECLARE SUB Recorre (n%)
DECLARE FUNCTION Alto% (n%)
DIM SHARED v%(1 TO 7), iz%(1 TO 7), de%(1 TO 7), l$
FOR i% = 1 TO 7
    READ v%(i%)
    IF i% > 1 THEN
        p% = 1
        DO
            IF v%(i%) < v%(p%) THEN
                IF iz%(p%) = 0 THEN iz%(p%) = i%: EXIT DO
                p% = iz%(p%)
            ELSE
                IF de%(p%) = 0 THEN de%(p%) = i%: EXIT DO
                p% = de%(p%)
            END IF
        LOOP
    END IF
NEXT
Recorre 1
PRINT RTRIM$(l$)
PRINT "Altura: " + LTRIM$(STR$(Alto%(1)))
DATA 50, 30, 70, 20, 40, 60, 80
END
SUB Recorre (n%)
    IF n% = 0 THEN EXIT SUB
    Recorre iz%(n%)
    l$ = l$ + LTRIM$(STR$(v%(n%))) + " "
    Recorre de%(n%)
END SUB
FUNCTION Alto% (n%)
    IF n% = 0 THEN Alto% = 0: EXIT FUNCTION
    a% = Alto%(iz%(n%)): b% = Alto%(de%(n%))
    IF a% < b% THEN a% = b%
    Alto% = a% + 1
END FUNCTION
''', "Matrices compartidas para valor, hijo izquierdo y derecho (0 es sin hijo). En orden: izquierda, nodo, derecha. Altura: 1 + la mayor de los hijos.")
ej("Reto interprete de ordenes", "haga un pequeno interprete que lea de DATA las ordenes PON A 5, SUMA A 3, PON B 10, RESTA B A, VER A, VER B (segundo dato numero o variable de una letra) y escriba lo que piden los VER, uno por linea",
   "8\n2", '''
DECLARE FUNCTION Valor% (t$)
DIM SHARED v%(65 TO 90)
DO
    READ o$, a$, b$
    k% = ASC(a$)
    SELECT CASE o$
        CASE "PON": v%(k%) = Valor%(b$)
        CASE "SUMA": v%(k%) = v%(k%) + Valor%(b$)
        CASE "RESTA": v%(k%) = v%(k%) - Valor%(b$)
        CASE "VER": PRINT LTRIM$(STR$(v%(k%)))
        CASE "FIN": EXIT DO
    END SELECT
LOOP
END
DATA PON,A,5, SUMA,A,3, PON,B,10, RESTA,B,A, VER,A,0, VER,B,0, FIN,A,0
FUNCTION Valor% (t$)
    IF t$ >= "A" AND t$ <= "Z" THEN Valor% = v%(ASC(t$)) ELSE Valor% = VAL(t$)
END FUNCTION
''', "Las variables A a Z son una matriz DIM SHARED indexada con ASC; una FUNCTION decide si el dato es letra o numero.")

# Lo que no estaba calculado arriba, por fuerza bruta
def sudoku():
    import itertools
    g = "1000003004000002"; F = list(itertools.permutations("1234")); r = []
    for q in itertools.product(*[[p for p in F if all(g[4*f+c] in ('0', p[c]) for c in range(4))] for f in range(4)]):
        if all(len({q[f][c] for f in range(4)}) == 4 for c in range(4)) and all(len({q[a+i][b+j] for i in (0, 1) for j in (0, 1)}) == 4 for a in (0, 2) for b in (0, 2)): r.append('\n'.join(map(''.join, q)))
    return r
SU = sudoku()
if len(SU) != 1: print('El sudoku tiene', len(SU), 'soluciones'); print(SU[:3])
from functools import lru_cache
@lru_cache(None)
def mon(n): return 0 if n == 0 else 1 + min(mon(n - v) for v in (1, 5, 12, 25) if v <= n)
@lru_cache(None)
def lcs(a, b): return 0 if not a or not b else lcs(a[1:], b[1:]) + 1 if a[0] == b[0] else max(lcs(a[1:], b), lcs(a, b[1:]))
FALTA = {"Reto sudoku de cuatro": SU[0] if SU else '', "Reto cambio optimo": J(mon(n) for n in (16, 30, 63)), "Reto subsecuencia comun": f"Longitud: {lcs('PROGRAMA', 'PANORAMA')}"}
E = [(t, k, w or FALTA[t], s, i, r) for t, k, w, s, i, r in E]

def run(sol):
    with tempfile.TemporaryDirectory() as d:
        f = Path(d) / 'p.bas'; f.write_bytes(sol.replace('\n', '\r\n').encode('ascii')); os.makedirs(Path(d) / 'IA/Lab')
        r = subprocess.run([str(CORRER), str(f)], capture_output=True, cwd=d, timeout=30)
        resto = [x.name for x in (Path(d) / 'IA/Lab').iterdir()]
        return r.returncode, r.stdout.decode('latin-1').replace('\r', ''), resto
clave = lambda t: re.sub('[^a-z0-9]', '_', t.lower())
viejos = {clave(l.split('\t')[0]) for f in (R / 'salida').glob('*.txt') if f.name.startswith(('ejercicios', 'programas_')) and f.name != 'ejercicios12.txt'
          for l in f.read_text('utf-8').split('\n') if '\t' in l}
mal = 0; vistos = set()
for t, k, w, s, i, r in E:
    T = clave('Programa QBASIC: ' + t); c, out, resto = run(s)
    # lo mismo que mira IA.MOD: que el texto este en la salida y que acabe bien; aqui, ademas, que no sobre nada
    e = [x for x, v in (('titulo repetido', T in viejos or T in vistos), ('titulo largo', len(T) > 63), ('codigo %d' % c, c), ('salida', w not in out),
         ('sobra', out.strip() != w.strip() and 'LOCATE' not in s), ('texto largo', len(w) > 290 or len(out) > 1000), ('deja archivos', resto), ('no ascii', not (t + k + w + i).isascii()), ('tab', '\t' in k + w)) if v]
    vistos.add(T)
    if e: mal += 1; print('MAL', t, e, repr(out[:250]), 'se esperaba', repr(w[:250]))
print(len(E), 'ejercicios,', sum(x[5] for x in E), 'retos,', mal, 'mal')
if not mal:
    o = R / 'salida/ejercicios12.txt'
    o.write_bytes(''.join('Programa QBASIC: %s\t%s\t%s\n' % (t, k, w.replace('\n', '\\n')) for t, k, w, s, i, r in E).encode())
    a = R / 'salida/apuntes_ejercicios12.txt'
    a.write_bytes(''.join('\x01Apunte: Programa QBASIC: %s (en QBasic)\tprofesor\nIdea: %s\n%s' % (t, i, '' if r else '```qbasic\n%s\n```\n' % s) for t, k, w, s, i, r in E).encode())
    print(o.stat().st_size, a.stat().st_size)
