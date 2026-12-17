# Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
# Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
# Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
# Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE.
"""Second QBASIC notes (2026-12-15): coder had 15 of 30. Its failures in IA/Registro/practica.txt: "_" to split a line
(not in QBasic 1.1), a stack index starting at -1, counting with ASC-65 and reading with i, output not exactly the one
asked. One note for each of the last 15 exercises, each run with modulos/qbasic/prueba/correr.exe against the expected
text. Usage: python apuntes_qbasic2.py -> salida/apuntes_qbasic2.txt"""
import subprocess, tempfile
from pathlib import Path
S = Path(__file__).with_name('salida')
CORRER = Path(__file__).parent.parent / 'modulos/qbasic/prueba/correr.exe'
G = 'Escribe exactamente el texto pedido, sin espacios de mas: numeros con LTRIM$(STR$(n)) unidos con +. '
NOTES = [
 ('Programa QBASIC: Piramide centrada',
  'SPACE$(n) da n espacios y STRING$(n, "*") n asteriscos.',
  'FOR i = 1 TO 4\n    PRINT SPACE$(4 - i) + STRING$(2 * i - 1, "*")\nNEXT i\n'),
 ('Programa QBASIC: Registro con TYPE',
  'El TYPE se define antes de usarlo; STRING * 10 rellena con espacios, asi que quitalos con RTRIM$ al escribir.',
  'TYPE Persona\n    Nombre AS STRING * 10\n    Edad AS INTEGER\nEND TYPE\nDIM p(1 TO 3) AS Persona\n'
  'p(1).Nombre = "Ana": p(1).Edad = 34\np(2).Nombre = "Luis": p(2).Edad = 19\np(3).Nombre = "Eva": p(3).Edad = 52\n'
  'm = 1\nFOR i = 2 TO 3\n    IF p(i).Edad > p(m).Edad THEN m = i\nNEXT i\nPRINT "Mayor: " + RTRIM$(p(m).Nombre)\n'),
 ('Programa QBASIC: Escribir y leer archivo',
  'Cierra con CLOSE #1 antes de abrirlo otra vez; lee con LINE INPUT #1 mientras NOT EOF(1).',
  'OPEN "IA/Lab/prueba_qb.txt" FOR OUTPUT AS #1\nPRINT #1, "uno"\nPRINT #1, "dos"\nPRINT #1, "tres"\nCLOSE #1\n'
  'OPEN "IA/Lab/prueba_qb.txt" FOR INPUT AS #1\nn = 0\nDO WHILE NOT EOF(1)\n    LINE INPUT #1, l$\n    n = n + 1\nLOOP\nCLOSE #1\n'
  'PRINT "Lineas: " + LTRIM$(STR$(n))\n'),
 ('Programa QBASIC: Contar palabras',
  'Una palabra empieza donde hay una letra y antes habia un espacio (o es el principio).',
  't$ = "  el   perro  come  pan "\nn = 0: antes$ = " "\nFOR i = 1 TO LEN(t$)\n    c$ = MID$(t$, i, 1)\n'
  '    IF c$ <> " " AND antes$ = " " THEN n = n + 1\n    antes$ = c$\nNEXT i\nPRINT "Palabras: " + LTRIM$(STR$(n))\n'),
 ('Programa QBASIC: Cifrado Cesar',
  'Con MOD 26 la Z vuelve a la A; lo que no es mayuscula se copia igual. La FUNCTION va despues del programa principal, '
  'con DECLARE al principio.',
  'DECLARE FUNCTION Cesar$ (t$, k)\nPRINT Cesar$("HOLA ZETA", 3)\nEND\n\nFUNCTION Cesar$ (t$, k)\n    r$ = ""\n'
  '    FOR i = 1 TO LEN(t$)\n        c$ = MID$(t$, i, 1)\n        IF c$ >= "A" AND c$ <= "Z" THEN c$ = CHR$((ASC(c$) - 65 + k) MOD 26 + 65)\n'
  '        r$ = r$ + c$\n    NEXT i\n    Cesar$ = r$\nEND FUNCTION\n'),
 ('Programa QBASIC: Matriz traspuesta',
  'La traspuesta t(j, i) = m(i, j); escribe cada fila juntando los numeros en una cadena.',
  'DIM m(1 TO 2, 1 TO 3), t(1 TO 3, 1 TO 2)\nk = 1\nFOR i = 1 TO 2: FOR j = 1 TO 3: m(i, j) = k: k = k + 1: NEXT j: NEXT i\n'
  'FOR i = 1 TO 2: FOR j = 1 TO 3: t(j, i) = m(i, j): NEXT j: NEXT i\nFOR i = 1 TO 3\n'
  '    PRINT LTRIM$(STR$(t(i, 1))) + " " + LTRIM$(STR$(t(i, 2)))\nNEXT i\n'),
 ('Programa QBASIC: Busqueda binaria',
  'Lee los numeros con DATA y READ; la posicion es el indice de 1 a 10. Mitad con division entera: (lo + hi) \\ 2.',
  'DECLARE FUNCTION Busca% (x)\nDIM SHARED v(1 TO 10)\nFOR i = 1 TO 10: READ v(i): NEXT i\n'
  'DATA 2,5,8,12,16,23,38,56,72,91\nFOR k = 1 TO 2\n    READ x\n    p = Busca%(x)\n'
  '    IF p THEN PRINT LTRIM$(STR$(x)) + " en la posicion " + LTRIM$(STR$(p)) ELSE PRINT LTRIM$(STR$(x)) + " no esta"\n'
  'NEXT k\nDATA 23,40\nEND\n\nFUNCTION Busca% (x)\n    lo = 1: hi = 10: Busca% = 0\n    DO WHILE lo <= hi\n'
  '        md = (lo + hi) \\ 2\n        IF v(md) = x THEN Busca% = md: EXIT FUNCTION\n'
  '        IF v(md) < x THEN lo = md + 1 ELSE hi = md - 1\n    LOOP\nEND FUNCTION\n'),
 ('Programa QBASIC: Torres de Hanoi',
  'El contador lo tienen que ver la SUB y el programa: DIM SHARED. Cada llamada mueve n-1, el disco y n-1 otra vez.',
  'DECLARE SUB Hanoi (n, de$, a$, por$)\nDIM SHARED mov&\nmov& = 0\nHanoi 10, "A", "C", "B"\n'
  'PRINT "Movimientos: " + LTRIM$(STR$(mov&))\nEND\n\nSUB Hanoi (n, de$, a$, por$)\n    IF n = 0 THEN EXIT SUB\n'
  '    Hanoi n - 1, de$, por$, a$\n    mov& = mov& + 1\n    Hanoi n - 1, por$, a$, de$\nEND SUB\n'),
 ('Programa QBASIC: Numeros romanos',
  'Tabla de valores de mayor a menor con sus letras (incluye 900 CM, 400 CD, 90 XC, 40 XL, 9 IX, 4 IV) y resta mientras quepa. RESTORE mueve la lectura de DATA para todo el programa: lee antes tus numeros.',
  'DECLARE FUNCTION Romano$ (n)\nDIM x(1 TO 5)\nFOR i = 1 TO 5: READ x(i): NEXT i\nr$ = ""\nFOR i = 1 TO 5\n    r$ = r$ + Romano$(x(i)) + " "\nNEXT i\n'
  'PRINT RTRIM$(r$)\nDATA 4,9,14,1994,2024\nEND\n\nFUNCTION Romano$ (n)\n    v = n: s$ = ""\n'
  '    RESTORE Valores\n    FOR i = 1 TO 13\n        READ a, l$\n        DO WHILE v >= a: s$ = s$ + l$: v = v - a: LOOP\n    NEXT i\n'
  '    Romano$ = s$\nEND FUNCTION\nValores:\n'
  'DATA 1000,M,900,CM,500,D,400,CD,100,C,90,XC,50,L,40,XL,10,X,9,IX,5,V,4,IV,1,I\n'),
 ('Programa QBASIC: Criba de Eratostenes',
  'Marca con -1 los posibles y tacha los multiplos desde n*n; luego cuenta.',
  'DIM p(1 TO 1000)\nFOR i = 2 TO 1000: p(i) = -1: NEXT i\nFOR i = 2 TO 31\n'
  '    IF p(i) THEN FOR j = i * i TO 1000 STEP i: p(j) = 0: NEXT j\nNEXT i\nc = 0\n'
  'FOR i = 2 TO 1000: IF p(i) THEN c = c + 1\nNEXT i\nPRINT "Primos: " + LTRIM$(STR$(c))\n'),
 ('Programa QBASIC: Mayusculas de cada palabra',
  'Una linea de QBasic no se puede partir. Usa UCASE$ y LCASE$ letra a letra: mayuscula si antes habia un espacio.',
  'DECLARE FUNCTION Titulo$ (t$)\nPRINT Titulo$("el GRAN libro de QBASIC")\nEND\n\nFUNCTION Titulo$ (t$)\n'
  '    r$ = "": antes$ = " "\n    FOR i = 1 TO LEN(t$)\n        c$ = MID$(t$, i, 1)\n'
  '        IF antes$ = " " THEN r$ = r$ + UCASE$(c$) ELSE r$ = r$ + LCASE$(c$)\n        antes$ = c$\n    NEXT i\n'
  '    Titulo$ = r$\nEND FUNCTION\n'),
 ('Programa QBASIC: Errores con ON ERROR',
  'El texto es "Error numero 11" sin tilde y con un solo espacio: une con + y LTRIM$(STR$(ERR)). Despues escribe Fin. '
  'La etiqueta del error va despues de END.',
  'ON ERROR GOTO Fallo\nx = 10 / 0\nPRINT "Fin"\nEND\n\nFallo:\n    PRINT "Error numero " + LTRIM$(STR$(ERR))\n    RESUME NEXT\n'),
 ('Programa QBASIC: Cuadrado magico',
  'En QBasic 1.1 no se puede partir una linea con _ . Suma en bucles y compara cada suma con la primera fila.',
  'DIM m(1 TO 3, 1 TO 3)\nFOR i = 1 TO 3: FOR j = 1 TO 3: READ m(i, j): NEXT j: NEXT i\nDATA 2,7,6,9,5,1,4,3,8\n'
  'obj = m(1, 1) + m(1, 2) + m(1, 3): ok = -1\nFOR i = 1 TO 3\n    f = 0: c = 0\n'
  '    FOR j = 1 TO 3: f = f + m(i, j): c = c + m(j, i): NEXT j\n    IF f <> obj OR c <> obj THEN ok = 0\nNEXT i\n'
  'd1 = m(1, 1) + m(2, 2) + m(3, 3): d2 = m(1, 3) + m(2, 2) + m(3, 1)\nIF d1 <> obj OR d2 <> obj THEN ok = 0\n'
  'IF ok THEN PRINT "Magico: " + LTRIM$(STR$(obj)) ELSE PRINT "No es magico"\n'),
 ('Programa QBASIC: Quicksort recursivo',
  'Una matriz se pasa a una SUB con a() y se declara (a(), lo, hi); en QBasic 1.1 no se escribe AS INTEGER en los '
  'parametros con sufijo. Recursivo: parte por un pivote y llama a Quick con cada mitad.',
  'DECLARE SUB Quick (a(), lo, hi)\nDIM v(1 TO 8)\nFOR i = 1 TO 8: READ v(i): NEXT i\nDATA 33,10,55,71,29,3,18,42\n'
  'Quick v(), 1, 8\nr$ = ""\nFOR i = 1 TO 8: r$ = r$ + LTRIM$(STR$(v(i))) + " ": NEXT i\nPRINT RTRIM$(r$)\nEND\n\n'
  'SUB Quick (a(), lo, hi)\n    IF lo >= hi THEN EXIT SUB\n    p = a(hi): i = lo - 1\n    FOR j = lo TO hi - 1\n'
  '        IF a(j) < p THEN i = i + 1: SWAP a(i), a(j)\n    NEXT j\n    SWAP a(i + 1), a(hi)\n'
  '    Quick a(), lo, i\n    Quick a(), i + 2, hi\nEND SUB\n'),
 ('Programa QBASIC: Contar letras',
  'Guarda y lee con el mismo indice: c(ASC(l$)) al contar y c(i) con i de 65 a 90 al escribir; la letra es CHR$(i).',
  'DIM c(65 TO 90)\nt$ = "BANANA"\nFOR i = 1 TO LEN(t$)\n    k = ASC(MID$(t$, i, 1))\n    c(k) = c(k) + 1\nNEXT i\n'
  'r$ = ""\nFOR i = 65 TO 90\n    IF c(i) > 0 THEN r$ = r$ + CHR$(i) + "=" + LTRIM$(STR$(c(i))) + " "\nNEXT i\nPRINT RTRIM$(r$)\n'),
]
lines = (S / 'programas_qb.txt').read_text(encoding='utf-8').split('\n')
out = ''
for title, why, code in NOTES:
    want = [l.split('\t')[2] for l in lines if l.startswith(title + '\t')][0].replace('\\n', '\n')
    with tempfile.TemporaryDirectory() as d:
        (Path(d) / 'IA' / 'Lab').mkdir(parents=True)
        f = Path(d) / 'prog.bas'
        f.write_text(code.replace('\n', '\r\n'), encoding='latin-1')
        got = subprocess.run([str(CORRER), str(f)], capture_output=True, cwd=d, timeout=30).stdout.decode('latin-1').replace('\r', '')
    ok = want in got and 'Error' not in got.replace('Error numero 11', '')
    print(title, 'OK' if ok else 'MAL ' + repr(got[:300]))
    if not ok: continue
    e = f'\x01Apunte: {title} (en QBasic)\tprofesor\n{G}{why}\n```qbasic\n{code}```\n'
    assert len(e.encode()) < 1600, (title, len(e.encode()))   # prog_apunte keeps 1600 bytes
    out += e
p = S / 'apuntes_qbasic2.txt'
p.write_text(out, encoding='utf-8', newline='\n')
print(p.name, len(out))
