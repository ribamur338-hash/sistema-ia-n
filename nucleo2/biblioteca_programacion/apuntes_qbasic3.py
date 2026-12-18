# Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
# Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
# Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
# Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE.
"""Third QBASIC notes (2026-12-17): coder had 28 of 30 and went round the last two for hours. Its failures in
IA/Registro/practica.txt: SUB Main never called, a variable with the FUNCTION's own name inside it (a call without
arguments: "numero de argumentos no valido"), STR$ with its leading space, the binary built backwards, Replace$ (not in
QBasic 1.1) and frase1$ written frase1%. Each note run with modulos/qbasic/prueba/correr.exe against the expected text.
Usage: python apuntes_qbasic3.py -> salida/apuntes_qbasic3.txt"""
import subprocess, tempfile
from pathlib import Path
S = Path(__file__).with_name('salida')
CORRER = Path(__file__).parent.parent / 'modulos/qbasic/prueba/correr.exe'
G = 'Escribe exactamente el texto pedido, sin espacios de mas: numeros con LTRIM$(STR$(n)) unidos con +. '
NOTES = [
 ('Programa QBASIC: Pasar a binario',
  'Sin SUB Main: el programa empieza en la primera linea y termina con END antes de las FUNCTION. Dentro de la FUNCTION '
  'no uses una variable con su mismo nombre (binario$ es Binario$: se llamaria a si misma sin argumentos); usa otra, '
  'como r$, y asigna el nombre solo al final. Cada cifra con CHR$(48 + n MOD 2) (sin espacio) delante de lo que hay, '
  'para que no quede al reves. Copia n a otra variable antes de dividirla.',
  'DECLARE FUNCTION Binario$ (n)\nPRINT Binario$(5) + " " + Binario$(10) + " " + Binario$(255)\nEND\n\n'
  'FUNCTION Binario$ (n)\n    m = n\n    r$ = ""\n    IF m = 0 THEN r$ = "0"\n    DO WHILE m > 0\n'
  '        r$ = CHR$(48 + (m MOD 2)) + r$\n        m = m \\ 2\n    LOOP\n    Binario$ = r$\nEND FUNCTION\n'),
 ('Programa QBASIC: Palindromo',
  'QBasic 1.1 no tiene Replace$: quita los espacios recorriendo con MID$ y juntando las letras que no son " ". '
  'Minusculas con LCASE$. El sufijo es parte del nombre: f$ (texto) y f% son variables distintas, usa siempre el mismo. '
  'Sin SUB Main y con END antes de la FUNCTION.',
  'DECLARE FUNCTION EsPalindromo% (t$)\nIF EsPalindromo%("Anita lava la tina") THEN PRINT "SI" ELSE PRINT "NO"\n'
  'IF EsPalindromo%("Hola mundo") THEN PRINT "SI" ELSE PRINT "NO"\nEND\n\n'
  'FUNCTION EsPalindromo% (t$)\n    s$ = ""\n    FOR i = 1 TO LEN(t$)\n        c$ = LCASE$(MID$(t$, i, 1))\n'
  '        IF c$ <> " " THEN s$ = s$ + c$\n    NEXT i\n    n = LEN(s$)\n    EsPalindromo% = -1\n'
  '    FOR i = 1 TO n \\ 2\n        IF MID$(s$, i, 1) <> MID$(s$, n - i + 1, 1) THEN EsPalindromo% = 0\n    NEXT i\n'
  'END FUNCTION\n'),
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
p = S / 'apuntes_qbasic3.txt'
p.write_text(out, encoding='utf-8', newline='\n')
print(p.name, len(out))
