# Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
# Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
# Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
# Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE.
"""Fifth QBASIC notes (2026-12-23): three challenges of level 12 that coder fails in IA/Registro/practica.txt.
TAB and POS are QBasic's own words (error 2 in the line of their DIM); its AND looks at both sides (error 9).
They are challenges: the note says the mistake and how to put it right with fragments, not the whole program. The
programs below use those same fragments and are run with modulos/qbasic/prueba/correr.exe.
prog_apunte keeps the last note of a title, so each one repeats the "Idea" of apuntes_ejercicios12.txt.
Usage: python apuntes_qbasic5.py -> salida/apuntes_qbasic5.txt"""
import subprocess, tempfile
from pathlib import Path
S = Path(__file__).with_name('salida')
CORRER = Path(__file__).parent.parent / 'modulos/qbasic/prueba/correr.exe'
G = 'Escribe exactamente el texto pedido. '
W = ('No uses como variable una palabra de QBasic: TAB, POS, VAL, LEN, STR$, MID$, INSTR, TIMER, POINT, SCREEN, COLOR, '
     'NAME, KEY, LINE, DATA, BASE. ')
F1 = 'DIM SHARED txt$, sitio%\n'
F2 = ('FUNCTION Fact%\n    IF MID$(txt$, sitio%, 1) = "(" THEN\n        sitio% = sitio% + 1\n        r% = Expr%\n'
      '        sitio% = sitio% + 1\n    ELSE\n        r% = 0\n        DO WHILE sitio% <= LEN(txt$)\n'
      '            c$ = MID$(txt$, sitio%, 1)\n            IF c$ < "0" OR c$ > "9" THEN EXIT DO\n'
      '            r% = r% * 10 + VAL(c$)\n            sitio% = sitio% + 1\n        LOOP\n    END IF\n    Fact% = r%\nEND FUNCTION\n')
F3 = ('        IF nf% >= 1 AND nf% <= 5 AND nc% >= 1 AND nc% <= 5 THEN\n'
      '            IF MID$(lab$(nf%), nc%, 1) <> "#" AND dist%(nf%, nc%) = 0 THEN\n'
      '                dist%(nf%, nc%) = dist%(f%, c%) + 1\n                fin% = fin% + 1\n'
      '                colaF%(fin%) = nf%\n                colaC%(fin%) = nc%\n            END IF\n        END IF\n')
F4 = 'DIM SHARED t%(3, 3), listo%\n'
F5 = ('SUB Resolver (n%)\n    IF n% = 16 THEN listo% = -1: EXIT SUB\n    f% = n% \\ 4\n    c% = n% MOD 4\n'
      '    IF t%(f%, c%) <> 0 THEN Resolver n% + 1: EXIT SUB\n    FOR v% = 1 TO 4\n        IF Cabe%(f%, c%, v%) THEN\n'
      '            t%(f%, c%) = v%\n            Resolver n% + 1\n            IF listo% THEN EXIT SUB\n'
      '            t%(f%, c%) = 0\n        END IF\n    NEXT\nEND SUB\n')
