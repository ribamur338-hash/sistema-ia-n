# Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
# Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
# Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
# Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE.
"""First QBASIC notes (IA/Registro/practica.txt, 2026-12-14): coder wrote FreeBASIC / Visual Basic, not QBasic.
Suma del 1 al 100 (FOR i AS INTEGER), Factorial con FUNCTION (PRINT left spaces round the numbers), Numeros primos
(AS BOOLEAN, TRUE/FALSE, an array used in a SUB without DIM SHARED). Each note is run with modulos/qbasic/prueba/
correr.exe against the exercise's expected text. Usage: python apuntes_qbasic1.py -> salida/apuntes_qbasic1.txt"""
import subprocess, tempfile
from pathlib import Path
S = Path(__file__).with_name('salida')
CORRER = Path(__file__).parent.parent / 'modulos/qbasic/prueba/correr.exe'
NOTES = [
 ('Programa QBASIC: Suma del 1 al 100',
  'Es QBasic 1.1, no FreeBASIC: "FOR i AS INTEGER = 1 TO 100" da error de sintaxis. El FOR es "FOR i = 1 TO 100" y '
  'el tipo va en el sufijo (s& es entero largo) o en un DIM aparte. Para escribir el numero sin espacios: '
  'LTRIM$(STR$(s&)) y unir con +.',
  's& = 0\nFOR i = 1 TO 100\n    s& = s& + i\nNEXT i\nPRINT "Suma: " + LTRIM$(STR$(s&))\n'),
 ('Programa QBASIC: Factorial con FUNCTION',
  'PRINT "10! = "; f# escribe "10! =  3628800 " (un espacio delante y otro detras del numero), y no vale. Construye '
  'la linea con LTRIM$(STR$(...)) y +. Recorre de 0 a 12 como pide el enunciado.',
  'DECLARE FUNCTION Fact# (n%)\nFOR i% = 0 TO 12\n    PRINT LTRIM$(STR$(i%)) + "! = " + LTRIM$(STR$(Fact#(i%)))\nNEXT i%\nEND\n\n'
  'FUNCTION Fact# (n%)\n    IF n% <= 1 THEN Fact# = 1 ELSE Fact# = n% * Fact#(n% - 1)\nEND FUNCTION\n'),
 ('Programa QBASIC: Numeros primos',
  'En QBasic no existen AS BOOLEAN, TRUE ni FALSE: usa enteros, -1 (cierto) y 0 (falso). Si un SUB usa una matriz '
  'del programa principal, declarala con DIM SHARED; si no, el SUB no la ve. Lo mas sencillo es no usar SUB: junta '
  'los numeros en una cadena y escribela al final sin el espacio sobrante.',
  'DIM SHARED primo%(50)\nFOR n = 2 TO 49: primo%(n) = -1: NEXT n\nFOR n = 2 TO 7\n    IF primo%(n) THEN\n'
  '        FOR m = n * n TO 49 STEP n: primo%(m) = 0: NEXT m\n    END IF\nNEXT n\nl$ = ""\nFOR n = 2 TO 49\n'
  '    IF primo%(n) THEN l$ = l$ + LTRIM$(STR$(n)) + " "\nNEXT n\nPRINT RTRIM$(l$)\n')]
lines = (S / 'programas_qb.txt').read_text(encoding='utf-8').split('\n')
out = ''
for title, why, code in NOTES:
    want = [l.split('\t')[2] for l in lines if l.startswith(title + '\t')][0].replace('\\n', '\n')
    with tempfile.TemporaryDirectory() as d:
        f = Path(d) / 'prog.bas'
        f.write_text(code.replace('\n', '\r\n'), encoding='latin-1')
        got = subprocess.run([str(CORRER), str(f)], capture_output=True, cwd=d, timeout=30).stdout.decode('latin-1').replace('\r', '')
    print(title, 'OK' if want in got else 'MAL ' + repr(got[:200]))
    assert want in got
    e = f'\x01Apunte: {title} (en QBasic)\tprofesor\n{why}\n```qbasic\n{code}```\n'
    assert len(e.encode()) < 1600, (title, len(e.encode()))   # prog_apunte keeps 1600 bytes
    out += e
p = S / 'apuntes_qbasic1.txt'
p.write_text(out, encoding='utf-8', newline='\n')
print(p.name, len(out))
