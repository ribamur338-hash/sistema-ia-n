# Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
# Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
# Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
# Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE.
"""Fourth QBASIC notes (2026-12-21): level 12 at 78/115, coder stuck on three even with apuntes_ejercicios12 in front.
Its failures in IA/Registro/practica.txt: in Ordenar por insercion "DO WHILE j% >= 0 AND a%(j%) < v%" (QBasic's AND
does not short-circuit: a%(-1), error 9) or "j% > 0" (skips a%(0)); in Constantes y tipos PRINT "x"; USING ... (error 2)
and SUB with empty parentheses; in Salir de bucles anidados DIM SHARED x% = 0 (error 2). Each note run with
modulos/qbasic/prueba/correr.exe against the expected text of ejercicios12.txt.
Usage: python apuntes_qbasic4.py -> salida/apuntes_qbasic4.txt"""
import subprocess, tempfile
from pathlib import Path
S = Path(__file__).with_name('salida')
CORRER = Path(__file__).parent.parent / 'modulos/qbasic/prueba/correr.exe'
G = 'Escribe exactamente el texto pedido. Sin SUB: el programa va de arriba abajo. '
NOTES = [
 ('Programa QBASIC: Ordenar por insercion',
  'ERROR TUYO: "DO WHILE j% >= 0 AND a%(j%) < v%" falla porque el AND de QBasic evalua los dos lados y mira a%(-1) '
  '(error 9). Y con "j% > 0" nunca compara con a%(0). Arreglo: el bucle solo pregunta j% >= 0 y la comparacion va en '
  'un IF aparte con EXIT DO. Indices de 0 a 6 y una sola linea con los numeros separados por espacio.',
  'DIM a%(0 TO 6)\nFOR i% = 0 TO 6\n    READ a%(i%)\nNEXT\nFOR i% = 1 TO 6\n    v% = a%(i%)\n    j% = i% - 1\n'
  '    DO WHILE j% >= 0\n        IF a%(j%) >= v% THEN EXIT DO\n        a%(j% + 1) = a%(j%)\n        j% = j% - 1\n'
  '    LOOP\n    a%(j% + 1) = v%\nNEXT\nl$ = ""\nFOR i% = 0 TO 6\n    l$ = l$ + LTRIM$(STR$(a%(i%))) + " "\nNEXT\n'
  'PRINT RTRIM$(l$)\nDATA 12, 45, 7, 33, 21, 98, 3\n'),
 ('Programa QBASIC: Constantes y tipos',
  'ERROR TUYO: PRINT "Total: "; USING "###.##"; x da error de sintaxis: USING va justo detras de PRINT y nunca en '
  'medio. Escribe el texto en un PRINT que acaba en ; y el numero en otro PRINT USING. El texto es "Total:" sin espacio: '
  'la mascara ###.## ya rellena por la izquierda. Sin SUB (y nunca SUB Nombre() con parentesis vacios).',
  'CONST IVA = 21\nFOR i% = 1 TO 3\n    READ p#\n    PRINT "Total:";\n    PRINT USING "###.##"; p# * (100 + IVA) / 100\n'
  'NEXT\nDATA 10, 49.99, 200\n'),
 ('Programa QBASIC: Salir de bucles anidados',
  'ERROR TUYO: DIM SHARED salir% = 0 no existe (error de sintaxis): en QBasic DIM no da valor. Escribe hay% = 0 en su '
  'propia linea. EXIT FOR solo sale del FOR de dentro; despues del NEXT de dentro, IF hay% THEN EXIT FOR sale del de '
  'fuera. Escribe el resultado al final, una sola vez.',
  'hay% = 0\nFOR a% = 1 TO 20\n    FOR b% = a% TO 20\n        IF a% * b% = 91 THEN hay% = -1: EXIT FOR\n    NEXT\n'
  '    IF hay% THEN EXIT FOR\nNEXT\nPRINT LTRIM$(STR$(a%)) + " x " + LTRIM$(STR$(b%))\n'),
]
lines = (S / 'ejercicios12.txt').read_text(encoding='utf-8').split('\n')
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
p = S / 'apuntes_qbasic4.txt'
p.write_text(out, encoding='utf-8', newline='\n')
print(p.name, len(out))
