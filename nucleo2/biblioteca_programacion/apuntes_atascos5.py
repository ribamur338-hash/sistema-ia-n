# Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
# Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
# Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
# Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE.
"""Fifth set of notes for the HP's coder (practica.txt, 2026-12-02): its mistake and the reference solution. Written as
IA/Programacion/apuntes_atascos5.txt. Usage: python apuntes_atascos5.py  ->  salida/apuntes_atascos5.txt"""
from pathlib import Path
S = Path(__file__).with_name('salida')
from ejercicios2 import EXERCISES2
from ejercicios4 import E

WHY = {
    'Leer JSON sencillo': 'Leer JSON: usa una sola posicion i compartida y una funcion interna v() que lee un valor y avanza i. '
                          'Salta los espacios antes de cada cosa. Objetos y listas llaman otra vez a v().',
    'Cambiar de base': 'Cambiar de base: el texto puede venir en mayusculas ("ZZ"). Si restas el codigo de "a" a una "Z" sale '
                       'un valor negativo. Pasa primero el texto a minusculas con toLowerCase().',
}
out = []
for x in list(EXERCISES2) + list(E):
    if x[0] in WHY:
        out.append(f'\x01Apunte: {x[0]} (en JavaScript)\tprofesor\n{WHY[x[0]]}\nEjemplo resuelto:\n```javascript\n{x[3]}\n```\n')
assert len(out) == len(WHY), len(out)
assert all(len(o.encode()) < 1550 for o in out), [len(o) for o in out]   # prog_apunte keeps 1600 bytes
p = S / 'apuntes_atascos5.txt'
p.write_text(''.join(out), encoding='utf-8', newline='\n')
print(p, [len(o) for o in out])