NOTES = [
 ('Programa QBASIC: Reto expresiones con parentesis',
  'Idea: Expr suma y resta Term, Term multiplica y divide Fact, y Fact es un numero o una Expr entre parentesis.\n'
  'ERROR TUYO: "DIM SHARED pos AS INTEGER" da error de sintaxis en la linea 1: POS es una palabra de QBasic. ' + W +
  'Una FUNCTION devuelve su valor con Expr% = r%, nunca con RETURN. No saltes el numero con LEN(STR$(n)): STR$ pone un '
  'espacio delante; avanza cifra a cifra. Son 3 expresiones: antes de cada una, txt$ = "..." y sitio% = 1.',
  F1 + F2,
  'DECLARE FUNCTION Expr% ()\nDECLARE FUNCTION Term% ()\nDECLARE FUNCTION Fact% ()\n' + F1 +
  'FOR i% = 1 TO 3\n    READ txt$\n    sitio% = 1\n    PRINT LTRIM$(STR$(Expr%))\nNEXT\n'
  'DATA "2+3*4", "(2+3)*4", "100/(2+3)-7"\n'
  'FUNCTION Expr%\n    r% = Term%\n    DO\n        c$ = MID$(txt$, sitio%, 1)\n        IF c$ = "+" THEN\n            sitio% = sitio% + 1\n            r% = r% + Term%\n'
  '        ELSEIF c$ = "-" THEN\n            sitio% = sitio% + 1\n            r% = r% - Term%\n        ELSE\n            EXIT DO\n        END IF\n    LOOP\n    Expr% = r%\nEND FUNCTION\n'
  'FUNCTION Term%\n    r% = Fact%\n    DO\n        c$ = MID$(txt$, sitio%, 1)\n        IF c$ = "*" THEN\n            sitio% = sitio% + 1\n            r% = r% * Fact%\n'
  '        ELSEIF c$ = "/" THEN\n            sitio% = sitio% + 1\n            r% = r% \\ Fact%\n        ELSE\n            EXIT DO\n        END IF\n    LOOP\n    Term% = r%\nEND FUNCTION\n' + F2),
 ('Programa QBASIC: Reto camino mas corto',
  'Idea: Guarda en una cola las casillas por visitar y en una matriz la distancia + 1 (0 es sin visitar). Las lineas con '
  '# en DATA van entre comillas.\n'
  'ERROR TUYO: "IF nf >= 1 AND ... AND laberinto(nf, nc) <> ..." da subindice fuera de rango (error 9): el AND de QBasic '
  'evalua SIEMPRE los dos lados y lee la casilla 0. Los limites van en un IF y la casilla en otro IF dentro. Usa una '
  'cola para filas y otra para columnas, y copia bien el laberinto: 5 cadenas, no casilla a casilla. Al final escribe la '
  'distancia de E menos 1.',
  F3,
  'DIM lab$(5), dist%(5, 5), colaF%(30), colaC%(30)\nFOR i% = 1 TO 5: READ lab$(i%): NEXT\nini% = 1: fin% = 1\n'
  'colaF%(1) = 1: colaC%(1) = 1: dist%(1, 1) = 1\nDO WHILE ini% <= fin%\n    f% = colaF%(ini%): c% = colaC%(ini%): ini% = ini% + 1\n'
  '    FOR k% = 1 TO 4\n        nf% = f%: nc% = c%\n        IF k% = 1 THEN nf% = f% - 1\n        IF k% = 2 THEN nf% = f% + 1\n'
  '        IF k% = 3 THEN nc% = c% - 1\n        IF k% = 4 THEN nc% = c% + 1\n' + F3 +
  '    NEXT\nLOOP\nPRINT "Pasos:"; dist%(5, 5) - 1\nDATA "S.#..", ".#...", "...#.", "##.#.", "....E"\n'),
 ('Programa QBASIC: Reto sudoku de cuatro',
  'Idea: Numera las casillas de 0 a 15; en cada vacia prueba 1 a 4 si cabe en su fila, columna y bloque, llama a la '
  'siguiente y, al volver, la deja a 0. Una bandera compartida para al encontrar la solucion.\n'
  'ERROR TUYO: "DIM SHARED tab(3, 3)" da error de sintaxis en la linea 1: TAB es una palabra de QBasic. ' + W +
  'Para salir de una SUB es EXIT SUB, no RETURN. Los datos son 1000 / 0030 / 0400 / 0002: copialos tal cual. Cada fila '
  'se escribe en una sola linea: junta las 4 cifras en una cadena y haz un solo PRINT.',
  F4 + F5,
  'DECLARE SUB Resolver (n%)\nDECLARE FUNCTION Cabe% (f%, c%, v%)\n' + F4 +
  'FOR f% = 0 TO 3\n    READ l$\n    FOR c% = 0 TO 3: t%(f%, c%) = VAL(MID$(l$, c% + 1, 1)): NEXT\nNEXT\nResolver 0\n'
  'FOR f% = 0 TO 3\n    l$ = ""\n    FOR c% = 0 TO 3: l$ = l$ + LTRIM$(STR$(t%(f%, c%))): NEXT\n    PRINT l$\nNEXT\n'
  'DATA "1000", "0030", "0400", "0002"\n'
  'FUNCTION Cabe% (f%, c%, v%)\n    Cabe% = -1\n    FOR i% = 0 TO 3\n        IF t%(f%, i%) = v% OR t%(i%, c%) = v% THEN Cabe% = 0\n'
  '        IF t%((f% \\ 2) * 2 + i% \\ 2, (c% \\ 2) * 2 + i% MOD 2) = v% THEN Cabe% = 0\n    NEXT\nEND FUNCTION\n' + F5),
]
lines = (S / 'ejercicios12.txt').read_text(encoding='utf-8').split('\n')
out, bad = '', 0
for title, why, part, code in NOTES:
    want = [l.split('\t')[2] for l in lines if l.startswith(title + '\t')][0].replace('\\n', '\n')
    with tempfile.TemporaryDirectory() as d:
        f = Path(d) / 'prog.bas'
        f.write_text(code.replace('\n', '\r\n'), encoding='latin-1')
        got = subprocess.run([str(CORRER), str(f)], capture_output=True, cwd=d, timeout=30, stdin=subprocess.DEVNULL).stdout.decode('latin-1').replace('\r', '')
    ok = want in got and 'Error' not in got
    bad += not ok
    e = f'\x01Apunte: {title} (en QBasic)\tprofesor\n{G}{why}\nUn trozo que funciona:\n```qbasic\n{part}```\n'
    print(title, 'OK' if ok else 'MAL ' + repr(got[:300]), len(e.encode()))
    assert e.isascii()
    out += e
assert not bad
(S / 'apuntes_qbasic5.txt').write_text(out, encoding='ascii', newline='\n')
