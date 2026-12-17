# Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
# Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
# Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
# Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE.
"""Fourth set of notes for the HP's coder (practica.txt, 2026-12-01), with the exact mistake of its attempt and the
reference solution of ejercicios2.py. Written as IA/Programacion/apuntes_atascos4.txt (the service does not overwrite,
so a new name). Usage: python apuntes_atascos4.py  ->  salida/apuntes_atascos4.txt"""
from pathlib import Path
from ejercicios2 import EXERCISES2

WHY = {
    'Agenda': 'Agenda: no cambies los nombres al guardarlos. Si guardas nombre.toLowerCase(), "Ana" pasa a "ana" y buscar ya '
              'no puede devolver "Ana" tal cual. Guarda el nombre como llega; solo al comparar pasa los dos a minusculas: '
              'n.toLowerCase().indexOf(p.toLowerCase())===0. Y ordena tambien sin mirar mayusculas.',
    'Cuenta bancaria': 'Cuenta bancaria: una propiedad y un metodo no pueden llamarse igual. Si en el constructor pones '
                       'this.saldo = 100, tapa el metodo saldo() y c.saldo() da "TypeError: not a function". Guarda el '
                       'dinero con otro nombre (this.s o this._saldo) y que saldo() lo devuelva. No lances error en el '
                       'constructor: la prueba no lo pide.',
}

out = []
for title, task, test, ref in EXERCISES2:
    if title in WHY:
        out.append(f'\x01Apunte: {title} ({task.split(" con ")[0]})\tprofesor\n{WHY[title]}\nEjemplo resuelto: {task}:\n```javascript\n{ref}\n```\n')
assert len(out) == len(WHY), 'falta algun ejercicio'
p = Path(__file__).with_name('salida') / 'apuntes_atascos4.txt'
p.write_text(''.join(out), encoding='utf-8')
print(p, len(out), 'apuntes', p.stat().st_size, 'bytes')
